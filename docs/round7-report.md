# Round 7 test report — QwertyEngine r14 (ef602c8) vs. original

Suspected spec corrections from this round are being verified against the original and will arrive as spec updates.

Method: clean build r14 (staging head ef602c8) on Xvfb :78 (`--run-dir` = disc Run folder,
`--user-dir /tmp/qe-users-r14`, seeded with copies of the original's `Zed.rec`, `Pat.rec`,
`Maximilianus Long.rec` and `Custom` folder), original under Wine on Xvfb :77, same steps driven side
by side, 640×480 client screenshots compared pixel by pixel / by bounding boxes. Original-side caveats
(marked **W?** where they may matter): Wine at 24 bpp, Liberation fonts substituted for MS fonts, no
audio device, AVI playback fails, custom radio/tab buttons ignore clicks under Wine. Coordinates are
640×480 client coordinates. "orig" = original, "clean" = r14 ef602c8. Written incrementally; sections
not filled were not reached.

---------------------------------------------------------------------------------------------------

## 0. Crashes / console
- **No crash, no hang** in r14 ef602c8 during two full program runs (≈45 min + ≈8 min), both ended
  through the quit box and the credits; exit status normal.
- Console (`round7-console.log`): one line only, "Failed to open VDPAU backend libvdpau_nvidia.so:
  cannot open shared object file: No such file or directory" (first run; video stack, harmless).

## A. Re-test of round-6 "Still wrong" items
Same user `Zed` on both sides (copied record; goal raised 30 → 31 through Settings > User on both).

### A.1 Settings > User spin control (ST-S1, ST-S2) — **Fixed**
- Spin control now present: orig edit x 484..515 / spin x 521..549, y 222..246, two buttons
  (y 222..233 and 235..246); clean edit 484..516, spin 521..549, buttons y 223..233 / 235..246 ✓.
  Value ink left-aligned from x ≈497 in both ✓. Up arrow click 30 → 31 in both ✓; OK saved 31 in both ✓.
- Remaining look only: spin face (245,245,245) orig vs (192,192,192) clean, orig edit sunken 2-px
  border vs clean 1-px black (both **W?** theme). After the arrow click orig shows the new value
  **selected** (navy highlight on "31"), clean shows it unselected with a caret after it; clean also shows
  the caret in the edit at page open (orig none).
- **ST-S2 Fixed:** OK after changing only the goal → no screen-mode box in clean, as orig ✓.
- Hover at open (B item, see B.5): pointer resting on USE DEFAULTS when the window opened — orig shows
  the USE DEFAULTS help text (one line, ink x 107..482, y 364..375); clean's help panel stays **empty**.
  (Button frames identical.)

### A.2 Progress chart axes/ticks (PG-S2, PG-O2) — **mostly Fixed**
Same record, goal 31, AWPM 22.
- **Summary — Fixed:** no axis line / baseline in clean any more ✓; ticks x 132..135 ✓; zero tick
  y 247 in both ✓; bars x 144..188, AWPM y 179..246, goal y 151..178 — pixel-identical ✓; label digits
  8 px tall in both ✓ (orig ink x 119..129, clean 117..128).
  - **PG-S3 (new) scale step:** with goal 31 / AWPM 22 orig labels **0..30 step 5** (7 labels: tick rows
    155, 170, 186, 201, 217, 232, 247); clean **0..30 step 6** (6 labels: 155, 173, 192, 210, 229, 247).
    Same record on Over Time: orig 0..36 step 6 (clean same ✓). Orig data points so far: Summary max
    31 → 30/5; max 30 → 36/6 (round 6); max 40 → 36/6 (round 6); max 60 → 60/10; 87 → 80/20;
    150 → 150/30; 191 → 180/30. See SC-PG.
  - **PG-S4 (minor) PRINT focus frame at Summary entry:** clean draws PRINT in frame 1 (shaded) with the
    pointer outside it (also after moving the pointer to (300,250)); orig frame 0 (diff (77,405)–(158,426),
    1127 px). On Over Time both frame 0 ✓.
