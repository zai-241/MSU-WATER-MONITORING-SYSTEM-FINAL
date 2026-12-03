# Test Procedure: Leak Detection (Night Watch) and Pump Dry-Run Guard

Prepared 3 Dec 2026 for Tank 1 (Pilot Test Tank, 200 L drum, 0.90 m). Every number below matches the current code:
night watch in `evaluateNight()` (`frontend/src/lib/alertEngine.ts`), dry-run guard in
`processAutomaticPumpControl()` (`backend/firmware/esp32_firmware.ino`). Method: `docs/Methodology.md` 4.1 and 4.3.

On the 200 L drum, 1 % = 2 L, so 3 % = 6 L, 5 % = 10 L.

---

## Part A: Leak detection (night watch)

### What the system should do

| Case | Rule | Expected alert |
|---|---|---|
| Fast drop (open faucet) | Level falls **5 %** or more below the highest level of the last **30 min**, and is still down after **60 s** | **"Possible Leak or Open Faucet"** (danger, push), repeated until acknowledged |
| Recovery | Level stops falling for **15 min** | **"Night Water Loss Stopped"** |
| Slow drop (drip) | Total drop over the whole window reaches **3 %**, and no fast alert fired that night | **"Possible Slow Leak"** (warning) at the **end** of the window |

Readings are ignored while the pump is on, during a level sensor fault, during live calibration, in maintenance
mode and while the controller is offline. The firmware only sends a new level after a 2 % change, so the level on
the dashboard moves in steps.

### Before you start (checklist)

- [ ] Tank 1 is **Online** on the Dashboard, level sensor OK, not in maintenance, live calibration not running.
- [ ] The alert worker is running: Render service up, and `/system/worker` heartbeat is recent (no
      "alert service offline" notice). If the worker is down, keep a dashboard open and visible the whole test.
- [ ] Drum filled to **at least 60 %** (about 120 L), so a drain never reaches the 15 % low threshold and starts the pump.
- [ ] Pump will not run: Admin Panel → Pump Mode **Manual**, or Pump System OFF. (Readings while the pump is on are skipped.)
- [ ] A phone with the Android app signed in, notifications allowed (to check the push).
- [ ] A stopwatch and a measuring container (a 10 L pail is ideal: 10 L = 5 % of the drum).

### Set a test window (you do not have to wait until 10 PM)

The window is Philippine time (UTC+8) and uses whole hours.

1. Admin Panel → Night Watch: **Enabled**, **Tanks to watch**: Tank 1 ticked.
2. Note the current hour, e.g. it is 2:20 PM → set **Start = 2 PM**, **End = 3 PM** (or 4 PM for more time).
   Start and End must differ (equal hours means no window).
3. Leave Fast drop = **5 %**, Slow drop = **3 %** (the minimum is 3 %; the Admin Panel refuses lower).
4. Save. Wait **2 minutes** with the drum untouched so the system records a starting level.

### Test A1: Fast drop (open faucet)

1. Write down the start level (Dashboard %) and the time. Start the stopwatch.
2. Open the drum faucet (or drain into the pail) and let out about **12–14 L** (6–7 %), then close it.
   Aim for more than 10 L because the level is sent in 2 % steps.
3. Record: time the Dashboard level first drops; time the alert **"Possible Leak or Open Faucet"** appears
   (web + phone push). Expected: about 1–2 min after the drop shows on the Dashboard (60 s confirmation).
4. Do not acknowledge it yet. It should repeat until acknowledged.
5. Leave the drum still for **15 min**. Expected: **"Night Water Loss Stopped"**.
6. Check **Notifications** and **Logs**; screenshot both for the paper.

**Pass:** alert raised within about 2 min of the 5 % drop being shown; push received; recovery after 15 min steady.

### Test A2: Small drop does not alarm (false-alarm check)

1. Wait for a new window, or save a new window (new start hour) so tracking starts fresh.
2. Drain only **4 L** (2 %). Wait 5 min.

