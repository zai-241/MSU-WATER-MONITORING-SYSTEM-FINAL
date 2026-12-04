// =============================================================================
// === a07_firebase.ino: FIREBASE ===
// Endpoints, sign-in and token refresh, the keep-alive TLS client, request timeouts, JSON helpers,
// pump state writes and the history sample. Before section 9, which resets this connection state.
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

#define FIREBASE_HOST                                                          \
  "msu-water-monitoring-system-default-rtdb.asia-southeast1.firebasedatabase." \
  "app"

String getTankBasePath() { return "/tanks/" + String(TANK_ID); }

String getHistoryBasePath() { return "/history/tanks/" + String(TANK_ID); }

String getTankBaseUrl() {
  return "https://" FIREBASE_HOST + getTankBasePath() + ".json";
}

String getHistoryBaseUrl() {
  return "https://" FIREBASE_HOST + getHistoryBasePath() + ".json";
}

const char *firebaseLogsBaseURL = "https://" FIREBASE_HOST "/logs.json";
const char *firebaseConfigBaseURL = "https://" FIREBASE_HOST "/config.json";

// Firebase Authentication State
String firebaseIdToken = "";
String firebaseRefreshToken = "";
unsigned long tokenAcquiredTime = 0;
unsigned long tokenExpiresInMs = 3600000;          // Default 1 hour
const unsigned long TOKEN_REFRESH_MARGIN = 300000; // Refresh 5 min early
bool firebaseAuthValid = false;

// Append ?auth=<idToken> to every RTDB request
String getTanksUrl() {
  String url = getTankBaseUrl();
  if (firebaseIdToken.length() > 0) {
    return url + "?auth=" + firebaseIdToken;
  }
  return url;
}

String getLogsUrl() {
  if (firebaseIdToken.length() > 0) {
    return String(firebaseLogsBaseURL) + "?auth=" + firebaseIdToken;
  }
  return String(firebaseLogsBaseURL);
}

String getConfigUrl() {
  if (firebaseIdToken.length() > 0) {
    return String(firebaseConfigBaseURL) + "?auth=" + firebaseIdToken;
  }
  return String(firebaseConfigBaseURL);
}

String getHistoryUrl() {
  String url = getHistoryBaseUrl();
  if (firebaseIdToken.length() > 0) {
    return url + "?auth=" + firebaseIdToken;
  }
  return url;
}

// Persistent TLS client for low-latency command polling with HTTP Keep-Alive
WiFiClientSecure commandClient;
bool commandClientConfigured = false;

// =================================================================================
// Firebase request timeouts
// At the Motor Pool a command poll often takes 1.5 to 3.8 s (logs of 13-17 Nov
// 2026), so the old 1.5 s read timeout made many uploads fail (HTTP -11) and the
// dashboard showed the controller offline. Each request is bounded: connect 5 s
// (HTTPClient default) + TLS handshake TLS_HANDSHAKE_TIMEOUT_S + read
// HTTP_TIMEOUT_MS, well under the 30 s task watchdog, which is fed before every
// request (feedWatchdog) so a loop with several slow requests does not reset it.
// =================================================================================
const uint16_t HTTP_TIMEOUT_MS = 5000;
const unsigned long TLS_HANDSHAKE_TIMEOUT_S = 10; // core default is 120 s
// A command poll slower than ETH_SLOW_POLL_MS is counted, and the count is
// logged at most once per SLOW_POLL_LOG_INTERVAL_MS (not one log per poll).
const unsigned long SLOW_POLL_LOG_INTERVAL_MS = 600000UL; // 10 min
unsigned long slowPollCount = 0;
unsigned long slowestPollMs = 0;
unsigned long lastSlowPollLog = 0;

int lastSentWaterLevelPercent = -999;
float lastSentWaterHeight = -999.0;
float lastSentPhValue = -999.0;

// Feeds the task watchdog before a network request, but only from a task that
// is subscribed to it (networkTask); elsewhere it does nothing.
void feedWatchdog() {
  if (esp_task_wdt_status(NULL) == ESP_OK) {
    esp_task_wdt_reset();
  }
}

// Sets up a TLS client for Firebase: no certificate check (as before) and a
// bounded handshake.
void prepareTlsClient(WiFiClientSecure &client) {
  client.setInsecure();
  client.setHandshakeTimeout(TLS_HANDSHAKE_TIMEOUT_S);
}

// The persistent keep-alive TLS client, shared by command polling and the
// sensor upload (one handshake instead of a new one every upload).
WiFiClientSecure &firebaseClient() {
  if (!commandClientConfigured) {
    prepareTlsClient(commandClient);
    commandClientConfigured = true;
  }
  return commandClient;
}

