// =============================================================================
// === a01_pins.ino: PINS AND HARDWARE SETTINGS ===
// W5500 Ethernet SPI pins (needs ESP32 core 3.x), the pump relay on GPIO 32, pH on GPIO 34
// and water level on GPIO 35.
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

// ==========================================
// W5500 Ethernet (SPI) Pin Definitions
// Needs ESP32 Arduino core 3.x (ESP-IDF 5), which has the W5500 driver.
// Relay (32), pH (34) and level (35) are not shared with these pins.
// ==========================================
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5, 0, 0)
#error "W5500 Ethernet needs ESP32 Arduino core 3.x: Tools > Board > Boards Manager > esp32 > update"
#endif
#define ETH_TYPE ETH_PHY_W5500
#define ETH_ADDR 1
#define ETH_SPI_SCK 18
#define ETH_SPI_MISO 19
#define ETH_SPI_MOSI 23
#define ETH_SPI_CS 5
#define ETH_SPI_INT 4
#define ETH_SPI_RST 14

// ==========================================
// Sensor & Actuator Pin Definitions
// ==========================================
// Pump relay on GPIO 32: the pump logic below decides ON/OFF (automatic start at the low
// threshold, stop at overflow, dashboard commands, maintenance and lock refusals), reports
// pumpOn, and drives the relay: HIGH = pump ON, LOW = pump OFF (LOW at boot).
// Set PUMP_RELAY_ENABLED to 0 to run the pump logic without switching any pin.
#define PUMP_RELAY_ENABLED 1
#define RELAY_PIN 32
#define PH_SENSOR_PIN 34
#define LEVEL_SENSOR_PIN 35
