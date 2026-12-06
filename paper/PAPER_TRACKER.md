# Paper Tracker

Paper: Google Doc "FINAL_CAPSTONE_PAPER_2026-11-24" (ID `1yEXorLOUeRNF9dIx8yQFLRsXXZQ6-aAuk8KJrlxgDGw`).
Edits go into the Doc as **suggestions**, and only after the wording has been approved in chat. No local .docx is edited.
System reference: [`SYSTEM_FACTS.md`](SYSTEM_FACTS.md). Paragraph numbers `[pN]` refer to the 26 Nov 2026 text export
(`thesis-review/extract-1126/draft.txt`, local only; re-export before using them, because they shift with every edit).

Last full check: **26 Nov 2026**, Doc revision `AHj4eMS5…`, code at `d1c4af6`. All 146 earlier suggestions in the Doc
had been resolved (139 accepted, 7 rejected); none were pending.

## A. Chapter Status Dashboard

| Chapter | Status | Aligned with System | Aligned with Other Chapters | Open Issues | Last Updated |
|---|---|---|---|---|---|
| Front matter (title, TOC, List of Figures/Tables) | ✅ Done | ✅ | ✅ (all entries match the headings and captions; every page number checked against the layout 6 Dec) | 0 (Roman-numeral pages not checked; signatures MI-04) | 2026-12-06 |
| Abstract | ✅ Done | ✅ | ✅ | 0 | 2026-11-26 |
| Ch 1 Introduction | ✅ Done | ✅ | ✅ | 0 | 2026-11-26 |
| Ch 2 Review of Related Literature and Systems | ✅ Done | ✅ | ✅ | 0 | 2026-11-26 |
| Ch 3 Methodology | ✅ Done | ✅ (per-tank dry-run guard sentence in; "333 tests" matches `npm test` 6 Dec: 43 files, 333 passing) | ✅ | 0 | 2026-12-06 |
| Ch 4 Results and Discussion | ✅ Done | ✅ | ✅ | 0 (D-01 placeholder gone; 4.2.1.6 night watch test accepted) | 2026-12-06 |
| Ch 5 Summary, Conclusion, Recommendations | ✅ Done | ✅ | ✅ | 0 (M-04 phrase gone; night watch sentences accepted) | 2026-12-06 |
| References | ✅ Done | n/a | ✅ (every citation listed, every entry cited) | 0 | 2026-11-26 |
| Appendices | ✅ Done | ✅ | ✅ | 0 | 2026-11-26 |

Structure note: the paper follows its own CICS capstone template (Ch 1 = Project Context, Purpose and Description,
Objectives, Scope and Limitations, Significance; Ch 2 = Related Concepts, Theories, Systems, Technical Background).
It has no Statement of the Problem, Conceptual Framework or Definition of Terms. These were **not** added; ask the
adviser only if the template requires them.

## B. Done Log

**Abstract**
- Checked against `SYSTEM_FACTS.md`: hardware, pilot drum vs Reservoir Tank No. 1, alerts, results (0.21 s, 2.64/1.36 s,
  ±0.16 pH, 4.8 %, 144/144, 0.7 s and 1.6–8.3 s failover, USE means). All match Ch 4 and Ch 5.

**Ch 1**
- 1.1–1.5 checked: four built-in tanks + admin can add (IDs 1–999), only Tank 1 has hardware, relay pump on the drum
  only, 30 s offline default, 15 %/95 % pump thresholds, dry-run guard (3 % in 10 min, 60 min), night watch 10 PM–3 AM,
  no SMS/iOS/ML, pH only. All match the code.
- Each of the 5 specific objectives has a method in Ch 3, a result in Ch 4 and a conclusion in Ch 5.

**Ch 2**
- Every in-text citation has a reference entry and every reference is cited.
- Research gap (Table 2.1, 2.3) matches what the system does (hydrostatic sensor vs ultrasonic, Ethernet + Wi-Fi failover, no SMS).

