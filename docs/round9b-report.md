# Round 9b test report — QwertyEngine r17 (02854f6) vs. original — lesson typing focus

Suspected spec corrections from this round are being verified and will arrive as spec updates.

Method: clean build r17 (staging head 02854f6) on Xvfb :78 (`--run-dir` = disc Run folder,
`--user-dir /tmp/qe-users-r17`, seeded with byte copies of the original's current user records and the
`Custom` folder; three fresh test users `A`, `B`, `C` added on both sides as byte-identical copies of an
unplayed new-user record, only the one-letter name changed), original under Wine on Xvfb :77. Keystrokes
are sent with XTest to both displays from one loop (same key, same instant, fixed intervals), so the
keystroke timing is identical on both sides. 640×480 client screenshots compared pixel by pixel / by
bounding boxes. Original-side caveats (**W?** where they may matter): Wine at 24 bpp, Liberation fonts
substituted for MS fonts, no audio device, AVI playback fails, custom radio/tab buttons ignore clicks under
Wine. Coordinates are 640×480 client coordinates. "orig" = original, "clean" = r17 02854f6. Written
incrementally; sections not filled were not reached.

---------------------------------------------------------------------------------------------------

## 0. Crashes / console
- **Round-9 blocker fixed (r17 02854f6 and r18 3f3d615):** every lesson type accepts keys again (INTRO key guide,
  DRILL, PROF, LAPTOP, quizzes, placement test, dictation, Practice, Speed Test, course Chameleon game).
- No crash, no hang in r17 (≈25 min, killed by the tester to switch builds) or r18 (≈35 min, ended through
  the quit box YES → credits; the process exited by itself a few seconds after Space).
- Console (`round9b-console.log`): **empty** for both builds (only my separator line).
- Biggest new items: **PL-1** (placement test always ends at checkpoint 1 with result 0), **PR-S** (Practice
  opens the wrong text), **TT-D** (DRILL time added to totalTypingMs), **RL-4 / PL-R** (extra recent-list
  entries), **DIC-R** (dictation rows 16 px too high), **CD-1** (countdown repaint phase).

## A. Course lessons, user `B` (new Beginner, BEGINNER TYPIST → chapter 1)
Login `B` → classroom monitor → placement prompt → BEGINNER TYPIST → lesson screen (long tour, waited 32 s)
→ lesson 1 INTRO → lesson 2 DRILL → lesson 3 PROF → lesson 4 QUIZ. **The round-9 blocker is fixed: every
lesson accepts keys in clean.** Keys sent to both sides by one loop (same instant).

### A.1 Lesson screen idle after the tour
- 0 px difference outside the Mavis text glyphs ✓ (no guide hands on the first entry in both ✓, Start
  frame 1 in both ✓).

### A.2 INTRO lesson 1 (key guide) — matches
- Start → key guide: line 1 ink x 127..481 (orig) / 126..482 (clean), y 141..153 in both; line 2 x 198..448 /
  197..448, y 157..169 in both ✓. Key label blue (0,0,255) ✓. Guide hands identical (left-hand pose of the
  shown key) ✓; control panel identical (Custom frame 3, Start Over in the shared slot, History / ◄► frame 3) ✓.
- Wrong key (`x` after three correct keys): "Try again." red, ink x 271..347 in both, rows 80..92 (orig) vs
  **79..91** (clean, 1 px higher); cursor not advanced, hands unchanged in both ✓.
- Clean draws all typing-window text **anti-aliased** (grey/light-blue edge pixels, e.g. (35,35,35),
  (219,219,219), (95,95,255)); orig only pure (0,0,0) / (0,0,255) / (255,0,0) pixels. Same in key guide,
  typing window, "Try again." (**W?** for the glyph shapes; the original's 8-bit target has no
  anti-aliasing — 04 §6.2 uses colour slots only).
- Lesson end (20th key): auto-advance to the DRILL description at once in both ✓, Start frame 1 ✓, hands at
  rest ✓, History disabled in both ✓.
