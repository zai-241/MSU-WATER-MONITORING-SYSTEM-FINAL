// =============================================================================
// === MAIN TAB: INCLUDES, SECRETS AND TANK_ID ===
// Libraries, the secrets.h checks, build switches (debug output), this tank's ID, and the
// shared types and forward declarations. Types come first: Arduino inserts function prototypes before the first function.
// The rest of the sketch is in the other tabs of this folder. The Arduino IDE
// joins this tab first, then the others in name order, into one file:
//   a01_pins, a02_timing, a03_calibration, a04_sensors, a05_thresholds,
//   a06_pump, a07_firebase, a08_network, a09_logging, a10_tasks_setup.
// Keep every tab in this folder, and keep the number in each tab's name.
// =============================================================================

#include "secrets.h"
#include <ETH.h>
#include <SPI.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <esp_task_wdt.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <time.h>

// ==========================================
// Required credentials (from secrets.h; copy secrets.example.h)
// ==========================================
// No fallback values: credentials must never be written in this file, because
// it is committed to git. A missing value stops the build here.
#if !defined(WIFI_SSID) || !defined(WIFI_PASSWORD)
#error "Define WIFI_SSID and WIFI_PASSWORD in secrets.h (copy secrets.example.h)"
#endif

#if !defined(FIREBASE_API_KEY) || !defined(FIREBASE_AUTH_EMAIL) || !defined(FIREBASE_AUTH_PASSWORD)
#error "Define FIREBASE_API_KEY, FIREBASE_AUTH_EMAIL and FIREBASE_AUTH_PASSWORD in secrets.h (copy secrets.example.h)"
#endif

// ==========================================
// Compile-Time Optimization Controls
// ==========================================
// Set to 1 to enable verbose debugging logs in Serial Monitor, or 0 for clean
// production operation
#define DEBUG_MODE 0

// Set to 1 to print the filtered level sensor voltage once per second on the
// Serial Monitor (115200 baud). Use it to read Vmin and Vmax for the Admin
// Panel calibration: Vmax with the sensor on the floor of the full drum,
// Vmin with the sensor lifted out of the water. Set to 0 when done.
#define LEVEL_VOLTAGE_PRINT 0

#if DEBUG_MODE
#define DEBUG_PRINT(x) Serial.print(x)
#define DEBUG_PRINTF(x, ...) Serial.printf(x, ##__VA_ARGS__)
#define DEBUG_PRINTLN(x) Serial.println(x)
#else
#define DEBUG_PRINT(x)
#define DEBUG_PRINTF(x, ...)
#define DEBUG_PRINTLN(x)
#endif

// ==========================================
// Tank ID & Firebase Endpoints Configuration
// ==========================================
const int TANK_ID = 1;

enum AlertState {
  STATE_NORMAL,
  STATE_WARNING,
  STATE_CRITICAL,
  STATE_RECOVERED
};

struct SystemAlert {
  const char *name;
  AlertState state;
  unsigned long abnormalStartTime;
  unsigned long normalStartTime;
  unsigned long lastLogTime;
  bool isCurrentlyAbnormal;
};

enum LogLevel { LEVEL_INFO, LEVEL_WARNING, LEVEL_ERROR, LEVEL_CRITICAL };

struct LogTracker {
  String lastAction;
  String lastDetails;
  unsigned long lastTime;
};

// Forward Declarations
void logSystemEvent(String action, String details, LogLevel level = LEVEL_INFO);
bool ensureFirebaseAuth();
bool firebaseSignIn();
bool firebaseRefreshTokenFunc();
String getStringFromJson(const String &json, const String &key);
String getTanksUrl();
String getLogsUrl();
String getConfigUrl();
String getHistoryUrl();
void postHistorySample();
void pushRamLog(const String &payload);
void flushRamLogBuffer();
void updateFirebasePumpState(bool pumpState);
void processAutomaticPumpControl();

// sortArray() is in the main tab on purpose: the Arduino IDE puts the
// prototypes it generates before the first function of the main tab. With
// no function here they would land above the #includes and the types, and
// the sketch would not compile. It uses no globals, so it can sit this early.
void sortArray(float arr[], int n) {
  for (int i = 0; i < n - 1; i++) {
    for (int j = 0; j < n - i - 1; j++) {
      if (arr[j] > arr[j + 1]) {
        float temp = arr[j];
        arr[j] = arr[j + 1];
        arr[j + 1] = temp;
      }
    }
  }
}
