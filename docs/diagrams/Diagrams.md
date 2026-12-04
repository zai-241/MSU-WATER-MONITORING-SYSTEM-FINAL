# Updated Diagrams for Chapter 3

These replace the figures that no longer match the system. They keep the design of the original thesis figures (same colors, fonts, avatars and photos); the content that was wrong changed, and most layouts were later made more compact for printing (see "Print size" below).

**To put a figure in Word:** use the PNG in `docs/diagrams/images/` (Insert → Pictures), or open `docs/diagrams/diagrams.html` in a browser to see them all with download links.

**To change a figure:** edit `figures.mjs`, then run `node docs/diagrams/build.mjs` (one-time setup: `npm i --no-save --prefix docs/diagrams puppeteer-core`). It needs Microsoft Edge and an internet connection for the fonts.

**File names follow the paper's figure numbers.** 2026-11-22: the adviser asked for the Firebase data model instead of an ERD, so section 3.4.7 is now "Data Model" and the ERD figure is gone. Figures 3-12 and 3-13 are the two data model figures, Figure 3-14 is the Architectural Design and Figure 3-15 the Network Design Topology. (2026-11-21 they were 3-13, 3-14, 3-15 and 3-16 after the ERD at 3-12; before that `Data_Model_1`, `Data_Model_2`, `Figure_3-13` and `Figure_3-14`.) The notes and tables below that were written before 22 Nov use the old numbers; their "3-12 ERD" rows no longer apply.

**Check of 22 Nov (second pass):** 3-12 adds `system/nightWatch/{tankId}` (the Alert Service saves the night watch state there, at most once a minute, so a restart at night keeps the slow-leak total); the SYSTEM table now covers both `system/worker` and `system/nightWatch`. 3-15 and 3-7 call Tank 1 the "Pilot Test Tank" (200 L drum) instead of a drum model of Reservoir Tank No. 1, because the paper now keeps pilot testing and the target deployment apart; 3-15 says "Other Tanks Planned" instead of "Tanks 2–4 Planned".

For Google Docs, `thesis-review/figures-2026-11-22/` (local only) has 2000 px wide copies of every figure the Doc still needs replaced, and `thesis-review/data-model-2026-11-22/` (local only) has 2000 px wide copies of the two data model figures: Docs refuses images over 25 megapixels, and the full-size PNGs here are about 31.

**System update (2026-12-04), per-tank dry-run guard (`1044752`):** 3-7 gives the dry-run guard numbers as defaults ("or the tank's own") and adds the dry-run guard to the pump settings input and to the admin control row; 3-9 adds "dry-run guard per tank" to the admin configuration input; 3-10 adds the use case Set Dry-Run Guard per Tank (extends Set Pump System & Pump Mode); 3-13 adds `pumpGuard` (OBJECT) to TANKS and "pump guard" to its writers (canvas 2230 → 2302 units tall). The firmware tab split (`6c21c3e`) changes no figure. Rendered with the pre-installed Chromium instead of Edge: the SVGs of unchanged figures come out identical. 2000 px copies for Google Docs: `thesis-review/figures-2026-12-04/` (local only).

**System update (2026-11-25), multi-point level calibration:** 3-7 computes height and level % on the tank's calibration table (Vmin/Vmax line without one) and lists the multi-point level table under admin calibration; 3-8 adds the level calibration table (levelCalPoints) to the admin calibration input; 3-9 says "Use live reading" fills a row of the level calibration table; 3-13 adds `levelCalPoints` to TANKS. 3-14 (Architectural Design) shows photos of the 5 V relay module on GPIO 32 and the 5 V mini refill pump in the sensor node (`assets/relay-5v.png`, `assets/pump-5v.png`, background removed; the relay photo is a store product image), so the figure is 140 units taller. 2000 px copies for Google Docs: `thesis-review/figures-2026-11-25/` (local only).

