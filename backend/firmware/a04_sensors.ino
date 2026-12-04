// =============================================================================
// === a04_sensors.ino: SENSOR READING, FILTERING AND FAULT LIMITS ===
// ADC sampling, median + moving-average filters, deadbands, spike rejection, the sensor
// fault limits and the pH and level processing pipelines.
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

// ==========================================
// FreeRTOS Mutex for shared sensor/pump data
// Protects all variables read by networkTask and written by sensorTask.
// ==========================================
SemaphoreHandle_t sensorDataMutex = NULL;

// ==========================================
// Filtering, Decoupling, and Deadband Constants
// ==========================================
const int FILTER_MEDIAN_WINDOW = 5;
const int FILTER_AVERAGE_WINDOW = 10;

const int WATER_LEVEL_DEADBAND = 2;
const float PH_LEVEL_DEADBAND = 0.15;

// Shared sensor data (protected by sensorDataMutex)
int stabilizedWaterLevelPercent = -999;
float stabilizedWaterHeight = -999.0;
float stabilizedPhValue = -999.0;

float lastPhValue = 7.0;

// =================================================================================
// Sensor Health and Validation Status
// =================================================================================
bool phSensorOk = true;
bool levelSensorOk = true;

// =================================================================================
// Sensor Validation and Stabilization Rules
// =================================================================================
const float PH_SPIKE_THRESHOLD = 1.50;
const int LEVEL_SPIKE_THRESHOLD = 15;
const int STABILIZATION_SAMPLES = 15;
const unsigned long SENSOR_FAULT_TIMEOUT = 10000;
// Unstable level signal: a disconnected or broken level sensor leaves GPIO 35
// floating, and the reading wanders across the range (e.g. 0 -> 57 -> 0 %)
// while staying inside the voltage and height bounds. If the level swings by
// LEVEL_UNSTABLE_RANGE % or more within LEVEL_STABILITY_WINDOW_S seconds, the
// reading counts as invalid (and, after SENSOR_FAULT_TIMEOUT, as a fault).
// A real 200 L drum cannot change that fast: 25 % in 30 s is about 100 L/min.
const int LEVEL_STABILITY_WINDOW_S = 30;
const int LEVEL_UNSTABLE_RANGE = 25;
// Lowest level voltage that counts as a real reading. With the 100 kOhm
// pull-down on GPIO 35 (docs/Level_Sensor_RC_Filter_Wiring.md) a disconnected
// HW-685 OUT wire is 0 V, but the ESP32 ADC reports about 0.14 V for 0 V, so
// the old 0.05 V limit never fired and only the height check (-0.5 m) caught
// it, by 12 mV on Tank 1 (20 Nov 2026). The limit was 0.30 V until 25 Nov 2026;
// since then the empty drum reads only about 0.39 V, which left 0.09 V of
// margin, so it is 0.20 V: still above a disconnected sensor (0.142 V measured
// on 20 Nov) and about 0.19 V below the empty drum. Keep it above about 0.20 V.
const float LEVEL_MIN_VALID_VOLTAGE = 0.20;

int consecutivePhSpikes = 0;
unsigned long phFaultTimer = 0;
unsigned long phRecoveryTimer = 0;

int consecutiveLevelSpikes = 0;
unsigned long levelFaultTimer = 0;
unsigned long levelRecoveryTimer = 0;

// =================================================================================
// Non-Blocking Sensor Circular Buffers & Scheduler Globals
// (only used by sensorTask - no mutex needed for these)
// =================================================================================
float levelRawSamples[FILTER_MEDIAN_WINDOW] = {0.0};
int levelRawIndex = 0;
bool levelBufferFilled = false;
float levelAverageHistory[FILTER_AVERAGE_WINDOW] = {0.0};
int levelAverageIndex = 0;
int levelAverageCount = 0;

float phRawSamples[FILTER_MEDIAN_WINDOW] = {0.0};
int phRawIndex = 0;
bool phBufferFilled = false;
float phAverageHistory[FILTER_AVERAGE_WINDOW] = {0.0};
int phAverageIndex = 0;
int phAverageCount = 0;

