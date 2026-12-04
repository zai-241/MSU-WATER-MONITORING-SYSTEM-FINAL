# Errors and Bugs: Work List by Group

First checked on 2026-11-14 against `main` at `2c05cd1`. **Updated 2026-11-20 against `main` at `9e51f66`:** see
**Open now** below for everything still open. Groups 1–8 further down are the record of the 14 Nov work.

**Status on 2026-11-20:** `npm test` 238 passed (35 files), `npm run typecheck` 0 errors, `npm run lint` 0 errors
and 0 warnings. Open: code item A4 (low, optional) and thesis items C2–C4 (A1, A2, A3, A5, A6 and C1 fixed).
All manual steps (B1–B3) are done.

**Status on 2026-11-14:** Groups 1 and 3–7 are done. Group 2 is fixed in the code but needs two manual steps
(deploy the database rules, change the router's Wi-Fi password). Group 8 (thesis) is partly done.
`npm test` 109 passed, `npm run typecheck` 0 errors, `npm run lint` 0 errors and 0 warnings.
Run `npm run deploy:hosting` to put the fixes on the website (and the APK).

**How to use this list:** each group can be done on its own, in any order. Tick the boxes as you go. File
references are `file:line` in the current code. After a group, run `npm test` and `npm run build`.

| Group | Topic | Items | Priority |
|---|---|---|---|
| 1 | Pump: virtual pump + Pump Demo Mode | 5 | **Done** (2026-11-14) |
| 2 | Security and access | 2 | **Done** (code 2026-11-14; rules deployed and Wi-Fi password changed 2026-11-20) |
| 3 | Tanks 1–4 consistency | 2 | **Done** (2026-11-14) |
| 4 | Reports correctness | 2 | **Done** (2026-11-14) |
| 5 | Settings and alerting | 3 | **Done** (2026-11-14) |
| 6 | Type-check and lint errors | 6 | **Done** (2026-11-14) |
| 7 | Build, performance and repo | 4 | **Done** (2026-11-14) |
| 8 | Thesis (paper, not code) | 8 | **Done** in the 19 Nov draft except 8.5 (two references); new items C1–C4 |

---

## Open now (re-checked 2026-11-20)

This is the one current list. `docs/Code_Cleanup.md` is fully done, and the "Still open" table in
`WEB_NOTIFICATION_RECOMMENDATIONS.md` now matches this section.

**New bugs found in the code added since 14 Nov** are listed separately in
[`docs/New_Bugs_2026-11-20.md`](New_Bugs_2026-11-20.md) (N1–N8). A3 below is N3 there, and A6 is N8.

### A. Code

- [x] **A1 Viewers can write to notifications (S6, medium).** *Fixed 2026-11-20:* only `admin` and `worker` may
  write `notifications/{id}` (delete stays admin only); the alert worker uses the Admin SDK and is not bound by the
  rules. A viewer's page no longer runs the fallback evaluator (`SystemMonitor.tsx`), so it never tries to write.
  Was: Any account with a `/roles` entry, viewer included,
  may write `notifications/{id}` (`backend/cloud/database.rules.json:108`), so a viewer could acknowledge an alert
  outside the web page. `acknowledgedByUid` must be the writer's own UID, so a name cannot be faked.
  *Fix:* allow notification writes only for `admin`, `worker` and the alert worker's service account, then
  `npx firebase deploy --only database`.
- [x] **A2 Every signed-in user can read all user profiles (S7, low).** *Fixed 2026-11-20:* `users/{uid}` is readable
  by its owner and by admins only. The Dashboard reads names from the new Firestore `directory/{uid}` (`{ username }`
  only), written by admins on create and rename, and synced on every admin sign-in (`AuthContext.tsx`). Was: `backend/cloud/firestore.rules:14`
  (`allow read: if isSignedIn()`) exposes every email address.
  *Fix:* own profile for everyone, all profiles for admins; give the dashboard only the names it needs.
- [x] **A3 Manual pump mode is in the Tank 1 sketch only.** *Fixed 2026-11-20 (N3).* `pumpMode` (`"auto"` / `"manual"`) is read by
  `esp32_firmware.ino`, but not by `tank2/`, `tank3/`, `tank4/`, nor by sketches made with
  `npm run firmware:new-tank` (they copy Tank 4). Those tanks always auto-start at the low threshold.
  *Fix:* port the `pumpMode` block to the Tank 4 sketch and copy it to Tanks 2–3 before their controllers are installed.
- [ ] **A4 ESP32 does not check Firebase's certificate (low).** `client.setInsecure()`
  (`a07_firebase.ino:104` in every sketch folder). Traffic is still encrypted.
  *Fix (optional):* pin the Google root CA with `setCACert()`. Be ready to explain it to the panel otherwise.
- [x] **A5 `Reports.tsx` keeps growing (Q1, cleanup).** *Fixed 2026-11-21:* the chart, table, summary, CSV, signal
  and pH-category calculations moved to `frontend/src/lib/reportCalculations.ts` (unit-tested in
  `reportCalculations.test.ts`), the 90-day cleanup to `hooks/useHistoryRetention.ts`, and the small table/status
  pieces to `components/reports/`. `Reports.tsx` is now about 1,310 lines of layout. Was: about 1,575 lines.
  *Fix:* move the chart and summary calculations into helpers or hooks.
- [x] **A6 Unused code.** *Fixed 2026-11-20 (N8).* `deleteUserProfile()` in `frontend/src/services/authService.ts:125` is no longer called
  since user deletion was removed on 20 Nov. *Fix:* delete it.

### B. Manual steps (cannot be checked from the code)

- [x] **B1 Change the router's Wi-Fi password** and put the new one in each tank's `secrets.h` (Group 2.1).
  *Done 2026-11-20.* The old password in git history (commits `9133053`, `a70e646`) no longer works.
- [x] **B2 Deploy the database rules.** *Done 2026-11-20* (`npx firebase deploy --only database,firestore` after
  commit `08fbded`). Live now: the worker `pumpOn` limit (Group 2.2), the `calibrationUntil` limit, per-tank
  maintenance, `/presence`, and the checks on per-tank thresholds (`tanks/{id}/thresholds`: admin only, all four
  values, in range, low < overflow, min pH < max pH) and `config/nightWatchTanks` (true/false per tank).
  Repeat this step after any later change to `database.rules.json` or `firestore.rules`.
- [x] **B3 Flash every installed controller** with the current sketch (Tank 1: RC filter fault limit 0.30 V, per-tank
  maintenance, live calibration, per-tank thresholds from 20 Nov). *Done 2026-11-20:* Tank 1 runs the sketch from
  commit `08fbded`, so its pump uses the tank's own thresholds when set. Re-flash after any later firmware change.
- [ ] **B4 Multi-point level calibration (24 Nov 2026).** In this order: (1) deploy the database rules
  (`levelCalPoints`: admin only, 2–20 points); (2) `npm run deploy:hosting` (web and APK); (3) flash Tank 1 (and any
  other installed controller) with the current sketch; (4) measure the table on the full drum (Admin Panel →
  Calibration → Level calibration table, `docs/Level_Sensor_Zero_Span_Calibration.md` D2) and Save; (5) check the Logs
  for "Level calibration: using the N-point table"; (6) re-test level accuracy at the 9 depths (10–90 cm) against
  the steel tape. Paper changes: `thesis-review/paper-changes-2026-11-24.md` (local).
- [x] **B5 Upload the firmware of 25 Nov 2026 to Tank 1** *Done 2026-12-04:* the team uploaded the current sketch
  (`backend/firmware/esp32_firmware/`, `6c21c3e`) and the rules were deployed the same day; the unplug test below is
  still to repeat. (The dry-run pump fault is kept in flash across restarts and
  power cuts; the level voltage fault limit is 0.20 V instead of 0.30 V). Use **ESP32 Arduino core 3.3.12** (Boards
  Manager): core 4.0.0 stops the build on Windows when the user folder name has a space (its `configure_link_libs.cmd`
  hook) and fills 97 % of flash (91 % on 3.3.12). After uploading, repeat the unplug test
  (`docs/Level_Sensor_RC_Filter_Wiring.md`, section 6): the unplugged sensor (about 0.14 V) must still raise a level fault.

### C. Thesis (before the defense)

- [x] **Group 8 (8.1–8.8)** re-checked 2026-11-21 against the 19 Nov draft
  (`FINAL_CAPSTONE_PAPER_0.90m_survey-records-filled-2026-11-19.docx`): all resolved there except two references in
  8.5 (C3 below).
- [x] **Thesis-vs-code check** done 2026-11-21 (`thesis-review/code-check-2026-11-20.md`, local only): 32 mismatches
  and 21 incomplete statements. All 58 text fixes are written as tracked changes ("Claude System Update") into
  `thesis-review/FINAL_CAPSTONE_PAPER_0.90m_system-update-2026-11-21.docx` (script: `thesis-review/update-1120/`).
  Review and accept them in Word. Run the check again after the next system change.
- [x] **C1 Redraw the figures.** *Done 2026-11-21:* the 19 Nov figure source (W5500) was merged into `main` from
  `update-chapter3-figures-2026-11-19`, then Figures 3.6–3.10, 3.12, 3.13, 3.14 and 3.15 were redrawn (no "Delete
  User", registered tanks instead of "Tanks 1–4", per-tank thresholds, tank maintenance, tanks to watch, online
  status, dry-run guard, USER_DIRECTORY and PRESENCE; see `docs/diagrams/Diagrams.md`). They replace the old pictures
  as tracked changes in `thesis-review/FINAL_CAPSTONE_PAPER_0.90m_system-update-2026-11-21.docx`.
- [ ] **C2 Fill the 31 "[NEEDS DATA: …]" markers** with your own results: level accuracy test (tape and dashboard
  readings, dates, percentage errors), wireless bridge power-off test, mounting positions of the two CPE210 units,
  the network link used on 9 Nov 2026, and five website retrieval dates in the References.
- [ ] **C3 Two references cannot be found online** (searched 2026-11-21): Burge (2021) in "Tech Innovations Journal"
  and UKAD (2017). Replace them with sources you have read, e.g. Lombardi, Pascale and Santaniello (2021), an IoT
  overview in *Information* 12(2), 87, if it supports the same sentences.
- [ ] **C4 Pump Control Lock wording (code question).** The Admin Panel says admins can still switch pumps while
  the lock is on, but every controller refuses all pump commands then, an admin's included. The paper matches the
  firmware. Decide which is right; changing the firmware would need the command to carry the sender's role.

### Superseded by later changes

- **Group 1** (virtual pump, "Pump Demo Mode"): the relay is enabled and a real pump is wired on Tank 1. See the
  note under Group 1.
- **Group 3.1** (only Tanks 1–4): tanks up to ID 999 can now be registered on purpose. See the note under 3.1.
- **Item 8.8** (crop the pump simulation controls): no longer applies.

### Not built (future work, listed in the paper's recommendations)

- R10 Telegram alerts; R11 email summaries and SMS for critical alerts.

---

## Group 1: Pump: virtual pump and Pump Demo Mode (Done 2026-11-14)

> **Superseded (2026-11-16 to 11-19):** the pump is no longer virtual. All four sketches now have
> `PUMP_RELAY_ENABLED 1` (GPIO 32 drives the relay, HIGH = ON), the "demo" wording was removed from the UI, reports
> and logs, the Admin Panel switch is now called "Pump System" (database key still `pumpDemoMode`), and a real relay
> and refill pump are wired on the Tank 1 drum. The text below is kept as the record of the 14 Nov fix.

**Decision (changed from "remove"):** the pump is kept so it can be shown to the panel, but as a clearly labelled
demo with **no physical pump**. The ESP32 runs its real pump logic with a *virtual pump*; no pin is switched. An admin
switch, **Pump Demo Mode** (on by default), shows or hides every pump feature. With it off, the app matches the thesis
(monitoring only) and the controller keeps the virtual pump off.

- [x] **1.1 Dashboard pump switch.** Labelled "Pump (Demo)" with a note that no physical pump is connected; shown only
  while Pump Demo Mode is on (`Dashboard.tsx`). The Pump Control Lock banner also shows only in demo mode, and the
  maintenance banner mentions the demo pump only then.
- [x] **1.2 Pump Control Lock and maintenance text.** New **Pump Demo Mode** switch in Admin Panel → Configuration →
  System Controls (`config/pumpDemoMode`; a missing value counts as on, `isPumpDemoOn()` in `useStore.ts`). The
  Pump Control Lock appears only in demo mode; maintenance mode reads "Suppresses alerts system-wide (and stops the
  demo pump)".