**Ch 3**
- Filter pipeline numbers (median 5, average 10, 16-sample oversampling, 10 s fault, 3 s recovery, 1.5 pH / 15 % spike,
  25 %/30 s instability, 2 % / 0.15 pH deadband, 10 s heartbeat, ≤ 1 write/s) match the firmware, except M-01.
- Respondents (N = 30, total enumeration) and the USE Questionnaire match Ch 4.
- Test suite count (309 tests) matches `npm test` on 26 Nov 2026.

**Ch 4**
- Network failover, self-restart (3 min, doubling to 24 min, never while the pump runs), pump rules and logs match the firmware.
- Figure and table captions are numbered in order and every one is referred to in the text.

**Ch 3 / Ch 4 / Ch 5 (26 Nov)**
- M-01–M-03 accepted: level fault limit now 0.20 V in 3.4.2 and 4.1.1, matching the firmware; 5.2 brackets merged.

**Ch 5**
- Recommendations list only features the system does not have (reservoir deployment, Tanks 2–4 hardware, solar,
  real pump control, turbidity/TDS/temperature, ML and flow meters, GSM SMS, iOS).

**Ch 2 (26 Nov)**
- S-01 closed: the Rogers (1995) quote is on p. 5 of the 4th edition, as cited.

**References**
- All 37 entries checked on 26 Nov 2026: every DOI is registered (doi.org handle API) and every URL loads, except
  sites that block automated checks (see F).

**Earlier work (before this tracker):** 23–25 Nov 2026 section-by-section and code checks; fixes A1–A16 accepted.
Records in `thesis-review/final-check-2026-11-25.md` and `thesis-review/paper-review-progress-2026-11-24.md` (local).

## C. Misalignment Log

