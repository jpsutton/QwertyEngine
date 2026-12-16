# Round 8 test report — QwertyEngine r15 (e2ba71f) vs. original

Suspected spec corrections from this round are being verified against the original and will arrive as spec updates.

Method: clean build r15 (staging head e2ba71f) on Xvfb :78 (`--run-dir` = disc Run folder,
`--user-dir /tmp/qe-users-r15`, seeded with byte copies of the original's current user records `Zed`,
`Pat`, `Maximilianus Long`, `W`, `V`, `Y`, `Test User` and the `Custom` folder), original under Wine on
Xvfb :77, same steps driven side by side, 640×480 client screenshots compared pixel by pixel / by
bounding boxes. Original-side caveats (marked **W?** where they may matter): Wine at 24 bpp, Liberation
fonts substituted for MS fonts, no audio device, AVI playback fails, custom radio/tab buttons ignore
clicks under Wine. Coordinates are 640×480 client coordinates. "orig" = original, "clean" = r15
e2ba71f. Written incrementally; sections not filled were not reached.

---------------------------------------------------------------------------------------------------

## 0. Crashes / console
- **No crash, no hang** in r15 e2ba71f during one long program run (≈2 h: all areas below) ended through the
  quit box YES and the credits (skipped with Space; process exited normally), plus two short runs (one killed by the tester, one ended through the quit box).
- Console (`round8-console.log`): **empty** (0 bytes) for all runs.

## A. Re-test of round-7 "Still wrong" / "New differences" items
User `Zed` (Beginner, goal 31) on both sides unless stated.

### A.1 Penguin Crossing (PG5a, PG6, PG7) — **all Fixed**
Game Hall → Penguin, auto-typist reading each iceberg word (0.11 s/key, ≈1.2 s wait after each word),
both runs started by REPLAY at the same instant, 0.2-s capture. Three runs ended in a crash (typist
misreads) and one in a win on both sides.
- **PG5a Fixed:** after the last key both play the dive as an animation: standing → lean → leap →
  head-first (a new image on every 0.2-s sample, 5 samples) and the movie starts in the next sample.
  Orig: last key ≈60.2, dive 60.2–61.0, movie 61.2; clean: last key ≈54.2, dive 54.2–55.2, movie 55.4.
  In orig the splash was visible right of the iceberg (x ≈520..600); in clean the iceberg was further
  right (penguin x ≈525..605 at the last key) and the dive left the screen at the right edge — consistent
  with the sprite being created at the penguin position, not a defect.
- **PG6 Fixed:** end box 5.2 s (orig: movie 61.2 → box 66.4) vs 5.0 s (clean: 55.4 → 60.4) after the
  movie's first sample, i.e. equal within the 0.2-s sampling.
- **PG7 Fixed (speed rule):** win, 130 letters on both sides (orig 27 words, clean 23 words): orig
  **39 WPM** with first→last key ≈55.3 s, clean **45 WPM** with ≈48.0 s. 39 WPM ⇒ timed ≈39.0–40.0 s,
  45 WPM ⇒ ≈34.7–35.5 s, i.e. ≈0.59 s excluded per jump on **both** sides (orig 26 jumps, clean 22).
  Crash end (same rule): orig 96 letters / 30 WPM, clean 105 letters / 36 WPM ⇒ ≈0.56 vs ≈0.62 s per jump.
  The different WPM values come from the different word counts / iceberg pacing, not from the clock.
- Penguin pause box (Esc, pointer outside the box): START OVER in frame 1 in **both** ✓ (GP1, see A.4);
  box buttons pixel-identical.

### A.2 Far Off Adventures (FOA-S1, descent, crash timing, FO8, FOP1)
User `Zed` (Beginner). Same procedure as round 7: START OVER on both at the same instant, after the launch
13 correct keys at exactly 0.4-s intervals sent to both displays in one loop (t = 0 at the first key,
actual send times 0.015 … 4.815 s), then nothing; 0.25-s capture; balloon top y from the dark outline
pixels (±1 px sprite noise).
- **FOA-S1 Fixed:** the descent is now **identical** on both sides: y 92 until 2.75, 96 at 3.00, 100 at
  4.00, 104 at 5.00, **108 at 5.50** (the 13th key at 4.8 no longer climbs in clean), 112 at 6.50, then
  +4 px per second on the same phase (116 at 7.5, 120 at 8.5, … 184 at 24.5–25.0) in both.
