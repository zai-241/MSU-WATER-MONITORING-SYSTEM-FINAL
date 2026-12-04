// =============================================================================
// === a09_logging.ino: LOGGING ===
// logSystemEvent, duplicate suppression, the local time string and the RAM buffer that keeps
// critical and error logs while offline.
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

// =================================================================================
// Optimized Categorized Logging & Duplicate Suppression Definitions
// =================================================================================
String getLogLevelStr(LogLevel l) {
  switch (l) {
  case LEVEL_INFO:
    return "INFO";
  case LEVEL_WARNING:
    return "WARNING";
  case LEVEL_ERROR:
    return "ERROR";
  case LEVEL_CRITICAL:
    return "CRITICAL";
  }
  return "INFO";
}

LogTracker lastLoggedEvent = {"", "", 0};

bool shouldSuppressLog(String action, String details) {
  unsigned long now = millis();
  if (action == lastLoggedEvent.lastAction &&
      details == lastLoggedEvent.lastDetails) {
    if (now - lastLoggedEvent.lastTime < LOG_DUPLICATE_COOLDOWN) {
      return true;
    }
  }
  return false;
}

// ==========================================
// Helper: Get Formatted Time String
// ==========================================
String getTimeString() {
  if (!timeInitialized) {
    return String(millis()) + "ms";
  }
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return String(millis()) + "ms";
  }
  char timeStringBuff[50];
  strftime(timeStringBuff, sizeof(timeStringBuff), "%Y-%m-%d %H:%M:%S",
           &timeinfo);
  return String(timeStringBuff);
}

// ==========================================
// RAM Ring Buffer for Offline Critical & Error Logs (20 entries)
// ==========================================
const int RAM_LOG_BUFFER_SIZE = 20;
String ramLogBuffer[RAM_LOG_BUFFER_SIZE];
int ramLogHead = 0;
int ramLogTail = 0;
int ramLogCount = 0;

void pushRamLog(const String &payload) {
  if (sensorDataMutex &&
      xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    ramLogBuffer[ramLogHead] = payload;
    ramLogHead = (ramLogHead + 1) % RAM_LOG_BUFFER_SIZE;
    if (ramLogCount < RAM_LOG_BUFFER_SIZE) {
      ramLogCount++;
    } else {
      ramLogTail = (ramLogTail + 1) % RAM_LOG_BUFFER_SIZE;
      DEBUG_PRINTLN(
          "[RamLogBuffer] 20-entry buffer full. Oldest log overwritten.");
    }
    DEBUG_PRINTF(
        "[RamLogBuffer] Buffered critical/error log. Buffer count: %d/%d\n",
        ramLogCount, RAM_LOG_BUFFER_SIZE);
    xSemaphoreGive(sensorDataMutex);
  }
}

void flushRamLogBuffer() {
  if (ramLogCount == 0)
    return;
  if (!isNetworkConnected())
    return;
  if (!ensureFirebaseAuth())
    return;

  DEBUG_PRINTF("[RamLogBuffer] Firebase reconnected. Flushing %d buffered "
               "log(s) to /logs...\n",
               ramLogCount);

  while (ramLogCount > 0) {
    if (!isNetworkConnected()) {
      DEBUG_PRINTLN("[RamLogBuffer] Network connection interrupted during "
                    "flush. Pausing.");
      break;
    }

    String payload = "";
    if (sensorDataMutex &&
        xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
      if (ramLogCount > 0) {
        payload = ramLogBuffer[ramLogTail];
      }
      xSemaphoreGive(sensorDataMutex);
    }
    if (payload.length() == 0)
      break;

    WiFiClientSecure secureClient;
    prepareTlsClient(secureClient);
    HTTPClient http;
    http.begin(secureClient, getLogsUrl());
    http.setTimeout(HTTP_TIMEOUT_MS);
    http.addHeader("Content-Type", "application/json");

    feedWatchdog(); // up to 20 buffered logs, each its own request
    int httpResponseCode = http.sendRequest("POST", payload);

    if (httpResponseCode == 401) {
      DEBUG_PRINTLN("[FirebaseAuth] Received 401 Unauthorized during flush. "
                    "Invalidating token.");
      firebaseAuthValid = false;
      http.end();
      break;
    }

    if (httpResponseCode >= 200 && httpResponseCode < 300) {
      DEBUG_PRINTF("[RamLogBuffer] Successfully flushed log to /logs (HTTP "
                   "%d). Remaining: %d\n",
                   httpResponseCode, ramLogCount - 1);
      if (sensorDataMutex &&
          xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        ramLogBuffer[ramLogTail] = "";
        ramLogTail = (ramLogTail + 1) % RAM_LOG_BUFFER_SIZE;
        ramLogCount--;
        xSemaphoreGive(sensorDataMutex);
      }
      http.end();
      vTaskDelay(pdMS_TO_TICKS(10));
    } else {
      DEBUG_PRINTF("[RamLogBuffer] HTTP error sending buffered log: %d. "
                   "Pausing flush.\n",
                   httpResponseCode);
      http.end();
      break;
    }
  }
}