// ==========================================
// Signal Filtering Implementation
// ==========================================
// ADC oversampling: each sample is the average of this many back-to-back
// conversions. Averaging N readings cuts random ADC and wiring noise by about
// sqrt(N) (16 -> ~4x) without adding delay (16 reads take well under 1 ms).
// The average voltage is unchanged, so existing calibration values stay valid.
const int ADC_OVERSAMPLE = 16;

float readVoltageOversampled(int pin) {
  uint32_t sum = 0;
  for (int i = 0; i < ADC_OVERSAMPLE; i++) {
    sum += analogRead(pin);
  }
  return ((float)sum / ADC_OVERSAMPLE / 4095.0) * 3.3;
}

// Level sensor: the same averaging, but with analogReadMilliVolts(), which applies
// the factory ADC calibration stored in each ESP32 (eFuse). The plain
// raw / 4095 * 3.3 conversion reads about 0.2 V low on Tank 1 (0.60 V vs 0.80 V
// and 1.17 V vs 1.37 V on a multimeter), so Vmin/Vmax read with a meter did not
// match what the firmware saw. With this, the Serial Monitor should match a
// meter closely. The pH sensor still uses readVoltageOversampled() so its
// existing calibration (phNeutralVoltage, phSlope) stays valid.
float readLevelVoltageCalibrated() {
  uint32_t sumMv = 0;
  for (int i = 0; i < ADC_OVERSAMPLE; i++) {
    sumMv += analogReadMilliVolts(LEVEL_SENSOR_PIN);
  }
  return (float)sumMv / ADC_OVERSAMPLE / 1000.0;
}

// Non-blocking sampling routine called every SENSOR_SAMPLE_INTERVAL ms.
void sampleSensorsNonBlocking() {
  unsigned long now = millis();
  if (now - lastSensorSampleTime >= SENSOR_SAMPLE_INTERVAL) {
    lastSensorSampleTime = now;

    levelRawSamples[levelRawIndex] = readLevelVoltageCalibrated();
    levelRawIndex = (levelRawIndex + 1) % FILTER_MEDIAN_WINDOW;
    if (levelRawIndex == 0) {
      levelBufferFilled = true;
    }

    phRawSamples[phRawIndex] = readVoltageOversampled(PH_SENSOR_PIN);
    phRawIndex = (phRawIndex + 1) % FILTER_MEDIAN_WINDOW;
    if (phRawIndex == 0) {
      phBufferFilled = true;
    }
  }
}

float readLevelVoltageStable() {
  if (!levelBufferFilled) {
    return readLevelVoltageCalibrated();
  }

  float tempSamples[FILTER_MEDIAN_WINDOW];
  memcpy(tempSamples, levelRawSamples, sizeof(levelRawSamples));
  sortArray(tempSamples, FILTER_MEDIAN_WINDOW);
  float medianVal = tempSamples[FILTER_MEDIAN_WINDOW / 2];

  levelAverageHistory[levelAverageIndex] = medianVal;
  levelAverageIndex = (levelAverageIndex + 1) % FILTER_AVERAGE_WINDOW;
  if (levelAverageCount < FILTER_AVERAGE_WINDOW) {
    levelAverageCount++;
  }

  float sum = 0.0;
  for (int i = 0; i < levelAverageCount; i++) {
    sum += levelAverageHistory[i];
  }
  return sum / levelAverageCount;
}

float readPhVoltageStable() {
  if (!phBufferFilled) {
    return readVoltageOversampled(PH_SENSOR_PIN);
  }

  float tempSamples[FILTER_MEDIAN_WINDOW];
  memcpy(tempSamples, phRawSamples, sizeof(phRawSamples));
  sortArray(tempSamples, FILTER_MEDIAN_WINDOW);
  float medianVal = tempSamples[FILTER_MEDIAN_WINDOW / 2];

  phAverageHistory[phAverageIndex] = medianVal;
  phAverageIndex = (phAverageIndex + 1) % FILTER_AVERAGE_WINDOW;
  if (phAverageCount < FILTER_AVERAGE_WINDOW) {
    phAverageCount++;
  }

  float sum = 0.0;
  for (int i = 0; i < phAverageCount; i++) {
    sum += phAverageHistory[i];
  }
  return sum / phAverageCount;
}

