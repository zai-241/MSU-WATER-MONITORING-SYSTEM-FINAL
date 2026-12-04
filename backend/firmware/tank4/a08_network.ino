// =============================================================================
// === a08_network.ino: NETWORK: ETHERNET/WI-FI FAILOVER AND THE CLOUD WATCHDOG ===
// Link state, Ethernet-first routing with Wi-Fi hot standby, failover and recovery, the zombie
// socket watchdog, the no-cloud restart, NTP time and the boot reason log.
// One tab of this sketch: the Arduino IDE joins the main .ino first, then
// the other tabs in name order (a01 to a10), into one file before compiling.
// =============================================================================

bool ethConnected = false;
bool wifiConnected = false;
bool timeInitialized = false;

// ==========================================
// Deferred-work flags.
// WiFi/ETH event callbacks run on the small "arduino_events" task, so they must
// NOT do HTTPS, NTP waits, or logging. They only set these flags, and
// networkTask does the heavy work.
// ==========================================
volatile bool needTimeInit = false;
volatile bool needAuth = false;
volatile bool needEthDownLog = false;
volatile bool needWifiDownLog = false;
volatile bool needEthFailover = false; // Ethernet dropped: move traffic to Wi-Fi now
volatile bool ethLinkUpPending = false; // cable is in, still waiting for an Ethernet IP
volatile unsigned long ethLinkUpAt = 0;

// Right after a link switch (Ethernet <-> Wi-Fi) the sensor upload goes out
// first, so the dashboard shows the switch as soon as possible. Until it has
// gone out (or LINK_UPLOAD_FIRST_MS has passed) command polling waits and logs
// are queued in RAM (their details keep the ESP32 local time).
bool linkUploadFirst = false;
unsigned long linkUploadFirstSince = 0;
const unsigned long LINK_UPLOAD_FIRST_MS = 5000UL; // 5s
volatile bool needEthPrimary = false;  // Ethernet got an IP: route traffic through it

// ==========================================
// Network Helper
// ==========================================
bool isNetworkConnected() { return ethConnected || wifiConnected; }

// Ethernet is the main link; Wi-Fi is the backup. Besides a cable unplug, the
// board also leaves Ethernet when it is connected but has no or slow internet:
// ETH_BAD_POLLS_TO_SWITCH polls in a row that fail or take longer than
// ETH_SLOW_POLL_MS. While on Wi-Fi for that reason (ethDegraded), Ethernet is
// tried again every ETH_RETRY_INTERVAL_MS, and at once if Wi-Fi drops.
const unsigned long ETH_SLOW_POLL_MS = 4000UL;
const int ETH_BAD_POLLS_TO_SWITCH = 3;
const unsigned long ETH_RETRY_INTERVAL_MS = 60000UL;
bool ethDegraded = false;
bool ethRetrying = false;
int ethBadPolls = 0;
unsigned long ethDegradedSince = 0;

// True when Ethernet is up and carrying the traffic.
bool ethActive() { return ethConnected && !ethDegraded; }

// =================================================================================
// Reconnection, Robustness & Micro-Scheduling Globals
// =================================================================================
unsigned long lastWifiRetry = 0;
int wifiReconnectAttempts = 0;
unsigned long wifiRetryInterval = 15000;

bool firebaseConnected = false;
int firebaseErrorCount = 0;
unsigned long currentCommandPollInterval = COMMAND_POLL_INTERVAL;

// =================================================================================
// Network Watchdog Globals
// Tracks the last time a Firebase HTTPS request succeeded. If WiFi reports
// WL_CONNECTED but all HTTPS requests keep failing for > 90 seconds, the router
// has silently deauthenticated the board (zombie socket). Force a full WiFi
// reconnect to recover.
// =================================================================================
unsigned long lastFirebaseSuccessTime = 0;
const unsigned long NETWORK_WATCHDOG_TIMEOUT = 90000UL; // 90s