**Pass:** no "Possible Leak or Open Faucet" alert.

### Test A3: Slow leak (drip)

Run in a window with no fast alert (a fast alert cancels the slow-leak notice for that night).

1. Set a fresh window, e.g. Start = current hour, End = next hour. Wait 2 min.
2. Drain slowly so the total over the window is **8–10 L** (4–5 %) but never 10 L within 30 min.
   Easiest: let out **2 L every 10 min**, or open the faucet to a slow drip.
3. Keep the worker running until the window ends. The notice is only written within 30 min after the end.
4. At the end hour, expected: **"Possible Slow Leak"** (warning) saying how many % / litres were lost.
5. When the next window starts, the slow-leak notice is closed automatically.

**Pass:** warning appears at the end of the window with the correct total (±2 %).

### Test A4: Pump-on readings are ignored (optional)

During a window, drain 6 L, run the pump (manual ON) to refill a bit, turn it off, drain 6 L again.
Expected: both drops are counted (refill in between ignored); the slow-leak total is about 6 %.

### Test A5: Tank not watched

Untick Tank 1 in "Tanks to watch" during an open alert. **Pass:** its open night alerts close; draining raises nothing.

### After the test

- [ ] Set the window back to **10 PM – 3 AM**, fast **5 %**, slow **3 %**, Tank 1 ticked.
- [ ] Acknowledge or clear the test notifications.
- [ ] Refill the drum; put Pump Mode back to **Auto** if you changed it.

---

## Part B: Pump dry-run guard

### What the system should do

While the pump runs (auto or manual start), the level must rise **3 %** every **10 min** (`PUMP_NO_RISE_TIMEOUT_MS`),
and one run may last at most **60 min** (`PUMP_MAX_RUN_MS`). Otherwise the ESP32:

1. stops the pump (relay GPIO 32 LOW),
2. writes a **CRITICAL** log "Pump stopped automatically ... did not rise 3% in 10 min" (or "ran for the maximum of 60 min"),
3. sets `tanks/1/pumpFault` = `no-rise` or `max-run`, which raises **"Pump Stopped: Check Water Supply"** (danger),
4. blocks every **automatic** start until someone turns the pump **ON from the Dashboard**,
5. keeps the fault in flash, so a **restart or power cut does not clear it**.

### Safety first: do not run the real pump dry for 10 minutes

A dry pump can overheat. Pick one setup:

- **Setup 1 (recommended): no-rise without running dry.** Pump runs normally with its intake in water, but its
  outlet hose is pointed **back into the source container** (not into the drum), so the drum level does not rise.
- **Setup 2: closed valve** on the outlet line, only if the pump is rated to run against a closed outlet.
- **Setup 3: relay disconnected.** Unplug the pump from the relay (the relay still clicks, the LED still shows).
  The logic is tested exactly the same; nothing pumps.

### Optional: shorter times for a quick test

Waiting 10 min (and 60 min for max-run) is fine for the formal test. For a rehearsal only, change the constants in
`backend/firmware/esp32_firmware.ino`, upload, and **change them back and re-upload afterwards**:

```cpp
const unsigned long PUMP_NO_RISE_TIMEOUT_MS = 2UL * 60UL * 1000UL; // TEST ONLY (normal: 10 min)
const unsigned long PUMP_MAX_RUN_MS = 4UL * 60UL * 1000UL;         // TEST ONLY (normal: 60 min)
```

Results that go in the paper must use the normal values (10 min / 60 min).

### Before you start (checklist)

- [ ] Tank 1 Online, level sensor OK, maintenance OFF, Pump Control Lock OFF, Pump System ON.
- [ ] Drum level between **20 % and 80 %** (above the 15 % low threshold, below the 95 % overflow stop).
- [ ] Serial Monitor open at 115200 baud (optional, for `[Pump]` messages).
- [ ] Stopwatch ready.

### Test B1: No-rise fault

