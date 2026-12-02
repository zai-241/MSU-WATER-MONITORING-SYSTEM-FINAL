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
| Front matter (title, TOC, List of Figures/Tables) | 👤 Waiting on Us | ✅ | ✅ (List of Figures entries now match the captions) | 1 (decide: front-matter footers print 2/6/8, contents list says ii/vi/viii) | 2026-12-02 |
| Abstract | ✅ Done | ✅ | ✅ | 0 | 2026-12-02 |
| Ch 1 Introduction | ✅ Done | ✅ | ✅ | 0 | 2026-11-26 |
| Ch 2 Review of Related Literature and Systems | ✅ Done | ✅ | ✅ | 0 | 2026-11-26 |
| Ch 3 Methodology | ✅ Done | ✅ | ✅ | 0 | 2026-12-02 |
| Ch 4 Results and Discussion | ✅ Done | ✅ | ✅ | 0 | 2026-12-02 |
| Ch 5 Summary, Conclusion, Recommendations | ✅ Done | ✅ | ✅ | 0 | 2026-12-02 |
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
| M-04 | Ch 5, 5.2 [p1689] | "and subject to the results still to be confirmed" | The pH results are reported as final (±0.16 pH) in the Abstract, 4.2.1 and 5.1 | Delete the phrase once D-01 is filled in | ✅ Done: accepted 2 Dec 2026 (verified) |
| M-05 | List of Figures [p151–p189] | Figure 3.1 "Agile Methodology Cycle…"; 3.12 "Entity-Relationship Diagram (ERD)"; 3.13–3.16 shifted by one | Captions: 3.1 "Iterative and Incremental Agile Methodology Cycle…"; 3.12 Data Model…; 3.13 Data Model of the Realtime Database…; 3.14 Architectural Design; 3.15 Network Design Topology; there is no 3.16 | ✅ Done: plain table accepted 26 Nov 2026; all 36 entries match the captions (verified) |
| M-06 | Ch 4, 4.2.1.4 pH Sensor Accuracy Evaluation, Table 4.5 (also the Abstract and 5.1, "±0.16 pH") | Certified buffers pH 4.01 / 7.00 / 10.01 at 25 °C read 4.18 / 6.86 / 10.18; mean deviation ±0.16 pH. No date (D-01) | On 2 Dec 2026 the probe had stopped responding; it was re-hydrated and recalibrated (neutral 1.775 V, slope 0.08 V/pH, was 0.18). So Table 4.5 describes the sensor **before** this recalibration. The team had only a pH 7.00 buffer on 2 Dec; the new check used baking soda, vinegar and distilled water, which have no certified pH (`SYSTEM_FACTS.md` §10) | (1) Keep Table 4.5 only if its record exists (D-01), and re-test with pH 4.01 and 10.01 buffers after the recalibration (D-03); replace the numbers if they change. (2) After the Table 4.5 discussion, add: "After the probe was re-hydrated and recalibrated on 2 December 2026 (neutral point 1.775 V with the pH 7.00 buffer; slope 0.08 V/pH), a repeatability check was run with household solutions. A baking soda solution read pH 8.4 to 8.5 in four trials (mean 8.48), vinegar pH 3.2 to 3.3 in four trials (mean 3.23), and distilled water pH 6.9 to 7.1 (mean 7.0). Each reading settled within about 5 to 15 seconds, and the dashboard raised the Unsafe pH Level alert for both solutions and cleared it after rinsing. Because these solutions have no certified pH value, this check shows repeatability and the correct direction of response, not accuracy." | ✅ Superseded by M-09; its paragraph is gone after accepting (verified 2 Dec 2026) |
| M-09 | Abstract; 2.1 [p502]; Ch 3 instruments [p1078], Step 1 [p1088], metric table [p1110]; Ch 4 test dates [p1302], summary table [p1316], 4.2.1.4 intro, Table 4.5 + caption, discussion; 5.1 [p1694]; 5.2 [p1702] | Certified pH 4.01 / 7.00 / 10.01 buffer test, Table 4.5 readings 4.18 / 6.86 / 10.18, "±0.16 pH"; test date "[NEEDS DATA]" | Team decision 2 Dec 2026: replace Table 4.5 with the 2 Dec household-solution test (no 4.01 / 10.01 buffers; `SYSTEM_FACTS.md` §10) | Table 4.5 → vinegar 3.23 (typical 2.4–3.4, within range), distilled water 7.0 (7.0, 0.0), baking soda 8.48 (8.3, 0.18), largest 0.18 pH, all Passed (≤ ±0.50 pH); caption "pH Sensor Readings vs. Typical pH of Household Test Solutions"; new intro and discussion (state that references are typical values and the slope came from the same solutions, so accuracy is approximate); "±0.16 pH" → "deviated by at most 0.18 pH from the typical pH of the test solutions" (Abstract, 5.1, summary table "0.18 pH (largest)"); buffer bullet → "pH 7.00 Buffer Solution: Used to set the neutral point…"; 2.1 "calibrated with a pH 7.00 buffer solution"; test date "2 December 2026" | ✅ Done: accepted 2 Dec 2026 (verified: no pending suggestions; no "±0.16", "certified reference" or "[NEEDS DATA]" left in the body). Generated List of Tables still shows the old caption until refreshed (MI-01) |
| M-10 | List of Tables [front matter] | Generated list (a Docs contents element) still showed the old Table 4.5 caption; refreshing it did not update it | Captions in the body are Normal text, so a refresh cannot pick them up | Rebuilt as a borderless 2-column table like the List of Figures: 21 entries copied from the current captions (Table 4.5 updated), page numbers carried over from the old list; empty paragraph after it set to Normal text without a page break | ✅ Done: accepted 2 Dec 2026 (verified: 0 pending suggestions, old generated list gone). Column widths set 2 Dec 2026 (see Change Log) |
| M-11 | Table of Contents [front matter] | Generated contents list (102 entries, linked to headings, refreshable) | Team asked for the same layout as the List of Figures / List of Tables | Rebuilt as a borderless 2-column table: 102 entries copied from the old list with the same heading levels as indents (0 / 12 / 24 / 36 pt), page numbers right-aligned, columns 5.94 in / 0.56 in. Trade-off: entries are no longer links and no longer update on refresh, so headings and page numbers must be kept in step by hand | ✅ Done: accepted 2 Dec 2026 (verified: 0 pending suggestions, no generated contents list left; all three lists are 5.94 / 0.56 in tables) |
| M-12 | Table of Contents, List of Figures, List of Tables | Page numbers carried over from the old lists; TOC entries "3.1 Agile Methodology" and "3.4.7 Entity-Relationship Diagram (ERD)"; no Appendix E or F | Team PDF export of 2 Dec 2026 (146 pages): body pages run 1–4 lower than listed; headings are now "3.1 Iterative and Incremental Agile Methodology" and "3.4.7 Data Model"; Appendix E (p. 135) and F (p. 137) exist | 143 page numbers corrected from the PDF (front matter ii / vi / viii); the two TOC entries renamed; Appendix E and F rows added; a stray list number ("4") on the empty line after the List of Tables removed | ✅ Done: accepted 2 Dec 2026 |
| M-13 | Ch 3 respondents and Ch 4 4.2.2 (survey date); dates throughout except the title page | Survey "conducted on 14 October 2026"; other dates written "9 November 2026", "28 October to 9 November 2026", etc. | Team instruction 2 Dec 2026: survey date is December 3, 2026; all other dates as "Month day, year" except page 1 (an mm/dd/yyyy version was suggested first and rejected by the team) | Survey → December 3, 2026 (2 places); 38 other dates → Month day, year (Abstract, Ch 3, Ch 4 text and tables, Ch 5, Appendices E–F), with a comma after the year where the sentence continues. Already in that format, so unchanged: APA citations/references and the Appendix A and D dates; also unchanged: title page and month-only dates | ✅ Done: accepted 2 Dec 2026 (verified: 0 pending, no day-month-year dates left). Note: December 3, 2026 is after the date of this change; the reported survey results must come from a survey held on that date |
| M-14 | Ch 4, 4.1.1 Safety Stops and Commands [p952] | "After a restart, the controller sets the pump to off before it reads any command." | Since the 2 Dec 2026 firmware fix the controller also keeps its dashboard pump settings in flash; a restart without internet uses the last ones seen, and with none saved there is no automatic start until Firebase is read | Add after that sentence: "It also keeps the last pump settings it received (maintenance, Pump System, Auto or Manual mode, and thresholds) in its memory, so after a restart without internet it follows those settings and does not start the pump with built-in defaults. When an operator turns the pump off from the dashboard, the automatic refill stays off, even at the low threshold, until the pump is turned on again from the dashboard or the pump mode is changed." Only after the new firmware is on Tank 1 | Proposed: waiting on team approval and the upload |
| M-07 | Ch 3, Instruments [p1078] | "pH Buffer Solutions (pH 4.01, 7.00 & 10.01): Used to calibrate the pH sensor and verify accuracy…" | 2 Dec 2026 calibration used the pH 7.00 buffer, plus household solutions for the slope and the check | Keep the buffer line if 4.01 / 10.01 were really used (D-01/D-03). Add: "**Household Test Solutions (baking soda solution, white vinegar) and Distilled Water:** Used after the 2 December 2026 recalibration to estimate the pH slope and check the repeatability and direction of the pH readings; distilled water was also used to rinse the probe." | ✅ Done: accepted 2 Dec 2026 (verified) |
| M-08 | Ch 3, 3.x hardware description of the PH-4502C [p1162] | "a signal conditioning module equipped with potentiometric gain adjustment" | The PH-4502C trimmer next to the BNC socket adjusts the **offset** (output at pH 7); the other only sets the Do limit. The gain (slope) is set in software (`phSlope`) | "equipped with potentiometric gain adjustment" → "equipped with **a** potentiometric **offset** adjustment" (the slope clause was left out, so the sentence does not get two parentheses in a row) | ✅ Done: accepted 2 Dec 2026 (verified) |