// ==========================================
// JSON Parsing Helpers
// ==========================================
bool getBoolFromJson(String json, String key) {
  int keyIndex = json.indexOf("\"" + key + "\"");
  if (keyIndex == -1)
    return false;

  int colonIndex = json.indexOf(":", keyIndex);
  if (colonIndex == -1)
    return false;

  int valStart = colonIndex + 1;
  while (valStart < json.length() &&
         (json[valStart] == ' ' || json[valStart] == '\t' ||
          json[valStart] == '\r' || json[valStart] == '\n')) {
    valStart++;
  }

  if (json.substring(valStart).startsWith("true")) {
    return true;
  }
  return false;
}

// Reads a whole-number epoch in milliseconds (e.g. 1795007397317) and returns
// it in seconds (0 if missing). getFloatFromJson() would round it by minutes.
long getEpochSecFromJson(String json, String key) {
  int keyIndex = json.indexOf("\"" + key + "\"");
  if (keyIndex == -1)
    return 0;
  int colonIndex = json.indexOf(":", keyIndex);
  if (colonIndex == -1)
    return 0;
  int i = colonIndex + 1;
  while (i < (int)json.length() && json[i] == ' ')
    i++;
  String digits = "";
  while (i < (int)json.length() && isDigit(json[i]))
    digits += json[i++];
  if (digits.length() <= 3)
    return 0;
  return digits.substring(0, digits.length() - 3).toInt();
}

bool hasKeyInJson(String json, String key) {
  return json.indexOf("\"" + key + "\"") != -1;
}

// Returns -999.0 if the key is not found or parsing fails
float getFloatFromJson(String json, String key) {
  int keyIndex = json.indexOf("\"" + key + "\"");
  if (keyIndex == -1)
    return -999.0;

  int colonIndex = json.indexOf(":", keyIndex);
  if (colonIndex == -1)
    return -999.0;

  int valStart = colonIndex + 1;
  while (valStart < json.length() &&
         (json[valStart] == ' ' || json[valStart] == '\t' ||
          json[valStart] == '\r' || json[valStart] == '\n')) {
    valStart++;
  }

  int valEnd = valStart;
  while (valEnd < json.length() &&
         (isDigit(json[valEnd]) || json[valEnd] == '.' || json[valEnd] == '-' ||
          json[valEnd] == '+')) {
    valEnd++;
  }

  if (valStart == valEnd)
    return -999.0;
  return json.substring(valStart, valEnd).toFloat();
}

String getStringFromJson(const String &json, const String &key) {
  String searchKey = "\"" + key + "\"";
  int keyIndex = json.indexOf(searchKey);
  if (keyIndex == -1)
    return "";

  int colonIndex = json.indexOf(":", keyIndex + searchKey.length());
  if (colonIndex == -1)
    return "";

  int start = colonIndex + 1;
  while (start < json.length() &&
         (json[start] == ' ' || json[start] == '\t' || json[start] == '\r' ||
          json[start] == '\n')) {
    start++;
  }
  if (start >= json.length())
    return "";

  if (json[start] == '\"') {
    int endQuote = json.indexOf('\"', start + 1);
    if (endQuote == -1)
      return "";
    return json.substring(start + 1, endQuote);
  } else {
    int end = start;
    while (end < json.length() && json[end] != ',' && json[end] != '}' &&
           json[end] != ']' && json[end] != ' ' && json[end] != '\r' &&
           json[end] != '\n') {
      end++;
    }
    return json.substring(start, end);
  }
}

// ==========================================
// Firebase Authentication Implementations
// ==========================================

// Authenticate using identitytoolkit signInWithPassword REST endpoint
bool firebaseSignIn() {
  if (!isNetworkConnected()) {
    DEBUG_PRINTLN("[FirebaseAuth] Cannot sign in: Network is offline.");
    return false;
  }

  Serial.println(
      "[FirebaseAuth] Authenticating via REST API (signInWithPassword)...");

  String url = "https://identitytoolkit.googleapis.com/v1/"
               "accounts:signInWithPassword?key=" +
               String(FIREBASE_API_KEY);

  String payload = "{";
  payload += "\"email\":\"" + String(FIREBASE_AUTH_EMAIL) + "\",";
  payload += "\"password\":\"" + String(FIREBASE_AUTH_PASSWORD) + "\",";
  payload += "\"returnSecureToken\":true";
  payload += "}";

  WiFiClientSecure secureClient;
  prepareTlsClient(secureClient);
  HTTPClient http;
  http.begin(secureClient, url);
  http.setTimeout(8000);
  http.addHeader("Content-Type", "application/json");

  feedWatchdog();
  int code = http.POST(payload);
  if (code == 200) {
    String response = http.getString();
    String idTok = getStringFromJson(response, "idToken");
    String refTok = getStringFromJson(response, "refreshToken");
    String expStr = getStringFromJson(response, "expiresIn");

    if (idTok.length() > 0) {
      firebaseIdToken = idTok;
      if (refTok.length() > 0) {
        firebaseRefreshToken = refTok;
      }
      long expSec = expStr.toInt();
      if (expSec > 0) {
        tokenExpiresInMs = expSec * 1000UL;
      } else {
        tokenExpiresInMs = 3600000UL;
      }
      tokenAcquiredTime = millis();
      firebaseAuthValid = true;
      Serial.println("[FirebaseAuth] Sign-in successful! ID token acquired.");
      http.end();
      return true;
    } else {
      Serial.println("[FirebaseAuth] Error: HTTP 200 received but idToken key "
                     "was missing.");
    }
  } else {
    Serial.printf("[FirebaseAuth] Sign-in failed. HTTP status code: %d\n",
                  code);
  }
  http.end();
  firebaseAuthValid = false;
  return false;
}