**System update (2026-11-19):** 3-5, 3-6, 3-13 and 3-14 say W5500 Ethernet instead of LAN8720; 3-13 shows the pump relay on GPIO 32 as installed (refill pump of the drum model); 3-10 uses "Pump System" instead of "Pump Demo Mode"; Data_Model_1/2 add pumpMode, the night watch settings, pumpCommandAt/Result, calibrationUntil/Live and the history sensor flags. The W5500 picture in 3-13 is still the module photo from the original figure.

**Features of 14–19 Nov (2026-11-19, second pass):**
- 3-4: "Filter, Convert & Run Pump Logic"; the level check also covers a falling level at night.
- 3-5: a faulty reading is held, then flagged and still sent; unstable level; pump logic; "Ethernet Up & Responding?"; night watch and the night-leak alert.
- 3-6: Night Leak Watch in the Alert Service.
- 3-7 (new in figures.mjs, same card style as 3-8/3-9): replaces the old picture that said LAN8720; adds the sensor fault, pump and live calibration rows.
- 3-8 / 3-9: sensor flags, night watch, predictive analytics, Pump Activity Log, pump command and live calibration rows.
- 3-10: Set Night Watch, View Live Sensor Readings (extends Calibrate), View Predictive Analytics (included by View Report) and Detect Night Water Loss (Alert Service).
- 3-12 ERD: pumpMode, night watch fields, pumpCommandAt/Result, calibrationUntil/Live, history sensor flags.

**System update (2026-11-21):** matches the thesis-vs-code check of 20 Nov (`thesis-review/code-check-2026-11-20.md`).
- Tanks: "Tanks 1–4" labels become "registered tank" (3-6, 3-8, 3-9, 3-10, 3-13); Data_Model_2 says tank IDs "1" to "999".
- 3-10: "Delete User" removed; new use cases View User Online Status (extends Manage User Account), Set Own Thresholds per Tank (extends Set Water Level Threshold), Set Tank Maintenance (extends Set Pump System & Pump Mode) and Choose Tanks to Watch (extends Set Night Watch); actor "IoT Sensors (one per tank)".
- 3-7 / 3-8 / 3-9: per-tank thresholds, dry-run guard and pumpFault, tanks to watch, maintenance for one tank, user directory and online status, only Admin and Worker browsers take over the alert checks.
- 3-12 ERD and Data_Model_1/2: TANKS.thresholds, maintenanceMode, pumpFault; CONFIG.nightWatchTanks; new USER_DIRECTORY (Firestore `directory/{uid}`) and PRESENCE (`presence/{uid}`).

3-10 and 3-12 are now taller than 9 in at full width, so in Word they are set to 9 in high and slightly narrower.

**Print size (2026-11-15):** Figures 3-4, 3-5 and 3-8 to 3-14 were redrawn for a portrait page because their text was too small to read on paper. Each is 1200 units wide with body text of 19 to 22 units, so at 6 inches wide the text prints at about 7 to 8 pt (it was 3 to 4 pt). To get this, the empty space was removed and some layouts changed: 3-4 and 3-11 use vertical lanes, 3-5 runs in two halves (reading and sending on the left, database and alerts on the right), 3-10 and 3-12 are stacked in columns, and 3-13 and 3-14 use two rows. The content is the same. Insert each PNG at the full text width; do not shrink it.

Only the figures that contradict the system are here. Figures 3-1 to 3-3 and 3-7 already match and stay as they are.

| Figure | What is wrong in the current figure | Paper edit |
|---|---|---|
| 3-4 Proposed Operational Workflow | Alert branch skips logging; no alert service or push | 3.1 |
| 3-5 System Data Processing and Logic Flowchart | Overflow shown as CRITICAL; ESP32/SystemMonitor broadcast alerts; no push, repeat or recovery | 3.3 |
| 3-6 HIPO | No alert service module | 3.4 |
| 3-8 IPO: Backend Server and Application Logic | Alerts issued by ESP32/clients; no alert service, push, offline detection or retention | 3.4 |
| 3-9 IPO: Web Dashboard and Mobile Application | Logs exported from the Logs page; tank assignments in Firestore; no push | 3.5, 3.6 |
| 3-10 Use Case Diagram | Has Edit User / Assign Role; missing Worker and Viewer use cases; no Alert Service | 3.7–3.10 |
| 3-11 Activity Diagram | Alert branch skips logging; no Alert Service lane | 3.1 |
| 3-12 ERD | Missing ROLES, USER_STATE, the Alert Service heartbeat, fields and correct relationships | 3.11–3.13 |
| 3-13 Architectural Design | No alert service or push; sensor wiring | 3.14, 4.1 |
| 3-14 Network Design Topology | Wi-Fi "only activates" on failure; reservoir test site | 3.15, 4.28 |