1. Use Setup 1, 2 or 3. Dashboard → Tank 1 → pump switch **ON**, confirm. Start the stopwatch when the
   spinner turns into ON (command accepted).
2. Do not touch the drum. Watch the level stay flat.
3. Record the time the pump turns **OFF** by itself. Expected: **10 min** (± a few seconds).
4. Check:
   - Logs: CRITICAL "Pump stopped automatically. Water level: X%. Reason: the level did not rise 3% in 10 min ..."
   - Notifications: **"Pump Stopped: Check Water Supply"** (danger) + push on the phone.
   - Firebase console: `tanks/1/pumpFault` = `"no-rise"`, `pumpOn` = false.
   - Relay off / pump stopped.

**Pass:** pump stopped at 10 min, all four checks true.

### Test B2: Automatic start is blocked

1. With the fault still set, Pump Mode **Auto**, drain the drum to **at most 15 %**.
2. Wait 2 min.

**Pass:** the pump does **not** start. Serial Monitor shows
`[Pump] Auto-start blocked: pump fault "no-rise" ...`. The low-level alert still appears.

### Test B3: Fault survives a restart / power cut

1. Unplug the ESP32 power for 10 s, plug it back in. Wait until it is Online again.
2. Check Logs: WARNING that pump fault "no-rise" was kept after the restart.
3. `tanks/1/pumpFault` is still `"no-rise"`; the level is still at or below 15 % and the pump still does **not**
   start automatically.

**Pass:** fault kept, no automatic start.

### Test B4: Manual ON clears the fault

1. Restore the normal setup (outlet into the drum, pump connected).
2. Dashboard → pump switch **ON**.
3. Expected: Logs INFO "Pump fault "no-rise" cleared by a manual ON command." then "Manual pump ON command accepted";
   `tanks/1/pumpFault` disappears; the alert closes; the level rises.
4. Let it run: it must **not** fault, because the level rises 3 % within each 10 min. It stops at 95 % (overflow
   shutoff) or when you turn it OFF.

**Pass:** fault cleared, pump runs, no new fault while the level rises.

### Test B5: Max-run fault (use the shortened time)

With the normal 60 min the drum fills to 95 % long before that, so test this with `PUMP_MAX_RUN_MS` set to a few minutes.

1. Start with a low level (about 20 %). Pump outlet into the drum (level rises).
2. Manual ON. Start the stopwatch.
3. Expected: pump stops at the max-run time even though the level is rising; CRITICAL log "it ran for the maximum
   of N min"; `pumpFault` = `"max-run"`; alert raised.
4. Manual ON to clear. Put the constants back to 10 min / 60 min and re-upload.

**Pass:** stop at the set time with `max-run`.

### After the test

- [ ] Firmware constants back to **10 min / 60 min** and uploaded (check the Serial boot message or the code).
- [ ] No `pumpFault` left on Tank 1 (manual ON once if needed); alerts acknowledged.
- [ ] Pump outlet back into the drum, pump plugged into the relay, Pump Mode **Auto**.

---

## Results sheet (fill in, keep for Chapter 4)

| Test | Date / time | Start level | Action | Expected | Actual (time / level) | Pass? |
|---|---|---|---|---|---|---|
| A1 fast drop | | | drained ___ L | alert ≤ 2 min after drop shown | | |
| A1 recovery | | | still 15 min | "Water Loss Stopped" | | |
| A2 small drop | | | drained 4 L | no alert | | |
| A3 slow leak | | | ___ L over ___ min | warning at window end | | |
| B1 no-rise | | | pump ON, no rise | stop at 10 min, `no-rise` | | |
| B2 auto blocked | | | level ≤ 15 % | no auto start | | |
| B3 restart | | | power cut 10 s | fault kept | | |
| B4 clear | | | manual ON | fault cleared, pump runs | | |
| B5 max-run | | | pump ON (short limit ___ min) | stop at limit, `max-run` | | |

Take screenshots of the Notifications page, the Logs page and the phone push for each alert.