- [x] **1.3 Reports pump sections.** The pump card, the demo pump histogram and "Demo Pump Cycles" appear only in demo
  mode (`Reports.tsx`).
- [x] **1.4 Excel and PDF pump sections.** Labelled "Demo Pump…"; left out when demo mode is off (`includePump` in
  `reportExport.ts`; the PDF alarm section is renumbered).
- [x] **1.5 Firmware pump logic and relay.** All four sketches: `PUMP_RELAY_ENABLED 0` keeps GPIO 32 unused (no
  `pinMode`/`digitalWrite`), so nothing physical can switch; the pump logic still runs and reports `pumpOn`. The
  sketches read `pumpDemoMode` from `/config`: when it is off, the virtual pump is stopped (logged) and dashboard pump
  commands are refused. To drive a real relay later, set `PUMP_RELAY_ENABLED` to 1 and flash again.

*To show it to the panel:* keep Pump Demo Mode on, lower the level below the low threshold (the virtual pump starts
and a "Pump started automatically" log appears), turn on maintenance mode (it stops and commands are refused), then
switch Pump Demo Mode off to show the monitoring-only system the thesis describes. Tests: `pumpDemoMode.test.tsx`.

**Still to do by hand:** flash the updated firmware to the Tank 1 ESP32, deploy the web app, and (with your adviser)
decide whether Chapter 1.4 / Chapter 5 should mention the demo mode.