// Refresh ID token using securetoken.googleapis.com REST endpoint
bool firebaseRefreshTokenFunc() {
  if (!isNetworkConnected()) {
    return false;
  }
  if (firebaseRefreshToken.length() == 0) {
    Serial.println("[FirebaseAuth] No refresh token found. Re-authenticating "
                   "via password...");
    return firebaseSignIn();
  }

  Serial.println(
      "[FirebaseAuth] Refreshing ID token via securetoken.googleapis.com...");

  String url = "https://securetoken.googleapis.com/v1/token?key=" +
               String(FIREBASE_API_KEY);
  String body =
      "grant_type=refresh_token&refresh_token=" + firebaseRefreshToken;

  WiFiClientSecure secureClient;
  prepareTlsClient(secureClient);
  HTTPClient http;
  http.begin(secureClient, url);
  http.setTimeout(8000);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  feedWatchdog();
  int code = http.POST(body);
  if (code == 200) {
    String response = http.getString();
    String newIdTok = getStringFromJson(response, "id_token");
    String newRefTok = getStringFromJson(response, "refresh_token");
    String expStr = getStringFromJson(response, "expires_in");

    if (newIdTok.length() > 0) {
      firebaseIdToken = newIdTok;
      if (newRefTok.length() > 0) {
        firebaseRefreshToken = newRefTok;
      }
      long expSec = expStr.toInt();
      if (expSec > 0) {
        tokenExpiresInMs = expSec * 1000UL;
      } else {
        tokenExpiresInMs = 3600000UL;
      }
      tokenAcquiredTime = millis();
      firebaseAuthValid = true;
      Serial.println("[FirebaseAuth] ID token successfully refreshed!");
      http.end();
      return true;
    } else {
      Serial.println("[FirebaseAuth] Error: HTTP 200 but id_token missing in "
                     "refresh response.");
    }
  } else {
    Serial.printf("[FirebaseAuth] Token refresh failed (HTTP %d). "
                  "Re-authenticating via password...\n",
                  code);
  }
  http.end();

  return firebaseSignIn();
}

// Ensure an active auth token is available (refreshes ~5 min before expiry)
bool ensureFirebaseAuth() {
  if (!isNetworkConnected()) {
    return false;
  }

  unsigned long now = millis();

  if (!firebaseAuthValid || firebaseIdToken.length() == 0) {
    return firebaseSignIn();
  }

  if (now - tokenAcquiredTime >= (tokenExpiresInMs - TOKEN_REFRESH_MARGIN)) {
    return firebaseRefreshTokenFunc();
  }

  return true;
}