// =================================================================================
// pH Sensor Processing Pipeline (Reading -> Validation -> Calibration ->
// Output)
// =================================================================================
void processPhSensor() {
  float rawPhVoltage = readPhVoltageStable();
  livePhVoltage = rawPhVoltage; // for the live calibration view

  bool electricalValid = (rawPhVoltage > 0.05 && rawPhVoltage < 3.25);

  // pH = 7.0 + ((Neutral_V - Raw_V) / Slope) + pH_Offset
  float phVal = 7.0 + ((phNeutralVoltage - rawPhVoltage) / phSlope) + phOffset;

  bool physicalValid = (phVal >= 0.0 && phVal <= 14.0);
  bool readingValid = electricalValid && physicalValid;

  unsigned long now = millis();

  if (!readingValid) {
    if (phFaultTimer == 0) {
      phFaultTimer = now;
    }
    phRecoveryTimer = 0;
    consecutivePhSpikes = 0;

    if (phSensorOk && (now - phFaultTimer >= SENSOR_FAULT_TIMEOUT)) {
      phSensorOk = false;
      logSystemEvent("Sensor Fault",
                     "pH Sensor FAULT! Out-of-bounds readings. Voltage: " +
                         String(rawPhVoltage, 2) + "V, pH: " + String(phVal, 2) +
                         ". Monitoring continues with the raw reading.",
                     LEVEL_CRITICAL);
    }
    // Monitoring is never suspended: once the fault is confirmed (10 s), the
    // live reading, clamped to 0-14, keeps flowing to the dashboard, history
    // and alerts, flagged by phSensorOk = false. During the 10 s check the
    // last good value is held so a short glitch does not show.
    if (!phSensorOk) {
      float clampedPh = constrain(phVal, 0.0f, 14.0f);
      if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
        if (stabilizedPhValue == -999.0 ||
            abs(clampedPh - stabilizedPhValue) >= PH_LEVEL_DEADBAND) {
          stabilizedPhValue = clampedPh;
        }
        xSemaphoreGive(sensorDataMutex);
      }
    }
    return;
  }

  phFaultTimer = 0;

  if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
    if (stabilizedPhValue == -999.0) {
      stabilizedPhValue = phVal;
      phSensorOk = true;
      xSemaphoreGive(sensorDataMutex);
      return;
    }

    float diff = abs(phVal - stabilizedPhValue);
    if (diff >= PH_SPIKE_THRESHOLD) {
      consecutivePhSpikes++;
      if (consecutivePhSpikes >= STABILIZATION_SAMPLES) {
        stabilizedPhValue = phVal;
        consecutivePhSpikes = 0;
        DEBUG_PRINTLN("pH sensor stabilized at new value: " + String(phVal, 2));
      } else {
        DEBUG_PRINTLN("pH spike ignored (count=" + String(consecutivePhSpikes) +
                      "): " + String(phVal, 2));
      }
    } else {
      consecutivePhSpikes = 0;
      if (!phSensorOk) {
        if (phRecoveryTimer == 0) {
          phRecoveryTimer = now;
        } else if (now - phRecoveryTimer >= 3000) {
          phSensorOk = true;
          phRecoveryTimer = 0;
          xSemaphoreGive(sensorDataMutex);
          logSystemEvent(
              "Sensor Recovery",
              "pH sensor has recovered and is sending stable readings",
              LEVEL_INFO);
          return;
        }
      }
      if (abs(phVal - stabilizedPhValue) >= PH_LEVEL_DEADBAND) {
        stabilizedPhValue = phVal;
      }
    }
    xSemaphoreGive(sensorDataMutex);
  }
}