## Group 2: Security and access (code done 2026-11-14)

**Done by hand on 2026-11-20:** the router's Wi-Fi password was changed (new one in each tank's `secrets.h`), and
the database rules were deployed, so 2.2 is live (see B1 and B2 above).

- [x] **2.1 Wi-Fi password in the code.** A fallback SSID and password are hard-coded in all four sketches
  (`backend/firmware/esp32_firmware.ino:16` and `:20`; same lines in `tank2/tank2.ino`, `tank3/tank3.ino`,
  `tank4/tank4.ino`) and are in the GitHub history.
  *Fix:* delete the fallback values so the sketch fails to compile without `secrets.h`, and **change the router's
  Wi-Fi password**, because the old one stays in git history.
  *Done (code):* the fallback block is replaced in all four sketches by `#error` checks, so a build without the five
  values in `secrets.h` stops with a message naming them. Checked with the ESP32 toolchain's preprocessor (fails with an
  empty `secrets.h`, passes with `secrets.example.h`). A test in `phase1.test.ts` fails if a sketch defines a credential
  again. The router password was changed on 2026-11-20, so the old one in commits `9133053` and `a70e646` no longer works.
- [x] **2.2 Workers can change tank settings in the database.** The rules let the `worker` role write any field of
  `tanks/{id}`: calibration, capacity and assignment (`backend/cloud/database.rules.json:31`). Only the web page
  stops them.
  *Fix:* allow `worker` to write only the fields it needs (or none, once Group 1 removes pump commands), then
  `npx firebase deploy --only database`. Deploy only while the `/roles` entries exist, or the ESP32 is rejected.
  *Done (code):* `tanks/{id}` is now writable by `admin` and `device` only. A `worker` may write just `pumpOn`
  (the Dashboard pump switch, kept because Group 1 made it a virtual pump), and only on a tank assigned to them while
  `config/pumpControlLock` is off: the same conditions the Dashboard already checks. `controllerOffline` keeps its own
  rule. Worker browsers can no longer recreate a missing Tank 1–4; an admin's browser still does. Test in
  `phase1.test.ts`. **Not live until the rules are deployed.**