- **RA-H (new): Repeat Audio slot after an INTRO / DRILL / PROF lesson ended.** Orig: shared slot (22..76,
  118..155) **empty** (Repeat Audio hidden, Start Over hidden). Clean: Repeat Audio drawn **disabled
  (frame 3)** there (diff (25,122)–(76,155), 1198 px). Seen after the INTRO auto-advance, after the DRILL
  auto-advance and with the PROF result text. 08 §5.2: "non-dictation lesson → once typing starts, 1161 is
  truly hidden … and it stays hidden after the lesson ends"; 08 §5.4 "After a result … Repeat Audio's slot
  empty". Clean re-shows it disabled when it returns to idle.

### A.3 DRILL lesson 2 (fixed text, 48 chars; keys every 0.35 s, wrong key `j` at positions 10 and 30)
- Typing window: lesson text ink x 121..502 (orig) / 120..502 (clean), rows 24..33 both; typed row 40..51
  both; typed correct blue, wrong red in both ✓. Wrong key advanced the cursor in both ✓ (04 §10.2 F0 off).
- End → auto-advance to the PROF description in both ✓ (no result text, no recent-list entry ✓).
- Hands during typing: one sample showed different poses (orig space-bar pose, clean `f` pose) while both
  screens showed the same 19 typed characters; this sample was taken ≤ 5 ms after a key was sent, so it is
  a race, not counted — see A.6 for a settled comparison.

### A.4 PROF lesson 3 (BASIC text; keys every 0.40 s, wrong key at positions 5 and 40)
- Generated texts differ (random, expected): orig 78, clean 77 characters (target 75 ✓ both, whole words ✓).
- **Results text values identical and correct on both:** accuracy **97 %**, **30 WPM**, **2 errors**,
  **29 AWPM** (orig 78 chars / 30.85 s; clean 77 chars / 30.45 s; 04 §9.1 gives 30 / 97 / 29 for both) ✓.
  Speed counter shows **29** at the end in both ✓, full pie in both ✓, History enabled ✓, Start frame 1 ✓.
  Mavis text: same wording; orig clips at x ≈480 (known **W?**), clean wraps one word earlier — no issue.

### A.5 QUIZ lesson 4 (Lesson.res 6004; keys every 0.30 s, wrong key at position 7, pause box at position 40 for ≈4.2 s → RESUME)
- **First Start after the PROF result** (= advance to the quiz description, 08 §5.4):
  - **HQ-1 (new): guide hands.** Orig keeps the hands **at rest** (diff (145,360)–(448,459), ≈19 300 px);
    clean shows **no hands**. 08 §5.4 / 04 §6.3: hands stay visible at rest after a result and while the
    Mavis panel shows the result/description, until the next lesson start.
  - **SK-Q (new): ► on a quiz.** Orig ► 1165 **disabled (frame 3)** (quiz, normalFlag 0); clean ► **enabled**
    (frame 0) (diff (53,251)–(64,264)). 08 §5.2: "on a quiz … ► is disabled (frame 3) while idle"; the
    "enabled after a result" exception ends with this press because a new lesson is loaded.
  - Repeat Audio slot: **disabled (frame 3) in both** here ✓ (so the original re-shows it on a lesson load
    by ►/Start-after-result, but not on the INTRO/DRILL auto-advance or with the result text — RA-H).
- Pause box (Esc before the first key and at position 40): box art and buttons identical, only Mavis-text
  glyphs differ ✓; caret not visible during the pause in both ✓.
- **Results (independent texts, orig 82 chars, clean 76 chars), both correct per 04 §9.1 with their own
  stored values:** orig "99 % / 39 WPM / 1 error / 39 AWPM" from (errors 1, ms 25 049, keystrokes 82);
  clean "99 % / 39 WPM / 1 error / 38 AWPM" from (1, 23 152, 76) — 39 × 75/76 + 0.5 = 38.99 → 38 ✓.
  Speed counter at the end: orig 39, clean 38 = their AWPM ✓.
