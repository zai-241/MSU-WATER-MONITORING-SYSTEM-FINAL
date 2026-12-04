// =============================================================================
// === a10_tasks_setup.ino: FREERTOS TASKS, setup() AND loop() ===
// sensorTask (Core 1) and networkTask (Core 0, the command/config poll and sensor upload),
// then setup() and loop(). They call into every section above, so they come last.
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

// =================================================================================
// SENSOR TASK  (Core 1)
// Handles: sensor sampling, stabilization, spike rejection, relay driving,
//          alert state machine.
// This task NEVER touches WiFi, HTTP, or Firebase so it runs uninterrupted.
// =================================================================================
void sensorTask(void *pvParameters) {
  esp_task_wdt_add(NULL); // Subscribe to hardware watchdog

  Serial.println("[SensorTask] Started on Core " + String(xPortGetCoreID()));

  // Pre-fill filter buffers
  for (int i = 0; i < FILTER_MEDIAN_WINDOW; i++) {
    levelRawSamples[i] = readLevelVoltageCalibrated();
    phRawSamples[i] = readVoltageOversampled(PH_SENSOR_PIN);
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  levelBufferFilled = true;
  phBufferFilled = true;

  unsigned long lastProcessTime = 0;

  for (;;) {
    esp_task_wdt_reset(); // Pet the watchdog

    // 1. Sample raw ADC values every 20 ms
    sampleSensorsNonBlocking();

    // 2. Every 200 ms: run full processing pipeline
    unsigned long now = millis();
    if (now - lastProcessTime >= SENSOR_PROCESSING_INTERVAL) {
      lastProcessTime = now;

      processPhSensor();
      processLevelSensor();

      // Snapshot current values for alert evaluation
      int lvlPct;
      float phV;
      if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
        lvlPct = stabilizedWaterLevelPercent;
        phV = stabilizedPhValue;
        xSemaphoreGive(sensorDataMutex);
      } else {
        vTaskDelay(pdMS_TO_TICKS(1));
        continue;
      }

      // Alert state machine
      bool isLowAbnormal = (lowLevelAlert.state == STATE_NORMAL)
                               ? (lvlPct < lowLevelThreshold)
                               : !(lvlPct >= (lowLevelThreshold + 2.0));

      bool isHighAbnormal = (highLevelAlert.state == STATE_NORMAL)
                                ? (lvlPct > overflowThreshold)
                                : !(lvlPct <= (overflowThreshold - 2.0));

      bool isPhAbnormal =
          (phAlert.state == STATE_NORMAL)
              ? (phV < minPh || phV > maxPh)
              : !(phV >= (minPh + 0.15) && phV <= (maxPh - 0.15));

      updateAlertState(lowLevelAlert, isLowAbnormal,
                       "Water level is extremely low: " + String(lvlPct) + "%");
      updateAlertState(
          highLevelAlert, isHighAbnormal,
          "Water level is reaching overflow capacity: " + String(lvlPct) + "%");
      updateAlertState(phAlert, isPhAbnormal,
                       "Unsafe pH level detected: " + String(phV, 2));

      // Drive relay directly with no network dependency (no pin when PUMP_RELAY_ENABLED is 0)
      bool desiredPumpState = currentPumpState;
      if (desiredPumpState != lastActualPumpState) {
#if PUMP_RELAY_ENABLED
        digitalWrite(RELAY_PIN, desiredPumpState ? HIGH : LOW);
#endif
        lastActualPumpState = desiredPumpState;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(5)); // Yield to other tasks
  }
}

// =================================================================================
// NETWORK TASK  (Core 0)
// Handles: WiFi/Ethernet management, Firebase auth, command polling,
//          sensor upload, config sync, history posting, RAM log flushing.
// All blocking TLS/HTTP calls live here, away from the sensor loop.
// =================================================================================
void networkTask(void *pvParameters) {
  esp_task_wdt_add(NULL); // Subscribe to hardware watchdog

  Serial.println("[NetworkTask] Started on Core " + String(xPortGetCoreID()));

  static bool lastSentPhHealth = true;
  static bool lastSentLevelHealth = true;
  // Link last reported to the dashboard. A change (Ethernet <-> Wi-Fi) is written
  // at once, so the dashboard shows a failover when it happens, not at the next
  // 10 s heartbeat.
  static bool lastSentEthLink = false;
  static bool lastSentWifiLink = false;
  static String lastSentPumpFault = "?"; // not sent yet: the first upload writes it

  for (;;) {
    esp_task_wdt_reset(); // Pet the watchdog

    // 0. Deferred work from WiFi/ETH event callbacks
    processDeferredNetworkWork();

    // 1. Manage WiFi reconnection
    manageConnections();

    // 2. Network watchdog: zombie socket detector
    checkNetworkWatchdog();

    // 2b. Back to Ethernet after a slow/no-internet switch to Wi-Fi
    checkEthernetRecovery();

    // 2c. Last resort: restart if nothing has reached Firebase for minutes
    checkCloudWatchdog();

    // 3. Low-heap guard
    {
      uint32_t freeHeap = ESP.getFreeHeap();
      DEBUG_PRINTF("[Heap] Free: %u bytes\n", freeHeap);
      if (freeHeap < MINIMUM_SAFE_HEAP && commandClientConfigured) {
        Serial.printf(
            "[HeapGuard] Free heap (%u B) below safe threshold (%u B). "
            "Resetting TLS client to prevent allocation failure.\n",
            freeHeap, MINIMUM_SAFE_HEAP);
        commandClient.stop();
        commandClientConfigured = false;
      }
    }

    // 4. Proactively refresh Firebase auth token
    if (isNetworkConnected()) {
      ensureFirebaseAuth();
    }

    // 5. Flush offline-buffered logs on reconnect
    if (isNetworkConnected() && firebaseConnected && ramLogCount > 0) {
      flushRamLogBuffer();
    }

    // 6. Automatic pump control decision (calls Firebase if state changes)
    processAutomaticPumpControl();

    // =============================================================
    // 7. CONSOLIDATED COMMAND POLLING (READS from Firebase)
    // =============================================================
    if (isNetworkConnected() && !linkUploadFirst &&
        (millis() - lastCommandPoll >= currentCommandPollInterval)) {
      lastCommandPoll = millis();
      unsigned long pollStartTime = millis();

      if (ensureFirebaseAuth()) {
        HTTPClient http;
        http.setReuse(true);
        http.begin(firebaseClient(), getTanksUrl());
        http.setTimeout(HTTP_TIMEOUT_MS);
        feedWatchdog();
        int httpResponseCode = http.GET();

        if (httpResponseCode == 401) {
          DEBUG_PRINTLN("[FirebaseAuth] Received 401 Unauthorized in command "
                        "polling. Invalidating token.");
          firebaseAuthValid = false;
        }

        if (httpResponseCode >= 200 && httpResponseCode < 300) {
          bool wasDisconnected = !firebaseConnected;
          firebaseConnected = true;
          markCloudOk();
          firebaseErrorCount = 0;
          currentCommandPollInterval = COMMAND_POLL_INTERVAL;

          if (wasDisconnected || ramLogCount > 0) {
            flushRamLogBuffer();
          }

          String payload = http.getString();
          payload.trim();

          bool firebasePump = getBoolFromJson(payload, "pumpOn");

          if (pumpSyncPending) {
            // The database does not hold our pump state yet: write it first
            // and read commands from the next poll on.
            updateFirebasePumpState(currentPumpState);
          } else if (hasKeyInJson(payload, "pumpOn") &&
                     firebasePump != lastSentPumpState) {
            if (firebasePump) {
              // Manual ON command requested
              bool lvlOk;
              int lvlPct;
              if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(10)) ==
                  pdTRUE) {
                lvlOk = levelSensorOk;
                lvlPct = stabilizedWaterLevelPercent;
                xSemaphoreGive(sensorDataMutex);
              } else {
                lvlOk = false;
                lvlPct = 0;
              }

              if (!pumpDemoMode) {
                DEBUG_PRINTLN("[Pump] Manual ON command refused: Pump system "
                              "is off.");
                logSystemEvent("Pump Controller",
                               "Manual pump ON command refused: Pump system "
                               "is off.",
                               LEVEL_WARNING);
                updateFirebasePumpStateWithResult(false, "refused-demo-off");
                currentPumpState = false;
              } else if (lvlOk && lvlPct >= 0 && lvlPct >= (int)overflowThreshold) {
                DEBUG_PRINTLN(
                    "[Pump] Manual ON command refused: Water level is "
                    "at or above overflowThreshold.");
                logSystemEvent("Pump Controller",
                               "Manual pump ON command refused: Water level (" +
                                   String(lvlPct) +
                                   "%) is at or above overflow threshold (" +
                                   String((int)overflowThreshold) + "%).",
                               LEVEL_WARNING);
                updateFirebasePumpStateWithResult(false, "refused-overflow");
                currentPumpState = false;
              } else if (maintenanceActive()) {
                DEBUG_PRINTLN("[Pump] Manual ON command refused: Maintenance "
                              "mode is active.");
                logSystemEvent("Pump Controller",
                               "Manual pump ON command refused: Maintenance "
                               "mode is active.",
                               LEVEL_WARNING);
                updateFirebasePumpStateWithResult(false, "refused-maintenance");
                currentPumpState = false;
              } else if (pumpControlLock) {
                DEBUG_PRINTLN("[Pump] Manual toggle refused: Pump control lock "
                              "is enabled.");
                logSystemEvent(
                    "Pump Controller",
                    "Manual pump toggle refused: Pump control lock is enabled.",
                    LEVEL_WARNING);
                updateFirebasePumpStateWithResult(currentPumpState,
                                                  "refused-lock");
              } else if (!lvlOk) {
                DEBUG_PRINTLN("[Pump] Manual ON command refused: Level sensor "
                              "is faulty.");
                logSystemEvent("Pump Controller",
                               "Manual pump ON command refused: Water level "
                               "sensor is faulty.",
                               LEVEL_CRITICAL);
                updateFirebasePumpStateWithResult(false, "refused-level-sensor");
                currentPumpState = false;
              } else {
                if (pumpFaultReason.length() > 0) {
                  logSystemEvent("Pump Controller",
                                 "Pump fault \"" + pumpFaultReason +
                                     "\" cleared by a manual ON command.",
                                 LEVEL_INFO);
                  pumpFaultReason = "";
                  savePumpFault();
                }
                currentPumpState = true;
                notePumpStarted(lvlPct);
                lastSentPumpState = true;
                logSystemEvent(
                    "Pump Controller",
                    "Manual pump ON command accepted. Water level: " +
                        String(lvlPct) + "%",
                    LEVEL_INFO);
                acknowledgePumpCommand("accepted");
              }
            } else {
              // Manual OFF command requested
              if (pumpControlLock) {
                DEBUG_PRINTLN("[Pump] Manual toggle refused: Pump control lock "
                              "is enabled.");
                logSystemEvent(
                    "Pump Controller",
                    "Manual pump toggle refused: Pump control lock is enabled.",
                    LEVEL_WARNING);
                updateFirebasePumpStateWithResult(currentPumpState,
                                                  "refused-lock");
              } else {
                currentPumpState = false;
                lastSentPumpState = false;
                lastPumpStopTime = millis();
                logSystemEvent(
                    "Pump Controller",
                    "Manual pump OFF command accepted. Water level: " +
                        String(stabilizedWaterLevelPercent) + "%",
                    LEVEL_INFO);
                acknowledgePumpCommand("accepted");
              }
            }
          }

          // --- DYNAMIC CALIBRATION SYNC ---
          if (hasKeyInJson(payload, "levelVmin")) {
            float val = getFloatFromJson(payload, "levelVmin");
            if (val != -999.0)
              levelVmin = val;
          }
          if (hasKeyInJson(payload, "levelVmax")) {
            float val = getFloatFromJson(payload, "levelVmax");
            if (val != -999.0)
              levelVmax = val;
          }
          if (hasKeyInJson(payload, "tankHeight")) {
            float val = getFloatFromJson(payload, "tankHeight");
            if (val != -999.0)
              tankHeight = val;
          }
          if (hasKeyInJson(payload, "levelOffset")) {
            float val = getFloatFromJson(payload, "levelOffset");
            if (val != -999.0)
              levelOffset = val;
          }
          if (hasKeyInJson(payload, "phNeutralVoltage")) {
            float val = getFloatFromJson(payload, "phNeutralVoltage");
            if (val != -999.0)
              phNeutralVoltage = val;
          }
          if (hasKeyInJson(payload, "phSlope")) {
            float val = getFloatFromJson(payload, "phSlope");
            if (val != -999.0)
              phSlope = val;
          }
          if (hasKeyInJson(payload, "phOffset")) {
            float val = getFloatFromJson(payload, "phOffset");
            if (val != -999.0)
              phOffset = val;
          }

          // --- MULTI-POINT LEVEL CALIBRATION (tanks/{TANK_ID}/levelCalPoints) ---
          // After tankHeight, which the table is checked against.
          syncLevelCalibration(payload);

          // --- THIS TANK'S OWN THRESHOLDS (tanks/{TANK_ID}/thresholds) ---
          // Used only when all four are there and valid (low < overflow within
          // 0-100 %, min pH < max pH within 0-14), the same check as the web app.
          {
            float ownLow = getFloatFromJson(payload, "lowLevelThreshold");
            float ownHigh = getFloatFromJson(payload, "overflowThreshold");
            float ownPhMin = getFloatFromJson(payload, "minPh");
            float ownPhMax = getFloatFromJson(payload, "maxPh");
            bool ownValid = ownLow != -999.0 && ownHigh != -999.0 &&
                            ownPhMin != -999.0 && ownPhMax != -999.0 &&
                            ownLow >= 0 && ownHigh <= 100 && ownLow < ownHigh &&
                            ownPhMin >= 0 && ownPhMax <= 14 &&
                            ownPhMin < ownPhMax;
            bool changed =
                ownValid != ownThresholdsSet ||
                (ownValid &&
                 (ownLow != ownLowLevelThreshold ||
                  ownHigh != ownOverflowThreshold || ownPhMin != ownMinPh ||
                  ownPhMax != ownMaxPh));
            if (ownValid) {
              ownLowLevelThreshold = ownLow;
              ownOverflowThreshold = ownHigh;
              ownMinPh = ownPhMin;
              ownMaxPh = ownPhMax;
            }
            ownThresholdsSet = ownValid;
            applyThresholds();
            if (changed) {
              logSystemEvent(
                  "Pump Controller",
                  ownValid ? "Using this tank's own thresholds: low " +
                                 String((int)ownLow) + "%, overflow " +
                                 String((int)ownHigh) + "%, pH " +
                                 String(ownPhMin, 1) + "-" +
                                 String(ownPhMax, 1)
                           : String("Using the shared thresholds"),
                  LEVEL_INFO);
            }
          }

          // --- DRY-RUN GUARD TIMES (tanks/{TANK_ID}/pumpGuard) ---
          // Used only when all three are there and valid, the same check as the
          // web app (frontend/src/lib/pumpGuard.ts) and the database rules: whole
          // numbers, rise 3-20 %, rise time 2-240 min, maximum run 5-1440 min and
          // longer than the rise time. Otherwise the defaults apply.
          {
            float guardNoRise = getFloatFromJson(payload, "noRiseMinutes");
            float guardRise = getFloatFromJson(payload, "minRisePercent");
            float guardMaxRun = getFloatFromJson(payload, "maxRunMinutes");
            bool guardValid =
                guardNoRise != -999.0 && guardRise != -999.0 &&
                guardMaxRun != -999.0 &&
                guardNoRise == (float)(long)guardNoRise &&
                guardRise == (float)(long)guardRise &&
                guardMaxRun == (float)(long)guardMaxRun &&
                guardNoRise >= 2 && guardNoRise <= 240 && guardRise >= 3 &&
                guardRise <= 20 && guardMaxRun >= 5 && guardMaxRun <= 1440 &&
                guardMaxRun > guardNoRise;
            unsigned long newNoRiseMs =
                guardValid ? (unsigned long)guardNoRise * 60000UL
                           : PUMP_NO_RISE_TIMEOUT_MS;
            int newRise = guardValid ? (int)guardRise : PUMP_MIN_RISE_PERCENT;
            unsigned long newMaxRunMs =
                guardValid ? (unsigned long)guardMaxRun * 60000UL
                           : PUMP_MAX_RUN_MS;
            if (guardValid != ownPumpGuardSet ||
                newNoRiseMs != pumpNoRiseTimeoutMs ||
                newRise != pumpMinRisePercent || newMaxRunMs != pumpMaxRunMs) {
              pumpNoRiseTimeoutMs = newNoRiseMs;
              pumpMinRisePercent = newRise;
              pumpMaxRunMs = newMaxRunMs;
              ownPumpGuardSet = guardValid;
              logSystemEvent(
                  "Pump Controller",
                  String(guardValid ? "Using this tank's own dry-run guard"
                                    : "Using the default dry-run guard") +
                      ": the level must rise " + String(newRise) + "% in " +
                      String(newNoRiseMs / 60000UL) + " min, maximum run " +
                      String(newMaxRunMs / 60000UL) + " min",
                  LEVEL_INFO);
            }
          }

          // --- LIVE CALIBRATION VIEW (calibrationUntil set by an admin) ---
          long newCalibUntil =
              hasKeyInJson(payload, "calibrationUntil")
                  ? getEpochSecFromJson(payload, "calibrationUntil")
                  : 0;
          if (newCalibUntil != calibUntilSec) {
            calibUntilSec = newCalibUntil;
            calibSeenAtMs = millis();
          }

          // --- PER-TANK MAINTENANCE (tanks/{TANK_ID}/maintenanceMode) ---
          bool newTankMaintenance =
              hasKeyInJson(payload, "maintenanceMode") &&
              getBoolFromJson(payload, "maintenanceMode");
          if (newTankMaintenance != tankMaintenanceMode) {
            tankMaintenanceMode = newTankMaintenance;
            logSystemEvent("Pump Controller",
                           String("Tank maintenance mode ") +
                               (tankMaintenanceMode ? "enabled" : "disabled"),
                           LEVEL_INFO);
          }
        } else {
          commandClient.stop();
          firebaseConnected = false;
          firebaseErrorCount++;
          currentCommandPollInterval =
              min(COMMAND_POLL_INTERVAL * (1 << min(firebaseErrorCount, 3)),
                  30000UL);

          DEBUG_PRINTF(
              "Error polling commands. HTTP Code: %d. Backing off to %lds\n",
              httpResponseCode, currentCommandPollInterval / 1000);
        }
        http.end();

        // Poll /config for the shared thresholds and system switches
        HTTPClient httpConfig;
        httpConfig.setReuse(true);
        httpConfig.begin(firebaseClient(), getConfigUrl());
        httpConfig.setTimeout(HTTP_TIMEOUT_MS);
        feedWatchdog();
        int configResponseCode = httpConfig.GET();

        if (configResponseCode == 401) {
          DEBUG_PRINTLN("[FirebaseAuth] Received 401 Unauthorized in config "
                        "polling. Invalidating token.");
          firebaseAuthValid = false;
        }

        if (configResponseCode >= 200 && configResponseCode < 300) {
          String configPayload = httpConfig.getString();
          configPayload.trim();

          if (hasKeyInJson(configPayload, "lowLevelThreshold")) {
            float val = getFloatFromJson(configPayload, "lowLevelThreshold");
            if (val != -999.0)
              sharedLowLevelThreshold = val;
          }
          if (hasKeyInJson(configPayload, "overflowThreshold")) {
            float val = getFloatFromJson(configPayload, "overflowThreshold");
            if (val != -999.0)
              sharedOverflowThreshold = val;
          }
          if (hasKeyInJson(configPayload, "minPh")) {
            float val = getFloatFromJson(configPayload, "minPh");
            if (val != -999.0)
              sharedMinPh = val;
          }
          if (hasKeyInJson(configPayload, "maxPh")) {
            float val = getFloatFromJson(configPayload, "maxPh");
            if (val != -999.0)
              sharedMaxPh = val;
          }
          applyThresholds(); // the tank's own values win when set
          if (hasKeyInJson(configPayload, "maintenanceMode")) {
            maintenanceMode = getBoolFromJson(configPayload, "maintenanceMode");
          }
          if (hasKeyInJson(configPayload, "pumpControlLock")) {
            pumpControlLock = getBoolFromJson(configPayload, "pumpControlLock");
          }
          if (hasKeyInJson(configPayload, "pumpDemoMode")) {
            pumpDemoMode = getBoolFromJson(configPayload, "pumpDemoMode");
          }
          // pumpMode: only "manual" selects manual; missing or anything else = auto.
          // Changing mode never switches the pump itself.
          bool newManualMode =
              hasKeyInJson(configPayload, "pumpMode") &&
              getStringFromJson(configPayload, "pumpMode") == "manual";
          if (!pumpModeLoaded) {
            pumpManualMode = newManualMode;
            pumpModeLoaded = true;
            DEBUG_PRINTF("[Pump] Pump mode at startup: %s\n",
                         pumpManualMode ? "MANUAL" : "AUTO");
          } else if (newManualMode != pumpManualMode) {
            pumpManualMode = newManualMode;
            logSystemEvent("Pump Controller",
                           String("Pump mode changed to ") +
                               (pumpManualMode ? "MANUAL" : "AUTO"),
                           LEVEL_INFO);
          }
        } else {
          if (configResponseCode <= 0) {
            commandClient.stop();
          }
          DEBUG_PRINTF(
              "Config read failed (HTTP %d). Falling back to last known "
              "thresholds (%.1f/%.1f/%.2f/%.2f)\n",
              configResponseCode, lowLevelThreshold, overflowThreshold, minPh,
              maxPh);
        }
        httpConfig.end();
      }

      unsigned long pollDuration = millis() - pollStartTime;
      bool pollOk = firebaseConnected &&
                    (long)(lastFirebaseSuccessTime - pollStartTime) >= 0;
      checkEthernetQuality(pollOk, pollDuration);
      // Slow polls are counted and summarized at most every 10 min (one log
      // per slow poll filled /logs: 4,265 entries in 4 days).
      if (pollDuration > ETH_SLOW_POLL_MS) {
        slowPollCount++;
        if (pollDuration > slowestPollMs)
          slowestPollMs = pollDuration;
      }
      if (slowPollCount > 0 &&
          millis() - lastSlowPollLog >= SLOW_POLL_LOG_INTERVAL_MS) {
        lastSlowPollLog = millis();
        logSystemEvent("System Performance",
                       String(slowPollCount) +
                           " command poll(s) took longer than " +
                           String(ETH_SLOW_POLL_MS) +
                           " ms in the last 10 min (slowest " +
                           String(slowestPollMs) + " ms)",
                       LEVEL_WARNING);
        slowPollCount = 0;
        slowestPollMs = 0;
      }
    }

    // 7b. Once per boot, after Firebase answers: log why the controller started
    if (!bootReported && firebaseConnected && !linkUploadFirst) {
      reportBootReason();
    }

    // =============================================================
    // 8. CONDITIONAL SENSOR UPLOADS (WRITES to Firebase)
    // =============================================================

    // Snapshot shared data under mutex
    int snapLevel;
    float snapPh, snapHeight;
    bool snapPhOk, snapLevelOk;
    if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(10)) == pdTRUE) {
      snapLevel = stabilizedWaterLevelPercent;
      snapPh = stabilizedPhValue;
      snapHeight = stabilizedWaterHeight;
      snapPhOk = phSensorOk;
      snapLevelOk = levelSensorOk;
      xSemaphoreGive(sensorDataMutex);
    } else {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }

    bool levelChangedSignificantly =
        (lastSentWaterLevelPercent == -999) ||
        (abs(snapLevel - lastSentWaterLevelPercent) >= WATER_LEVEL_DEADBAND);
    bool phChangedSignificantly =
        (lastSentPhValue == -999.0) ||
        (abs(snapPh - lastSentPhValue) >= PH_LEVEL_DEADBAND);
    bool phHealthChanged = (snapPhOk != lastSentPhHealth);
    bool levelHealthChanged = (snapLevelOk != lastSentLevelHealth);
    String snapPumpFault = pumpFaultReason;
    bool pumpFaultChanged = (snapPumpFault != lastSentPumpFault);
    bool alertStateChanged =
        (lowLevelAlert.state != lastSentLowLevelAlertState) ||
        (highLevelAlert.state != lastSentHighLevelAlertState) ||
        (phAlert.state != lastSentPhAlertState);
    bool snapEth = ethActive();
    bool snapWifi = wifiConnected;
    bool linkChanged =
        (snapEth != lastSentEthLink) || (snapWifi != lastSentWifiLink);
    bool heartbeatElapsed =
        (millis() - lastSensorWrite >= SENSOR_WRITE_HEARTBEAT);
    bool rateLimitElapsed = (millis() - lastSensorWrite >= MIN_WRITE_INTERVAL);
    // Live calibration view: upload every MIN_WRITE_INTERVAL (1 s) while open.
    bool calibLive = calibrationLiveOn();
    if (calibLive != calibLiveWasOn) {
      calibLiveWasOn = calibLive;
      logSystemEvent("Calibration",
                     calibLive ? "Live calibration readings started (sent "
                                 "once per second)."
                               : "Live calibration readings stopped.",
                     LEVEL_INFO);
    }

    if (isNetworkConnected()) {
      if (rateLimitElapsed &&
          (levelChangedSignificantly || phChangedSignificantly ||
           phHealthChanged || levelHealthChanged ||
           alertStateChanged || linkChanged || pumpFaultChanged ||
           heartbeatElapsed ||
           calibLive)) {
        if (ensureFirebaseAuth()) {

          // Compute overall status from alert states
          String status = "safe";
          if (lowLevelAlert.state == STATE_CRITICAL ||
              phAlert.state == STATE_CRITICAL) {
            status = "danger";
          } else if (highLevelAlert.state == STATE_WARNING) {
            status = "warning";
          }

          String jsonPayload;
          jsonPayload.reserve(704);

          jsonPayload = "{";
          jsonPayload += "\"waterLevel\":" + String(snapLevel) + ",";
          jsonPayload += "\"phLevel\":" + String(snapPh, 2) + ",";
          jsonPayload += "\"waterHeight\":" + String(snapHeight, 2) + ",";
          jsonPayload += "\"status\":\"" + status + "\",";
          // No pumpOn here: it is written only by updateFirebasePumpState().
          // pumpFault: set by the dry-run guard; null removes it.
          jsonPayload += "\"pumpFault\":" +
                         (snapPumpFault.length() > 0
                              ? "\"" + snapPumpFault + "\""
                              : String("null")) +
                         ",";
          jsonPayload +=
              "\"phSensorOk\":" + String(snapPhOk ? "true" : "false") + ",";
          jsonPayload +=
              "\"levelSensorOk\":" + String(snapLevelOk ? "true" : "false") +
              ",";
          jsonPayload += "\"lowLevelAlert\":\"" +
                         getAlertStateStr(lowLevelAlert.state) + "\",";
          jsonPayload += "\"highLevelAlert\":\"" +
                         getAlertStateStr(highLevelAlert.state) + "\",";
          jsonPayload +=
              "\"phAlert\":\"" + getAlertStateStr(phAlert.state) + "\",";
          jsonPayload += "\"rssi\":" + String(WiFi.RSSI()) + ",";
          jsonPayload +=
              "\"wifiConnected\":" + String(snapWifi ? "true" : "false") +
              ",";
          jsonPayload += "\"firebaseConnected\":" +
                         String(firebaseConnected ? "true" : "false") + ",";
          jsonPayload +=
              "\"ethConnected\":" + String(snapEth ? "true" : "false") +
              ",";
          if (calibLive) {
            jsonPayload += "\"calibrationLive\":{";
            jsonPayload += "\"voltage\":" + String((float)liveLevelVoltage, 3) + ",";
            jsonPayload += "\"heightM\":" + String((float)liveLevelHeight, 3) + ",";
            jsonPayload += "\"percent\":" + String((int)liveLevelPercent) + ",";
            jsonPayload += "\"calPoints\":" + String((int)levelCalCount) + ",";
            jsonPayload += "\"phVoltage\":" + String((float)livePhVoltage, 3) + ",";
            jsonPayload += "\"at\":{\".sv\":\"timestamp\"}},";
          }
          jsonPayload += "\"lastUpdate\":{\".sv\":\"timestamp\"}";
          jsonPayload += "}";

          // Same keep-alive connection as the command poll: no new TLS
          // handshake (1-2 s on this link) for every upload.
          HTTPClient http;
          http.setReuse(true);
          http.begin(firebaseClient(), getTanksUrl());
          http.setTimeout(HTTP_TIMEOUT_MS);
          http.addHeader("Content-Type", "application/json");

          feedWatchdog();
          int httpResponseCode = http.sendRequest("PATCH", jsonPayload);
          if (httpResponseCode == 401) {
            DEBUG_PRINTLN("[FirebaseAuth] Received 401 Unauthorized in sensor "
                          "upload. Invalidating token.");
            firebaseAuthValid = false;
          }

          if (httpResponseCode >= 200 && httpResponseCode < 300) {
            DEBUG_PRINTLN("Firebase Sensors Updated successfully.");
            linkUploadFirst = false;
            bool wasDisconnected = !firebaseConnected;
            if (wasDisconnected) {
              logSystemEvent(
                  "Firebase Recovery",
                  "Firebase live sensor connection successfully restored.",
                  LEVEL_INFO);
            }
            firebaseConnected = true;
            markCloudOk();
            firebaseErrorCount = 0;
            currentCommandPollInterval = COMMAND_POLL_INTERVAL;

            if (wasDisconnected || ramLogCount > 0) {
              flushRamLogBuffer();
            }

            lastSentWaterLevelPercent = snapLevel;
            lastSentPhValue = snapPh;
            lastSentWaterHeight = snapHeight;
            lastSentPhHealth = snapPhOk;
            lastSentLevelHealth = snapLevelOk;
            lastSentLowLevelAlertState = lowLevelAlert.state;
            lastSentHighLevelAlertState = highLevelAlert.state;
            lastSentPhAlertState = phAlert.state;
            lastSentEthLink = snapEth;
            lastSentWifiLink = snapWifi;
            lastSentPumpFault = snapPumpFault;
            lastSensorWrite = millis();
          } else {
            if (httpResponseCode <= 0) {
              commandClient.stop(); // broken socket: the next request reconnects
            }
            firebaseConnected = false;
            firebaseErrorCount++;
            currentCommandPollInterval =
                min(COMMAND_POLL_INTERVAL * (1 << min(firebaseErrorCount, 3)),
                    30000UL);

            DEBUG_PRINTLN("Error Sending Data to Firebase!");
            logSystemEvent("Firebase Error",
                           "Failed to patch live sensor data. HTTP Code: " +
                               String(httpResponseCode),
                           LEVEL_ERROR);
          }
          http.end();
        }
      }
    } else if (!isNetworkConnected() &&
               millis() - lastSensorWrite > SENSOR_WRITE_HEARTBEAT) {
      lastSensorWrite = millis();
      DEBUG_PRINTLN("No Internet Connection. All remote updates failing.");
    }

    // =============================================================
    // 9. HISTORICAL TELEMETRY SAMPLING (EVERY 10 MINUTES)
    // =============================================================
    if (isNetworkConnected()) {
      if (lastHistorySampleTime == 0) {
        if (snapLevel != -999) {
          lastHistorySampleTime = millis();
          postHistorySample();
        }
      } else if (millis() - lastHistorySampleTime >= HISTORY_SAMPLE_INTERVAL) {
        lastHistorySampleTime = millis();
        postHistorySample();
      }
    }

    vTaskDelay(pdMS_TO_TICKS(10)); // Yield - prevents starvation of other tasks
  }
}