## Group 3: Tanks 1–4 consistency (Done 2026-11-14)

**Done:** both items, in the web app only. The database rules still let an admin write any `tanks/{id}`.

- [x] **3.1 A fifth tank can be added.** Tank Assignment only checks that the ID is new
  (`frontend/src/pages/admin/TankAssignment.tsx:56`), but calibration is fixed to Tanks 1–4
  (`Configuration.tsx:56`) and there is firmware only for 1–4.
  *Fix:* allow IDs 1–4 only (or extend the Configuration selector to every registered tank).
  *Done:* `SUPPORTED_TANK_IDS` in `constants.ts`. "Register New Tank" offers only the missing IDs 1–4 (greyed out when all
  four exist), and `addTank` rejects other IDs. Configuration uses the same list.
  *Superseded (2026-11-20):* tanks beyond 1–4 are allowed again, this time on purpose and fully supported. Any free
  whole-number ID from 1 to 999 can be registered (`isValidTankId`, `MAX_TANK_ID` in `constants.ts`); calibration,
  maintenance, Reports, alerts and the offline watchdog follow every registered tank, and
  `npm run firmware:new-tank -- <id>` makes the sketch. Tanks 1–4 (`DEFAULT_TANK_IDS`) still cannot be deleted.
- [x] **3.2 A deleted Tank 1–4 comes back.** On every page load an admin or worker browser recreates any missing
  Tank 1–4 (`frontend/src/store/useStore.ts:593`, `addMissingDefaultTanks`).
  *Fix:* disable "Delete" for Tanks 1–4, or seed only once (for example a `/config/tanksSeeded` flag).
  *Done:* Delete is locked for Tanks 1–4 (tooltip says to use Disable), and `deleteTank` rejects them. A stray tank
  with another ID can still be deleted. Tests in `defaultTanks.test.ts`.