**What each new figure shows**

| Figure | What changed |
|---|---|
| 3-4 Proposed Operational Workflow | Readings are logged in both branches; alert service and push added |
| 3-5 System Data Processing and Logic Flowchart | Real filter stages, heartbeat, 5-second rule, alert service, push, repeat/resolve |
| 3-6 HIPO | Alert Service added to the Process Layer; current-to-voltage module in the sensors |
| 3-8 IPO: Backend Server and Application Logic | Alert service, push, offline detection, retention |
| 3-9 IPO: Web Dashboard and Mobile Application | Push, acknowledgment location, reports and exports |
| 3-10 Use Case Diagram | No Edit User / Assign Role; Worker and Viewer use cases; Alert Service actor; Set Pump System & Pump Mode and Switch Pump |
| 3-11 Activity Diagram | Logging in both branches; Alert Service lane |
| 3-12 ERD | ROLES, USER_STATE, ALERT_SERVICE_HEARTBEAT; missing fields; corrected relationships; pump demo fields (TANKS.pumpOn, CONFIG.pumpDemoMode and pumpControlLock) |
| 3-13 Architectural Design | Alert Service, FCM, real hardware parts |
| 3-14 Network Design Topology | Wi-Fi standby link, 15–20 m test link, drum test site |

**Final alignment (2026-11-14):** the system supports up to four tanks (Tanks 1–4), each with its own ESP32 controller, calibration, capacity and history; Tank 1 was tested on a 200-liter drum model of Reservoir Tank No. 1. The Alert Service is cloud-hosted, so no figure says "Node.js" or "worker" for it.

| Figure | Changed in the final alignment |
|---|---|
| 3-5 System Data Processing and Logic Flowchart | Only critical logs are buffered (20 entries); the ESP32 logs the event; push only when the alert starts, toast and chime re-shown every 60 s; pH recovery 6.65–8.35 |
| 3-6 HIPO | One ESP32 edge node per tank (Tanks 1–4); Alert Service shown as cloud-hosted |
| 3-8 IPO: Backend Server and Application Logic | Each tank's ESP32; cloud-hosted service checks every tank; alert written to /notifications and logged by the ESP32; push at alert start; per-tank calibration and capacity |
| 3-9 IPO: Web Dashboard and Mobile Application | Tank selection (Tanks 1–4) in Reports; log category tabs; calibration and capacity of the selected tank |
| 3-10 Use Case Diagram | Calibrate Sensors & Set Capacity includes Select Tank (Tank 1–4); IoT Sensors (Tanks 1–4) |
| 3-12 ERD | TANKS.capacityLiters and firebaseConnected; LOGS.tankId with a TANKS–LOGS link; ALERT_SERVICE_HEARTBEAT; USERS to ROLES is zero or one (ROLES also holds device accounts) |
| 3-13 Architectural Design | "One Sensor Node per Tank (Tanks 1–4)" group; Cloud-Hosted Alert Service |
| 3-14 Network Design Topology | Sensor site: one ESP32 node per tank, Tank 1 drum model, Tanks 2–4 planned; Cloud-Hosted Alert Service |

**Pump demo (2026-11-14):** there is no physical pump, but the firmware runs the pump logic as a virtual pump and reserves GPIO 32 for a relay, so real pump control can be added later (Chapter 1 limitation, Chapter 5 recommendation). The figures show this as ready for the future:

| Figure | Pump demo content |
|---|---|
| 3-8 IPO: Backend | Offline time set by the admin (30 s by default); dashboards show "Alert Service Offline" when the heartbeat stops |
| 3-10 Use Case | Configure System includes Set Pump Demo Mode; Switch Pump (Demo Mode) extends Monitor Tank Telemetry for the Admin and a Worker on an assigned tank |
| 3-12 ERD | TANKS.pumpOn; CONFIG.pumpDemoMode and pumpControlLock |
| 3-13 Architectural Design | Dashed "Relay, GPIO 32 (Future Pump)" box next to the ESP32: reserved, not installed |

---

## Figure 3-4: Proposed Operational Workflow of MPWSD

![Figure 3-4: Proposed Operational Workflow of MPWSD](images/Figure_3-4.png)

Adds an Alert Service lane. Readings are logged before the checks, so logging happens in both branches.

## Figure 3-5: System Data Processing and Logic Flowchart

![Figure 3-5: System Data Processing and Logic Flowchart](images/Figure_3-5.png)

Adds the change/heartbeat check, alert service, push, 60-second repeat, acknowledgment and recovery (17% / 93%).

## Figure 3-6: Hierarchical Input-Process-Output (HIPO) Model

![Figure 3-6: Hierarchical Input-Process-Output (HIPO) Model](images/Figure_3-6.png)

Adds the Alert Service to the Process Layer and the current-to-voltage module to the sensors.

## Figure 3-8: Input-Process-Output (IPO) Model for Backend Server and Application Logic

![Figure 3-8: Input-Process-Output (IPO) Model for Backend Server and Application Logic](images/Figure_3-8.png)

Alerts now come from the Alert Service; adds push, offline detection, retention and heartbeat rows.

## Figure 3-9: Input-Process-Output (IPO) Model for Web Dashboard and Mobile Application

![Figure 3-9: Input-Process-Output (IPO) Model for Web Dashboard and Mobile Application](images/Figure_3-9.png)

Adds push notifications; exports come from the Reports page; tank assignment is stored in the Realtime Database.

## Figure 3-10: Use Case Diagram for the Water Level and Quality Monitoring System

![Figure 3-10: Use Case Diagram for the Water Level and Quality Monitoring System](images/Figure_3-10.png)

Removes Edit User and Assign Role; adds View System Logs, View Notification History and the Alert Service actor.

## Figure 3-11: Activity Diagram

![Figure 3-11: Activity Diagram](images/Figure_3-11.png)

Adds an Alert Service lane; telemetry is logged before the decision.

## Figure 3-12: Data Model of the Cloud Firestore and Realtime Database Structure

![Figure 3-12: Data Model of the Cloud Firestore and Realtime Database Structure](images/Figure_3-12.png)

## Figure 3-13: Data Model of the Realtime Database Tank, History, Notification and Log Records

![Figure 3-13: Data Model of the Realtime Database Tank, History, Notification and Log Records](images/Figure_3-13.png)

Section 3.4.7 Data Model (Figures 3-12 and 3-13; they replaced the ERD on 22 Nov). They show the two Firestore collections (`users`, `directory`), the RTDB path tree, each record's key, fields and types, and who writes it. The model is split in two portrait figures so the text stays readable (about 8–9 pt) when a figure is inserted at the full 6.5-inch text width. The same model is written out in `docs/Methodology.md` §5.

## Figure 3-14: Architectural Design of the System

![Figure 3-14: Architectural Design of the System](images/Figure_3-14.png)

Adds the current-to-voltage module, the CPE210 bridge pair, the cloud-hosted Alert Service and Firebase Cloud Messaging; the sensor node is repeated for each tank (Tanks 1–4).

## Figure 3-15: Network Design Topology

![Figure 3-15: Network Design Topology](images/Figure_3-15.png)

Wi-Fi is a standby link; one ESP32 node per tank, with Tank 1 tested on the drum model and Tanks 2–4 planned; the P2P link was 15–20 m in testing; adds the cloud-hosted Alert Service.