// ==========================================
// Pump Control & Synchronization Helper
// ==========================================
// Sends one PATCH to tanks/{TANK_ID} with the pump fields.
//   writePumpOn:   include pumpOn = pumpState.
//   commandResult: when not NULL, also acknowledges a pump command from the web
//                  app: pumpCommandAt (server time) and pumpCommandResult
//                  ("accepted" or "refused-<reason>"). The dashboard shows a
//                  waiting spinner until pumpCommandAt changes.
// Returns true when the database accepted the write.
bool sendPumpPatch(bool writePumpOn, bool pumpState,
                   const char *commandResult) {
  if (!isNetworkConnected() || !ensureFirebaseAuth()) {
    return false;
  }
  WiFiClientSecure secureClient;
  prepareTlsClient(secureClient);
  HTTPClient http;
  http.begin(secureClient, getTanksUrl());
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.addHeader("Content-Type", "application/json");
  String patchPayload = "{";
  if (writePumpOn) {
    patchPayload += "\"pumpOn\":" + String(pumpState ? "true" : "false") + ",";
  }
  if (commandResult != NULL) {
    patchPayload += "\"pumpCommandResult\":\"" + String(commandResult) + "\",";
    patchPayload += "\"pumpCommandAt\":{\".sv\":\"timestamp\"},";
  }
  patchPayload += "\"lastUpdate\":{\".sv\":\"timestamp\"}}";
  feedWatchdog();
  int code = http.sendRequest("PATCH", patchPayload);
  if (code == 401) {
    DEBUG_PRINTLN("[FirebaseAuth] Received 401 in sendPumpPatch.");
    firebaseAuthValid = false;
  }
  bool ok = (code >= 200 && code < 300);
  if (ok) {
    lastSensorWrite = millis();
    markCloudOk();
    DEBUG_PRINTF("[Pump] Updated pump fields in tanks/%d (pumpOn %s, result "
                 "%s, HTTP %d)\n",
                 TANK_ID,
                 writePumpOn ? (pumpState ? "true" : "false") : "unchanged",
                 commandResult != NULL ? commandResult : "-", code);
  } else {
    DEBUG_PRINTF("[Pump] Failed to PATCH pump fields in tanks/%d. Code: %d\n",
                 TANK_ID, code);
  }
  http.end();
  return ok;
}

// Writes the ESP32's pump state to pumpOn, and acknowledges a pump command
// when commandResult is not NULL (used when a command is refused).
void updateFirebasePumpStateWithResult(bool pumpState,
                                       const char *commandResult) {
  lastSentPumpState = pumpState;
  pumpSyncPending = true; // cleared only when the write succeeds
  if (sendPumpPatch(true, pumpState, commandResult)) {
    pumpSyncPending = false;
  }
}

void updateFirebasePumpState(bool pumpState) {
  updateFirebasePumpStateWithResult(pumpState, NULL);
}

// Acknowledges an accepted pump command without touching pumpOn: it already
// holds the commanded value, and rewriting it could undo a newer command.
void acknowledgePumpCommand(const char *commandResult) {
  sendPumpPatch(false, false, commandResult);
}

void postHistorySample() {
  if (!isNetworkConnected())
    return;
  if (!ensureFirebaseAuth())
    return;

  // Snapshot sensor data under mutex
  int lvlPercent;
  float lvlHeight, phVal;
  bool lvlOk, phOk;
  bool pumpOn;
  if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
    lvlPercent = stabilizedWaterLevelPercent;
    lvlHeight = stabilizedWaterHeight;
    phVal = stabilizedPhValue;
    lvlOk = levelSensorOk;
    phOk = phSensorOk;
    pumpOn = currentPumpState;
    xSemaphoreGive(sensorDataMutex);
  } else {
    return;
  }

  // Samples are kept during a sensor fault too (monitoring is never
  // suspended); the health flags let Reports mark them as faulty readings.
  String jsonPayload;
  jsonPayload.reserve(320);

  jsonPayload = "{";
  if (lvlPercent != -999) {
    jsonPayload += "\"waterLevel\":" + String(lvlPercent) + ",";
    jsonPayload += "\"waterHeight\":" + String(lvlHeight, 2) + ",";
  } else {
    jsonPayload += "\"waterLevel\":null,";
    jsonPayload += "\"waterHeight\":null,";
  }

  if (phVal != -999.0) {
    jsonPayload += "\"phLevel\":" + String(phVal, 2) + ",";
  } else {
    jsonPayload += "\"phLevel\":null,";
  }

  jsonPayload += "\"levelSensorOk\":" + String(lvlOk ? "true" : "false") + ",";
  jsonPayload += "\"phSensorOk\":" + String(phOk ? "true" : "false") + ",";

  jsonPayload += "\"pumpOn\":" + String(pumpOn ? "true" : "false") + ",";
  jsonPayload += "\"timestamp\":{\".sv\":\"timestamp\"}";
  jsonPayload += "}";

  WiFiClientSecure secureClient;
  prepareTlsClient(secureClient);
  HTTPClient http;
  http.begin(secureClient, getHistoryUrl());
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.addHeader("Content-Type", "application/json");

  feedWatchdog();
  int httpResponseCode = http.sendRequest("POST", jsonPayload);
  if (httpResponseCode == 401) {
    DEBUG_PRINTLN("[FirebaseAuth] Received 401 Unauthorized in history post. "
                  "Invalidating token.");
    firebaseAuthValid = false;
  } else if (httpResponseCode >= 200 && httpResponseCode < 300) {
    markCloudOk();
    DEBUG_PRINTF("[History] Sample successfully posted to /history/tanks/%d.\n",
                 TANK_ID);
  } else {
    DEBUG_PRINTF("[History] Failed to post history sample. HTTP Code: %d\n",
                 httpResponseCode);
  }
  http.end();
}