## Group 4: Reports correctness (Done 2026-11-14)

**Done:** both items. **Thesis check:** if the paper says Reports colours a level at 20% or 90%, it now follows the
configured thresholds (default 15% and 95%).

- [x] **4.1 Fixed colour cut-offs.** Reports colours a level red below 20% and amber above 90%
  (`frontend/src/pages/Reports.tsx:619–620`, `639–640`, `995`), but the configured thresholds are 15% and 95%.
  A tank at 18% shows red in Reports with no alert.
  *Fix:* use `config.lowLevelThreshold` and `config.overflowThreshold`.
  *Done:* the level dot, the level bar and the history table use the configured thresholds with the alert engine's
  comparisons (`<` low, `>` overflow). The history table now also marks overflow rows amber.
- [x] **4.2 Offline status ignores the admin setting.** Reports always uses the 30-second default
  (`Reports.tsx:139`, `713`); the Dashboard uses the admin's offline threshold (`Dashboard.tsx:449`).
  *Fix:* pass `offlineThresholdMs(config)` as the Dashboard does.
  *Done:* both calls now pass `offlineThresholdMs(config)`.

## Group 5: Settings and alerting (Done 2026-11-14)

**Done:** all three items. **Thesis follow-up:** the Chapter 5 recommendation "Alert Service Health Notice"
says the dashboards *only* take over the checks; they now also show an "Alert Service Offline" notice (push
or email is still not sent). Section 4.1.3 and the Figure 4.9 placeholder describe the toast as a banner with
an icon; it is now also tinted (light red, amber or green).

- [x] **5.1 Misleading setting label.** "Alert Re-evaluation Interval (s) — Interval between alert evaluation passes"
  (`Configuration.tsx:470`, `478`) actually sets how often an **unacknowledged alert is shown again**; evaluation
  runs every 2 seconds.
  *Done:* renamed to "Alert Repeat Interval (s)" — "How often an unacknowledged alert is shown again".
- [x] **5.2 Nobody is told when the Alert Service stops.** Open dashboards take over the checks and the Admin Panel
  shows "Alert service: not running" (`Configuration.tsx:455`), but no push or email is sent. (The thesis lists this
  as a Chapter 5 recommendation.)
  *Done:* an open dashboard raises one "Alert Service Offline" warning after the heartbeat has been gone for 60 s
  (restarts and redeploys stay quiet), and resolves it when the heartbeat returns; the Alert Service also closes it
  when it starts (`SystemMonitor.tsx`, `alertEngine.ts` `ALERT_SERVICE_OFFLINE_ID`, `backend/worker/src/index.ts`;
  tests in `alertServiceNotice.test.tsx`). Push or email is still not sent while the service is down.
- [x] **5.3 Toasts have no colour.** The toast component is mounted without `richColors` (`frontend/src/App.tsx:17`),
  so warnings and critical alerts look the same apart from the icon. The thesis now describes it this way.
  *Done:* `richColors` is on and the toast styles no longer override it, so warnings are amber, critical alerts red and
  recoveries green. The toaster now defaults to the light theme, because the app has no dark mode
  (`App.tsx`, `components/ui/sonner.tsx`). Checked in the browser.

## Group 6: Type-check and lint errors (Done 2026-11-14)