| ID | Chapter/Section | What the paper says | What the system/other chapter says | Fix applied or proposed | Status |
|---|---|---|---|---|---|
| M-01 | Ch 3, 3.4.2 System Data Processing Algorithm [p755] | Fault when the input "stays at or below 0.30V for the level sensor" | `LEVEL_MIN_VALID_VOLTAGE = 0.20` in all four sketches since `d1c4af6` (25 Nov 2026) | "at or below **0.30V** for the level sensor" → "at or below **0.20V** for the level sensor" | ✅ Done: accepted in the Doc 26 Nov 2026 (verified) |
| M-02 | Ch 4, 4.1.1 [p1012] | "level readings at or below 0.30 V … are treated as invalid"; "For this reason the lower limit for the level sensor is 0.30 V, while an empty drum reads about 0.389 V." | Same as M-01 | "level readings at or below **0.30 V**" → "**0.20 V**"; "the lower limit for the level sensor is **0.30 V**, while an empty drum reads about 0.389 V" → "the lower limit for the level sensor is **0.20 V**, **above the 0.14 V of a disconnected sensor and below the 0.389 V of an empty drum**" | ✅ Done: accepted in the Doc 26 Nov 2026 (verified) |
| M-03 | Ch 5, 5.2 [p1688] | "…in all 70 recorded measurements (push notifications were switched off during the test) (the longest was 0.33 seconds)." | Grammar: two parentheses in a row | → "…in all 70 recorded measurements (the longest was 0.33 seconds; push notifications were switched off during the test)." | ✅ Done: accepted in the Doc 26 Nov 2026 (verified) |
| M-04 | Ch 5, 5.2 [p1689] | "and subject to the results still to be confirmed" | The pH results are reported as final (±0.16 pH) in the Abstract, 4.2.1 and 5.1 | Delete the phrase once D-01 is filled in | Waiting on D-01 |
| M-06 | Ch 3 (pump rules / dry-run guard) and Ch 1, 1.4 Scope (wherever "3 % in 10 min, 60 min" appears; find the paragraphs in a fresh export) | The dry-run guard stops the pump if the level has not risen 3 % in 10 min, or after 60 min | Still the defaults, but since 4 Dec 2026 an admin can set them per tank in the Admin Panel (`tanks/{id}/pumpGuard`) | Proposed: after the sentence with "3 % in 10 min … 60 min" add "These are default values; an administrator can set different values for each tank in the Admin Panel to suit its pump and size." | Proposed, waiting for team approval |
| M-07 | Ch 3, test suite count | "309 tests" | `npm test` on 4 Dec 2026: 42 files, 326 tests, all passing | "309 tests" → "326 tests" (only if this change is kept before the defense) | Proposed, waiting for team approval |
| M-05 | List of Figures [p151–p189] | Figure 3.1 "Agile Methodology Cycle…"; 3.12 "Entity-Relationship Diagram (ERD)"; 3.13–3.16 shifted by one | Captions: 3.1 "Iterative and Incremental Agile Methodology Cycle…"; 3.12 Data Model…; 3.13 Data Model of the Realtime Database…; 3.14 Architectural Design; 3.15 Network Design Topology; there is no 3.16 | ✅ Done: plain table accepted 26 Nov 2026; all 36 entries match the captions (verified) |
| M-08 | Ch 4, new 4.2.1.6 after 4.2.1.5; 4.2.1 opening paragraph (test dates); Tables 4.7–4.12 renumbered | Night watch is described in 4.1.3, but no test of it is reported | Night Watch test on the drum, nights of 1 to 5 December 2026 (`docs/Night_Watch_Test_2026-12.md`) | New subsection and Table 4.7 as in C.1, with the `[NEEDS DATA]` placeholders; Tables 4.7–4.12 renumbered (text and List of Tables); new rows in the Table of Contents and List of Tables (page numbers left empty) | 📝 Suggested in the Doc 6 Dec 2026, placeholders filled; wording changed to what the system gives for the readings (column "Alert Given by the System"); the procedure sentence (faucet fully open Night 1, dripping Nights 4–5, nothing Nights 2–3) suggested after D-04; Ch 5 sentences added (5.1 after the bridge test, 5.2 before "The night-time leak…"). Waiting for acceptance |

### C.1 Draft for M-08: Chapter 4, Night Watch test

Style follows 4.2.1.5 (past tense, "the researchers"). Text in `[NEEDS DATA: …]` stays as a placeholder until the
team supplies it (D-03, D-04). Numbers: % = water height / 0.90 m; litres = % × 200 L.

**(a) 4.2.1, opening paragraph.** After "…and the Ethernet failover test was conducted on November 17, 2026." add:

> The night watch test was conducted over five nights, from December 1 to December 6, 2026.

**(b) New subsection after 4.2.1.5 (after the paragraph that ends "…were added in response."):**