- Paused time: expected ms from my send log (first→last key minus Esc→RESUME-click) orig 24 851, clean
  23 051; stored orig 25 049 (+198), clean 23 152 (+101). The two RESUME clicks were sent one after
  the other by separate xdotool calls (orig first), so this ±0.2 s is within my click-timing
  uncertainty — no finding (re-measured in a later section with per-side click stamps if time allows).

### A.6 User record `B.rec` after PROF (saved after the lesson) and after the quiz — offsets for a 1-letter name
Parsed field by field (05 §3); identical unless listed:
- Course state identical after the quiz ✓: level 0, **G[0] 22 → 24** in both (adaptive goal ✓), N[0] 4,
  chapter[0] 1 → **2**, sub[0] 0, failCount 0, savedQuizSub[0] 3, gameDrift −3 → −4, keyAnalysisCount[0] 2,
  historyCount[0] 1 (kind 3, goalAtTime 40, title/keys identical), recentCount[0] 2, recentLessons 2 ✓.
  last/recent/recentSum triples = each side's own (errors, ms, keystrokes) ✓.
- **TT-D (new): totalTypingMs[0] (offset 202).** After INTRO + DRILL + PROF: orig **30 853** = the PROF ms
  only; clean **46 903** = PROF 30 453 + **16 450** (the DRILL's first→last-key span). After the quiz: orig
  55 902 = PROF + quiz, clean 70 055 = PROF + quiz + DRILL. The original does **not** add DRILL (or INTRO)
  typing time; see SC-TT.
- **RL-V (new): recent-list CLesson version tag.** Orig writes each recent-list lesson with tag
  `Mavis100` **plus the trailing u16 field #18 = 46**; clean writes `Mavis900` without field #18 (3 bytes
  shorter per entry incl. text-length difference). 05 §6.2: writers should emit `Mavis100` + field 18.
- **RL-C (new): recent-list CLesson field #8 (content source) and #2 (time limit).** Orig PROF entry
  (lesson 3, BASIC): #8 = **0x1028**, #2 = 0; orig quiz entry (lesson 4, BASIC): #8 = **0x1026**, #2 =
  **2048**. Clean both: #8 = **0x8000** (user text), #2 = 0. L0..L15 and F0..F23 identical ✓. See SC-RL.
- History record reserved2 (offset 2790+24): orig 299, clean 0 (05 §3.5: write 0 — fine).

**Sections B onward: clean r18 (staging head 3f3d615)** — restarted with a byte copy of the r17 user folder
(`/tmp/qe-users-r18`); the original restarted at the same time. Items A.1–A.6 above were found on r17 02854f6;
HQ-1, RA-H were re-seen on r18 (see B).

## B. Placement test (users `A`, `C`, fresh new users; TEST TYPING LEVEL) — r18 3f3d615
### B.1 **PL-1 (new, major): clean ends the placement test at the first checkpoint with result 0 although the section passes.**
User `A`: the full Lesson.res 6000 text (397 chars, identical on both sides) typed at 0.27 s/key
(≈44 WPM) with wrong keys at positions 30 and 120. Section 1 (positions 0..47, 1 error = 98 %, ≈44 WPM)
clearly passes the start thresholds (0.80 / 20 WPM, 04 §7).
- Orig: the test went on through the checkpoints and ended with **result index 5** (saved record: chapter 13,
  level 1 Intermediate, G 30, N 36).
- Clean: at the first checkpoint key (position 48, the space after the first marker) the test **ended**
  with Lesson.res 9300 index 0 (chapter 1, level 0, G 20, N 4).