// ==========================================
// Logging System (Firebase)
// NOTE: never call this from a WiFi/ETH event callback (it does HTTPS).
// ==========================================
void logSystemEvent(String action, String details, LogLevel level) {
  if (shouldSuppressLog(action, details)) {
    DEBUG_PRINTF("[SUPPRESSED DUPLICATE LOG] Action: %s, Details: %s\n",
                 action.c_str(), details.c_str());
    return;
  }

  lastLoggedEvent.lastAction = action;
  lastLoggedEvent.lastDetails = details;
  lastLoggedEvent.lastTime = millis();

  String logStr = "[" + getTimeString() + "] [" + getLogLevelStr(level) + "] " +
                  action + " - " + details;
  Serial.println(logStr);

  String dummyId = "esp32-" + String(millis());

  String jsonPayload;
  jsonPayload.reserve(300);

  jsonPayload = "{";
  jsonPayload += "\"id\":\"" + dummyId + "\",";
  jsonPayload += "\"action\":\"" + action + "\",";
  jsonPayload +=
      "\"details\":\"" + details + " (Local Time: " + getTimeString() + ")\",";
  jsonPayload += "\"performedBy\":\"ESP32 System\",";
  jsonPayload += "\"tankId\":\"" + String(TANK_ID) + "\",";
  jsonPayload += "\"logLevel\":\"" + getLogLevelStr(level) + "\",";
  jsonPayload += "\"timestamp\":{\".sv\":\"timestamp\"}";
  jsonPayload += "}";

  bool isCriticalOrError = (level == LEVEL_CRITICAL || level == LEVEL_ERROR);

  // CRITICAL FIX: If called from sensorTask (Core 1), do NOT execute HTTPS!
  // Doing mbedTLS on Core 1's smaller stack causes stack overflow and crashes.
  // Buffer the log in RAM so networkTask (Core 0) can flush it safely.
  if (xPortGetCoreID() == 1) {
    pushRamLog(jsonPayload);
    return;
  }

  // Just after a link switch the sensor upload goes first; send this later.
  if (linkUploadFirst) {
    pushRamLog(jsonPayload);
    return;
  }

  bool sentSuccessfully = false;

  if (isNetworkConnected()) {
    ensureFirebaseAuth();

    WiFiClientSecure secureClient;
    prepareTlsClient(secureClient);
    HTTPClient http;
    http.begin(secureClient, getLogsUrl());
    http.setTimeout(HTTP_TIMEOUT_MS);
    http.addHeader("Content-Type", "application/json");

    feedWatchdog();
    int httpResponseCode = http.sendRequest("POST", jsonPayload);
    if (httpResponseCode == 401) {
      DEBUG_PRINTLN(
          "[FirebaseAuth] Received 401 Unauthorized in logSystemEvent.");
      firebaseAuthValid = false;
    }

    if (httpResponseCode >= 200 && httpResponseCode < 300) {
      sentSuccessfully = true;
      markCloudOk();
      DEBUG_PRINTF("Log seamlessly tracking on Web System. Firebase Code: %d\n",
                   httpResponseCode);
    } else {
      DEBUG_PRINTF("Error syncing log to Web System. Code: %s\n",
                   http.errorToString(httpResponseCode).c_str());
    }
    http.end();
  }

  if (!sentSuccessfully && isCriticalOrError) {
    pushRamLog(jsonPayload);
  }
}