> **4.2.1.6 Night Watch (Leak and Open-Faucet Detection) Test**
>
> To evaluate the night watch described in Section 4.1.3, the researchers recorded the water height of the Tank 1
> drum model over five nights, from December 1 to December 6, 2026, with the default settings (a window of 10 PM to
> 3 AM, a fast-drop limit of 5% within 30 minutes, and a slow-drop limit of 3% over the whole window). The water
> height was read manually at 9 PM and then about every hour until 3 AM, with additional readings during the fast
> drop on the first night. The pump was off during every window. [NEEDS DATA: how the water loss was produced on
> each night, for example the drum faucet fully opened on Night 1 and left dripping on Nights 4 and 5, and nothing
> opened on Nights 2 and 3.] Each night was compared with the night watch limits, and the alerts shown on the
> dashboard were recorded. Readings taken before 10 PM were not counted, as in the system.
>
> ***Table 4.7:*** *Night Watch Test Results on the Tank 1 Drum Model (December 1–6, 2026)*
>
> | Night | Water height, 10 PM → 3 AM | Largest drop within 30 minutes | Total drop over the window | Expected result | Alert shown on the dashboard |
> |---|---|---|---|---|---|
> | 1 (Dec 1–2) | 0.90 m → 0.37 m | 17.8% (0.60 m to 0.44 m, 11:30–11:45 PM) | 58.9% (about 118 liters) | Possible Leak or Open Faucet | [NEEDS DATA] |
> | 2 (Dec 2–3) | 0.91 m → 0.91 m | 0% | 0% | No alert | [NEEDS DATA] |
> | 3 (Dec 3–4) | 0.87 m → 0.87 m | 0% | 0% | No alert | [NEEDS DATA] |
> | 4 (Dec 4–5) | 0.74 m → 0.68 m | at most 2.2% per hour | 6.7% (about 13 liters) | Possible Slow Leak at 3 AM | [NEEDS DATA] |
> | 5 (Dec 5–6) | 0.89 m → 0.83 m | at most 2.2% per hour | 6.7% (about 13 liters) | Possible Slow Leak at 3 AM | [NEEDS DATA] |
>
> As shown in Table 4.7, the water level fell quickly on the first night: from 0.90 m at 10 PM to 0.37 m at 11:55 PM,
> a loss of 58.9% (about 118 liters). Between 11:30 and 11:45 PM alone it fell by 17.8%, well above the 5% fast-drop
> limit, so this night called for a "Possible Leak or Open Faucet" alert. [NEEDS DATA: the time the alert appeared on
> the dashboard.] The level then held at 0.37 m until 3 AM, so the alert was expected to clear as "Night Water Loss
> Stopped." On the second and third nights the level did not change, and no night alert was expected. [NEEDS DATA:
> confirm that no night alert was raised on these nights.] On the fourth and fifth nights the level fell slowly, by
> 0.01 to 0.02 m per hour, which stayed below the fast-drop limit, but the total loss over the window was 6.7% (about
> 13 liters), above the 3% slow-drop limit, so a "Possible Slow Leak" warning was expected when each window ended at
> 3 AM. [NEEDS DATA: confirm that the warning appeared at 3 AM on both nights.] Because the manual readings were taken
> about once an hour, the exact time when a fast drop first exceeded 5% within 30 minutes could not be determined, and
> the water height was read to the nearest centimeter (about 1.1% of the drum height). On the 200-liter drum, the 3%
> slow-drop limit corresponds to about 6 liters, so a smaller loss over a night would not be detected.

**Renumbering if (b) is accepted:** Tables 4.7–4.12 in 4.2.2 become 4.8–4.13, with every "Table 4.x" reference in
4.2.2 and the List of Tables. If the team prefers no renumbering, the table can go without a number and the text can
say "as shown below".

**Cross-chapter chain:** objective (1.3 "night-time leak and open-faucet alerts") → feature (4.1.3 Night Watch) →
result (new 4.2.1.6) → conclusion (5.2 already mentions the night-time alerts; once D-03 is in, add one sentence with
the result there and in 5.1). Ch 3 (3.6) has no night watch test procedure; the first sentences of (b) describe it,
so a separate Ch 3 change is optional.

## D. Manual Intervention Needed (with solutions)