**Now:** `npm run typecheck` 0 errors (was 14); `npm run lint` 0 errors, 0 warnings (was 83 errors, 14 warnings).

- [x] **6.1 Type-check: 14 errors in two old test files.** Fake users are missing fields and one mock has the wrong shape:
  `frontend/src/test/notificationAcknowledgment.test.ts:63, 74, 93, 118, 141, 161` and
  `frontend/src/test/reportsHistory.test.tsx:99, 147, 224, 285, 330, 386, 437, 506`.
  *Done:* fake users have `email` and `createdAt`; the mock and the anchor cast are typed.
- [x] **6.2 Lint: 78 × `no-explicit-any`.** `reportsHistory.test.tsx` 32, `Configuration.tsx` 14, `offlineController.test.ts` 6,
  `TankAssignment.tsx` 5, `AuthContext.tsx` 4, `useStore.ts` 4, `Reports.tsx` 3, `UserManagement.tsx` 3,
  `alertHistory.test.ts` 2, `DeviceAccounts.tsx` 2, `LoginPage.tsx` 2, `Notifications.tsx` 1.
  Most are `e.target.value as any` in form inputs and `catch (err: any)`.
  *Done:* the 19 `catch (err: any)` blocks use `errorMessage()` / `errorCode()` (`lib/utils.ts`); the Configuration
  form state is typed `Editable<…>` (number or typed text); `sanitizeTank` and the notification/log readers take
  `unknown` / `Partial<…>`; chart formatters take `unknown`. The 40 in test files are allowed by an ESLint override for
  `frontend/src/test/` (they mock Firebase functions).
- [x] **6.3 Lint: unnecessary escapes.** `frontend/src/pages/Logs.tsx:52` and `frontend/src/pages/Notifications.tsx:61` (`\/` in a regex).
- [x] **6.4 Lint: empty interfaces.** `frontend/src/components/ui/command.tsx:24`, `frontend/src/components/ui/textarea.tsx:5`
  (shadcn/ui files; use a `type` alias).
- [x] **6.5 Lint: `require()` import.** `frontend/tailwind.config.ts:95`.
- [x] **6.6 Lint warnings (14).** 10 × `react-refresh/only-export-components` in UI files; 2 × `react-hooks/exhaustive-deps`
  in `Configuration.tsx:87`, `93` (intentional: add a comment explaining why); 2 unused `eslint-disable` lines in
  `firebase-messaging-sw.js`.
  *Done:* shadcn/ui files are exempt from `only-export-components`; the Dashboard time helpers moved to
  `lib/formatTime.ts`; AuthContext and the two Configuration effects carry a commented disable; the unused
  directive was removed (the `dist` copy disappears on the next build).

## Group 7: Build, performance and repo (Done 2026-11-14)

- [x] **7.1 One 3.26 MB JavaScript file** (905 KB compressed): slow first load on phones.
  *Fix:* load pages with `React.lazy`, and split `exceljs`, `jspdf`, `html2canvas` and `recharts` into separate
  chunks (`build.rollupOptions.output.manualChunks` in `frontend/vite.config.ts`).
  *Done:* pages after login load on first visit (`App.tsx`, with a one-time reload if a page file from before a
  deploy is gone). Reports loads `reportExport` (exceljs, jspdf, html2canvas) only when an export button is clicked;
  recharts goes with the Reports page. React and Firebase have their own chunks. The login screen now loads
  1.12 MB of JavaScript (290 KB compressed). Vite still warns about chunks over 500 kB: Firebase (746 kB, needed on
  every page), Reports and the export libraries (both loaded only when used).
- [x] **7.2 Lint scans the build output.** `eslint.config.js:8` ignores `dist` only at the root, so `frontend/dist` is linted.
  *Fix:* `ignores: ["**/dist"]`.
  *Done.* `frontend/dist` is no longer linted. After Groups 6 and 7 were merged, `npm run lint` reports 0 errors and 0 warnings.
- [x] **7.3 Hosting cache in git.** `.firebase/hosting.*.cache` changes after every deploy.
  *Fix (team decision):* add `.firebase/` to `.gitignore` and `git rm --cached` the file, or keep committing it after deploys.
  *Done:* `.firebase/` is ignored and the cache files were removed from git (they stay on each PC). No need to commit after a deploy any more.
