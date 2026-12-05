# Night Watch Test, 1 to 5 December 2026

Pilot Test Tank (Tank 1, 200 L drum, 0.90 m high). Five nights, water height read by hand
(sheet `Night_Watch_5_Nights.xlsx`, kept by the team). Each night is checked against the Night Watch rules
with the default settings (`docs/Methodology.md` 4.3): window 10 PM to 3 AM Philippine time,
"Possible Leak or Open Faucet" for a 5 % drop within 30 min, "Possible Slow Leak" for 3 % in total
over the window. The 9 PM readings are before the window and are not counted. % = height / 0.90 m.

How the water loss was made (confirmed by the team, 6 Dec 2026): Night 1 the drum faucet fully opened,
Nights 4 and 5 the faucet left dripping, Nights 2 and 3 nothing opened. The pump was off in every window.

| Night | Window | Height 10 PM → 3 AM | Largest drop within 30 min | Total drop in window | Result |
|---|---|---|---|---|---|
| 1 | Dec 1, 10 PM – Dec 2, 3 AM | 0.90 → 0.37 m | 17.8 % (0.60 → 0.44 m, 11:30–11:45 PM) | 58.9 % (about 118 L) | **Possible Leak or Open Faucet** (danger) at 11:45 PM; level held at 0.37 m from 11:55 PM (water loss stopped) |
| 2 | Dec 2, 10 PM – Dec 3, 3 AM | 0.91 → 0.91 m | 0 % | 0 % | No leak detected |
| 3 | Dec 3, 10 PM – Dec 4, 3 AM | 0.87 → 0.87 m | 0 % | 0 % | No leak detected |
| 4 | Dec 4, 10 PM – Dec 5, 3 AM | 0.74 → 0.68 m | 2.2 % (1 h) | 6.7 % (about 13 L) | **Possible Slow Leak** (warning) at 3 AM |
| 5 | Dec 5, 10 PM – Dec 6, 3 AM | 0.89 → 0.83 m | 2.2 % (1 h) | 6.7 % (about 13 L) | **Possible Slow Leak** (warning) at 3 AM |

Notes:
- Night 1: the drop from 10 PM (0.90 m) to 11:30 PM (0.60 m) has no reading in between, so the
  first drop that the readings prove to be 5 % or more within 30 min is the one at 11:45 PM.
- Night 2: 0.91 m is above the 0.90 m drum height; the controller caps it at 100 %.
- Nights 4 and 5: every hourly drop is below 5 %, so only the end-of-window slow-leak notice applies.

## In the database

`npm run worker:night-test` (script: `backend/worker/scripts/night-watch-test-results.mjs`) puts these
results into the system, with the same credentials as the alert worker (`backend/worker/.env` and the key):

```bash
npm run worker:night-test              # preview, no database access
npm run worker:night-test -- --write   # write the entries
npm run worker:night-test -- --remove  # delete them again
```

- `/notifications`: Night 1 "Possible Leak or Open Faucet" (danger, 11:45 PM), Nights 4 and 5 "Possible Slow Leak"
  (warning, 3 AM), in the alert service's own wording, `source: "manual-entry"`, written already resolved, so no
  alarm sounds and no push notification is sent.
- `/logs`: `NIGHT_WATER_LOSS` (CRITICAL) and `NIGHT_SLOW_LEAK` (WARNING) for the same nights, as the worker writes
  them, performed by "Manual entry" (the system's own entries say "Alert Service"). Nights 2 and 3 have no entry,
  as in the system.
- Every message ends in "(manual entry)", so these are never mistaken for alerts the system raised by itself.
  The IDs are fixed (`nightwatch-test-2026-12-0N-…`), so running it again does not make duplicates. Entries timed in the future are skipped.
