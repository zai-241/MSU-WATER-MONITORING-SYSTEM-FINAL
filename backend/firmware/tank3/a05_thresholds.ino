// =============================================================================
// === a05_thresholds.ino: THRESHOLDS, MAINTENANCE, PUMP MODE AND /config SWITCHES ===
// Shared and per-tank thresholds, maintenance, pump lock, Pump System and pump mode, and the
// local alert state machine that uses the thresholds.
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

// =================================================================================
// Alert Validation, False Alarm Prevention, and Status Handling
// =================================================================================
// Thresholds in use (pump rules and local alerts). They are this tank's own
// values (tanks/{TANK_ID}/thresholds, set by an admin in Reservoir Settings)
// when all four are present and valid, otherwise the shared ones in /config.
float lowLevelThreshold = 15.0;
float overflowThreshold = 95.0;
float minPh = 6.5;
float maxPh = 8.5;
// Shared values from /config
float sharedLowLevelThreshold = 15.0;
float sharedOverflowThreshold = 95.0;
float sharedMinPh = 6.5;
float sharedMaxPh = 8.5;
// This tank's own values (read with the 1 s command poll)
bool ownThresholdsSet = false;
float ownLowLevelThreshold = 15.0;
float ownOverflowThreshold = 95.0;
float ownMinPh = 6.5;
float ownMaxPh = 8.5;

void applyThresholds() {
  lowLevelThreshold = ownThresholdsSet ? ownLowLevelThreshold : sharedLowLevelThreshold;
  overflowThreshold = ownThresholdsSet ? ownOverflowThreshold : sharedOverflowThreshold;
  minPh = ownThresholdsSet ? ownMinPh : sharedMinPh;
  maxPh = ownThresholdsSet ? ownMaxPh : sharedMaxPh;
}
bool maintenanceMode = false; // config/maintenanceMode: all tanks
// tanks/{TANK_ID}/maintenanceMode: this tank only (set by an admin, read with the
// 1 s command poll). Either one holds the pump off and refuses pump ON commands.
bool tankMaintenanceMode = false;
bool maintenanceActive() { return maintenanceMode || tankMaintenanceMode; }
bool pumpControlLock = false;
// Pump demo mode (config/pumpDemoMode, on unless an admin turns it off): when off, the
// virtual pump stays OFF and every pump command is refused.
bool pumpDemoMode = true;
// Pump mode (config/pumpMode = "auto" | "manual"; missing or invalid = auto).
// Manual: only operator commands start the pump (no low-level auto refill); the
// safety stops (demo off, maintenance, faulty level sensor, overflow, dry-run
// guard) still apply.
bool pumpManualMode = false;
bool pumpModeLoaded = false; // false until the first /config read sets the mode

SystemAlert lowLevelAlert = {"Low Water Level", STATE_NORMAL, 0, 0, 0, false};
SystemAlert highLevelAlert = {"High Water Level", STATE_NORMAL, 0, 0, 0, false};
SystemAlert phAlert = {"Unsafe pH Level", STATE_NORMAL, 0, 0, 0, false};

AlertState lastSentLowLevelAlertState = STATE_NORMAL;
AlertState lastSentHighLevelAlertState = STATE_NORMAL;
AlertState lastSentPhAlertState = STATE_NORMAL;

String getAlertStateStr(AlertState s) {
  switch (s) {
  case STATE_NORMAL:
    return "NORMAL";
  case STATE_WARNING:
    return "WARNING";
  case STATE_CRITICAL:
    return "CRITICAL";
  case STATE_RECOVERED:
    return "RECOVERED";
  }
  return "NORMAL";
}

void updateAlertState(SystemAlert &alert, bool abnormalCondition,
                      String details) {
  unsigned long now = millis();
  alert.isCurrentlyAbnormal = abnormalCondition;

  switch (alert.state) {
  case STATE_NORMAL:
    if (abnormalCondition) {
      if (alert.abnormalStartTime == 0) {
        alert.abnormalStartTime = now;
      } else if (now - alert.abnormalStartTime >= ALERT_VALIDATION_TIME) {
        if (strcmp(alert.name, "High Water Level") == 0) {
          alert.state = STATE_WARNING;
          logSystemEvent(String(alert.name) + " Alert",
                         details + " [Status: Triggered]", LEVEL_WARNING);
        } else {
          alert.state = STATE_CRITICAL;
          logSystemEvent(String(alert.name) + " Alert",
                         details + " [Status: Triggered]", LEVEL_CRITICAL);
        }
        alert.abnormalStartTime = 0;
        alert.lastLogTime = now;
      }
    } else {
      alert.abnormalStartTime = 0;
    }
    break;

  case STATE_WARNING:
  case STATE_CRITICAL:
    if (!abnormalCondition) {
      if (alert.normalStartTime == 0) {
        alert.normalStartTime = now;
      } else if (now - alert.normalStartTime >= RECOVERY_VALIDATION_TIME) {
        alert.state = STATE_RECOVERED;
        alert.normalStartTime = 0;
        alert.lastLogTime = now;
        logSystemEvent(String(alert.name) + " Alert",
                       details + " [Status: Recovered]", LEVEL_INFO);
      }
    } else {
      alert.normalStartTime = 0;
      if (now - alert.lastLogTime >= COOLDOWN_DURATION) {
        alert.lastLogTime = now;
        logSystemEvent(
            String(alert.name) + " Alert", details + " [Status: Persistent]",
            (alert.state == STATE_WARNING) ? LEVEL_WARNING : LEVEL_CRITICAL);
      }
    }
    break;

  case STATE_RECOVERED:
    alert.state = STATE_NORMAL;
    alert.abnormalStartTime = 0;
    alert.normalStartTime = 0;
    break;
  }
}