- [x] **7.4 Alert Service type check fails on this PC.** `backend/worker` dependencies are not installed here, so `tsc`
  reports `implicit any` at `backend/worker/src/index.ts:370–373`.
  *Fix:* run `npm install` in `backend/worker`, then re-run `npx tsc --noEmit`; it is expected to pass.
  *Done:* after `npm install` in `backend/worker`, `npx tsc --noEmit` passes with no errors. No code change was needed.

## Group 8: Thesis (paper, not code; before the defense)

Paragraph numbers are from `thesis-review/extract-accepted/draft.txt` (the paper with all tracked changes accepted).
In Word, search for the words instead. The full proofreading list (70 items) is in
`thesis-review/proofread-2026-11-14.md`.

- [x] **8.1 Fill in the 11 open markers** *(done in the 19 Nov draft)* (search Word for "[CHECK" and "[STUDENT"):
  - [p332] calibration values (0.25 V, 1.1 V, 1.5 m) for the 200-liter drum
  - [p886] how the Tank 2–4 controllers will connect to the network
  - [p917], [p993] number of tests at field deployment (37) vs today (98)
  - [p982], [p1693] where the wireless bridge was mounted in the drum-model test
  - [p1157] what the first latency time stamp marked
  - [p1158] low threshold used in the test (20%) vs the default (15%)
  - [p1201] what Trial 6 measured (an Ethernet failover logs, it shows no toast)
  - [p1317] 1–5 m test depths vs a 200-liter drum
  - [p1398] whether a 1-second test build was used
- [x] **8.2 Numbers that disagree:** *(done in the 19 Nov draft: grand mean 5.99 throughout, total enumeration, Gantt months without a year; level error now waits for C2)*
  - grand mean 5.95 in the text ([p41], [p1677], [p1729], [p1733]) vs 5.99 in Table 4.12
  - water-level error 1.82% in the text vs 1.84% from the Table 4.4 rows
  - respondents: 3 engineers + 27 others ([p980]) vs 5 / 15 / 10 in Table 4.7 and [p1729]
  - "random sampling" ([p980]) vs "the entire workforce" ([p1450])
  - Gantt chart dates (Sept–Dec 2025) vs the title page (December 2026)
- [x] **8.3 Duplicate caption boxes.** *(none left in the 19 Nov draft)* Figures 2.12, 3.2, 3.3, 3.4 and 3.11 each have an extra tiny text box with a
  second caption (Rectangles 1, 2, 3, 5, 7). For Figure 2.12 both print side by side. Delete the extra boxes.
- [x] **8.4 Table of contents and lists.** *(References has its TOC entry in the 19 Nov draft)*
  - "References" has no TOC entry (its heading is merged into the first reference).
  - The List of Figures and List of Tables are typed text inside fields: **never press F9 on them**.
  - After accepting the tracked changes, update only the main TOC (right-click → Update Field → Page numbers only).
- [ ] **8.5 APA 7 references.** *(19 Nov draft: DOIs added for Raghava Rao et al. and Pasika & Gandla, Macarambon cited as a personal communication; Burge and UKAD still open, see C3)*
  - "(MSU MPWSD Organizational Chart, 2025)" has no reference entry.
  - The Macarambon interview is a personal communication: cite it in text only.
  - The Davis and Rogers quotations need page numbers.
  - DOIs/URLs are missing for Burge, Raghava Rao et al., UKAD, and Pasika & Gandla.
  - Tabs split several URLs.
- [x] **8.6 Test-condition notes.** *(done in the 19 Nov draft: tools list names pH 4.01, 7.00 and 10.01)*
  - The tools list names only the pH 4.0 and 7.0 buffers ([p986]), but Table 4.5 also uses pH 10.01.
  - Tests transmitted every second, while the firmware writes on change or every 10 seconds (see [p1398]).
- [x] **8.7 Appendix A.** *(no duplicated answer in the 19 Nov draft)* The answer at [p1856] is a word-for-word copy of [p1859]; check against the recording.
- [x] **8.8 Screenshots and panel questions.** *(no image placeholders left in the 19 Nov draft)*
  - Insert the 9 "[Insert Image/Screenshot: …]" placeholders in 4.3. (The old advice to crop out the pump
    simulation controls no longer applies: the pump is real now. Take the screenshots from the current app.)
  - Be ready to explain that the heartbeat key in the Firebase console is still named `system/worker`.