- **Crash timing Fixed:** fall starts at 40.0 (y ≈266) in both, machine down (y ≈297) by 40.75 in both,
  end box at **44.0** in both, same end message (rhythm failure). (Clean's machine drifted left
  of x 240 after 37 s, which made my colour detector unreliable there; no step difference visible in the
  frames.)
- The pirate ship enters from the right at ≈26 s in both ✓.
- **FO8 Fixed (drift before the first key):** both machines now wander horizontally from the launch end.
  Orig (dark-pixel bbox left edge, 0.5-s samples, 10 s): 138 → 205 → 273 → 295 → 239 → 314 → 262 (≈180 px
  range); clean 287 … 321 (≈35 px range). The amplitude is rate-dependent (06p2 §4.5); the original's range
  under Wine was larger than in round 7 (≈40 px / 8 s then) — **W?** (idle-loop rate), no action suggested.
- **FOP1 Fixed:** FOA pause box (Esc, pointer outside the box): START OVER frame 1, RESUME frame 0 in both ✓.

### A.3 Check-Out Time result speed (CO-S1) and item cycle — **Still wrong**
Game Hall → Check-Out Time (forces 10-key), user `Zed`, an OCR typist reading each price from the price
box (fixed 8-px cell font at (483,338)) and typing it + space at 0.1 s/key, waiting ≈0.25 s after the box
appears (detect + confirm). Runs ended normally by the text end on both sides.
- Both texts = **21 prices ≈ 91 characters** (30 × 3 = 90, 04 §16.4 ✓; groups of 2–4 digits, some
  `d.dd` / `0.d` prices in both ✓).