- **Over Time — Fixed except details:** axis x 192 (y 126..223) ✓, ticks x 188..191 at y 137, 152, 166,
  181, 195, 210 ✓, baseline y 224 to x 504 ✓, bar x 198..249 / AWPM top 171 / goal top 127 identical ✓.
  Remaining: (a) clean draws a zero tick x 188..191 on y 224 (orig: baseline starts at x 192, nothing left
  of it); (b) slot ticks below the baseline: orig 5 at x 224, 286, 348, 410, **472**; clean only 4 (no
  tick at x 472); (c) label "1": orig ink x 223..227, y 232..239 solid black; clean x 220..225, y 232..239
  (2–3 px left, anti-aliased grey).
- Key Proficiency: left SHIFT still frame 1 in clean at entry (orig frame 0; diff (77,176)–(157,217)),
  unchanged from round 6.

### A.3 VCR disclaimer (VCR1) — **Fixed except line pitch**
- Text now centred ✓ (line centres 315.5..320 in clean, 316.5..321 orig); OK/Cancel at orig
  (179,327)–(278,354) / (369,327)–(468,354); clean OK frame 178..279 × 326..355 including the 1-px
  default-button frame, Cancel same column ✓.
- Remaining: line pitch **15 px** in clean (line tops 154, 169, 184, 214, 229, 244, 259, 274, 289) vs
  **16 px** orig (156, 172, 188, 220, 236, 252, 268, 284, 300); same 9 lines, same wrap. Clean's text
  block therefore starts 2 px higher and ends 11 px higher. 03 §9.6 (MS Sans Serif 10 pt): line height
  16 px.
- Body colour (245) vs (192) and caption bar — **W?** as in round 6. OK → VCR screen: Progress and Settings
  disabled in both ✓.

### A.4 Practice list (PR8, PR9)
- **PR9 Fixed:** scroll bar in the grey focused art at entry in both ((148,132,123) at (460,150)) ✓.
- **PR8 Still wrong (smaller):** white list area orig y 107..230, clean y 107..**232** (2 px too tall; was
  6). Rows 231..235 in orig are the frame stripe ((206,214,214)/(198,206,206)); clean shows the stripe
  only from y 233. Row text positions identical (bands 123/137/…/221) ✓.
- Minor: selection bar of the first row orig y 107..120 (14 px), clean y 108..120 (row 107 white); the
  dotted focus rectangle is a 1-on/1-off XOR pattern in orig ((255,255,127)/(0,0,128) alternating), clean
  2-on/1-off.


### A.5 Keys & Fingers line 2 (KF2) — **Fixed**
Help > finger positions, Shift+P on both: three lines, ink x 120..493 / y 180..192, x 144..508 (clean
..507) / y 196..208, x 303..346 / y 212..221 in both ✓ (line pitch 16 ✓). Entry screen 0 px diff ✓.

### A.6 Ergonomics (ER3b, ER3c, ER4, ER5) — **Fixed**, two small new items
Same record on both sides (stored ratings from round 6).
- **ER5 Fixed:** at window open both draw Bob's feet in the stored red part ✓ (0 px diff in Bob's area).
- **ER3b Fixed:** Evaluation "Finished" page (i = 13) shows the disabled Video button (264 px of the flat
  face colour in (525..611, 275..299)) in both ✓.
- **ER3c Fixed:** enabled Video button drawn in frame 0 (967 px flat colour) on pages 3, 5, 6, 8, 12 in
  both ✓; disabled pages 1 and 13 identical ✓.
- **ER4 Fixed:** STR 63613 kept on Evaluation i = 13 in both ✓.
- **ER6 (new) Checklist "Finished" page help:** after question 12, NEXT shows the Checklist "Finished"
  page; orig keeps STR 63612 in the help panel (ink x 354..603, y 342..381), clean shows an **empty**
  panel. (Same pattern as the old ER4, now on the Checklist side.)
- **ER7 (new, minor) NEXT focus frame at open:** with the pointer away from the buttons (at (100,235),
  on Bob) clean draws NEXT in frame 1 (shaded) at window open; orig frame 0 (diff (438,423)–(510,444),
  1059 px). After the first NEXT click both show NEXT in frame 1 ✓.
- Question 1 now pre-frames the stored answer (slot 3) in **both** ✓ (the record has an answer from round 6).