// Ethernet -> Wi-Fi failover. After the cable is unplugged, Wi-Fi must reach
// Firebase within WIFI_FAILOVER_CHECK_MS, or Wi-Fi is reconnected to get a fresh
// DHCP lease (the DNS servers may still be the ones Ethernet's DHCP set).
const unsigned long WIFI_FAILOVER_CHECK_MS = 10000UL; // 10s
// While Ethernet is up, the Wi-Fi backup is kept associated (hot standby). If it
// is not, it is re-joined in the background at most this often.
const unsigned long WIFI_STANDBY_RETRY_MS = 60000UL; // 60s
bool wifiFailoverPending = false;
unsigned long wifiFailoverStart = 0;
// Set when Ethernet is lost, so its return is logged (not the first IP at boot).
bool ethWasLost = false;
unsigned long ethLostAt = 0;
// After the cable is plugged back in, the W5500 often gets no IP at all (a DHCP
// restart alone did not help in the 17 Nov 2026 test). If no IP arrives within
// this time, the W5500 driver is restarted (hardware reset through RST).
const unsigned long ETH_RESTART_WAIT_MS = 3000UL; // 3s
bool ethWaitRouted = false; // Wi-Fi pinned as the route while Ethernet has no IP

// =================================================================================
// Low-Heap Guard
// TLS handshakes require ~40 KB of contiguous internal heap. When free heap
// drops below this threshold, reset the persistent TLS commandClient before the
// allocator fails and causes a crash or hang.
// =================================================================================
const uint32_t MINIMUM_SAFE_HEAP = 60000; // bytes

// =================================================================================
// Last-resort restart (cloud watchdog)
// If nothing has reached Firebase for NO_CLOUD_RESTART_MS, on Ethernet or Wi-Fi,
// the board restarts itself. Before this, a stuck connection lasted until someone
// unplugged the board (outages of up to 10 h in the 16-17 Nov 2026 logs) while its
// power LED stayed on. The pump logic is local, so a running pump is never cut:
// the restart waits until the pump is OFF. If the internet stays down, the wait
// doubles after each such restart (3, 6, 12, 24 min) so the board does not keep
// restarting; the first successful request resets it to 3 min.
// =================================================================================
const unsigned long NO_CLOUD_RESTART_MS = 180000UL; // 3 min
const uint32_t NO_CLOUD_RESTART_MAX_DOUBLINGS = 3;  // 3 min x 2^3 = 24 min
unsigned long lastCloudOkTime = 0; // 0 = nothing reached Firebase since boot

// Kept in RTC memory, which survives a software or watchdog restart (not a
// power cut), so the boot log can say why the controller restarted itself.
#define RESTART_INFO_MAGIC 0x57A7E201UL
RTC_NOINIT_ATTR uint32_t rtcRestartMagic;
RTC_NOINIT_ATTR uint32_t rtcNoCloudRestarts;   // in a row, without a success
RTC_NOINIT_ATTR uint32_t rtcLastRestartWasNoCloud;
RTC_NOINIT_ATTR uint32_t rtcLastNoCloudSeconds;
bool bootReported = false;

// Call after every request that Firebase answered.
void markCloudOk() {
  lastFirebaseSuccessTime = millis();
  lastCloudOkTime = lastFirebaseSuccessTime;
  rtcNoCloudRestarts = 0;
}

// How long the cloud watchdog waits now (doubles after each restart in a row).
unsigned long noCloudRestartWaitMs() {
  uint32_t doublings = rtcNoCloudRestarts;
  if (doublings > NO_CLOUD_RESTART_MAX_DOUBLINGS)
    doublings = NO_CLOUD_RESTART_MAX_DOUBLINGS;
  return NO_CLOUD_RESTART_MS << doublings;
}

// Last-resort restart: see NO_CLOUD_RESTART_MS.
void checkCloudWatchdog() {
  unsigned long now = millis();
  unsigned long silentMs = now - lastCloudOkTime; // since boot if never OK
  if (silentMs < noCloudRestartWaitMs())
    return;
  if (currentPumpState)
    return; // never cut a running pump; restart once it is OFF
  Serial.printf("[CloudWatchdog] Nothing reached Firebase for %lu s. "
                "Restarting the controller.\n",
                silentMs / 1000);
  rtcRestartMagic = RESTART_INFO_MAGIC;
  rtcLastRestartWasNoCloud = 1;
  rtcLastNoCloudSeconds = silentMs / 1000;
  rtcNoCloudRestarts++;
  Serial.flush();
  ESP.restart();
}

