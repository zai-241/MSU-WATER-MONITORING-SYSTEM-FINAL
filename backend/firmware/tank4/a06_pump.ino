// =============================================================================
// === a06_pump.ino: PUMP CONTROL AND DRY-RUN GUARD ===
// Pump state, the dry-run guard and its fault kept in flash (savePumpFault/loadPumpFault),
// and the automatic pump rules (processAutomaticPumpControl).
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

// ==========================================
// Global Variables
// ==========================================
bool lastPumpState = false;
bool currentPumpState = false;
bool lastSentPumpState = false;
// pumpOn in tanks/{TANK_ID} is a command field: the web app writes it, and the
// ESP32 writes it only through updateFirebasePumpState() (never in the regular
// sensor upload, which would overwrite a command sent between two polls).
// While this flag is set, the ESP32's own pump state has not reached the
// database yet (boot, or a failed write), so the value there is not read as a
// command; the next poll writes the ESP32's state instead. Starting at true also
// means a leftover pumpOn=true does not restart the pump after a power cut.
bool pumpSyncPending = true;
unsigned long lastPumpStopTime = 0;

bool lastActualPumpState = false;

// Dry-run guard: a running pump must raise the level by pumpMinRisePercent
// within pumpNoRiseTimeoutMs, and may run at most pumpMaxRunMs in one go.
// Otherwise it is stopped (empty source, closed valve, blocked pipe, pump
// running dry), tanks/{id}/pumpFault is set, and no automatic start happens
// until an operator turns the pump ON from the dashboard. The fault is kept in
// flash (savePumpFault()), so a restart or a power cut does not clear it.
// The three values are set per tank in the Admin Panel (Pump Dry-Run Guard,
// tanks/{TANK_ID}/pumpGuard, read with the 1 s command poll); while that is
// missing or invalid the defaults below apply. Tune them to the pump: time a
// refill from the low to the overflow threshold and allow about 1.5 times that.
const unsigned long PUMP_NO_RISE_TIMEOUT_MS = 10UL * 60UL * 1000UL; // default 10 min
const int PUMP_MIN_RISE_PERCENT = 3; // default, above the 2 % level deadband
const unsigned long PUMP_MAX_RUN_MS = 60UL * 60UL * 1000UL;         // default 60 min
unsigned long pumpNoRiseTimeoutMs = PUMP_NO_RISE_TIMEOUT_MS; // in use
int pumpMinRisePercent = PUMP_MIN_RISE_PERCENT;              // in use
unsigned long pumpMaxRunMs = PUMP_MAX_RUN_MS;                // in use
bool ownPumpGuardSet = false; // tanks/{TANK_ID}/pumpGuard is set and valid
unsigned long pumpRunStartMs = 0; // when the pump last started (0 = off)
unsigned long pumpRiseRefMs = 0;  // when the level last rose by pumpMinRisePercent
int pumpRiseRefLevel = 0;         // the level at that time
String pumpFaultReason = "";      // "" | "no-rise" | "max-run" (tanks/{id}/pumpFault)
bool pumpFaultRestored = false;   // a fault was loaded from flash at boot

// The dry-run fault is kept in flash (NVS namespace "pump"), written only when it
// is set or cleared, so a restart (for example by the cloud watchdog while the
// internet is down) or a power cut keeps blocking automatic starts. Only a
// manual ON from the dashboard clears it.
void savePumpFault() {
  Preferences prefs;
  if (prefs.begin("pump", false)) {
    prefs.putString("fault", pumpFaultReason);
    prefs.end();
  }
}

void loadPumpFault() {
  Preferences prefs;
  if (prefs.begin("pump", false)) {
    String saved = prefs.getString("fault", "");
    prefs.end();
    if (saved == "no-rise" || saved == "max-run") {
      pumpFaultReason = saved;
      pumpFaultRestored = true;
    }
  }
}

// Starts the dry-run guard's clocks. Call whenever the pump is switched ON.
void notePumpStarted(int levelPercent) {
  pumpRunStartMs = millis();
  pumpRiseRefMs = pumpRunStartMs;
  pumpRiseRefLevel = levelPercent;
}