// ==========================================
// Setup
// ==========================================
void setup() {
  Serial.begin(115200);
  vTaskDelay(pdMS_TO_TICKS(1000));

  Serial.println(
      "Starting ESP32 Water Monitor System (FreeRTOS dual-core mode)...");

#if PUMP_RELAY_ENABLED
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
#endif

  prepareTlsClient(commandClient);
  commandClientConfigured = true;

  // RTC memory holds garbage after a power cut: start the restart info fresh.
  esp_reset_reason_t bootReason = esp_reset_reason();
  Serial.println("Reset reason: " + resetReasonText(bootReason));
  if (rtcRestartMagic != RESTART_INFO_MAGIC || bootReason == ESP_RST_POWERON ||
      bootReason == ESP_RST_BROWNOUT) {
    rtcRestartMagic = RESTART_INFO_MAGIC;
    rtcNoCloudRestarts = 0;
    rtcLastRestartWasNoCloud = 0;
    rtcLastNoCloudSeconds = 0;
  }

  // Dry-run pump fault from before this restart (kept in flash)
  loadPumpFault();
  if (pumpFaultRestored)
    Serial.println("[Pump] Dry-run fault \"" + pumpFaultReason +
                   "\" kept from before the restart: automatic starts stay "
                   "blocked.");

  // Create the shared sensor data mutex
  sensorDataMutex = xSemaphoreCreateMutex();
  if (sensorDataMutex == NULL) {
    Serial.println("[FATAL] Failed to create sensorDataMutex!");
    while (true) {
      vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }

  // Configure hardware watchdog timer.
  // If any FreeRTOS task hangs for WDT_TIMEOUT_SECONDS, the board resets.
  esp_task_wdt_config_t wdtConfig = {.timeout_ms = WDT_TIMEOUT_SECONDS * 1000,
                                     .idle_core_mask = 0,
                                     .trigger_panic = true};
  esp_task_wdt_reconfigure(&wdtConfig);

  WiFi.onEvent(WiFiEvent);

  Serial.println("Initializing WiFi Backup...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  // Disable WiFi modem sleep. This prevents the router from silently
  // deauthenticating the board after ~30 minutes of low traffic.
  WiFi.setSleep(false);

  Serial.println("Initializing Ethernet...");
  SPI.begin(ETH_SPI_SCK, ETH_SPI_MISO, ETH_SPI_MOSI);
  if (!ETH.begin(ETH_TYPE, ETH_ADDR, ETH_SPI_CS, ETH_SPI_INT, ETH_SPI_RST, SPI)) {
    Serial.println("W5500 not found: check SPI wiring and 3.3V power. Using Wi-Fi only.");
  }

  // Spawn sensorTask on Core 1 (dedicated to real-time sensor work)
  xTaskCreatePinnedToCore(
      sensorTask,   // task function
      "SensorTask", // name for debugging
      10240,        // stack in bytes (expanded from 8KB for safety buffer)
      NULL,         // parameter
      2,            // priority (higher = more urgent; sensors must not starve)
      NULL,         // task handle (not needed)
      1             // CPU core 1
  );

  // Spawn networkTask on Core 0 (the "protocol CPU" which also handles WiFi
  // stack)
  xTaskCreatePinnedToCore(
      networkTask,   // task function
      "NetworkTask", // name for debugging
      20480,         // stack in bytes (TLS + HTTP needs a large stack)
      NULL,          // parameter
      1,             // priority (lower than sensorTask)
      NULL,          // task handle (not needed)
      0              // CPU core 0
  );

  Serial.println("FreeRTOS tasks launched. System Ready.");

  // Arduino's loop() task runs on Core 1 at priority 1.
  // We don't use it, so delete it to free 8KB of stack memory.
  vTaskDelete(NULL);
}

// loop() is intentionally left empty.
// All work is done in the FreeRTOS tasks above.
void loop() {}