// Readable reset reason for the boot log.
String resetReasonText(esp_reset_reason_t reason) {
  switch (reason) {
  case ESP_RST_POWERON:
    return "power-on (power restored, EN/reset button or firmware upload)";
  case ESP_RST_EXT:
    return "external reset pin";
  case ESP_RST_SW:
    return "software restart";
  case ESP_RST_PANIC:
    return "crash (panic or task watchdog)";
  case ESP_RST_INT_WDT:
    return "interrupt watchdog";
  case ESP_RST_TASK_WDT:
    return "task watchdog (a task hung for 30 s)";
  case ESP_RST_WDT:
    return "watchdog";
  case ESP_RST_BROWNOUT:
    return "brownout (supply voltage dropped: check the power supply and "
           "relay wiring)";
  case ESP_RST_DEEPSLEEP:
    return "wake from deep sleep";
  default:
    return "unknown (" + String((int)reason) + ")";
  }
}

// Logs once, after the first successful Firebase request, why the controller
// started. Abnormal restarts are logged as ERROR so they are kept in the RAM
// buffer if the log upload fails.
void reportBootReason() {
  bootReported = true;
  if (pumpFaultRestored)
    logSystemEvent("Pump Controller",
                   "Pump fault \"" + pumpFaultReason +
                       "\" kept from before the restart. Automatic starts stay "
                       "blocked until the pump is turned ON from the dashboard.",
                   LEVEL_WARNING);
  esp_reset_reason_t reason = esp_reset_reason();
  bool selfRestart = (reason == ESP_RST_SW &&
                      rtcRestartMagic == RESTART_INFO_MAGIC &&
                      rtcLastRestartWasNoCloud == 1);
  String details;
  LogLevel level = LEVEL_INFO;
  if (selfRestart) {
    details = "Controller restarted itself: nothing reached Firebase for " +
              String(rtcLastNoCloudSeconds / 60) + " min " +
              String(rtcLastNoCloudSeconds % 60) + " s.";
    level = LEVEL_WARNING;
  } else {
    details = "Controller started. Reset reason: " + resetReasonText(reason) +
              ".";
    if (reason == ESP_RST_PANIC || reason == ESP_RST_INT_WDT ||
        reason == ESP_RST_TASK_WDT || reason == ESP_RST_WDT ||
        reason == ESP_RST_BROWNOUT) {
      level = LEVEL_ERROR;
    }
  }
  rtcLastRestartWasNoCloud = 0;
  logSystemEvent("System Power Tracker", details, level);
}

// ==========================================
// NTP Time Sync (called from networkTask, NOT from the event callback)
// ==========================================
void initTime() {
  Serial.println("Syncing Time from NTP Server...");
  configTime(8 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 2000)) { // Wait up to 2 seconds for sync
                                       // (prevents long startup blockage)
    timeInitialized = true;
    logSystemEvent(
        "System Power Tracker",
        "Device Powered ON & Hardware Clock Synced. ESP32 is fully active.",
        LEVEL_INFO);
  } else {
    Serial.println("Failed to get accurate time from NTP.");
  }
}

// ==========================================
// Network Event Handler
// Runs on the small arduino_events task. ONLY set flags / print here.
// ==========================================
void WiFiEvent(arduino_event_id_t event) {
  switch (event) {
  case ARDUINO_EVENT_ETH_START:
    Serial.println("ETH Started");
    ETH.setHostname("esp32-water-monitor");
    break;
  case ARDUINO_EVENT_ETH_CONNECTED:
    Serial.println("ETH Connected");
    ethLinkUpAt = millis();
    ethLinkUpPending = true;
    break;
  case ARDUINO_EVENT_ETH_GOT_IP:
    Serial.print("ETH IP: ");
    Serial.println(ETH.localIP());
    ethConnected = true;
    ethLinkUpPending = false;
    needEthPrimary = true;
    needTimeInit = !timeInitialized;
    needAuth = true;
    break;
  case ARDUINO_EVENT_ETH_DISCONNECTED:
    Serial.println("ETH Disconnected");
    ethLinkUpPending = false;
    if (ethConnected) {
      ethConnected = false;
      needEthDownLog = true;
      needEthFailover = true;
    }
    break;

  case ARDUINO_EVENT_ETH_LOST_IP:
    Serial.println("ETH Lost IP");
    if (ethConnected) {
      ethConnected = false;
      needEthDownLog = true;
      needEthFailover = true;
    }
    break;

  case ARDUINO_EVENT_WIFI_STA_CONNECTED:
    Serial.println("WiFi Connected");
    break;
  case ARDUINO_EVENT_WIFI_STA_GOT_IP:
    Serial.print("WiFi IP: ");
    Serial.println(WiFi.localIP());
    wifiConnected = true;
    needTimeInit = !timeInitialized;
    needAuth = true;
    break;
  case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
    Serial.println("WiFi Disconnected");
    if (wifiConnected) {
      wifiConnected = false;
      needWifiDownLog = true;
    }
    break;

  default:
    break;
  }
}

