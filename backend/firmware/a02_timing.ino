// =============================================================================
// === a02_timing.ino: TIMING CONSTANTS ===
// Task watchdog, command poll, upload heartbeat, sensor sampling, history interval and the
// cooldowns. Timings that sit inside a feature's own comment block stay with that feature.
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

// ==========================================
// Hardware Watchdog Timeout
// If either FreeRTOS task hangs for this long, the board hard-resets.
// ==========================================
#define WDT_TIMEOUT_SECONDS 30

const unsigned long COMMAND_POLL_INTERVAL = 1000;
unsigned long lastCommandPoll = 0;

const unsigned long SENSOR_WRITE_HEARTBEAT = 10000;
const unsigned long MIN_WRITE_INTERVAL = 1000;
unsigned long lastSensorWrite = 0;

unsigned long lastSensorSampleTime = 0;
const unsigned long SENSOR_SAMPLE_INTERVAL = 20;

unsigned long lastSensorProcessingTime = 0;
const unsigned long SENSOR_PROCESSING_INTERVAL = 200;

// ==========================================
// Historical Telemetry Sampling (every 10 mins)
// ==========================================
const unsigned long HISTORY_SAMPLE_INTERVAL = 600000UL;
unsigned long lastHistorySampleTime = 0;

const unsigned long PUMP_MIN_OFF_TIME = 30000; // anti-chatter

const unsigned long ALERT_VALIDATION_TIME = 5000;
const unsigned long RECOVERY_VALIDATION_TIME = 5000;
const unsigned long COOLDOWN_DURATION = 60000;

const unsigned long LOG_DUPLICATE_COOLDOWN = 300000; // 5 minutes