| ID | Chapter/Section | Problem | Why Claude can't do it | Recommended solution / steps for us | Priority |
|---|---|---|---|---|---|
| MI-01 | List of Figures | Rebuilt as a borderless 2-column table (accepted 26 Nov 2026, verified: 36 entries match the captions, old generated list gone, no stray page break). Still open: the columns are split evenly, and the page numbers were carried over from the old list | Column widths cannot be set as a suggestion, and a direct edit was blocked; page numbers need the rendered pages | (1) Click inside the table → Format → Table → Table properties → Columns: column 1 = 5.94 in, column 2 = 0.56 in; (2) check page numbers in print preview, especially Figures 3.12–3.15 and Ch 4; (3) refresh the Table of Contents | High |
| MI-02 | Ch 3 Figures 3.7, 3.8, 3.9, 3.13, 3.14 | Were the 25 Nov redrawn images swapped in? | — | ✅ **Done (checked 26 Nov 2026):** the images in the Doc were downloaded and compared with `docs/diagrams/images/` and `thesis-review/figures-2026-11-25/`. All five match the new versions (calibration table, `levelCalPoints`, relay and pump photos); 3.14 is byte-identical to the 25 Nov file | — |
| MI-03 | Tank 1 hardware | The paper will describe the 0.20 V limit and the stored dry-run fault; on 25 Nov the new firmware was not on the Tank 1 ESP32 and the 0.20 V database rules were not deployed | Needs the physical board and the Firebase login | ✅ **Done (4 Dec 2026):** the team uploaded the `backend/firmware/esp32_firmware/` sketch (all tabs, `6c21c3e`) to the Tank 1 ESP32; the board's copy was checked against the repo tabs and matches. The database rules (0.20 V limit, `pumpGuard`) were deployed on 4 Dec after `1044752`. Still worth doing before the defense: repeat the unplug test (`docs/Level_Sensor_RC_Filter_Wiring.md`, section 6) | — |
| MI-04 | Signatures / approval sheet | Not checked here | Requires signatures | Collect adviser, panel and dean signatures on the approval sheet before submission | Medium |

## E. Human Data Needed

| ID | Chapter/Section | Data needed | How to collect it (instrument, respondents, procedure) | Where it goes in the paper | Placeholder tag |
|---|---|---|---|---|---|
| D-01 | Ch 4, 4.2.1 [p1092] | Date of the pH accuracy test | From the pH test record sheet (`thesis-review/pH_Sensor_Test_Record.xlsx`) or the team's notes / photo timestamps | Replace the placeholder; then remove the phrase in M-04 | `[NEEDS DATA: date of the pH accuracy test]` (already in the Doc) |
| D-02 | Appendix A, question 16 [p1807–p1808] | The real answer to "Do you think students, faculty, and staff should also have limited access to water supply information…" (it was a copy of the answer to question 17) | Supplied by the team on 26 Nov 2026 | ✅ Done: accepted in the Doc 26 Nov 2026 (verified; the copied text is gone) | none |
| D-03 | Ch 4, new 4.2.1.6 (M-08) | Whether the dashboard showed each night's alert, and when (Night 1 "Possible Leak or Open Faucet" and "Night Water Loss Stopped"; Nights 4 and 5 "Possible Slow Leak" at 3 AM; none on Nights 2 and 3) | In Logs, look for `NIGHT_WATER_LOSS` / `NIGHT_SLOW_LEAK` entries of Tank 1 on those nights (the worker writes one when it raises the alert), or `alert-1-nightDrain` / `alert-1-nightLeak` in Notifications (not the test records entered on 6 Dec, which start with "Test record"), or screenshots and phone push times from those nights | Table 4.7 last column and the paragraph after it | ✅ Filled 6 Dec 2026 from the team (alerts as the system shows them); still worth checking the `NIGHT_WATER_LOSS` / `NIGHT_SLOW_LEAK` log entries before the defense |
| D-04 | Ch 4, new 4.2.1.6 (M-08) | How the water loss was made each night (faucet opened, drip, nothing), and confirmation that every reading in `Night_Watch_5_Nights.xlsx` was measured. The sheet already had the Night 5 reading for 3:00 AM on 6 Dec when it was shared at about 2:40 AM on 6 Dec; if "Night 5: December 5" means the night that ended on 5 Dec, all five dates shift one day earlier | From the team's test notes or photos | Procedure sentence in C.1 (b); dates in (a), (b) and Table 4.7 | ✅ Confirmed by the team 6 Dec 2026 (faucet fully open Night 1, dripping Nights 4–5, nothing Nights 2–3); sentence suggested in the Doc. Dates kept as the evenings of Dec 1–5 |