## D. Manual Intervention Needed (with solutions)

| ID | Chapter/Section | Problem | Why Claude can't do it | Recommended solution / steps for us | Priority |
|---|---|---|---|---|---|
| MI-01 | List of Figures | Rebuilt as a borderless 2-column table (accepted 26 Nov 2026, verified: 36 entries match the captions, old generated list gone, no stray page break). Still open: the columns are split evenly, and the page numbers were carried over from the old list | Column widths cannot be set as a suggestion, and a direct edit was blocked; page numbers need the rendered pages | (1) Click inside the table → Format → Table → Table properties → Columns: column 1 = 5.94 in, column 2 = 0.56 in; (2) check page numbers in print preview, especially Figures 3.12–3.15 and Ch 4; (3) refresh the Table of Contents | High |
| MI-02 | Ch 3 Figures 3.7, 3.8, 3.9, 3.13, 3.14 | Were the 25 Nov redrawn images swapped in? | — | ✅ **Done (checked 26 Nov 2026):** the images in the Doc were downloaded and compared with `docs/diagrams/images/` and `thesis-review/figures-2026-11-25/`. All five match the new versions (calibration table, `levelCalPoints`, relay and pump photos); 3.14 is byte-identical to the 25 Nov file | — |
| MI-03 | Tank 1 hardware | (2 Dec 2026: the team uploaded the 25 Nov firmware; the 2 Dec fixes need a new upload; database rules deployment still to confirm) The paper will describe the 0.20 V limit and the stored dry-run fault; on 25 Nov the new firmware was not on the Tank 1 ESP32 and the 0.20 V database rules were not deployed | Needs the physical board and the Firebase login | Upload `backend/firmware/esp32_firmware.ino` over USB (ESP32 core 3.x), then `npx firebase deploy --only database,firestore` | High |
| MI-04 | Signatures / approval sheet | Not checked here | Requires signatures | Collect adviser, panel and dean signatures on the approval sheet before submission | Medium |
| MI-05 | Front matter / chapter headings | The PDF shows list numbers before the Heading 1 titles ("1 ABSTRACT", "2 LIST OF FIGURES", "3 LIST OF TABLES", "5 Chapter 1" … "11 Appendices"): they are in a numbered list (`kix.list.78`) | — | Team asked to remove them: list numbering removed from all 10 Heading 1 titles and their list indent reset to 0, accepted 2 Dec 2026 (verified: no Heading 1 is in a list) | ✅ Done |