// =================================================================================
// Level Signal Stability Check
// =================================================================================
// Keeps the min and max level per second for the last LEVEL_STABILITY_WINDOW_S
// seconds. Returns true when the swing over the full window reaches
// LEVEL_UNSTABLE_RANGE (see the constants above). Called every 200 ms.
int levelWindowMin[LEVEL_STABILITY_WINDOW_S];
int levelWindowMax[LEVEL_STABILITY_WINDOW_S];
int levelWindowIdx = 0;
int levelWindowFilled = 0;
unsigned long levelWindowSecond = 0;
int lastLevelSwing = 0; // for the fault log message

bool levelSignalUnstable(int levelPercent, unsigned long now) {
  unsigned long second = now / 1000;
  if (levelWindowFilled == 0) {
    levelWindowIdx = 0;
    levelWindowMin[0] = levelWindowMax[0] = levelPercent;
    levelWindowFilled = 1;
    levelWindowSecond = second;
  } else if (second != levelWindowSecond) {
    unsigned long steps = second - levelWindowSecond;
    if (steps > (unsigned long)LEVEL_STABILITY_WINDOW_S)
      steps = LEVEL_STABILITY_WINDOW_S;
    for (unsigned long i = 0; i < steps; i++) {
      levelWindowIdx = (levelWindowIdx + 1) % LEVEL_STABILITY_WINDOW_S;
      levelWindowMin[levelWindowIdx] = levelWindowMax[levelWindowIdx] =
          levelPercent;
      if (levelWindowFilled < LEVEL_STABILITY_WINDOW_S)
        levelWindowFilled++;
    }
    levelWindowSecond = second;
  } else {
    if (levelPercent < levelWindowMin[levelWindowIdx])
      levelWindowMin[levelWindowIdx] = levelPercent;
    if (levelPercent > levelWindowMax[levelWindowIdx])
      levelWindowMax[levelWindowIdx] = levelPercent;
  }

  if (levelWindowFilled < LEVEL_STABILITY_WINDOW_S)
    return false; // not enough history yet (first 30 s after boot)

  int lo = 100, hi = 0;
  for (int i = 0; i < LEVEL_STABILITY_WINDOW_S; i++) {
    if (levelWindowMin[i] < lo)
      lo = levelWindowMin[i];
    if (levelWindowMax[i] > hi)
      hi = levelWindowMax[i];
  }
  lastLevelSwing = hi - lo;
  return lastLevelSwing >= LEVEL_UNSTABLE_RANGE;
}