- Likely cause in the clean source: `LessonRunner.cpp:408` calls `onBeforeKey` (the placement checkpoint
  hook) **before** `TypingSession::key()` starts the clock on the first keystroke; `LapTop.cpp:571-575`
  initialises the first section's `startTime` from `firstTime()` on that very first call, i.e. while it is
  still 0. The first section's ms is then "now − 0", its speed ≈0, and the test always fails at checkpoint 1.
  (Expected per 04 §7: section 1 timed from the first keystroke.)
- Consequence for the user: every placement test in clean puts the user at chapter 1 / Beginner.

### B.2 Placement test with both sides failing checkpoint 1 (user `C`, 1.2 s/key ≈ 10 WPM, no errors) — comparable run
- Typing window, text, caret, typed colours: identical apart from glyphs ✓. No countdown, pie or speed
  digits in both ✓ (04 §6.3).
- **Guide hands (settled samples, 1.17 s after a key, same text on both sides): identical at positions 1, 3,
  4, 9, 25, 40** (letters, `;`, space) ✓ — so the hand poses follow the cursor correctly in clean.
- Checkpoint at position 48 (the space after the marker) ended the test in both on that keystroke ✓;
  same result text (9300 index 0) ✓; full panel at once ✓.
- Result screen differences: **History** orig disabled (frame 3), clean **enabled** (diff (26,212)–(77,233))
  — consequence of PL-R below; Repeat Audio slot: orig empty, clean disabled frame 3 (RA-H, still in r18).
- **PL-R (new): clean pushes the placement item into the recent-lesson list.** `C.rec`/`A.rec` after the
  test: orig recentLessons **0**; clean **1** (a CLesson with the placement text, L15 = **0**). 04 §16.3: L15 is
  set on the placement-test item → never pushed; 04 §9.2 "placement test records nothing".
- **PL-K (new): key analysis after the placement test.** Orig keyAnalysisCount[0] (offset 200 for a 1-letter
  name) 0 → **1** and the persistent key block filled (e.g. `C`: 32 values, letter scores 9–10, accuracies 100);
  clean **0**, block unchanged. 04 §10.3: "the placement test also ends with outcome 6 and reaches the
  analysis".
- Record written at the end of the placement test: placementPending (offset 30) orig **1**, clean 0. At the
  logout save both write 0 (orig `A.rec` after START AS A DIFFERENT USER: 0). See SC-PP.
- Both: totalTypingMs unchanged (0) ✓, no history record ✓, chapter/level/G/N identical for result 0 ✓.

### B.3 **KB-S (new): Space does not press the focused Start button in clean.**
Placement result shown, Start in frame 1 in both, pointer away from the panel. Key Space: orig **presses
Start** (advances to the chapter-1 INTRO description — same as a click); clean nothing happens. (In the
`A` run the original also ran on into the next lessons through the spaces of my typist after its result.)
Standard push-button behaviour (03 §8.5: frame 1 = the button holds the keyboard focus) — see SC-KB.
- After the advance (clean by a click): **HQ-1 seen again in r18**: orig hands at rest, clean no hands
  (diff (145,360)–(448,459)).

## C. Speed Test (user `C`, from the lesson screen via Go To > Speed Test) — r18 3f3d615
### C.1 Entry panel
- 0 px difference outside the Mavis-text glyphs ✓ (buttons, keyboard strip, no hands in both ✓).
- **CL-T (new, minor): click on a transparent button pixel.** A click at (181,209) — the top-left corner
  pixel of CUSTOM's rectangle, which shows the panel background (239,239,247), i.e. a transparent pixel of the
  button bitmap — opened the chooser in clean; the original ignored it (twice); a click at the button centre
  (226,220) opened it. 03 §8.5: "Only non-transparent pixels are clickable."