- **Result:** orig **98 %, 386 KPM**, 2 errors (one misread at the end), 377 AKPM; clean **100 %, 669 KPM**,
  0 errors, 669 AKPM, same typist. 386 KPM ⇒ ≈14.1 s timed ≈ 21 × (0.32 s typing + 0.35 s from the box
  appearing to the first key); 669 KPM ⇒ ≈8.2 s ≈ the pure key-to-key typing time (70 digits × 0.1 s ≈ 7.0 s)
  + ≈0.06 s per price. So clean does **not count the time between the price box being shown and the first
  key of the price**: its excluded gap apparently runs to the next keystroke instead of ending when the
  next price box is shown (04 §9.1: "from the keystroke that finishes a price … to the moment the next item
  reaches the scanner and the price box is shown again").
- **CO-S2 (new) item cycle ≈1 s slower in clean.** 0.1-s capture of one cycle (typist finished the price
  at t = 0.59 orig / 0.70 clean): orig — box hidden 0.5, finished item slides to the bag 0.5–0.8, the
  **next item is already on the belt at x ≈580 at 0.7 s** (0.1 s after the last key), travels left
  (≈128 px/s), flash, price box at **3.3 s**. Clean — box hidden 0.6, slide 0.6–0.9, **no item on the belt
  until ≈1.6 s**, item enters at the right edge (left edge x ≈590 at 1.7 s, ≈117 px/s), price box at **5.0 s**.
  Over whole runs, last key of a price → next price read: orig 2.85–3.32 s (mean ≈3.1), clean 3.96–4.48 s
  (mean ≈4.2). 06p1 §4.2 step 1: the next item spawns right after each finished word.
- Pause box (Esc): START OVER frame 1 in both ✓ (GP1); price box hidden behind the box in both ✓.
- **W? note:** after START OVER from the one-row pause box (board 13100, used after a REPLAY) the original
  under Wine accepted no keys until the price box was clicked (focus); clean not affected.

### A.4 Game pause boxes (GP1, GP2) — **Fixed**
- **GP1 Fixed:** Esc with the pointer outside the box: Creature Lab, Road Race, Chameleon, Space Junk,
  Shark Attack, Penguin (three-row box) and Far Off Adventures, Check-Out Time — START OVER frame 1,
  RESUME frame 0 in **both** ✓. END GAME → Hall 0 px diff after every game ✓.
- **GP2 Fixed:** caret sampled every 0.15 s for 2 s before and 2 s during the pause (Shark Attack: 8×4 at
  (300,402); Space Junk: 8×1 at (286,403)): visible before the pause with the same blink (≈0.45–0.6 s on /
  0.6 s off) in both ✓, **0** caret pixels while paused in both ✓.
- Minor (**W?**): one-row pause box (board 13100, after a REPLAY in Check-Out Time) opened with the pointer
  resting on END GAME: orig START OVER frame 1 / END GAME frame 0; clean END GAME frame 1 (hover).
  The original under Wine often does not re-evaluate hover for a window opening under a still pointer.

### A.5 Lesson Designer, wizard page 1, designer lesson
- **LD-L Fixed:** designer list 1175 white area y 152..**329** in both ✓ (178 px). Minor: the selection bar of
  the first row is y 152..165 (14 rows) in orig, 152..164 (13 rows) in clean (same 1-px difference as the
  practice list in round 7).
- **LD-F2 Fixed:** after the wizard's CANCEL the designer screen is identical in both (CREATE same frame) ✓.
- **LD6 help following the pointer — Fixed, one new difference (LD6b):** pointer moved in 6-px steps onto each
  control, 1 s wait, dark-ink bbox in the help panel:

  | pointer on | orig | clean |
  |---|---|---|
  | (at open) | STR 41225, x 104..269, y 337..345 | **empty** |
  | title edit | unchanged (41225) | unchanged (empty) |
  | Standard radio | unchanged **W?** (radios ignore the pointer under Wine) | x 105..351, y 337..348 (round-7 orig: to x 357) |
  | Speed Test radio | unchanged **W?** | x 105..458, one line |
  | Dictation radio | unchanged **W?** | two lines to x 522 / y 362 (round-7 orig: x 531 / y 362) |
  | Transcription radio | unchanged **W?** | two lines to x 500 / y 362 |
  | list 1192 | x 104..345, y 337..348 | x 105..340 ✓ |
  | OTHER TEXT… | two lines x 104..507, y 337..359 | x 105..498, y 337..359 ✓ |
  | empty page / NEXT / description | blank | blank ✓ |
  | title edit again | blank (unchanged) | blank ✓ |
  | Standard again | unchanged **W?** | x 105..351 |

  **LD6b:** the wizard was opened by clicking CREATE, so the pointer rests at (540,140), which lies on the
  description panel 1185 of page 1. Orig shows STR 41225 and keeps it (also 1.6 s later, pointer still);
  clean shows an **empty** panel from the first frame. 05 §6.6: page init shows 41225; the text changes only
  when the pointer *moves* onto a control. Clean apparently re-evaluates the hovered control when the
  wizard opens (description → blank).
- **LW1 Fixed:** "Runtime Test" line 1 (exactly 49 characters up to a space) now keeps all 49 characters
  on line 1 in clean, as orig ✓.
- **LD13d Fixed:** same first key on both sides (sent at the same instant): countdown changes at key + 0.1
  (first value) and key + 1.1 s (first decrement) in both; afterwards orig changes at x.10, clean at x.20
  (≤0.1 s, the 0.1-s sampling) with identical images at every step ✓ (no whole-second lag any more).
- **YN1 / YN2 Fixed:** ASK box after END LESSON (pointer resting on where YES appears): YES button x 217..288,
  NO from x 350 in both (clean round 7: 206 / 363) ✓; YES frame 1 and NO frame 0 in both ✓; box buttons
  pixel-identical (only text glyphs differ).
- **LD9c (new) Start Lesson focus after BEGIN:** three entries into "Runtime Test" (BEGIN with the pointer
  resting on BEGIN; BEGIN then pointer moved away; double-click on the list row), sampled every 0.25 s: orig
  shows Start Lesson in **frame 1 (red) from 0.25 s on** every time; clean frame 0 (blue) for 5–8 s every
  time. (These were not the first lesson-screen entries of the run, so no tour ran.) The round-7 "frame 0"
  observation for this path was probably taken during the long tour of the first lesson-screen visit — see
  A.8 and SC-LD9.
- **LD11 nearly Fixed:** wizard list 1192: selection bar x 88..260 from y 175 (orig) / 176 (clean, at x 200) to
  y 188 in both; the 5th row is clipped at y **235** in orig and **236** in clean (round 7: 241) — one pixel row
  too many. White area to y 251 in both ✓.
- **Other Text… path (SC-OT) — Fixed except the pointer warp.** Same 125-byte text file on both sides:
  - Open dialog starts in the user's `Custom` folder and shows the filter "Text Files (*.txt)" in both ✓
    (dialog look **W?**).
  - After the pick: label 1109 = STR 7155, list selection removed, description = STR 41224, help 7502 in
    both ✓.
  - **OT-P (minor):** orig moves the mouse pointer back onto OTHER TEXT… after the pick (pointer read back at
    client (145,271)); clean leaves it where the file was double-clicked (05 §6.6 "the mouse pointer is put back
    on the Other Text... button"). Consequence: after moving the pointer out of the wizard, orig keeps 7502,
    clean shows an empty help panel.
  - Page 3: Number of Errors = **12** in both ✓ (recomputed from the user text).
  - FINISH → saved file `12161942.mcq`, **476 bytes in both and byte-identical** except offset 475 (trailing
    field 0x18 orig / 0x20 clean, never read) ✓ — trailing CR kept, max errors 12, L15 = 1.
- **WZ-N (new, minor) NEXT frame after a page change:** pages 2, 3, 4 reached by clicking NEXT (pointer resting
  on NEXT): orig draws NEXT in frame 1 (diff (352,413)–(424,434), ≈1050 px), clean frame 0.

### A.6 Practice area (PR8, PR10) and Delete confirmation
- **PR8 Fixed:** practice list white area y 107..**230** in both, frame stripe from y 231 in both ✓. Minor
  (unchanged): selection bar of the first row at x 300 is y 107..119 in orig, 108..120 in clean.
- **PR10 Fixed:** after END PRACTICE the item list returns identical in both (only list glyphs differ) ✓.
- **PR-C (new) caret while the practice pause box is open:** sampled every 0.15 s for 2 s — orig **0** caret
  pixels (no caret), clean blinks a 8×4 caret at (195..202, 55..58) (32 px in 6 of 14 samples). Same rule as
  GP2 (caret only while the typing window has the focus; hidden while a pause box is open).
- Practice pause box text: same wording, buttons pixel-identical; WPM after a 9-key burst 45 (orig) vs 50
  (clean) — timing noise of the key sender, not evaluated.
- **LD8c / button under modal box Fixed:** DELETE confirmation (pointer resting on DELETE) identical in both,
  DELETE behind the box in the same frame ✓; after NO the designer screen identical except list text/scroll
  (LD12, **W?**) ✓.

### A.7 Progress window (PG-S3, PG-S4, Over Time, Key Proficiency) — same record, goal 31, AWPM 22
Opened through the Progress menu items (Summary / Progress Over Time / Key Proficiency).
- **PG-S3 Fixed:** Summary scale 0..30 **step 5** in both: 7 labels (ink rows 151–158 … 243–250) and ticks at
  y 155, 170, 186, 201, 217, 232, 247 in both ✓.
- **PG-S4 Fixed:** PRINT frame 0 at Summary entry in both ✓ (no button diff).
- **Over Time:** no zero tick left of the axis in either ✓; slot ticks below the baseline at x 224, 286, 348,
  410, **472** in both ✓ (round-7 (a), (b) Fixed). Remaining:
  - **OT-0 (new, regression):** the Y-axis label **"0" is missing in clean** — orig 7 labels 0..36 (ink rows
    133–140 … 220–227, x 175..185), clean 6 labels 6..36 (rows 133–140 … 206–213, nothing at 220–227).
    Round 7 clean had the 0 label.
  - Labels are 1 px further left in clean (ink x 174..184 vs 175..185).
  - Slot label "1": orig ink x 223..227, clean x 221..225 (y 232..239, both solid black now) — still 2 px left.
- **Key Proficiency Fixed:** left SHIFT frame 0 at entry in both ✓; key colours identical ✓.
- **Print paths (clean only):** PRINT on Over Time → save dialog "*.pdf" (default name Progress.pdf, opens in
  the process working directory) → 1-page PDF titled "Progress Over Time Graph", an image of the tab (PRINT
  drawn in its hover frame because the pointer was on it). PRINT CERTIFICATE on Summary → PDF titled "MAVIS
  CERTIFICATE", letter portrait, certificate 502 stretched to the page, name "Zed" centred in its field,
  accuracy 99%, speed 22, date "December 16, 2026" at the spec positions ✓ (05 §7.6/§7.7). The original
  (Wine) opens its printer dialog (not printed).
- **MN1 (new) Progress sub-menu closing:** after a click on the Progress menu title, warping the pointer onto
  the classroom whiteboard (250,200) or the upper wall (450,60): orig keeps the sub-menu open (03 §menu
  "Closing / hover hand-over": non-button sprite → nothing changes), clean closes it at once. (The wall case
  should close per the spec text; the original did not — **W?**.)
- **MB-F (new, minor):** on the Practice screen a click on the disabled Progress menu title takes the focus
  from the item list in clean (scroll bar switches to the unfocused orange art); orig keeps the list focused
  (grey art).

### A.8 Start Lesson focus per entry path and during the lesson-screen tour (LD9b/LD9c) — 0.25-s sampling of the red Start text
| Entry | orig | clean |
|---|---|---|
| classroom monitor, user Zed, no tour (2nd visit) | frame 1 from 0.25 s for 14 s | frame 1 ✓ |
| designer BEGIN / list double-click (3 runs, no tour) | **frame 1 from 0.25 s** | frame 0 (LD9c, A.5) |
| placement prompt BEGINNER TYPIST (new user `U`, long tour) | **frame 1 at 0.25–2.0 s** | frame 1 at entry ✓ |
| END LESSON from the lesson pause box (Zed, 2 runs, pointer resting on / moved away from the button) | **frame 0** for 4 s | frame 1 |
| END TEST (speed test) → back to the lesson screen | frame 1 | frame 1 ✓ |
| INTRO lesson finished → auto-advance to the drill | frame 1 | frame 1 ✓ |

(The END LESSON result contradicts round 7, where orig showed frame 1 after END LESSON; both rounds were
under Wine — **W?**; see SC-LD9.)
- **LT1 (new) tour rows do not take the focus from Start in clean.** Long tour (new user `U` after BEGINNER
  TYPIST, and again for `U` after re-login; also the first lesson-screen visit of `Zed`): row timing identical
  in both (Custom 2.25–6.0 s, Repeat Audio 6.25–13.5, History 13.75–17.5, ◄ 17.75–21.5, ► 21.5–25.25, Start
  from 25.5 s) ✓. But orig shows **only the row's control** focused — Start drops to frame 0 at 2.25 s
  and returns to frame 1 at 25.5 s — while clean keeps Start in frame 1 for the whole tour, so two panel
  buttons are drawn focused at once (e.g. Custom Lesson and Start Lesson both red at 3 s). 08 §5.3: the row's
  control gets the keyboard focus (focused frame = highlight).

### A.9 User record after a session (RL1, RS1, key analysis, gameDrift, RS2)
Both programs started from byte-identical records; same activities on both sides (games incl. Penguin win,
FOA crash ends, Check-Out Time runs, five games ended from the pause box, three aborted designer lessons,
Other-Text wizard lesson, practice, two aborted course INTRO lessons, aborted speed test), then quit box →
START AS A DIFFERENT USER.
- `Zed.rec` 5839 bytes in both; **only 8 bytes differ**:
  - **RL1 Fixed:** recentCount (offset 5500) = 1 in both ✓ (aborted INTRO / designer lessons not pushed).
  - **Key analysis Fixed:** keyAnalysisCount[0] (offset 204) = 2 in both, key block unchanged in both ✓.
  - **gameDrift Fixed:** −2 in both ✓.
  - totalTypingMs[0] (offset 206): orig +107 839 ms, clean +108 223 ms (difference 0.4 s over the session) ✓.
  - totalTypingMs[1] (offset 2837, 10-key): orig 169 194 ms, clean 39 587 ms — Check-Out Time time is booked to
    mode 1 in both ✓; the amounts differ only because the original ran several extra Check-Out replays.
  - Offsets 2802/2806 (history reserved fields): orig 0x96, clean 0 (spec: write 0 — fine).
  - **RS3 (new) offset 174 = CScript chapter[1] (10-key chapter):** orig **0** (unchanged from the start
    record), clean **1**. The only 10-key activity was Check-Out Time (Game Hall, forces 10-key mode while it
    runs). Clean apparently initialises/advances the 10-key course position when the game switches the mode;
    the original leaves the stored chapter[1] untouched.
- **New user `U`** (created after Zed, USE DEFAULTS): record after creation byte-identical (5433 bytes) ✓.
  INTRO lesson 1 typed to the end on both (20 identical keys via the key guide) → drill lesson 2 shown in both
  ✓ → START AS A DIFFERENT USER → `U.rec` 5433 bytes, **sub[0] (offset 152) = 0 in both** ✓, chapter[0] = 1,
  gameDrift −1 in both. Only difference: **offset 32 (CUser user state) orig 3, clean 2** (same as round 7).
  05 §3.2: 2 = created with defaults this session, 3 = loaded from disk — the original writes 3 for a user
  created in this session once a lesson has been played (see SC-US).
- **RS2 Fixed:** re-login `U` → classroom → lesson screen shows the chapter's INTRO lesson (lesson 1) in **both**
  ✓ (the long tour played again in both).

### A.10 Other round-7 leftovers
- **VCR disclaimer line pitch Fixed:** clean line tops 155, 171, 187, 219, 235, 251, 267, 283, 299 (pitch 16 ✓)
  vs orig 156, 172, 188, 220, …, 300 — the whole block is still **1 px higher** in clean (ink y 155..308 vs
  156..309). Box body colour / caption bar **W?** as before. Cancel → Media Center 0 px diff ✓.
- **Settings > User (A.1 of round 7) — unchanged:** opened with the pointer resting where USE DEFAULTS appears:
  button frames identical, but orig shows the USE DEFAULTS help (ink x 107..482, y 364..375) and clean's help
  panel is empty; clean draws a caret after "31" in the goal edit at open (orig none).
- **Button under a modal box — partly Fixed:** designer DELETE behind its confirmation now frame 0 in both ✓;
  registration USE DEFAULTS behind the USE-DEFAULTS box still frame 1 in clean (diff (110,422)–(228,443)).
  Quit box: orig draws the menu-bar "Exit" title in its hover colour while the box is open, clean white
  (diff (578,465)–(595,473)) — unchanged.
- **Key guide line 1** (INTRO lesson, key `j`): orig ink rows 141..153, clean 140..151 (1 px higher, 1 px
  shorter); line 2 rows 157..169 in both ✓.
- **Login list scroll thumb** (8 entries, top position): orig thumb rows 161..170, clean 159..168 (2 px higher);
  also present in the round-7 shots.
- ER6 / ER7 (ergonomics) **not re-tested**: the Media Center ergonomics button (hover label shown) did not open
  the window on **either** side this session (several clicks on opaque parts of the button, no console
  output) — cause unknown.

## B. Regression sweep
Path: login (Zed) → classroom → course lesson (long tour, INTRO start/abort ×2) → Game Hall (all 8 games:
start, pause, END GAME; Penguin ×4, FOA ×3, Check-Out ×several runs to the end) → Media Center → Lesson
Designer (wizard incl. Other Text…, FINISH, BEGIN ×5, ASK box, DELETE/NO) → Practice (category, item, typing,
pause, END PRACTICE) → Progress (3 tabs via the menu, PRINT / PRINT CERTIFICATE on clean) → Settings > User →
VCR disclaimer → Speed Test (start, type, pause, END TEST) → quit box → START AS A DIFFERENT USER →
registration of `U` (USE DEFAULTS) → placement prompt → INTRO lesson → logout/login → 10-key user `V`
lessons 1–3 → `Zed` dictation lesson → Help > Finger Positions (Shift+P) → quit → credits. **Every screen
reached on both sides; no crash.**
- Screens with 0 px difference: login, Media Center, Game Hall after every game, VCR cancel → Media Center,
  Keys & Fingers entry; credits sequence (0–3 px over 11 s).
- Credits: both start in the same 0.5-s sample after YES and stay pixel-identical ✓.
- New-user record (`U`) byte-identical after creation ✓ (savedQuizSub carry-over still identical).
- Penguin / FOA / Check-Out / pause boxes / designer / practice / progress / records: see A.
- **Ergonomics:** the Media Center ergonomics button showed its hover label but did not open the window on
  either side (also after a fresh program start, several clicks) — not compared this round.

## C. Not covered before

### C.1 10-key course lessons (user `V`, typing mode set to 10-key in the record on both sides)
`V.rec` patched identically on both sides (CSettings typing mode, offset 75: 0 → 1), then login `V` →
classroom → placement prompt (10-key chapter 0) → BEGINNER TYPIST, keys sent from the on-screen key guide
(green keypad key → KP_x keysym), 0.8 s/key.
- Classroom whiteboard, placement prompt, lesson screen with the keypad view and the KPM monitor at the
  right: identical apart from text glyphs ✓.
- Lesson 1 (INTRO, keys 4 5 6): 17 identical prompts on both sides, auto-advance to lesson 2 in both ✓.
- Lesson 2 (drill): identical text (one line, 37 keys) on both ✓, auto-advance to lesson 3 ✓.
- Lesson 3 (scored): the generated text was **identical** on both sides (two lines, 56 keys) ✓. Results:
  orig 100 %, **70 KPM**, 0 errors, 70 AKPM; clean 100 %, **67 KPM**, 0 errors, 67 AKPM (the two key senders
  ran independently, ≈5 % pace difference — not a finding). Openers differ (random choice between the two
  rating-2 openers, 04 §9.3) ✓. Result icon in the right panel in both ✓; History enabled afterwards in both ✓.
- Check-Out Time in 10-key: see A.3.

### C.3 Dictation lesson (the designer's shipped dictation sample lesson, user `Zed`, first lesson-screen visit after re-login → long tour)
No audio on the original (**W?** for everything voice-timed).
- BEGIN → description, tour Custom row at 4 s: Custom frame 1 and Start frame 0 in both ✓ (clean's LD9c
  frame-0 entry makes this match).
- Start pressed during the Custom tour row (aborts the tour): both show STR 53 in the Mavis panel ✓. Differences:
  orig draws Custom Lesson **disabled** (frame 3) and the guide hands at rest on the keyboard; clean keeps Custom
  Lesson in **frame 1** (focused, enabled — so Custom and Start are both red) and shows **no guide hands**.
- Second Start (dictation running): orig shows **Repeat Audio** (enabled, frame 0) in the shared slot 2; clean
  shows **Start Over** there (08 §5.2: dictation → 1164 hidden, Repeat Audio takes the shared slot).
  Hands: orig at rest (no key-cap highlight) at the start; clean shows the pose for the first hidden character
  (Shift + `D` highlighted), i.e. it reveals the dictated text before the first key. After the first keys both
  show the pose for the next character.
- **Ctrl+R** pressed before any other key: orig shows the countdown **59:59 at once** (the Ctrl+R keystroke
  starts the lesson clock: 18 s later, after typing the first four characters of the dictated text, orig showed 59:41 and **2 WPM**); clean ignores Ctrl+R
  for the clock (59:58 and 37 WPM after the same four keys). Possibly a quirk of the original's key handling
  (Ctrl+R arrives as character 0x12); 04 §5.5 only says Ctrl+R replays the current cue.
- Lesson pause box during dictation: clean blinks the caret after the typed text, orig none (same as PR-C).
- END LESSON → ASK → YES → designer, "Runtime Test" selected in both ✓.

### C.2 Printing (clean only): see A.7 — Progress tab export and certificate PDF work as specified.

## Not done / not observable
- Ergonomics window (ER6, ER7): could not be opened on either side this session (see B).
- Registration pages 3–6 and progress-tab clicks (Wine radio/tab controls); original credits skip by key (Wine
  focus) — unchanged limitations.
- Dictation audio / Ctrl+R replay sound (no audio device under Wine).
- Original-side Wine copy changed this round: new user `U`; `V.rec` patched to 10-key mode (CSettings offset
  75 = 1) and played lessons 1–3 in 10-key; custom lesson `12161942.mcq` (Other Text) added; Zed's record
  updated by the session. Clean user folder `/tmp/qe-users-r15` holds the same users.