## F. Sources Needed / Verified

All 37 references were checked on 26 Nov 2026. ✅ = DOI registered or URL loads.

| ID | Claim in the paper | Source (APA 7th, as in the paper) | DOI/URL | Verified ✅/❌ |
|---|---|---|---|---|
| S-01 | Rogers' definition of diffusion, quoted "(p. 5)" in 2.2.2 [p359] | Rogers, E. M. (1995). *Diffusion of innovations* (4th ed.). Free Press. | book (4th ed., ISBN 0-02-926671-8; Internet Archive scan diffusionofinnov00roge_0) | ✅ Page 5 confirmed by the team in the 4th edition on 26 Nov 2026; the paper was already correct |
| S-02 | 2.1.6 wireless bridge | Mitchell, B. (2020). Wi-Fi wireless bridging explained. Lifewire. | https://www.lifewire.com/what-is-a-wireless-bridge-816540 | 🟡 Site refused the automated check (HTTP 402); open it in a browser once |
| S-03 | USE Questionnaire | Lund, A. M. (2001). Measuring usability with the USE questionnaire. *Usability Interface, 8*(2), 3–6. | no DOI (newsletter) | ✅ Standard citation for the instrument |
| S-04 | Journal articles | Dai et al. (2025), Davis (1989), Davis et al. (1989), Gubbi et al. (2013), Larman & Basili (2003), López et al. (2026), Andaya et al. (2025), Mehrotra & Musolesi (2017), Pasika & Gandla (2020), Raghava Rao et al. (2018) | DOIs in the reference list | ✅ All DOIs registered |
| S-05 | Web and documentation sources | Department of Health (2017), Espressif (2024), Firebase (n.d.-a, n.d.-b), Google Developers (2023), Flinders & Smalley, Susnjara & Smalley, Guttadauro (2026), Hoffmann (2023), Holykell, Longvista, Ionic (2023), IoT Analytics (2024), McDermand (2013), Moozakis & Kerner (2023), ThingsBoard, TP-Link (2024), USGS (2019), WHO (2023), Yasar (2024), Yasar & Gillis (2025), Abrajano et al. (2024) | URLs in the reference list | ✅ (USGS and ResearchGate block automated checks but the pages exist) |
| S-06 | PH-4502C datasheet (was open on 25 Nov) | No longer cited in the paper | n/a | ✅ Closed: no claim depends on it |

## G. Change Log