// Runs at the top of networkTask: does the work the event callback deferred.
void processDeferredNetworkWork() {
  if (linkUploadFirst && millis() - linkUploadFirstSince >= LINK_UPLOAD_FIRST_MS) {
    linkUploadFirst = false; // upload did not get through; poll as usual
  }
  if (needEthFailover) {
    needEthFailover = false;
    if (!ethConnected)
      startWifiFailover();
  }
  if (needEthPrimary) {
    needEthPrimary = false;
    if (ethConnected) {
      Serial.println("[Failover] Ethernet is up. Routing traffic through Ethernet.");
      ethDegraded = false;
      ethRetrying = false;
      ethBadPolls = 0;
      routeViaEthernet();
      resetFirebaseSocket();
      linkUploadFirst = true;
      linkUploadFirstSince = millis();
      if (ethWasLost) {
        ethWasLost = false;
        Serial.printf("[Failover] Back on Ethernet (%lu s after it was lost).\n",
                      (millis() - ethLostAt) / 1000);
        logSystemEvent("Network Recovery",
                       "Ethernet connection restored. Wi-Fi is on standby again.",
                       LEVEL_INFO);
      }
    }
  }
  // Cable is in but no Ethernet IP yet. Keep traffic on Wi-Fi (an Ethernet
  // interface without an IP must not become the route), and restart the W5500
  // if no IP arrives. Its own ETH_CONNECTED event starts the wait again.
  if (ethLinkUpPending && !ethConnected) {
    if (!ethWaitRouted) {
      ethWaitRouted = true;
      routeViaWifi();
    }
    if (millis() - ethLinkUpAt >= ETH_RESTART_WAIT_MS) {
      ethLinkUpPending = false;
      ethWaitRouted = false;
      restartEthernet();
    }
  }
  if (needEthDownLog) {
    needEthDownLog = false;
    logSystemEvent("Network Alert",
                   "Ethernet connection unexpectedly disconnected",
                   LEVEL_CRITICAL);
  }
  if (needWifiDownLog) {
    needWifiDownLog = false;
    logSystemEvent("Network Alert", "WiFi backup connection disconnected",
                   LEVEL_WARNING);
  }
  if (needTimeInit && isNetworkConnected()) {
    needTimeInit = false;
    if (!timeInitialized)
      initTime();
  }
  if (needAuth && isNetworkConnected()) {
    needAuth = false;
    ensureFirebaseAuth();
  }
}