void processAutomaticPumpControl() {
  unsigned long now = millis();

  // Snapshot sensor values under mutex
  int levelPercent;
  bool levelOk;
  if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
    levelPercent = stabilizedWaterLevelPercent;
    levelOk = levelSensorOk;
    xSemaphoreGive(sensorDataMutex);
  } else {
    return;
  }

  // Rule 0: with the pump system off (config/pumpDemoMode false) the pump stays OFF.
  if (!pumpDemoMode) {
    if (currentPumpState) {
      currentPumpState = false;
      lastPumpStopTime = now;
      logSystemEvent("Pump Controller",
                     "Pump stopped automatically. Water level: " +
                         String(levelPercent) +
                         "%. Reason: Pump system turned off.",
                     LEVEL_INFO);
      updateFirebasePumpState(false);
    }
    return;
  }

  // Rule 1: maintenance (system-wide or this tank) forces the pump OFF and
  // blocks automatic starts.
  if (maintenanceActive()) {
    if (currentPumpState) {
      currentPumpState = false;
      lastPumpStopTime = now;
      logSystemEvent(
          "Pump Controller",
          "Pump stopped automatically. Water level: " + String(levelPercent) +
              "%. Reason: Maintenance mode active.",
          LEVEL_WARNING);
      updateFirebasePumpState(false);
    }
    return;
  }

  // Rule 3: faulty level sensor -> never auto-start, stop if running.
  if (!levelOk) {
    if (currentPumpState) {
      currentPumpState = false;
      lastPumpStopTime = now;
      logSystemEvent(
          "Pump Controller",
          "Pump stopped automatically. Water level: " + String(levelPercent) +
              "%. Reason: Water level sensor faulty.",
          LEVEL_CRITICAL);
      updateFirebasePumpState(false);
    }
    return;
  }

  if (levelPercent < 0) {
    return;
  }

  // Rule 2: overflow shutoff always applies.
  if (currentPumpState && (levelPercent >= (int)overflowThreshold)) {
    currentPumpState = false;
    lastPumpStopTime = now;
    logSystemEvent(
        "Pump Controller",
        "Pump stopped automatically. Water level: " + String(levelPercent) +
            "% reached overflow threshold (" + String((int)overflowThreshold) +
            "%). Reason: Overflow shutoff protection.",
        LEVEL_INFO);
    updateFirebasePumpState(false);
    return;
  }

  // Rule 4: dry-run guard. The level must keep rising while the pump runs.
  if (currentPumpState) {
    if (pumpRunStartMs == 0)
      notePumpStarted(levelPercent);
    if (levelPercent >= pumpRiseRefLevel + pumpMinRisePercent) {
      pumpRiseRefLevel = levelPercent;
      pumpRiseRefMs = now;
    }
    const char *fault = NULL;
    String why;
    if (now - pumpRunStartMs >= pumpMaxRunMs) {
      fault = "max-run";
      why = "it ran for the maximum of " + String(pumpMaxRunMs / 60000UL) +
            " min";
    } else if (now - pumpRiseRefMs >= pumpNoRiseTimeoutMs) {
      fault = "no-rise";
      why = "the level did not rise " + String(pumpMinRisePercent) +
            "% in " + String(pumpNoRiseTimeoutMs / 60000UL) + " min";
    }
    if (fault != NULL) {
      currentPumpState = false;
      lastPumpStopTime = now;
      pumpRunStartMs = 0;
      pumpFaultReason = fault;
      savePumpFault();
      logSystemEvent("Pump Controller",
                     "Pump stopped automatically. Water level: " +
                         String(levelPercent) + "%. Reason: " + why +
                         ". Check the water source, valve and pipe. Automatic "
                         "starts are blocked until the pump is turned ON from "
                         "the dashboard.",
                     LEVEL_CRITICAL);
      updateFirebasePumpState(false);
      return;
    }
  }

  // Manual pump mode: no automatic start; only operator commands turn it on.
  if (pumpManualMode) {
    return;
  }

  // Automatic start when level falls to lowLevelThreshold or below
  if (!currentPumpState && (levelPercent <= (int)lowLevelThreshold)) {
    if (pumpFaultReason.length() > 0) {
      DEBUG_PRINTF("[Pump] Auto-start blocked: pump fault \"%s\" (turn the pump "
                   "ON from the dashboard to clear it)\n",
                   pumpFaultReason.c_str());
    } else if (now - lastPumpStopTime >= PUMP_MIN_OFF_TIME) {
      currentPumpState = true;
      notePumpStarted(levelPercent);
      logSystemEvent(
          "Pump Controller",
          "Pump started automatically. Water level: " + String(levelPercent) +
              "% fell to low level threshold (" +
              String((int)lowLevelThreshold) +
              "%). Reason: Low water level refill triggered.",
          LEVEL_INFO);
      updateFirebasePumpState(true);
    } else {
      DEBUG_PRINTF(
          "[Pump] Auto-start pending anti-chatter cooldown (%lus remaining)\n",
          (PUMP_MIN_OFF_TIME - (now - lastPumpStopTime)) / 1000);
    }
  }
}