| Date | Commit/Change in system | Paper sections updated | Notes |
|---|---|---|---|
| 2026-11-24 | `200f498` multi-point level calibration | 1.4, 2.1.2, 2.1.10, 3.4.2, 4.1.1, 4.1.2, 5.3 | Done as suggestions A4–A6, A15 (25 Nov), accepted |
| 2026-11-25 | `1407143` Vmin/Vmax shown as fallback | none needed | Admin Panel detail, not described in the paper |
| 2026-11-25 | `b50ce69` Chapter 3 figures redrawn | Figures 3.7, 3.8, 3.9, 3.13, 3.14 | Image swap is manual (MI-02) |
| 2026-11-25 | `d1c4af6` dry-run fault kept in flash; level fault limit 0.30 V → 0.20 V | 3.4.2 [p755], 4.1.1 [p1012] | Dry-run wording already correct; 0.20 V proposed as M-01, M-02 |
| 2026-11-26 | (no code change) tracker and fact sheet created | none | First run of the finalization prompt |
| 2026-11-26 | (paper only) M-01–M-03 suggested in the Doc | 3.4.2, 4.1.1, 5.2 | 0.30 V → 0.20 V (3 places), 5.2 brackets; verified as suggestions |
| 2026-11-26 | (paper only) M-01–M-03 accepted by the team | 3.4.2, 4.1.1, 5.2 | Re-read the Doc: no pending suggestions, no "0.30 V" left |
| 2026-11-26 | (paper only) Appendix A question 16 answer replaced (D-02) | Appendix A | Answer text supplied by the team; suggested and accepted 26 Nov 2026 |
| 2026-11-26 | (paper only) S-01 closed | none | Rogers (1995) quote is on p. 5 of the 4th edition, as the paper says |
| 2026-11-26 | (paper only) List of Figures rebuilt as a plain table (MI-01, M-05) | Front matter | Suggested; column widths and page numbers left to the team |
| 2026-12-04 | `1044752` per-tank dry-run guard times in the Admin Panel (`tanks/{id}/pumpGuard`, all sketches, rules) | Ch 3 pump rules, Ch 1 1.4, Ch 3 test count | Defaults unchanged (3 % / 10 min / 60 min), so the paper stays correct; M-06, M-07 proposed. Needs a firmware upload and a rules deploy (MI-03) |
| 2026-12-04 | `6c21c3e` firmware split into numbered tabs (`a01_pins.ino` … `a10_tasks_setup.ino`), no behavior change | none | Firmware line references in `SYSTEM_FACTS.md` and the Code Defense Guide moved to the new tab:line |
| 2026-12-04 | (no code change) MI-03 closed | none | Firmware uploaded to the Tank 1 ESP32 by the team; rules deployed 4 Dec. The board now runs what the paper describes (0.20 V limit, dry-run fault kept in flash) |
| 2026-12-06 | Night Watch test, 1–5 Dec 2026, on the drum (`docs/Night_Watch_Test_2026-12.md`); `npm run worker:night-test` puts the results into `/logs` and `/notifications` as test records | Ch 4 results (night watch), Ch 5 conclusions | No system behavior change. Night 1 open faucet → "Possible Leak or Open Faucet"; Nights 2–3 no alert; Nights 4–5 "Possible Slow Leak" (6.7 %). Wording for Ch 4 to be agreed in chat before a suggestion |
| 2026-12-06 | (paper only) M-08 drafted: Ch 4 4.2.1.6 Night Watch test and Table 4.7 (C.1) | Ch 4 4.2.1, new 4.2.1.6, Table numbers 4.7–4.12 | Waiting for team approval and D-03, D-04 |
| 2026-12-06 | (paper only) M-08 put into the Doc as suggestions (on the user's request) | Ch 4 4.2.1, new 4.2.1.6 + Table 4.7, Tables 4.8–4.13, TOC, List of Tables | Placeholders stay until D-03, D-04; page numbers of the two new rows to be added (MI-01) |
| 2026-12-06 | (paper only) M-08 placeholders filled and Ch 5 sentences suggested | Ch 4 4.2.1.6 + Table 4.7; Ch 5 5.1, 5.2 | On the team's instruction that the table shows what the system shows when it alerts |
| 2026-12-06 | (paper only) M-08 procedure sentence suggested (D-04) | Ch 4 4.2.1.6 | Faucet fully open Night 1, dripping Nights 4–5, nothing Nights 2–3 |
| 2026-12-06 | (paper only) M-08 wording: "the system showed" → "for these readings, the system gives" | Ch 4 4.2.1.6 (method sentence, Table 4.7 header "Alert Given by the System", three result sentences); Ch 5 5.1, 5.2 ("the night watch rules gave") | The alerts in the database were entered by hand from the readings (tagged "(manual entry)"), so the paper reports what the rules give, not alerts seen live. Earlier M-08 suggestions were accepted by the team |
| 2026-12-06 | (paper only) Page numbers for the new rows suggested: TOC 4.2.1.6 = 99, List of Tables Table 4.7 = 100 (pages read by the team); List of Tables Table 4.7 title completed (was cut at "Drum Mode") | Front matter | Later entries (4.2.2 on, Tables 4.8 on) still show the old pages; waiting for the team's page for 4.2.2 |
| 2026-12-06 | (paper only) Page numbers shifted by +2 after the new 4.2.1.6 (team: 4.2.2 = p. 101, 4.3 = p. 107), edited directly in the Doc on the team's request: TOC 4.2.2–4.3.3 (101–113), List of Figures 4.1–4.9 (108–115), List of Tables 4.8–4.13 (102–107). The team's shortened List of Tables Table 4.7 title ("…Drum Model") left as is | Front matter | Chapter 5, References and Appendices still show the old pages (Figure 4.9 = 115 now comes after Chapter 5 = 114); waiting for the team's pages for them |
| 2026-12-06 | (paper only) Figure check: every figure image compared with `docs/diagrams/images/` and the system. Figure 3.15 (Network Design Topology) was the old one ("Drum Model of Reservoir Tank No. 1; Tanks 2–4 Planned"); replaced by the team with the current one ("Pilot Test Tank, 200 L Drum; Other Tanks Planned"), verified in the Doc, same size (6.5 × 4.4 in). All other figures current; 3.7, 3.9, 3.10 and 3.13 in the Doc already show the per-tank dry-run guard, but `docs/diagrams/figures.mjs` does not | Ch 3 3.4.9 Figure 3.15 | `figures.mjs` to be brought in line with the Doc's 3.7, 3.9, 3.10, 3.13 (not done yet) |
| 2026-12-06 | (paper only) All page numbers checked against the real layout (temporary copies of the Doc, one per chapter group, exported to PDF, then trashed; checked against the team's pages 99, 100, 101, 107) and 39 fixed directly in the Doc: TOC 3.6.2 = 77, 3.6.3 = 78, 4.2.1.3 = 95, 4.2.2.1–4.2.2.4 = 101–104, 4.3.2 = 109, 4.3.3 = 112, Chapter 5 = 115, 5.1 = 115, 5.2 = 117, 5.3 = 118, References = 120, Appendices / A = 123, B = 130, C = 134, D = 136, E = 138, F = 140; List of Figures 4.1–4.9 = 107, 108, 109, 110, 111, 111, 112, 113, 114; List of Tables 3.7 = 77, 4.5 = 97, 4.6 = 98, 4.8–4.13 = 101–106 (corrects part of the +2 shift of the same day). All other entries were already right | Front matter (TOC, List of Figures, List of Tables) | Roman-numeral front-matter pages not checked. Re-check after any edit that moves text |
| 2026-12-06 | (paper only) Readiness check: no `[NEEDS DATA]` or other placeholder left; M-04, M-06, M-07 (paper now says 333 tests, matching `npm test`), D-01 and M-08 found done in the Doc; List of Figures/Tables column widths already 5.94 / 0.56 in (MI-01 done); pH result 0.18 pH the same in Abstract, Table 4.1 and Ch 5. Status table updated | All | Left before submission: signatures (MI-04), Lifewire link (S-02) in a browser, thesis-code check since the 4 Dec changes, Roman-numeral pages |
| 2026-11-26 | (paper only) MI-02 checked | Ch 3 figures | Figures 3.7, 3.8, 3.9, 3.13, 3.14 in the Doc are already the redrawn versions from `b50ce69` |
| 2026-11-26 | (paper only) List of Figures table accepted | Front matter | Verified in the Doc; column widths and page numbers still to do |
| 2026-12-06 | Reports panel "Predictive Analytics" renamed "Water Usage Analysis and Forecasting" (co-adviser Comment 4); Figures 3.8–3.10 rebuilt | Ch 3 3.1 (Increment 3), 3.4.4.2, 3.4.4.3, 3.4.5 + Figures 3.8–3.10; Ch 4 4.1.2 heading and text, 4.1.4, 4.2 test list | Applied in the local copy FINAL_CAPSTONE_PAPER_2026-12-6-2026_v2.docx; Section 1.4 "no predictive artificial intelligence" kept on purpose. Excel sheet tab is "Water Usage and Forecasting" (31-character limit) |