## E. Human Data Needed

| ID | Chapter/Section | Data needed | How to collect it (instrument, respondents, procedure) | Where it goes in the paper | Placeholder tag |
|---|---|---|---|---|---|
| D-01 ✅ 2 Dec 2026 (M-09) | Ch 4, 4.2.1 [p1092] | Date of the pH accuracy test | From the pH test record sheet (`thesis-review/pH_Sensor_Test_Record.xlsx`) or the team's notes / photo timestamps | Replace the placeholder; then remove the phrase in M-04 | `[NEEDS DATA: date of the pH accuracy test]` (already in the Doc) |
| D-03 | Ch 4, 4.2.1.4, Table 4.5 (M-06) | Readings of the recalibrated sensor in pH 4.01 and pH 10.01 buffers (and pH 7.00 again), and the calibration values shown in Admin Panel → Calibration → Tank 1 | Buy pH 4.01 / 10.01 buffer powder sachets; rinse the probe with distilled water, 1–2 min per buffer, read the dashboard pH and the live pH voltage, 3 trials each; note the temperature and date | Table 4.5 (replace the numbers if they differ) and the slope in 3.x | ✅ Closed 2 Dec 2026: no pH 4.01 / 10.01 buffers available; the team keeps the 2 Dec household-solution check as the final pH test |
| D-02 | Appendix A, question 16 [p1807–p1808] | The real answer to "Do you think students, faculty, and staff should also have limited access to water supply information…" (it was a copy of the answer to question 17) | Supplied by the team on 26 Nov 2026 | ✅ Done: accepted in the Doc 26 Nov 2026 (verified; the copied text is gone) | none |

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
| 2026-11-26 | (paper only) MI-02 checked | Ch 3 figures | Figures 3.7, 3.8, 3.9, 3.13, 3.14 in the Doc are already the redrawn versions from `b50ce69` |
| 2026-11-26 | (paper only) List of Figures table accepted | Front matter | Verified in the Doc; column widths and page numbers still to do |
| 2026-12-02 | `d58f092` pH test results (xlsx); pH probe re-hydrated and recalibrated (about 1.76 V, 0.08 V/pH; Admin Panel values, no code change) | 4.2.1.4 / Table 4.5, Abstract, 5.1 (M-06); Ch 3 instruments (M-07) and PH-4502C description (M-08) | Proposed only; `SYSTEM_FACTS.md` §10 and `docs/Methodology.md` 3.2 updated. Table 4.5 kept until D-01 / D-03 |
| 2026-12-02 | (paper only) M-06 part (2), M-07, M-08 suggested in the Doc | 4.2.1.4, Ch 3 instruments, PH-4502C description | Approved by the team in chat; read back: all three show as pending suggestions. Table 4.5 itself unchanged (D-01 / D-03) |
| 2026-12-02 | (no code change) Admin Panel values confirmed: neutral 1.775 V, slope 0.08 V/pH | 4.2.1.4 (M-06 suggestion) | Pending suggestion in the Doc changed from 1.76 V to 1.775 V (read back: still one pending insertion); `SYSTEM_FACTS.md`, `Methodology.md` and the test xlsx updated |
| 2026-12-02 | (paper only) D-03 closed | none | No pH 4.01 / 10.01 buffers; no further pH testing planned |
| 2026-12-02 | (paper only) M-09: Table 4.5 replaced with the 2 Dec household-solution results | Abstract, 2.1, Ch 3 instruments / Step 1 / metric table, Ch 4 summary table, test dates, 4.2.1.4, Table 4.5, 5.1, 5.2 (M-04) | Team decision (no certified buffers); suggested in the Doc and read back. D-01 answered (2 Dec 2026). List of Tables needs a refresh after accepting |
| 2026-12-02 | (paper only) M-04, M-06–M-09 accepted by the team | Abstract, 2.1, Ch 3, Ch 4, Ch 5 | Re-read the Doc: 0 pending suggestions; new Table 4.5 in place. List of Tables not yet refreshed |
| 2026-12-02 | (paper only) M-10 List of Tables rebuilt as a plain table | Front matter | Suggested; same layout as the List of Figures; page numbers to check in print preview |
| 2026-12-02 | (paper only) M-10 accepted | Front matter | Verified; column widths in the List of Figures and List of Tables still read as evenly distributed |
| 2026-12-02 | (paper only) List of Figures and List of Tables column widths set directly (5.94 in / 0.56 in, fixed) | Front matter | Team asked for a direct edit (widths cannot be suggested); formatting only, no text changed; verified. MI-01 left: page numbers |
| 2026-12-02 | (paper only) M-11 Table of Contents rebuilt as a plain table | Front matter | Suggested; no longer auto-updating. Old list's page numbers carried over (some were out of order, e.g. 3.4.9 Network Design 74 before 3.5 Build 73) |
| 2026-12-02 | (paper only) M-11 accepted | Front matter | Verified. Only page numbers remain (MI-01) |
| 2026-12-02 | (paper only) M-12 page numbers from the team's PDF | Front matter | Suggested; also noticed numbered Heading 1 titles (MI-05) |
| 2026-12-02 | (paper only) M-12 accepted; MI-05 heading numbers removal suggested | Front matter, Chapter 1–5, References and Appendices headings | Formatting only; page numbering unaffected |
| 2026-12-02 | (paper only) MI-05 accepted | Heading 1 titles | Verified, 0 pending suggestions |
| 2026-12-02 | (paper only) List of Figures / List of Tables rebuilt again to remove a 0.5 in table indent left from the numbered headings; TOC entries un-bolded | Front matter | Suggested and accepted; column widths set directly and one extra empty line after each list removed (team asked for the fix). Verified |
| 2026-12-02 | (paper only) M-13 survey date and mm/dd/yyyy dates | Abstract, Ch 3, Ch 4, Ch 5, Appendices | Suggested; APA references and title page left as they are |
| 2026-12-02 | (paper only) M-13 redone as Month day, year (mm/dd/yyyy version rejected) | Abstract, Ch 3, Ch 4, Ch 5, Appendices | Suggested |
| 2026-12-02 | (paper only) M-13 accepted | Abstract, Ch 3, Ch 4, Ch 5, Appendices | Verified |
| 2026-12-02 | (paper only) Page numbers re-checked against the team's second PDF (147 pages) after their own edits | Front matter | All 158 list entries still match the headings and captions; 20 page numbers changed (4.2.2.5 onward, Ch 5, References, Appendices; Figures 4.5, 4.7–4.9), suggested. PDF also confirmed the three lists now sit within the margins (72–539 pt) and the heading numbers are gone |
| 2026-12-02 | (paper only) Second page-number update accepted | Front matter | Verified: all 20 new numbers in place, 0 pending |
| 2026-12-02 | Firmware fixes, all four sketches: dashboard pump settings kept in flash (no auto start with defaults after an offline restart), log text escaped (two pump-fault logs were lost), invalid tank height / pH slope / pH neutral ignored | 4.1.1 [p952] (M-14, proposed) | `docs/Methodology.md` 4.1 item 5, `SYSTEM_FACTS.md`, CLAUDE.md updated. Not compiled here (Arduino servers blocked): compile and upload from the Arduino IDE |
| 2026-12-02 | Firmware, all four sketches: manual OFF hold (Auto mode no longer restarts the pump 30 s after a manual OFF at low water; held until a manual ON or a pump-mode change, kept in flash) | 4.1.1 [p952] (M-14 wording extended, proposed) | Team decision in chat. Methodology 4.1, SYSTEM_FACTS, CLAUDE.md updated. Not compiled here |