### A.7 Lesson Designer, Custom Lesson wizard, designer lesson
Designer screen entered from the Media Center (same `Custom` folder both sides).
- **LD-M Fixed:** Progress menu item disabled on the designer screen and while the wizard is open in both ✓.
- **LD-F Fixed:** CREATE in frame 1 at designer entry in both ✓; after returning from a designer lesson
  (ASK box → YES) both frame 1 ✓. New minor **LD-F2:** after the wizard's CANCEL orig shows CREATE in
  frame 0, clean frame 1 (diff (489,130)–(589,151), 1424 px). After the DELETE confirmation's NO orig shows
  DELETE in frame 0, clean frame 1 (diff (516,315)–(616,336)).
- **LD-L Still wrong (smaller):** designer list 1175 white area orig y 152..329 (178 px = 184 − 6, the
  spec's non-client bottom strip, 03 §8.6), clean y 152..**333** (182 px). Together with Practice
  (orig 124 = 130 − 6, clean 126) clean appears to round the item area to whole 14-px rows (182 = 13 rows,
  126 = 9 rows) instead of "list height − 6".
- Wizard page 1:
  - **LD6 help text — Still wrong.** 13 pointer positions (title edit, the four radios, list 1192,
    OTHER TEXT…, empty page, NEXT, description panel, back to the edit, back to Standard) — orig changes
    the panel as in round 6 (e.g. Standard → one line to x 357, Dictation → two lines to x 531/y 362,
    list → to x 345, OTHER TEXT… → two lines to x 507, empty/NEXT/description → blank, title edit → no
    change); clean shows STR 41225 (ink x 105..265, y 337..345) for **every** position, also with
    stepwise pointer motion (6 steps of 4 px onto Standard) and after clicking the Standard radio.
  - **LD10 Fixed:** label 1109 ink orig x 93..171, clean 94..169, y 153..161 in both ✓.
  - **LD11 Still wrong (rows):** selection bar x 88..260, top y 175 in both ✓ (bottom 188 orig / 187
    clean). Orig shows 4 full rows + the top 3 pixel rows of the 5th (text clipped at y 235); clean draws
    the 5th row completely (ink to y 241). White area to y 251 in both ✓.
  - Title edit: unchanged from round 6 (**W?**).
- **LD4 spin controls — Fixed.** Page 3: edit x 332..358 + spin x 359..388, y 152..171 in both ✓ (value
  ink x 338.. orig / 336.. clean, left-aligned ✓). Page 4: edit 345..371 + spin 372..410 in both ✓.
  Face colour (245) vs (192) **W?**.
- **LD9 Fixed:** Start Lesson in frame 0 (blue text) on entering the lesson screen by BEGIN in both ✓.
- **LD13 countdown:**
  - (a) **Fixed:** nothing in the countdown slot after Start Lesson, before the first key, in both ✓;
    (c) **Fixed:** no extra right-panel icon in clean any more (LS2) ✓.
  - (b) idle ticking **Fixed** (clean now decrements while no key is pressed ✓), but **LD13d (new) clean
    runs one tick late:** same first-key instant on both sides (limit 0 + Timer on → 3599 s), sampled
    every 0.05 s from key + 21 s: orig changes at key + N + 0.04 s, clean at key + N + 0.20 s, and at
    key + 23.15 s orig shows 59:36 (= 3599 − 23), clean 59:37 (= 3599 − 22). At key + 1 s orig already
    shows 59:58, clean 59:59. I.e. orig's first decrement is ≈1.0 s after the first key; clean's first
    visible decrement comes one second later. Pause box opened 10 s later: orig 59:48, clean 59:49.
- **LD8b Fixed:** typing window with its text stays visible above the ASK box in clean ✓.
- **LD8c Fixed:** DELETE confirmation opens with NO focused (frame 1) in both ✓ (pointer resting on
  DELETE, outside the box's buttons). Clean still shows DELETE (under the modal box) in its hover frame
  while the box is open (orig frame 0).
- **YN1 (new) Yes/No button positions** (ASK box and DELETE confirmation, board 13100 at (113,108)): orig
  YES ink x 217..288, NO x 349..422 (board-relative left edges ≈104 and ≈236); clean YES x 206..277, NO x
  363..434 (≈93 and ≈249) — clean uses the generic two-button "three equal gaps" rule. Not a regression
  (round-6 shots show the same positions in r13). See SC-YN.
- **YN2 (new) ASK box focus:** pointer resting where YES appears (from the END LESSON click): orig YES
  frame 1, NO frame 0; clean YES frame 1 **and** NO frame 1 (both shaded). 03 §9.4: the hovered button
  takes the focus, so No should repaint in frame 0.
- **LW1 (new) line wrap at exactly 49 characters.** Designer lesson "Runtime Test": its first line
  is exactly 49 characters long up to a space. Orig puts all 49 characters on line 1 (ink x 120..511);
  clean moves the last word (3 letters) to line 2. 04 §6.2: small font 49 characters per line, wrap at the
  last space before the limit — the space after character 49 may be past the limit (clean apparently
  requires the trailing space to fit too).

### A.8 Course lesson screen entry (LD9 follow-up) — **new difference**
- **LD9b (new, regression of the LD9 fix):** user `Zed` (Beginner, normal course lesson, INTRO type),
  classroom monitor → lesson screen: orig draws **Start Lesson in frame 1 (red text) from the first
  captured frame** (0.02 s after the click; 0.2-s sampling for 16 s, never changes), pointer at (300,360)
  away from the panel. Clean draws it in frame 0 (blue) for the whole 16 s. Same after END LESSON from the
  pause box (orig red, clean blue). By BEGIN from the designer orig shows frame 0 (A.7, round 6) — so the
  two entry paths differ in orig; clean now uses frame 0 for both. 08 §5.2 says "focus 12031" for both
  the designer path and *normal* = 0; see SC-LD9.
- Key guide line 1 (INTRO lesson, key `j`): orig ink y 141..153, clean 140..152 (1 px higher; line 2
  y 157..169 in both; x identical, blue key x 233..237 / 233..236).
- Lesson pause box: key-guide window blanked behind the box in both ✓ (identical apart from text glyphs).

### A.9 Penguin Crossing win (PG4, PG5) — r14
Auto-typist reading the current iceberg's word (0.12 s/key, 1.0 s pause after each word), one run per
side started by REPLAY at the same instant; 0.2-s capture. Both won (orig 22 words / 136 letters,
clean 24 words / 135 letters).
- **PG4 Fixed:** finished words stay (typed colour) on their icebergs and drift with them in clean ✓.
- **PG5 timing Fixed:** orig: last key ≈46.0, dive frames 46.0–47.0, `pgsucd.flc` first frame at 47.2
  (≈1.2 s after the last key); clean: last key ≈49.5, dive 49.6–50.4, movie 50.6 (≈1.1 s) ✓ — no 3-s
  wait any more.
- **PG5a Still wrong — dive animation:** orig's dive changes every sample (lean → leap → head-first →
  splash; dark-pixel count in (430..639, 0..199) 1988/2002/2032/2257/1894); clean holds **one lean frame**
  for all 5 samples (2275..2292, only water ripple changes) and then cuts to the movie. 06p2 §3.9 step 2:
  2396 (PGPDIVE) plays as a one-shot animation.
- **PG6 (new) end box late:** box after the movie: orig 52.4 (5.2 s after the movie's first frame), clean
  56.6 (6.0 s). `pgsucd.flc` = 81 frames × 67 ms = 5.43 s, so orig shows the box on/just after the last
  frame; clean ≈0.6 s later (same in round 6: 5.4 vs 6.0).
- **PG7 (new) end speed differs strongly:** result text orig "55 WPM", clean "35 WPM" (both 100 %, 0
  errors) for runs of nearly equal length and the same typist rhythm. First key → last key: orig
  5.6 → 46.0 s, clean 5.9 → 49.5 s (relative to REPLAY). With ≈157 characters advanced (letters + spaces),
  clean's 35 WPM corresponds to ≈54 s of timed play (≈ from game start, not from the first key), orig's
  55 WPM to ≈34 s — less than its first-to-last-key span of 40.4 s. 04 §9.1: ms = first keystroke → last
  keystroke minus paused time. So clean seems to start the clock too early, and orig seems to exclude some
  time (possibly the jump phases while typing is disabled) — see SC-PG7. (Round 6 crash-end speed numbers
  29/56 vs 21/35 point the same way.)

### A.10 Far Off Adventures (FO5, FO6, FO7, descent step sequence) — r14
User `Zed` (Beginner: 50 BPM, slack 150). Same input on both sides: 13 correct keys at exactly 0.4-s
intervals sent to both displays in the same loop (t = 0 at the first key), then nothing; 0.25-s capture;
visible balloon top y from the dark-red balloon pixels (±1 px sprite-frame noise).
- **FO5 Fixed:** compass and altimeter visible from screen entry and after START OVER, before the first
  key, in both ✓.
- **Descent clock — Fixed in phase, one wrong keystroke class remains (FOA-S1):**

  | t (s) | 2.6 | 2.85 | 3.85 | 4.6 | 4.85 | 5.6 | 6.6 | 8.6 | 10.6 | 20.86 | 30.86 | 38.86 | 40.36 |
  |---|---|---|---|---|---|---|---|---|---|---|---|---|---|
  | orig | 96 | 100 | 104 | 105 | 108 | 112 | 116 | 124 | 133 | 172 | 212 | 244 | 294 (fallen) |
  | clean | 96 | 100 | 104 | 104 | **100** | 104 | 108 | 116 | 124 | 164 | 204 | 236 | 240 |

  - Both start descending at the warm-up key (8th key, t = 2.8) and then step +4 px once per second on
    the same phase ✓ (no stray climbs or lost steps between keys any more ✓).
  - **FOA-S1:** at the **13th key (t = 4.8)** clean **climbs 4 px** (in-sync step, 104 → 100 at 4.86),
    orig keeps descending (108 at 4.85). Expected per 06p2 §4.5 (pre-fill 14 synthetic keystrokes 1200 ms
    apart, n = 14): period after key 12 = ((4400) + (3600)) / 14 = 571 ms, window for key 13 =
    [t12 + 421, t12 + 721] ms; key 13 comes at t12 + 400 → **early → out of sync** (orig ✓). Clean
    classifies it in sync, so clean's beat period/history differs from the spec after 12 keys. From then
    on both step every second (state change to "no sync" ≈0.7 s after the last key gives the next step
    on both sides ✓), clean 8 px behind orig.
  - Altimeter frame changes follow each side's y (orig at 3.85, 5.85, 7.85, 10.85, 13.86, 16.86, 18.86,
    21.86, …; clean 3.85, 6.86, 9.86, 12.86, 15.86, 18.86, 20.86, …) ✓ consistent.
  - Crash: orig y 240 at 38.36, fallen (294) by 40.36, box 43.86; clean y 240 at 40.36, fallen (292) by
    42.37, box 45.87 — same "first tick after alt < 1" rule and ≈3.5–4 s to the box ✓, 2 s later only
    because of FOA-S1.
- **FO6 Fixed:** after the crash clean's machine falls once and stays at y 292 until the box ✓ (orig 294/296).
- **FO7 Fixed:** 13 wrong keys at 0.45 s: in both the strip (both rows) disappears at t = 5.00 together
  with the start of the fall (y 145 → 247 → 284 at 5.00/5.50/5.75), box at 9.00 in both ✓.
- **FO8 (new) horizontal drift before the first key:** orig's machine wanders horizontally from the
  moment it appears (launch end), before any key: e.g. x ≈241 → ≈280 in 8 s after START OVER, and in
  another run from x ≈110 to off-screen left within 10 s, y unchanged. Clean's machine stays at the same
  x (277, 0.5-s samples over 10 s) until the first key. 06p2 §4.5: the ±2 px jitter runs on every update
  while the normal animation is showing — it does not wait for the flight start.
- **FOP1 (new, W?) FOA pause box focus:** with the pointer resting on RESUME (board 13100, three buttons
  in row A) orig showed START OVER in frame 1 and RESUME frame 0; clean RESUME frame 1. 03 §9.4 says
  pause boxes focus Resume; the lesson pause box showed RESUME focused in both. Possibly Wine.

### A.11 Credits name phase (CR2) — **Fixed**
User `Maximilianus Long` (17 characters) on both sides, quit box YES clicked on both at the same instant,
25-fps lossless capture. Clean skipped by a key (Space) 5.2 s after YES; the original ignored the key
again (also when sent to its window explicitly, **W?**) and was skipped by a mouse click ≈18.5 s after
YES. Times relative to the skip's visible effect (phase start):
- Letters: orig bursts at +0.40, +0.88, +1.40, +1.88 s (3 capture frames per burst); clean +0.40, +0.92,
  +1.40, +1.92 (3 frames per burst) ✓ — no letters on the caption frame any more ✓. Ink x 268..371,
  y 169..186 in both ✓.
- Window closes 6.60 s after the phase start in both ✓. Caption 2637 in clean 3.12 s after YES ✓.
- Clean exit normal; console: only one line "Failed to open VDPAU backend libvdpau_nvidia.so…" (from the
  video stack, harmless).

### A.12 Course lessons 2–3 (LS1) and course resume — user `W`
- **LS1 Fixed:** lesson 2 (drill, identical text both sides) and lesson 3 (random text per side) typed
  from each side's screen at 0.2 s/key: lesson 3 ended on its last character in **both** (no extra space),
  results identical (100 %, 60 WPM, 0 errors, 60 AWPM); History enabled afterwards in both ✓; record's
  recent list holds lesson 3 only in both ✓.
- **RS2 (new) course position after re-login:** after lesson 1 (first session) and again after lessons
  1–3 (second session) the user was switched away (quit box → START AS A DIFFERENT USER) and logged in
  again. **Orig showed lesson 1 (the chapter's INTRO) again both times; clean resumed at the next lesson**
  (lesson 2, then lesson 4). Saved `W.rec` after lessons 1–3 (5771 vs 5770 bytes): CScript chapter[0] = 1
  in both (offset 150), **sub[0] (offset 152) orig 0, clean 3** (after lesson 1: orig 0, clean 1). The
  rest of the differences are the random lesson-3 text and its timings (offsets 202..308, 5463..5769) and
  the recent-list copy's signature ("Mavis100" orig, "Mavis900" clean, offset ≈5508). 04 §8.2 says
  sub += 1 after every completed non-quiz lesson; the original's saved sub did not advance — see SC-SUB.
  (First-session record written at the re-login also differed at offset 32, CUser user-state: orig 3,
  clean 2.)

## B. Round-8 spec batch items

### B.1 Progress menu disabled on designer / VCR / practice — **OK**
Designer screen + wizard (A.7), VCR screen (A.3) and Practice (A.4): Progress item drawn disabled in
both ✓; Settings disabled in both on those screens ✓.

### B.2 Yes/No initial focus — **OK** (DELETE → NO focused; ASK box with the pointer on YES → YES
focused) — but see YN1 (button positions) and YN2 (clean leaves NO in frame 1 as well) in A.7.

### B.3 Hover re-evaluation when a window opens under a still pointer — **partly**
- Key Proficiency opened with the pointer resting where PRINT appears: PRINT in hover frame in both ✓.
- Settings > User opened with the pointer resting where USE DEFAULTS appears: button frame identical,
  but orig also shows the USE DEFAULTS **help text** in the help panel, clean's panel stays empty (A.1).
- Button under a modal box (new, minor, several places): clean keeps the button that opened the box in
  its hover/focus frame while the box is open — registration USE DEFAULTS behind the USE-DEFAULTS box
  (diff (110,422)–(228,443)), designer DELETE behind its confirmation; orig draws them in frame 0.
  Quit dialog: orig draws the menu-bar "Exit" title in its hover colour while the box is open, clean white
  (diff (578,465)–(595,473)).

### B.4 savedQuizSub carry-over in new user records — **Fixed (byte-identical)**
User `Zed` (savedQuizSub[0] = 3) loaded first, then quit box → START AS A DIFFERENT USER → <Create New
User> → one-letter name → USE DEFAULTS → ENTER CLASSROOM, same keys on both sides. Three runs: `Y` (Zed
had played lessons/games before the switch), `W` (Zed additionally single-clicked in the login list
first), `V` (fresh program start, Zed logged in and out with no activity). All three new records are
5433 bytes and **identical** orig vs clean; savedQuizSub[0] = **3**, savedQuizSub[1] = 0 in all of them
(for a one-letter name the field is at file offset 166; the CUser strings shift it by 2 bytes per name
character relative to `Pat.rec`'s 170) ✓.

### B.5 History enable rule / recent list — **Still wrong (record contents)**
- **LS3 Fixed (button):** new user `W`, INTRO lesson 1 typed to the end on both sides (same keys): on
  the next lesson's intro History is disabled in both ✓.
- **RL1 (new) recent list in the saved record (`Zed.rec`, same session on both sides):** orig's record
  after the session still holds **1** recent lesson (the stored quiz). Clean's holds **4**: the course
  INTRO lesson that was started and ended from the pause box (END LESSON), the designer lesson
  "Runtime Test" **twice** (BEGIN → typed → END LESSON → YES, two times), then the stored quiz
  (u16 recentCount at offset 5500: orig 1, clean 4; file 5839 vs 7007 bytes).
  - The designer lesson file has L15 = 1 (offset 0x41) → 04 §9.2 excludes L15 items from the recent
    list; clean's stored copies have L15 = **0** (the L block in the record copy ends `0000`, the file's
    ends `0100`) — clean loses L15 when it loads a custom lesson file, so the item is not excluded.
  - The aborted INTRO lesson (type 0, END LESSON from the pause box) was not added by orig either.
- **RS1 (new) other record differences after the same session** (orig vs clean, all from one start
  record): gameDrift (i16 at offset 150) orig 0, clean **−6**; CStats keyAnalysisCount[0] (offset 204)
  orig 2 (unchanged), clean **4**, and clean's persistent key-proficiency block (offsets 250..~700)
  rewritten — orig did not merge any analysis this session (activities: two aborted designer lessons,
  one aborted INTRO lesson, Keys & Fingers, a Penguin win, FOA crash/error ends, five games started and
  ended from the pause box); totalTypingMs[0] (offset 206) orig +27 736 ms, clean +43 487 ms. Offsets
  2802/2806 (history record reserved fields) orig 0x96, clean 0 (spec: write 0 — fine).

### B.6 L15 in saved custom lessons — **Fixed**
Wizard lesson saved on both sides from the same user text file (D.1): u16 at 0x41 = **1** in both ✓.
Other differences in that file: see D.1.

### B.7 Ergonomics stored ratings at open — **Fixed** (A.6, ER5).


## C. Regression sweep
### C.0 Path covered
Login (Zed) → Settings > User → Progress (3 tabs) → Media Center (VCR disclaimer + VCR screen, Practice,
Keys & Fingers, Ergonomics, Lesson Designer + wizard + designer lessons) → classroom → course lesson →
Game Hall (8 games) → quit box → START AS A DIFFERENT USER → registration of two new users (USE DEFAULTS)
→ placement prompt → BEGINNER TYPIST → INTRO lesson 1 typed to the end → designer wizard with Other
Text… → Speed Test (start, type, pause, END TEST) → Practice (category, item, type, pause, END PRACTICE)
→ quit → credits. **No crash, no hang**; every screen reached on both sides.
- **PR10 (new, minor):** after END PRACTICE the category list returns with orig's list focused (grey
  scroll bar, OPEN frame 0); clean shows OPEN in frame 1 and the orange (unfocused) bar.