### C.2 Custom speed-test chooser (dialog 119 on board 13115) — opened with the pointer resting on the list
Both list only the five type-11 sample lessons, first one selected ✓, same order ✓. Differences:
- **CS-1 label 1174 (selected lesson name above the list):** orig shows the selected name (ink x 86..244,
  y 120..141 — clipped at the label's right edge); clean label **empty**. (08 §5.7 label 1174.)
- **CS-2 list height:** orig rows (text bands) 149..162 (selected), 165..176, 179..190, 193..204, 207..218, white
  list area to y 369, scroll bar art over the full list height (≈148..330) in the grey/brown "no focus / nothing
  to scroll" look. Clean rows **147..160** (2 px higher), 163..174, …, the fifth row **cut off at y 211**, its scroll
  bar (orange, x 259..280) only **y 148..216** — the list control is ≈70 px high instead of 210 (08 §5.7:
  list (23,118)–(223,328), dialog-relative).
- **CS-3 description 1176 line breaks:** orig shows the lesson text with its CRs as line breaks (the title line
  alone, then a blank line, then the paragraph; ink x 322..536, y 127..348); clean drops the CRs, so the
  title runs into the first sentence on one line (no break, no blank line). 08 §5.7: "the lesson's
  description, a blank line, then the lesson text".
- Clean draws CANCEL in frame 1 (focused) at open, orig OK and CANCEL both frame 0 (pointer on the list).
  (**W?** low — dialog default focus under Wine.)

### C.3 Test run (custom speed-test sample `06105018.mcq`, 2 187 chars incl. 13 CRs, identical text, keys every 0.11 s, wrong key at 100 and 1000)
- Typing window: same wrap points on every sampled screen (positions 50, 300, 1200, 2183), same `¶` lines,
  scrolling identical ✓; guide hands identical at every sample (incl. the Enter pose) ✓; live counter 109
  in both at the last samples ✓.
- The text's three trailing CRs must be typed in both ✓ (end after the third Return in both).
- **End panel numbers identical: WPM 104, AWPM 104, 4 minutes 11 seconds** ✓ (exe 17).
- **ST-E (new): screen at the speed-test end panel.** Orig: guide hands **removed** and the speed counter
  **blank**; clean: hands at rest (≈19 300 px) and the counter shows **104**. (runtime finding of the original:
  "WPM counter blank after the end"; 04 §13.3 step 6 says nothing about it — see SC-ST.)
- **Record (`C.rec`) after the test: history record byte-identical in content** — errors 2, ms **251 867** (same
  to the millisecond), keystrokes 2 187, kind 2, goalAtTime 40, title/keys of the current course lesson ✓
  (reserved2: orig 110, clean 0 — fine). totalTypingMs identical ✓; no recent-list push ✓; last/recent
  unchanged ✓. keyAnalysisCount orig 2 / clean 1 only because of PL-K (placement analysis missing in clean).

## D. Practice area (user `C`, Media Center → Practice) — r18 3f3d615
Entry list, `A-ENGLISH` category board, list after End / 12 × Up: identical apart from glyphs ✓ (caption shows the
selected row in both ✓).
### D.1 **PR-S (new, major): Open starts the wrong text in clean when the list file is not alphabetical.**
`A-ENGLISH` category, the row whose entry is `WORD-RT5.txt` selected (bar and caption show it in both) → OPEN: orig starts
`A-WORD-RT5`, clean starts **`A-WORD-RT4`**. Cause visible in the clean source: `ListBox::setItems`
(`core/shell/Controls.cpp:63-69`) sorts the displayed rows, but `openSelected()` (`core/features/Areas.cpp:410-418`)
indexes `m_entries` — the entries in **file order** — with the sorted row number. The `A-ENGLISH` list is not
alphabetical (its first twelve entries sort last), so most rows open another text; in `A-MAIN` the `TenKey` and
`tests` entries are out of order too (the sorted row of `TenKey` opens the `poetry` category, etc.). 04 §13.2 step 3/4: the list is sorted and
Open acts on the selected item. (For the comparison below clean was given the row whose file-order entry is RT5.)

### D.2 Typing `A-WORD-RT5` (131 chars, identical text; keys every 0.20 s, wrong key at 20, pause at 60 for ≈3.2 s → RESUME)
- Window, text, wrap, typed colours, hands at every sample: identical apart from glyphs ✓.
- **PR-B (new): category board around the typing window.** Orig keeps the category board (11012, green) drawn
  behind the typing window: its edge shows in the 4-px strip y 20..23 (e.g. (116,20) = (123,198,82)) and at
  x 533; clean shows the background there ((165,181,181)) — clean hides the board during the session
  (diff (116,20)–(533,304) frame, ≈4 000 px). After the session ends the original still shows the category
  board (with its own tab art) behind the end box, clean shows the 11004
  panel. 04 §13.2 step 6 hides only the list, caption and the three buttons.
- **PR-L (new): live values one keystroke early in clean.** Pause box after 60 keys (key 59 at 11.826 s after
  the first key, 1 error): orig "**59** WPM, **58** AWPM, 98 %", clean "**60** WPM, **59** AWPM, 98 %". 04 §9.1 live
  meters (computed before the keystroke is judged, from position 59 and 1 error): 59·12000/11 826 = 59.9 → 59;
  59 × 58/59 → 58 = orig. Clean's values correspond to position 60 (after judging). Same lag visible on the
  speed counter (sample at position 100: orig 56, clean 57).
- **End box numbers identical:** "58 WPM, 58 AWPM, 99 %" in both ✓ (exe 24).
- **PR-H (new): hands at the practice end.** Orig keeps the pose of the **last character** (right hand, the
  `u` pose; hands area identical to the sample taken before the last key, 7 940 px different from the rest
  pose); clean shows the **rest** pose. Speed counter at the end: orig blank, clean **58** (same as ST-E).
- **PR-E (new): list after END PRACTICE.** Orig: list reloaded — scrolled to the top, **first row selected**,
  caption **empty**. Clean: keeps the previous scroll position and selection, caption shows the row name
  (diff (176,90)–(479,230)). 04 §13.2 step 3 ("every list load … clears the caption … selects the first row").
- Caret before the first key: seen in clean at once (8×4 at (123,55)), orig none in two samples — blink phase
  not verified, no finding.
- Practice wrote nothing to `C.rec` in either program ✓ (no save after the session).

## E. Dictation lesson (Lesson Designer → designer sample dictation lesson `03302617.mcq` → BEGIN; user `C`) — r18 3f3d615
- BEGIN → description: identical apart from Mavis glyphs ✓.
- **DIC-H Fixed (r18):** first Start (STR 53 panel): guide hands **at rest in both** (0 px difference outside the
  Mavis text) ✓; Custom disabled, Start frame 1 in both ✓.
- Second Start: typing window empty, Repeat Audio enabled in the shared slot in both ✓; hands at rest in both ✓.
- Hands while typing the hidden text (12 and 70 keys): identical in both ✓. Pie shown in both ✓.
- **DIC-R (new): typed rows 16 px too high in clean.** Hidden-text layout, line pitch 32 px in both ✓, but orig
  draws the typed text in the **second** row of each line pair: first typed line ink y 41..51, then 72..84,
  104..113, caret 8×4 at y **53..56**; clean draws it in the **first** row: ink y 25..35, 56..68, 88..97, caret at
  y **37..40**. I.e. the original keeps the (empty) hidden lesson row above each typed row and drops the blank
  row; clean drops the hidden lesson row and keeps the blank row. 04 §6.2 "Hidden-text modes: the lesson text
  is not drawn and one row fewer is used per line" — see SC-HID for wording.
- **CD-1 (new): countdown display timing.** Ctrl+R as the first key (t = 1.007 s), then 70 keys every 0.15 s
  from t = 3.0 s; countdown region sampled every ≈20 ms on both:
  - Orig: 59:59 shown at **1.018** (at once), then every value exactly on the 1-s phase of the Ctrl+R stamp:
    2.015, 3.012, 4.020, 5.020, 6.018, …, 15.017 (no drift) — 04 §6.6 ✓ (Ctrl+R starts the clock ✓).
  - Clean: the same sequence of values, but 59:59 appears only at **1.903** (0.9 s late) and 59:58 at 2.910; while
    keys are typed each new value appears with the next keystroke after the original's tick (3.164, 4.061,
    5.111, 6.018, 7.067, … +0.00..0.15 s); after the typing stopped (t ≈ 13.4) the values change at 14.905 and
    15.912, i.e. ≈0.9 s after the original's ticks again. So clean's countdown value is right but its repaint is
    driven by keystrokes / a timer with an unrelated phase, not by the 1-s anchor (04 §6.6 "a tick happens on the
    first update where now > anchor + 1000"; the original updates on its idle loop).
  - After a pause (RESUME): orig shows the reloaded value at once (59:53 at the resume click) and ticks 1.0 s
    later; clean keeps the old value, then jumps **two** values (59:53 → 59:51) at its next update (1.47 s).
- **DIC-SO (new, minor): START OVER from the pause box on the dictation lesson.** Orig: the hands show a
  key pose (right hand, Enter key highlighted) right after START OVER; clean: rest pose (diff
  (150,360)–(520,459)). Not covered by the spec (hidden-text: hands at rest until the first keystroke); reported
  for completeness — please check the original's Start Over path.

## F. Check-Out Time result speed (CO-S1) — r18 3f3d615 (contains the r17 separator-stamp fix)
Same template typist as round 9 (fixed reaction R after the price box appears, digits + separator every K),
both games started by START OVER / REPLAY at the same instant. Expected per 04 §9.1 from the logged stamps:
ms = (price 1: separator − first key) + Σ(price ≥ 2: separator − box visible).

| run | R / K | chars | spec ms | spec KPM | orig reported | clean reported |
|---|---|---|---|---|---|---|
| 1 | 0.35 / 0.10 | 90 (orig) / 91 (clean) | 13.68 / 13.78 s | 395 / 396 | **393** (88 %, typist misreads) | **391** (100 %) |
| 2 | 0.35 / 0.25 | 91 / 91 | 24.63 / 24.63 s | 222 / 222 | **221** (88 %) | **220** (100 %) |

- **CO-S1 Fixed:** clean now within 1.3 % of the formula at both key intervals (round 9: +16 % / +26 %); the
  residual (clean ≈0.18 s more ms over 20 prices in run 1, ≈0.25 s in run 2) is of the same size as the
  original's (+0.06 / +0.08 s) and does not grow with K.
- Item cycle (separator → next box visible): orig mean 3.00 / 2.97 s, clean 3.20 / 3.23 s (min 2.98, max 3.46) —
  clean ≈0.2 s slower on average, as in round 9 (not a spec value; minor).

## G. Course chapter 2 on r18 (user `B`: INTRO, DRILL, PROF, Chameleon course game, LAPTOP lesson, Quiz 2) — r18 3f3d615
- INTRO (21 keys, 0.4 s) and DRILL (48 keys, 0.3 s, 1 error): identical apart from glyphs; auto-advance ✓.
  **RA-H still present in r18** after both auto-advances and with every result text.
- PROF (orig 74 / clean 76 chars) and LAPTOP lesson 6011 (78 / 77 chars): result texts correct for each side's
  own numbers ✓, counters = AWPM ✓.
- **HQ-1 and SK-Q still present in r18:** after the PROF result → Start: orig hands at rest, clean none; on the
  Quiz-2 description (6012, normalFlag 0) orig ► disabled (frame 3), clean ► enabled (diff (53,251)–(64,264)).
- Chameleon course game (6010; my typist could not read the game, so both sides got the same wrong keys):
  both ended with the same too-many-errors box (exe 7303) ✓. **GM-A (new): after OK** the original shows the **next**
  lesson's description (6011; course advanced), clean shows the **Chameleon lesson's description again**
  (course not advanced; needed ► in clean to continue). The game's own background also differed at that box
  (orig: beach scene in the upper left, clean: picnic-table underside) — not investigated.
- Quiz 2 (6012; 77 / 75 chars, 0 errors): result texts correct ✓; history record kind 3, title/keys identical,
  goalAtTime 40 in both ✓; lesson goal G 22 → 24 → 26 → 28 identical through the chapter ✓.
- **`B.rec` after Quiz 2 (field-by-field):**
  - **TT-D confirmed in r18:** totalTypingMs[0] orig 127 354 = exactly the sum of the five recorded results
    (recentSum ms); clean 155 406 = its recentSum 124 856 + 30 550 (= the two DRILL spans 16 450 + 14 100).
    Neither side added the Chameleon (too many errors) time ✓.
  - **RL-4 (new): recent-lesson list.** Orig 7 entries (front first): Quiz 2, 6011, Chameleon item ×2 (outcome 4
    double insert ✓), 6009 PROF, Quiz 1, 6003 PROF. Clean **9**: Quiz 2, 6011, Chameleon item **×4**, 6009,
    Quiz 1, 6003. The two extra Chameleon copies were added by clean after the game box's OK and/or the ►
    press on the game lesson (04 §8.5: ► runs §8.2 with 0/0 and loads the next lesson — no end-of-lesson
    step, so no push).
  - **RL-L6 (new): Chameleon item option flags.** L6 (caret hidden) = 0 in the original's stored Chameleon
    item, **1** in clean's; all other L / F flags identical.
  - RL-V / RL-C confirmed in r18: every orig entry `Mavis100` + field 18 = 46, clean `Mavis900` without it;
    field #8 orig **0x1026** for the LAPTOP / quiz / Chameleon items and **0x1028** for the PROF items, clean
    0x8000 for all; field #2 (time limit) orig **2048** for the LAPTOP / quiz / Chameleon items and 0 for the
    PROF items, clean 0 for all.
  - History reserved1/2: orig 300/300 (and 0/299 for Quiz 1), clean 0/0 — fine per 05 §3.5.

## H. Quick re-check of round-9 items on r18 3f3d615
- **SC-MN2 / MN1 Fixed:** classroom, Progress sub-menu opened by a click, pointer warped to the whiteboard
  (250,200), the GAMES door (600,300) and the floor: the sub-menu **stays open in both**, the door shows its hover
  popup in both; 137 px difference only (Mavis animation) ✓.
- **Settings > User (round-9 A.6) Fixed:** opened with the pointer resting where USE DEFAULTS appears: USE DEFAULTS
  frame 1 and its help text shown in **both** ✓ (remaining diffs: tab/radio art **W?**, spin control).
- Classroom whiteboard after the session: same AWPM (36) in both ✓.
- Exit save of `B.rec` (quit box YES): course state identical (chapter 3, sub 0, savedQuizSub 5, gameDrift −4) ✓.
- History dialog (Previous Lesson) layout identical apart from glyphs; clean draws the list's scroll bar in the
  focused (orange) frame and CANCEL in frame 1 at open, orig neither (same as C.2, **W?** low). Clean lists two
  more Chameleon rows (RL-4).

## Not done / not observable
- Placement test results above index 0 in clean (blocked by PL-1); placement hands/caps poses beyond position 49
  compared only on the orig side.
- Speed Test built-in (random paragraph) path: only the custom path was typed (texts would differ).
- Repeat Audio clicks / dictation audio (no audio under Wine); Ctrl+R checked only for the clock.
- Large-font / Overstrike / EOL-off layouts, Backspace in lessons, time-expired endings, remedial / extra-practice
  progression, Advanced-level lessons.
- Paused-time exclusion measured only within ±0.2 s (separate click calls); identical-timing results otherwise
  matched to the millisecond (speed test history ms 251 867 on both).
- Original-side Wine copy changed this round: new users `A`, `B`, `C` (and `C`'s speed-test record), `B` at chapter 3.