// =================================================================================
// Connection Manager (WiFi Reconnection & Non-Blocking Backoff)
// =================================================================================
void manageConnections() {
  unsigned long now = millis();

  if (ethActive()) {
    if (wifiConnected) {
      wifiConnected = false;
      DEBUG_PRINTLN("Ethernet is active. Disabling backup WiFi flag.");
    }
    // Hot standby: keep the Wi-Fi backup joined while Ethernet carries the
    // traffic, so unplugging the cable switches over in seconds instead of
    // starting Wi-Fi from scratch.
    if (WiFi.status() != WL_CONNECTED &&
        now - lastWifiRetry >= WIFI_STANDBY_RETRY_MS) {
      lastWifiRetry = now;
      DEBUG_PRINTLN("Wi-Fi backup not joined. Re-joining it in the background.");
      WiFi.disconnect();
      WiFi.setSleep(false);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (wifiConnected) {
      wifiConnected = false;
      logSystemEvent("Network Alert", "WiFi backup connection lost!",
                     LEVEL_WARNING);
    }

    if (now - lastWifiRetry >= wifiRetryInterval) {
      lastWifiRetry = now;
      wifiReconnectAttempts++;

      // Backoff: 15s -> 30s -> 60s max
      if (wifiReconnectAttempts == 1)
        wifiRetryInterval = 15000;
      else if (wifiReconnectAttempts == 2)
        wifiRetryInterval = 30000;
      else
        wifiRetryInterval = 60000;

      Serial.printf(
          "Attempting WiFi reconnection (Attempt %d)... Next retry in %lds\n",
          wifiReconnectAttempts, wifiRetryInterval / 1000);

      WiFi.disconnect();
      WiFi.setSleep(false);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  } else {
    if (!wifiConnected) {
      wifiConnected = true;
      wifiReconnectAttempts = 0;
      wifiRetryInterval = 15000;
      WiFi.setSleep(false);
      logSystemEvent("Network Recovery",
                     "WiFi backup connection established successfully.",
                     LEVEL_INFO);
    }
  }
}

// =================================================================================
// Ethernet -> Wi-Fi failover (runs in networkTask right after the cable is
// unplugged, before anything else uses the network).
// =================================================================================
// Sends new connections through Wi-Fi or Ethernet (the default route).
void routeViaWifi() {
  esp_netif_t *staNetif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
  if (staNetif != NULL) {
    esp_netif_set_default_netif(staNetif);
  }
}

void routeViaEthernet() { ETH.setDefault(); }

// Closes the persistent TLS socket (it stays on the link it was opened on) and
// clears the poll backoff, so the next poll opens a new socket at once.
void resetFirebaseSocket() {
  commandClient.stop();
  firebaseConnected = false;
  firebaseErrorCount = 0;
  currentCommandPollInterval = COMMAND_POLL_INTERVAL;
  lastCommandPoll = millis() - COMMAND_POLL_INTERVAL;
}

// Called after every command poll. Leaves Ethernet for Wi-Fi when Ethernet is
// connected but its internet fails or is slow.
void checkEthernetQuality(bool pollOk, unsigned long pollMs) {
  if (!ethActive()) {
    ethBadPolls = 0;
    return;
  }
  bool bad = !pollOk || pollMs > ETH_SLOW_POLL_MS;
  if (!bad) {
    ethBadPolls = 0;
    if (ethRetrying) {
      ethRetrying = false;
      logSystemEvent("Network Recovery",
                     "Ethernet internet recovered. Back on Ethernet.", LEVEL_INFO);
    }
    return;
  }
  ethBadPolls++;
  if (ethBadPolls < ETH_BAD_POLLS_TO_SWITCH || WiFi.status() != WL_CONNECTED)
    return; // not bad enough yet, or no Wi-Fi to switch to

  bool firstSwitch = !ethRetrying;
  ethDegraded = true;
  ethRetrying = false;
  ethBadPolls = 0;
  ethDegradedSince = millis();
  Serial.printf("[Failover] Ethernet has no or slow internet (last poll %lu ms, "
                "%s). Switching to the Wi-Fi backup.\n",
                pollMs, pollOk ? "ok" : "failed");
  routeViaWifi();
  resetFirebaseSocket();
  if (firstSwitch) { // a failed retry does not log again every minute
    logSystemEvent("Network Alert",
                   "Ethernet is connected but has no or slow internet. "
                   "Switched to the Wi-Fi backup.",
                   LEVEL_WARNING);
  }
}

// Runs every networkTask loop: while on Wi-Fi because Ethernet was bad, try
// Ethernet again after ETH_RETRY_INTERVAL_MS, or at once if Wi-Fi drops.
void checkEthernetRecovery() {
  if (!ethConnected || !ethDegraded)
    return;
  if (WiFi.status() == WL_CONNECTED &&
      millis() - ethDegradedSince < ETH_RETRY_INTERVAL_MS)
    return;
  Serial.println("[Failover] Trying Ethernet again.");
  ethDegraded = false;
  ethRetrying = true;
  ethBadPolls = 0;
  routeViaEthernet();
  resetFirebaseSocket();
}

void startWifiFailover() {
  unsigned long now = millis();
  Serial.println("[Failover] Ethernet lost. Switching to the Wi-Fi backup now.");
  ethWasLost = true;
  ethLostAt = now;
  linkUploadFirst = true;
  linkUploadFirstSince = now;
  ethDegraded = false;
  ethRetrying = false;
  ethBadPolls = 0;

  // The persistent TLS socket was open on the Ethernet link and is dead now.
  resetFirebaseSocket();

  // Restart the Wi-Fi retry schedule so manageConnections() retries at once
  // if Wi-Fi is not joined.
  wifiReconnectAttempts = 0;
  wifiRetryInterval = 15000;
  lastWifiRetry = now - wifiRetryInterval;

  if (WiFi.status() == WL_CONNECTED) {
    // Route traffic through Wi-Fi now instead of waiting for the stack to
    // retire the Ethernet interface.
    routeViaWifi();
    wifiFailoverPending = true;
    wifiFailoverStart = now;
  }
}

// The cable is in but no Ethernet IP came: restart the W5500 driver (this also
// resets the chip through its RST pin), so it starts fresh and asks for a lease.
void restartEthernet() {
  Serial.println("[Failover] Ethernet cable is in but has no IP. Restarting "
                 "the W5500.");
  ETH.end();
  SPI.begin(ETH_SPI_SCK, ETH_SPI_MISO, ETH_SPI_MOSI);
  if (!ETH.begin(ETH_TYPE, ETH_ADDR, ETH_SPI_CS, ETH_SPI_INT, ETH_SPI_RST,
                 SPI)) {
    Serial.println("[Failover] W5500 restart failed. Staying on Wi-Fi.");
  }
  routeViaWifi(); // until the restarted Ethernet has an IP
}

// Drops the Wi-Fi connection and joins again (fresh DHCP lease: IP, gateway, DNS).
void forceWifiReconnect(unsigned long now) {
  commandClient.stop();
  commandClientConfigured = false;
  firebaseConnected = false;
  firebaseAuthValid = false;
  wifiConnected = false;
  // Give the new connection a full watchdog period before judging it. (With 0
  // here the watchdog fired again as soon as Wi-Fi came back, before the first
  // poll could succeed, and kept dropping Wi-Fi in a loop.)
  lastFirebaseSuccessTime = now;

  WiFi.disconnect(true);
  vTaskDelay(pdMS_TO_TICKS(500));
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiRetry = now;
  wifiReconnectAttempts = 0;
  wifiRetryInterval = 15000;
}

// =================================================================================
// Network Watchdog - Zombie Socket Detector
// WiFi.status() can return WL_CONNECTED even after the router silently deauths
// the board (e.g. ARP timeout, DHCP lease expired, router restart). In this
// state all HTTPS calls fail but no disconnect event fires. This function
// detects the condition by checking how long it has been since any Firebase
// call succeeded, and forces a full WiFi reconnect to tear down the zombie TCP
// stack.
// =================================================================================
void checkNetworkWatchdog() {
  if (ethActive() || !wifiConnected) {
    wifiFailoverPending = false; // Ethernet is back, or Wi-Fi re-joins anyway
    return;
  }

  unsigned long now = millis();

  // Right after an Ethernet -> Wi-Fi failover: Wi-Fi gets WIFI_FAILOVER_CHECK_MS
  // to reach Firebase, not the full 90 s watchdog period.
  if (wifiFailoverPending) {
    if (firebaseConnected &&
        (long)(lastFirebaseSuccessTime - wifiFailoverStart) >= 0) {
      wifiFailoverPending = false;
      Serial.printf("[Failover] Wi-Fi backup is carrying data (%lu ms after "
                    "Ethernet was lost).\n",
                    lastFirebaseSuccessTime - wifiFailoverStart);
    } else if (now - wifiFailoverStart >= WIFI_FAILOVER_CHECK_MS) {
      wifiFailoverPending = false;
      Serial.println("[Failover] No reply over Wi-Fi yet. Re-joining Wi-Fi for a "
                     "fresh DHCP lease.");
      forceWifiReconnect(now);
      return;
    }
  }
  unsigned long referenceTime =
      (lastFirebaseSuccessTime > 0)
          ? lastFirebaseSuccessTime
          : (now < NETWORK_WATCHDOG_TIMEOUT
                 ? 0
                 : now - NETWORK_WATCHDOG_TIMEOUT - 1);

  if (referenceTime == 0)
    return;

  if ((now - referenceTime) >= NETWORK_WATCHDOG_TIMEOUT) {
    Serial.printf(
        "[NetworkWatchdog] HTTPS failing for %lus despite WL_CONNECTED. "
        "Router may have silently deauthenticated. Forcing WiFi reconnect.\n",
        (now - referenceTime) / 1000);
    logSystemEvent("Network Watchdog",
                   "Forced WiFi reconnect: HTTPS failing for 90s while "
                   "WL_CONNECTED (zombie socket).",
                   LEVEL_WARNING);

    forceWifiReconnect(now);
  }
}