- Speed Test: entry panel, typing screen, pause box (RESUME focused in both ✓, Progress/Settings disabled
  ✓) and END TEST → previous screen identical in behaviour; passages random per side (not compared).
- Practice pause box text: same wording; WPM values from a 3-key burst differ (1000 vs 1500, timing
  noise).
- Placement prompt: orig draws TEST TYPING LEVEL with a dark outline in its focused frame (diff
  (138,284)–(308,303)), clean frame 1 without that outline (look only).
- Lesson screen long tour (new user `W`): Start Lesson gets the focus (red) at ≈entry + 14 s in both,
  but **clean drops it after the row (≈5.7 s later)** while orig keeps Start Lesson focused afterwards
  (08 §5.3 "End/abort: … focus 12031") — consistent with LD9b.

### C.1 Game Hall — all 8 games start / pause / end (user Zed)
All eight start from the Hall buttons, pause with Esc and return to the Hall with END GAME in both; no
crash, nothing on the console. Hall screen 0 px diff after every return ✓. Game screens at start match
apart from random content (Road Race / Chameleon backgrounds, words, items) ✓. Road Race pause: pace car
visible behind the box in both ✓ (D item). Penguin and FOA win/crash/error ends: A.9/A.10.
- **GP1 (new) game pause box focus:** for Creature Lab, Check-Out, Road Race, Chameleon, Space Junk,
  Shark Attack and Penguin (Mavis board, three rows) orig opens the pause box with **START OVER** in
  frame 1 and RESUME frame 0 (pointer resting outside the box). Clean focuses **RESUME**. Round-5/6 orig
  shots (Chameleon, Road Race) show the same. The lesson pause box (Esc during a lesson) has RESUME focused
  in both ✓. 03 §9.4 lists "pause boxes (08 §5.8 styles 1–4) → Resume"; the game boxes evidently differ
  — see SC-GP. (FOA's one-row box: START OVER focused in orig too, FOP1.)
- **GP2 (new) typing caret while paused:** Space Junk and Shark Attack: orig draws **no** caret while
  the pause box is open (0 white caret pixels in 6 samples over 1.6 s; before the pause the caret was
  drawn at (300,402)–(307,405) in both); clean keeps the caret drawn (32 px) for the whole pause.


## D. Not covered before

### D.1 Wizard "Other Text…" path (05 §6.6) — user `W`, same 125-byte plain-text file on both sides
(own test sentences, ending CR LF), title left "Untitled", all other pages at defaults, FINISH.
- **File dialog:** orig opens in the user's `Custom` folder with the filter shown as "Text Files (*.txt)";
  clean's dialog opens in the program's working directory (here the build's parent folder) with the
  filter shown as "*.txt". (Dialog look itself **W?**.)
- **Page 1 after picking the file:** orig: label 1109 shows STR 7155 (ink x 93..140, y 153..161), the list
  selection is removed, description 1185 shows the user-text description (one two-line sentence),
  help shows 7502 (pointer on the button). Clean: list selection removed ✓, but label 1109 still shows
  the previous source name ("Common Words") and the description panel still shows the Common Words
  description.
- **Saved file** (`12165140.mcq`, both 24 words): orig 476 bytes, clean 475. Differences:
  - max errors (u16 at offset 0x17): orig **12** (= 123 characters / (100 − 90), truncated), clean **15** (the
    Common-Words default for 30 words) — clean does not recompute page-3 limits from the user text; the
    generated description therefore says 12 vs 15.
  - lesson text: orig keeps the file's line end as one trailing CR (0x0D, byte 468), clean drops it
    (text one character shorter).
  - trailing field 18: orig 0x0018, clean 0x0020 (never read).
  - L15 = 1 in both ✓.
- Designer list after FINISH: orig selects the new lesson in the middle one of three "Untitled" rows
  (list scrolled by one row), clean the last row (LD12, **W?**).

### D.2 Pause re-checks and credits key
- **Road Race pause:** pace car stays visible behind the pause box in both ✓ (C.1).
- **Speed Test pause:** box text, RESUME focus, Progress/Settings disabled and END TEST → previous screen
  identical in behaviour ✓ (C.0).
- **Credits skip by key:** clean skipped on Space 5.2 s after YES ✓ (A.11). The original under Wine
  ignored the key again, also when sent explicitly to its window (no keyboard focus without a window
  manager, **W?**) — still no orig reference for the key path.

## Not done / not observable
- Registration pages 3–6 (Wine radios); progress-tab switching by click (Wine tabs).
- Original credits skip by key (Wine focus) — only mouse skip possible.
- LD6 title-edit hover on real Windows (W?).
- Penguin crash-end timing and Penguin immediate spawn (PG3) not re-timed.
- RS2 root cause (why the original saves sub 0) not investigated in code beyond the serializer (it
  writes the in-memory sub as is).
- Original-side Wine copy changed this round: users `Y`, `W`, `V` created; `Zed` goal 31; custom lesson
  `12165140.mcq` and `Custom/ottest.txt` (test text) added. Clean user folder `/tmp/qe-users-r14` holds the
  same plus copies of Zed/Pat/Maximilianus Long.