// =================================================================================
// Water Level Sensor Processing Pipeline
// =================================================================================
void processLevelSensor() {
  float rawLevelVoltage = readLevelVoltageStable();

  bool electricalValid = (rawLevelVoltage > LEVEL_MIN_VALID_VOLTAGE &&
                         rawLevelVoltage < 3.25);

  // Unclamped height: the calibration table, or the Vmin/Vmax line without one
  float height = levelHeightFromVoltage(rawLevelVoltage);

#if LEVEL_VOLTAGE_PRINT
  static unsigned long lastVoltagePrint = 0;
  if (millis() - lastVoltagePrint >= 1000) {
    lastVoltagePrint = millis();
    Serial.printf("[LevelCal] V=%.3f V | height=%.3f m | Vmin=%.3f Vmax=%.3f "
                  "tankHeight=%.2f m | table points=%d\n",
                  rawLevelVoltage, height, levelVmin, levelVmax, tankHeight,
                  (int)levelCalCount);
  }
#endif

  bool physicalValid = (height >= -0.5 && height <= (tankHeight + 0.5));

  float clampedHeight = height;
  if (clampedHeight < 0.0)
    clampedHeight = 0.0;
  if (clampedHeight > tankHeight)
    clampedHeight = tankHeight;

  int levelPercent = (clampedHeight / tankHeight) * 100;
  levelPercent += (int)levelOffset;
  if (levelPercent < 0)
    levelPercent = 0;
  if (levelPercent > 100)
    levelPercent = 100;

  liveLevelVoltage = rawLevelVoltage; // for the live calibration view
  liveLevelHeight = height;
  liveLevelPercent = levelPercent;

  unsigned long now = millis();

  bool signalUnstable = levelSignalUnstable(levelPercent, now);
  bool readingValid = electricalValid && physicalValid && !signalUnstable;

  if (!readingValid) {
    if (levelFaultTimer == 0) {
      levelFaultTimer = now;
    }
    levelRecoveryTimer = 0;
    consecutiveLevelSpikes = 0;

    if (levelSensorOk && (now - levelFaultTimer >= SENSOR_FAULT_TIMEOUT)) {
      levelSensorOk = false;
      String reason =
          (electricalValid && physicalValid)
              ? "Unstable readings (level swung " + String(lastLevelSwing) +
                    "% within " + String(LEVEL_STABILITY_WINDOW_S) +
                    " s; sensor may be disconnected)"
              : String("Out-of-bounds readings");
      logSystemEvent(
          "Sensor Fault",
          "Water Level Sensor FAULT! " + reason + ". Voltage: " +
              String(rawLevelVoltage, 2) + "V, Height: " + String(height, 2) +
              "m. Monitoring continues with the raw reading.",
          LEVEL_CRITICAL);
    }
    // Monitoring is never suspended: once the fault is confirmed (10 s), the
    // live reading, clamped to 0-100 %, keeps flowing to the dashboard,
    // history and alerts, flagged by levelSensorOk = false. During the 10 s
    // check the last good value is held so a short glitch does not show.
    // The pump still stops on a faulty level sensor (processAutomaticPumpControl).
    if (!levelSensorOk) {
      if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
        if (stabilizedWaterLevelPercent == -999 ||
            abs(levelPercent - stabilizedWaterLevelPercent) >=
                WATER_LEVEL_DEADBAND) {
          stabilizedWaterLevelPercent = levelPercent;
          stabilizedWaterHeight = clampedHeight;
        }
        xSemaphoreGive(sensorDataMutex);
      }
    }
    return;
  }

  levelFaultTimer = 0;

  if (xSemaphoreTake(sensorDataMutex, pdMS_TO_TICKS(5)) == pdTRUE) {
    if (stabilizedWaterLevelPercent == -999) {
      stabilizedWaterLevelPercent = levelPercent;
      stabilizedWaterHeight = clampedHeight;
      levelSensorOk = true;
      xSemaphoreGive(sensorDataMutex);
      return;
    }

    int diff = abs(levelPercent - stabilizedWaterLevelPercent);
    if (diff >= LEVEL_SPIKE_THRESHOLD) {
      consecutiveLevelSpikes++;
      if (consecutiveLevelSpikes >= STABILIZATION_SAMPLES) {
        stabilizedWaterLevelPercent = levelPercent;
        stabilizedWaterHeight = clampedHeight;
        consecutiveLevelSpikes = 0;
        DEBUG_PRINTLN("Level sensor stabilized at new value: " +
                      String(levelPercent) + "%");
      } else {
        DEBUG_PRINTLN(
            "Level spike ignored (count=" + String(consecutiveLevelSpikes) +
            "): " + String(levelPercent) + "%");
      }
    } else {
      consecutiveLevelSpikes = 0;
      if (!levelSensorOk) {
        if (levelRecoveryTimer == 0) {
          levelRecoveryTimer = now;
        } else if (now - levelRecoveryTimer >= 3000) {
          levelSensorOk = true;
          levelRecoveryTimer = 0;
          xSemaphoreGive(sensorDataMutex);
          logSystemEvent(
              "Sensor Recovery",
              "Water Level sensor has recovered and is sending stable readings",
              LEVEL_INFO);
          return;
        }
      }
      if (abs(levelPercent - stabilizedWaterLevelPercent) >=
          WATER_LEVEL_DEADBAND) {
        stabilizedWaterLevelPercent = levelPercent;
        stabilizedWaterHeight = clampedHeight;
      }
    }
    xSemaphoreGive(sensorDataMutex);
  }
}
