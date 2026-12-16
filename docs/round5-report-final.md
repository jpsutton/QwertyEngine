# Round 5 test report — QwertyEngine r8 (f52efc6) vs. original

FINAL REPORT (supersedes round5-report-partial.md). Suspected spec corrections are being verified and will arrive as spec updates.

Method: clean build on Xvfb :78 (`--run-dir` = disc Run folder, fresh `--user-dir`), original under
Wine on Xvfb :77, same steps driven side by side, 640×480 client screenshots compared pixel by pixel /
by bounding boxes. Original-side caveats (marked **W?** where they may matter): Wine at 24 bpp,
Liberation fonts substituted for MS fonts, no audio device, AVI playback fails, custom radio/tab
buttons ignore clicks under Wine. Coordinates are 640×480 client coordinates. "orig" = original,
"clean" = this build. Written incrementally; sections not filled were not reached.

---------------------------------------------------------------------------------------------------

## 0. Crashes / console
- **X1 CRASH, blocking — r8 f52efc6 (3/3) and r9 d7e7a5c (1/1): first keystroke in the registration name edit.** Login →
  `<Create New User>` → ENTER CLASSROOM → NEXT (name page, edit shows the placeholder) → press any
  letter key (with or without clicking into the edit first) → SIGSEGV, process gone, nothing on the
  console. gdb (clean symbols):
  `#0` varies between runs (`0x0000555555dce1c0 in ???` = jump to a non-code address; another run
  `QRasterPaintEngine::drawTextItem`, i.e. a call through a garbage function pointer) ←
  `#1 std::_Function_handler<void (), qe::(anonymous namespace)::showPage(std::shared_ptr<qe::(anonymous namespace)::State> const&)::{lambda()#1}>::_M_invoke` ←
  `#2 qe::EditBox::keyPress(QKeyEvent*)` ← `#3 qe::GraphicDialog::keyPress(QKeyEvent*)` ← `QWidget::event`.
  Looks like the edit's change callback installed by showPage refers to a destroyed/moved state or
  std::function. r9 backtrace identical (`#0 0x00005555559eb110 in ???` ← showPage lambda ← `EditBox::keyPress` ←
  `GraphicDialog::keyPress`). Consequence: **no new user can be created in r8 or r9.** For the rest of this round the
  clean user folder was seeded with a copy of the original's own user record (`Zed.rec` from the Wine
  copy), so both sides ran with the same user data.
  **Fixed in r10 2aa7606** (see A.11).
- No other crash in r8–r11. Console (`round5-console.log`): only gdb thread noise, one
  `Failed to open VDPAU backend libvdpau_nvidia.so …` line (media back-end probing), and "No stack."
  after the normal exit through the credits (r11).
- Build sequence this round: r8 f52efc6 (A.1), r9 d7e7a5c (A.2–A.10, B.1, B.2, A.8), r10 2aa7606
  (A.11, A.12, B.3, B.4), r11 e23cd1f (A.13–A.15, B.5). Each finding is labelled with the build it was
  observed on; "Fixed (rN)" means verified on that build.

## A. Re-test of round-4 findings

Builds: areas A.1 (Creature Lab) tested on **r8 (f52efc6)**; everything after that on **r9 (d7e7a5c)**
(lead's instruction mid-round). Each finding is labelled with its build.

### A.1 Creature Lab (06p2 §5) — r8 f52efc6
Played with an OCR auto-typist (0.15 s/key, always the first readable strand), same user record on
both sides; full runs to the end on both sides (orig 1 success + 1 too-many-errors run, clean 3
success runs + 1 too-many-errors run).
- **CL1 word completion — Fixed (r8).** Typing the last letter removes the strand at once, the
  replacement takes its place, votes/round progress advance; runs reach the end (outcome 5). Orig run:
  15 words (N = 3); clean runs needed 15–20 words (texts differ per run, N not comparable).
- **CL2 round capsules at start — Fixed (r8).** At entry only round 0's capsule (bottom) is drawn in
  both; per round the swirl segment takes the winner colour and the next capsule climbs one slot, same
  look in both through rounds 1–5.
- **CL3 time gauge 1100 — Still wrong (r8), now one frame ahead.** Orig at entry shows the *empty*
  tube look (no fluid, no cyan box) until the first keystroke; then the fluid-filled tube with the cyan
  box at the bottom, the box climbing over time. Clean shows the fluid-filled tube with the box at the
  bottom already at entry, and at equal progress (after word 5 / 10, same typing rate) its box is one
  step higher than orig's. Looks like clean starts on the second frame (or advances once at entry);
  06p2 §5.2 says frame 0 until the first non-space key.
- **CL4 Strands not removed at the end (r8).** Success: orig hides all remaining strands and their
  words when the run ends; the dish is empty while `DNASUCD.FLC` and the assembled creature play and
  behind the end box. Clean keeps the 4–5 remaining strands (still animating) and their words drawn,
  in front of/behind the creature parts and behind the box. Fail (too many errors): orig dish empty after
  `DNAfail.flc` and behind the box; clean keeps strands + words and leaves parts of the fail movie's
  last frame (grey blob areas) visible behind the box.
- **CL5 Delay creature → end box (r8).** Orig: creature parts stop changing 4.2 s after the run end and
  the box appears 7.9 s after that (spec "8 s after it finishes" ✓). Clean: creature finished ≈4.1 s
  after the burst start and the box appeared ≈4.5 s later (0.2-s sampling) — about half the wait.
- Success sequence order in clean: `DNASUCD.FLC` (sphere frames seen), then the creature built from
  parts in the dish, then the box ✓. In both runs the auto-typist produced the same pure-fish-looking
  creature, so part positions were compared only visually (same placement).
- **CL6 Swirl indicators at the end (r8, low confidence).** After the success movie orig's swirl column
  (x 507) shows the uncoloured (frame 0) look for all five rounds and the capsule tube is empty; clean
  keeps the five winner colours in the swirl. Not in 06p2 §5.6; may come from the movie's last frame
  — see spec note SC-CL.
- End box board: first game from the hall → Mavis board; after REPLAY → default board 13100 in both ✓.
- **Re-check on r9 d7e7a5c** (one more full success run each side): CL1/CL2 still fixed; **CL3 still
  wrong** (entry gauge diff identical, 2263 px in (593,45)–(614,232)); **CL4 still wrong** (strands +
  words stay visible through `DNASUCD.FLC`, creature and box); **CL5 still wrong**: clean movie start
  14.05 s → creature parts last change 19.91 s → box 24.52 s (4.6 s after the creature); orig second
  run: creature last change 59.04 s → box 67.37 s (8.3 s; first run 7.9 s).

### A.2 Chameleon Picnic (06p1 §3) — r9 d7e7a5c
Auto-typist reading the placards (one key per placard change), two full wins each side, one
too-many-errors run each side (after REPLAY).
- **CH1 parade drift — Fixed (r9).** 4 correct keys 0.12 s apart: tile 0 at x 351 for one sample,
  back at x 324 within ≈0.45 s, stays at 324 (both). Minor: clean shows intermediate placard states
  (2 chars consumed at 0.45 s, 4 at 0.67 s); orig consumed all four in one visible update.
- **CH2 win box text — Fixed (r9).** Standard result text shown; box geometry identical to orig
  (diff only in the text digits and portrait). Board: first game Mavis board, after REPLAY default ✓.
- **CH4 parade on failure — Fixed (r9).** Too-many-errors box: frozen bugs + placards visible behind
  the box at x ≈300..640, y 350..397 in both ✓.
- **CH5 Win: box delay (r9, timing now measured on orig).** Burst sampling 0.1 s, t = 0 at burst start:
  orig last key 1.66, win anims start 1.75, flower frame changes 2.38 / 3.00 / 3.73, box 5.64 →
  **box 1.9 s after the last flower frame appears**. Clean: last key 1.09, win anims 1.13, flower
  changes 1.81 / 2.50 / 3.17 / 3.84, box 7.70 → **3.9 s after the last flower frame** (≈2 s late).
  Interpretation: the 2-s wait (06p1 §3.4) should start when the last flower's final frame is shown,
  not one or more frame periods later.
- **CH6 Last placard on the winning key (r9, minor).** Orig keeps the last placard tile visible until
  the tongue reaches it (tile still on screen 0.09 s after the key with the tongue extended to it,
  gone on the next sample); the bugs are hidden at once. Clean removes bugs and the last tile at the
  key, before the tongue starts (06p1 §3.2/§3.4: placards refreshed at the tongue's middle frame).
  (Orig also flashed the bug parade with blank placard tiles for ≈0.2 s right after the tongue's
  catch — transient, possibly a Wine redraw artefact **W?**.)

### A.3 Check-Out Time (06p1 §4) — r9 d7e7a5c
- **CO1 price text — Fixed (r9).** First price (3 digits) ink x 483/484..505, y 338..346 in both, same
  font, left-aligned ✓.
- **CO1b caret — Still wrong (r9).** Orig: 8 px wide at x 483..490 under the first typed cell,
  **blinking** — on-phase solid rows y 367..370, off-phase only rows 366 and 370 (alternating every
  ≈0.3 s in 0.1-s samples; the two-line off-phase may be a Wine XOR artefact **W?**). Clean: solid
  8×4 at y 366..369 (1 px higher), never changes over 12 samples (no blink).
- **CO2 first-item countdown — Fixed (r9).** First price box still open after 25 s without typing in
  both. Later items (after typing) close after ≈5 s idle in both (orig 5.9/5.1 s, clean 5.1/4.5 s,
  0.27-s sampling) ✓.
- **CO3 screen behind the fail box — Fixed (r9).** After `grocfail.smk` both show the box over the
  movie's last frame (no game scene, no title/menu bar); diff only text wrap (**W?** font) + portrait.
- **CO4 board — consistent (r9).** In this round orig's first-game fail box (after `grocfail.smk`,
  game entered from the hall) was on the **Mavis board** with portrait, and clean too ✓. (Round 4
  saw the default board on orig in that situation; the game in round 4 may not have been the first
  one after entering the hall.)
- Idle fail: clean box 49 s after the measurement start, orig 64 s (different item timing/word
  lengths; not compared further).

### A.4 Road Race (06p1 §5) — r9 d7e7a5c
- **RR1 caret before the first key — Fixed (r9).** 8×4 white at x 300..307, y 337..340 in both.
- **RR2 speed gauge before the first key — Fixed (r9).** Not drawn in either (diff 10 px only).
- **RR3 countdown — Partly fixed (r9).** Now displayed, ticking 1 Hz ✓, at the right place. Remaining:
  (a) clean shows and runs it **from screen entry** (e.g. "02:55" 6 s after entry with no key typed;
  clean then stayed ≈26 s lower than orig over the same typing period, and one clean game expired
  ("time has expired" box) while the player had typed little). Orig shows **nothing** until the first
  key, then starts at the full limit (02:56 2.5 s after the first key). 06p1 §1.5: the first keystroke
  starts the clock. (b) Look: orig draws the digits directly on the dashboard colour (8,0,8) with no
  box (ink x 279..312, y 423..432, bold white **W?** font); clean fills a (0,0,0) rectangle
  (278,420)–(317,433) behind thinner digits (ink x 282..312, y 422..430). (8,0,8) is presumably
  palette 0xEB → clean's background colour should be that entry, not black.
  (c) At game end: success → both keep the countdown visible behind the box; fail/time-out → orig
  hides it (blank behind the box), clean keeps showing it.
- **RR4 splat frame — Fixed (r9).** Squashed-bug frames in both.
- **RR5 scenery at the end — Partly fixed (r9).** Road lines and mirror stop ✓, but the speed-limit
  sign 2459 keeps re-appearing behind/next to the result box in clean (visible at x 534..575,
  y 165..249 for ≈0.3 s every ≈4.2 s, 0.25-s sampling, three times in 10 s). Orig: no motion at all.
- **RR6 pace car while paused — clean now differs from orig (r9).** With the pace car visible in front
  (right part at x 528..600, y 100..220 outside the box), orig **keeps it drawn** during pause (no
  change in 5 s apart from the frozen mirror); clean hides it. Round 4's "orig hides it" was observed
  with the car out of view; see spec correction SC-RR6.
- **RR7 Fail/time-out screen behind the box (r9).** Both play the fail movie (start ≈9 s after the
  first of 88 wrong keys at 0.08 s; same timing ±0.3 s) ✓. Afterwards orig leaves the movie's last frame
  (dust cloud over the windshield) behind the box with a few splats in front; clean redraws the plain
  game scene (road, sky) with all splats and the countdown. Same class as CO3/SH3 (held movie frame).
- Success: both play `REWARD.FLC` and show the result text box (default board after REPLAY) ✓.

### A.5 Space Junk (06p1 §6) — r9 d7e7a5c
- **SJ1 junk speed — Fixed (r9).** Idle after one key, health-meter hits: orig 5.1, 12.3, 20.8, 29.6,
  38.1, 46.2, 53.0, 60.2, 67.0 s; clean 5.3, 14.1, 23.2, 30.2, 37.6, 46.4, 55.1, 64.2 s (0.33-s
  sampling) — same first hit and same 7–9 s cadence.
- **SJ2 typing box at the end — Fixed (r9).** End screens differ only in the text/portrait (3707 px).
- **SJ3 caret — Fixed (r9).** 8×1 at x 286..293, y 403 before the first key, blinking in both.

### A.6 Shark Attack (06p1 §7) — r9 d7e7a5c
- **SH1 caret — Fixed (r9).** 8×4 at x 300..307, y 402..405 before the first key in both.
- **SH2 countdown — Partly fixed (r9).** Displayed and ticking, but (a) as RR3: clean shows/runs it
  from screen entry ("02:54" before any key); orig shows nothing until the first key, then 03:04 →
  counting down. (b) Colours/look: orig digits palette green (23,154,33) on (8,0,8), no box, ink x
  306..340, y 29..38 (bold **W?**); clean bright anti-aliased (0,255,0) digits, ink x 309..338,
  y 28..36, on a black (0,0,0) rectangle (305,26)–(344,39). 06p1 §7/§1.3: text palette 0x3E,
  background 0xEB → clean should use those palette entries ((23,154,33) / (8,0,8) here).
- **SH3 screen after `subfail.smk` — Fixed (r9).** Box over the movie's last frame in both.
- **SH4 board — Fixed/consistent (r9).** First game from the hall: Mavis board with portrait in both.
- SH5 (minor, r9): after `subfail.smk` the box's outer rim (1600 px along x 119..523, y 109..371)
  is (108,106,116) in orig and (123,115,132) in clean — palette entry not re-mapped the same way after
  the partial-screen movie. Not seen after `grocfail.smk`.

### A.7 Penguin Crossing (06p2 §3) — r9 d7e7a5c
- **PG1 idle / first leap — Fixed (r9).** 0.1-s bursts from the click: penguin held on the shore
  (visible ink bbox x 478..537, y 95..172) in both until ≈5.0 s (clean) / ≈5.2 s (orig), then the leap
  onto the first iceberg; afterwards same positions frame by frame (see PG2).
- **PG2 riding height after the first boarding — Fixed to within 1 px (r9).** Measured on 8 frames
  6.5–7.3 s after entry, same iceberg timing in both (glyph tops equal frame by frame, y 239→245):
  head-top ink of the penguin = glyph top **−134 px in orig, −133 px in clean on every frame**
  (clean 1 px lower); penguin left ink x orig 476/469/466/463/459/453/449/447, clean
  471/469/465/462/455/452/448/445 (clean 0–5 px left, mean ≈2 px; the plate steps ≈3 px per 83 ms,
  so part of this is sampling phase). Round 4 had clean 9 px too high — now essentially correct.
  After normal jumps (word completed) the head-top offset was −143/−144 in orig (2 samples) and
  −141..−143 in clean (26 samples) ✓.
- Crash path (no typing): string 67 box, first game Mavis board, after REPLAY default board, box over
  the fail movie's last frame — identical in both (diff only text wrap **W?**) ✓.
- **PG3 Iceberg spawned "immediately" far up in the sky (r9, needs orig confirmation).** In one clean
  run, after the player finished a word before the next word's iceberg existed, the next iceberg
  appeared off-screen right and **≈85 px above lane A** (its word glyphs at y ≈108–130, i.e. plate
  y ≈ 80–100, lane A is 175); the penguin jumped up to it and rode it across the far bank, its sprite
  drawn **over the title bar** (y 0..20); every later iceberg chained from it also spawned high, and
  they stayed visible (stopped, in the sky) behind the crash box. The immediate-spawn path was not hit
  on orig this round, so it is unknown whether orig does the same; if the 06p2 §3.5 spacing rule
  "raise by (x − 550) div |trunc(vx·vy)|" is implemented literally, |trunc(vx·vy)| = 1 (slow v) gives a
  100-px raise — which matches what clean did. See SC-PG3.
- Penguin win path: **not reached** on either side (the OCR auto-typist kept failing on words with
  `l`); not tested.

### A.9 Speed Test, Practice, Keys & Fingers (08 §4, §5.9; 04 §13) — r9 d7e7a5c
- **ST1 entry panel — Fixed.** Pixel-identical to orig except the text wrap (**W?** font).
- **ST2 menu states — Fixed.** Entry and typing states: menu bar pixel-identical to orig.
- **ST3 WPM counter — Fixed.** After typing one correct line at 0.18 s/key: orig 66→67, clean 66→67.
  Minor: while every key so far was wrong (19 wrong keys), orig showed 2 and clean 0.
- **ST4 exit — Fixed.** END TEST returns to the Game Hall, pixel-identical (0 px diff).
- **PR1/PR2/PR3 — Fixed.** First row selected on entry and after OPEN; ALL CATEGORIES disabled at top
  level; category board and tab drawn correctly.
- **PR4 caption — Still wrong.** After clicking an item in an opened category orig shows the item name
  as caption (ink x 176..222, y 92..100 for a 9-letter name); clean shows nothing there.
- **PR5 WPM / PR6 menus while typing — Fixed.** Counter 36 in both; menu bar 0 px diff.
- PR7 (minor): after clicking a list row orig draws OPEN in frame 0 (list has focus); clean keeps
  OPEN in its focused frame. Scroll bar: orig grey focused art while the list has focus, clean orange
  (round-3 L3, still open).
- **KF1 key-guide box — Fixed** (entry screen 0 px diff). **KF3 hands over the menu bar — Fixed.**
- **KF2 line-1 layout — Still wrong.** After `P`: orig line 1 ink x 120..493, y 180..192, the key
  letter at x 254..259 with very wide gaps on both sides of it (line justified); clean x 120..457,
  y 179..191 (1 px higher), key at 238..243. Lines 2/3 start at x 148/307 in clean vs 144/303 in orig
  (+4 px). Orig font here is the fixed-pitch Courier substitute (**W?** for glyph shapes only).

### A.10 VCR disclaimer (03 §9.6) — r9 d7e7a5c
- **VCR1 — Fixed (style), details remain.** Clean now shows a system-style dialog (grey body, OK/Cancel
  push buttons, whole text visible) ✓. Differences: (a) clean outer window (79,130)–(559,348) with a
  navy caption bar (y 133..150) → client ≈ 475×196; orig (Wine shows no caption without a window
  manager, **W?**) client (79,143)–(560,362) = 482×220 → clean's client is ≈24 px shorter, 7 px
  narrower and placed 13 px higher; (b) font: orig draws the text in the sans-serif dialog font
  (ink x 107..531, y 156..351, ~7 lines + OK/Cancel at y ≈330..350); clean uses a serif face
  (Times-like) with a different wrap (ink y 170..364). The dialog template's own font (MS Sans
  Serif 8 class) should be used. VCR screen after OK identical except the list (**W?**, as round 4).

### A.11 Registration (05 §5.3) — r10 2aa7606
- **X1 crash — Fixed (r10).** Typing in the name edit works; the first key replaces the placeholder
  (round-3 W5 ✓); FINISH writes `<name>.rec` and enters the classroom.
- **W2 goal below minimum — mostly fixed (r10).** Goal 30 (minimum 135 KPM / 35 WPM) → NEXT: a
  system-style message box (grey, navy caption with the program title, OK) appears and after OK the
  wizard stays on the goal page with the value kept ✓. **Defect W2b:** the wizard's page picture
  (x 117..256) and the goal edit (≈361..425 × 223..250) are painted **on top of** the message box,
  covering its left part and the start of its text (box ≈(170,177)–(469,304)). The message box must
  be above all wizard content. (Orig cannot reach this page under Wine — radios ignore input — so
  checked against the spec only.)
- W2c (minor): changing the typing mode back (page 4) does not reset the goal edit — the old value
  30 was kept and re-validated against the new minimum (box shown again). Orig behaviour unknown (**W?**).

## B. Areas not covered before

### B.1 Far Off Adventures crash path (06p2 §4.5, §4.8) — r9 d7e7a5c
Beginner user (same record both sides), 13 keys typed at 0.4 s/key (faster than the 50-BPM beat),
then no keys.
- **FO1 Descent rate after typing stops is half the original's.** Balloon top y (0.25-s samples):
  orig 156 → 211 between 8.5 s and 23.7 s after the last key, in steps of ≈4 px about once per second
  (**≈3.6–4 px/s**); clean 104 → 154 over 24.2 s in 1–2 px steps (**≈2.0 px/s** = 2 × NoSync for
  Beginner). Consequence: crash box ≈26 s after the last key in orig, ≈62 s in clean. Orig's rate equals
  2 × the Beginner *OutSync* value (−2.0): it looks as if orig keeps the out-of-sync state (the last
  classification of the early keys) when beats are missed, instead of switching to NoSync — see
  SC-FO1.
- **FO2 Typing strip behind the crash box.** Orig keeps both strip rows (upper tiles + typed lower
  tiles) visible, frozen, behind the crash box; clean hides the strip. 06p2 §4.8 says "stop the …
  typing strip" (not hide) — orig agrees with the spec, clean hides it.
- Crash box text (crashed/out-of-rhythm message) and board (first game: Mavis board) identical ✓.

### A.8 Far Off Adventures landing (round-4 FOA1–3) — r9 d7e7a5c
Typed in rhythm (1.2 s/key, Beginner beat 50 BPM) with an auto-typist, ≈100 keys.
- **FOA2 arrival movie — Fixed (r9).** Run 1: both landed at the standing stones and showed the
  result box (base text + rhythm line, default board after REPLAY) over the last frame of
  `Nshd.smk` (no title/menu bars) ✓. Orig run 2: pagoda cliffs (`Elot.smk`) — rotation 0 → 2 ✓.
- **FOA3 strip hidden on landing — not captured** this round (landing fell between samples on both
  sides). **FOA1** repetition: not reached (only ≈100 characters typed per run).
- **FO3 REPLAY after the arrival box leaves the screen frozen on the movie frame (r9, major).**
  Clean: arrival box → REPLAY → the screen keeps showing the arrival movie's last frame full-screen
  (no title bar, no menu bar, no game scene) while the new game runs underneath: keys are accepted
  (the auto-typist's random keys produced a "blown off course" box drawn over the same stale frame),
  Esc opens the pause box over it, END GAME returns to a correct Game Hall. Expected: REPLAY reloads
  `mvFly.fsc` and draws the new game scene (orig: new game shown normally after REPLAY).
- **FO4 Destination does not rotate (r9).** Clean landed at the standing stones (dest 0) in run 1 and
  again in run 3 (run 2 in between was the frozen-screen game); expected order 0, 2, 1 (06p2 §4.2),
  as orig did (stones, then pagoda). Possibly the rotation value is not stored with dest + 1 or not
  saved when the game ends.
  **FO4 re-check (requested by the clean side) — confirmed, not a seeding artefact.** The clean user
  folder was seeded only once (02:36, before the first r9 start); all r9 runs were in that same
  folder without re-seeding. Two further FOA games in a row, each started from the Game Hall and
  ended by a crash (record saved at 03:53 and ≈03:56), read the stored rotation value (u32 at file
  offset 5401 of `Zed.rec` — the same offset holds orig's value, 3 after its stones→pagoda runs):
  before = 1 → after game A = **2** → after game B = **1**. Per 06p2 §4.2 it should go 1 → 3 → 2
  (destinations 2, then 1). So clean persists the value, but the stored number alternates 1 ↔ 2,
  i.e. only two destinations are ever chosen (stones was seen twice). Check the read/advance/store
  arithmetic (dest = (r + 1) mod 3, store dest + 1).


### B.2 Ergonomics (05 §8) — r9 d7e7a5c
- Opening: the Media Center hotspot 12171 reacts only on the figure's opaque pixels in both (a press
  at (70,290) did nothing on either side, (100,245) opened it) ✓. Window, board, Bob, page board,
  title strip ("Welcome" ink x 347..487, y 85..93), panels, BACK/NEXT/CLOSE positions identical;
  closing returns to an identical Media Center (0 px diff) ✓. Bob recolouring after an answer
  identical ✓. Checklist → Evaluation switch after item 13 via NEXT ✓; findings text block same
  place (orig ink x 352..608, y 142..223; clean 353..603, same rows; font **W?**).
- **ER1 Selected-answer frame drawn as an opaque magenta box (major).** After clicking answer
  picture 3 on question 1, orig draws the 12588 frame as a thin black rectangle around the picture
  (x ≈527..611, y ≈195..269) with the picture visible inside; clean fills the whole 85×74 slot with
  magenta (255,0,255) — the frame's transparent centre is not keyed. Before any click clean already
  shows a 21-px magenta fragment at (518..526, 263..268) (bottom-right corner of slot 2), orig nothing.
- **ER2 Help text on page entry.** Orig shows the page's help text in the help panel as soon as the
  window opens (ink x 354..602, y 342..381) and when the Evaluation page is entered; clean leaves the
  panel empty until the first NEXT on that page.
- **ER3 Video button missing on the Evaluation page.** Orig shows the Video button (disabled frame,
  ink area (532,280)–(605,297)) on Evaluation items 0 and 1; clean draws no button there.
- Tab art: clean draws the active tab in the selected (green) art; orig under Wine draws both tabs
  light (**W?**, Wine ignores the custom tab state). AVI not testable on orig (**W?**).

### B.3 Progress window (05 §7) — r10 2aa7606
Same user record on both sides (orig's `Zed.rec`, goal 40, AWPM 22, 1 history slot). Orig opened
on each tab through the Progress menu items (tab buttons ignore clicks under Wine **W?**); in clean
switching by tab gives pixel-identical pages to opening via the menu ✓.
- Window frame, tabs, panels, status text (orig ink x 319..539, y 117..212; clean 319..536 — same
  wording and wrap), PRINT / PRINT CERTIFICATE / CLOSE positions identical ✓.
- **PG-S1 Summary chart scale and plot box.** Orig: Y labels 0, 6, 12, 18, 24, 30, 36 (step 6, top
  label below the goal value 40, as ChartFX "nice" scaling), labels ink x 119..129, short grey ticks
  at x 132..135, bars x 144..188 (45 wide), base y 246, AWPM bar top 195, goal bar top 151; no white
  plot box — the chart sits inside the rounded white panel. Clean: labels 0, 10, 20, 30, 40 (step 10),
  bars x 160..201 (42 wide), base y 267, AWPM top 205, goal top 153, and a **white plot rectangle
  that extends outside the panel** (to y ≈270 below the panel's bottom edge and to the right over
  the legend words, covering the left part of "GOAL" / "WPM" / "AWPM").
- **PG-O1 Over Time chart.** Orig: same 0..36 step-6 scale, bar x 198..249, base y 223, goal top
  127, grey baseline with slot ticks to x 504; clean: 0..40 step 10, bar x 196..247, base y 238, goal
  top 125, baseline to x 513 (plot ≈15 px taller). **ZOOM** button: orig disabled (frame 3) with one
  record, clean enabled.
- **PG-K1 Key Proficiency SHIFT buttons missing.** Orig shows SHIFT buttons 1324/1325 at both ends
  of the bottom key row (left one ink x 77..147, y 197..217, right one ≈492..562); clean draws none.
- **PG-K2 Keycap labels for non-tracked keys.** Orig draws no label on the `` ` `` key (row 0 left)
  and the `\` key (row 1 right); clean labels both (row-0 label ink starts at x 91 instead of 123).
- PG-K3 Legend text: clean starts 15 px further right (x 150 vs 135) and ends 10 px further right
  (559 vs 549); markers and key colours for this record identical ✓. Bottom buttons identical ✓.

### B.4 Lesson Designer and Custom Lesson wizard (05 §6) — r10 2aa7606
Same user record and the same custom-lesson files on both sides (orig's `MavUser/Custom`, 13 disc
samples + 1 earlier test lesson, copied into the clean user folder).
- **LD1 Custom folder not found when spelled `Custom` (r10).** With the files in
  `<user-dir>/Custom` (the disc's and the original's spelling) the clean designer list was empty;
  after adding a lower-case `custom` link the list filled. The folder name must be matched
  case-insensitively (05 §2 writes `custom`, the disc and orig use `Custom`). Clean then wrote its
  `ToDelete` inside `Custom` (followed the link) ✓.
- List, buttons, enable states (BEGIN/MODIFY/EXPORT/DELETE disabled while empty, UNDELETE disabled
  while ToDelete empty) ✓; list contents/sorting identical ✓.
- **LD2 Label 1174 empty.** Orig shows the selected lesson's title above the list (ink x 91..156,
  y 138..146 for a 12-char title) on the designer screen and the selected source name on wizard
  page 1 (ink to y 157); clean leaves both labels empty.
- **LD3 Description 1176 content.** Orig shows the stored description, a blank line and then the
  beginning of the lesson text (ink y 152..303); clean shows only the description (y 152..258). See
  spec note SC-LD3 (05 §6.4 says only "description"; 08 §5.7 already describes the 3-part content for
  the Custom Lesson dialog).
- Wizard (CREATE, 4 pages, defaults, FINISH): page boards, titles, radios positions, list, OTHER
  TEXT…, values identical (page 3: 0 / 15 / 30; page 4: 35 / 90) ✓; FINISH saves `MMDDhhmm`-style
  name (both created `12160326.mcq` in the same minute) and selects it ✓.
  - **LD4 Spin buttons missing** next to the four numeric edits on pages 3 and 4 (orig: up/down
    spin control right of each edit, e.g. x ≈ 205..222 beside "Time Limit"); clean shows bare edits.
  - **LD5 10-key picture on page 2:** orig draws the Check-Out (10 key) picture greyed/disabled in
    typing mode; clean draws it in full colour (diff area (452,224)–(517,273)).
  - LD6 Page-1 help static: orig shows the title edit's help string (the edit has focus), clean
    shows the page's default help string (different text, longer line: ink x 105..362 vs 104..269).
  - Edit look: orig caret at the start of "Untitled", bevelled border (**W?**); clean caret at the end,
    1-px black border.
  - **LD7 Generated text uses only known keys.** Saved file comparison (same title/limits/goals):
    orig's text (Common Words) uses letters a–y freely (22 distinct letters in 18 sampled words);
    clean's text uses only `a d f k l s` (30 words) — clean applies the user's known-key/forbidden
    rule to custom-lesson text, orig does not (F19/F23-type "all keys" behaviour, 04 §5.3 rule 4).
    Other file differences: one flag byte at file offset 0x41 (orig 1, clean 0) and the trailing
    u16 (orig 0x0018, clean 0x0020).
- BEGIN: lesson screen in designer mode, countdown 59:59 ✓, typing, Esc → END LESSON → ASK box ✓,
  YES → designer ✓. **LD8 Yes/No boxes on the wrong board:** the ASK box and the DELETE confirmation
  use the default board 13100 in orig (no portrait), clean uses the Mavis portrait board — 03 §9.4
  says Yes/No boxes always use 13100. Also behind the ASK box orig keeps the typing window text and
  guide hands; clean blanks the typing window and removes the hands.
  LD9 (minor): on entering the lesson screen from BEGIN orig draws Start Lesson in frame 0 (blue
  text), clean in the focused frame (red text).
- DELETE (file moved to `ToDelete`) → UNDELETE dialog (first entry preselected) → UNDELETE → CLOSE →
  file back, list refreshed — same in both ✓. MODIFY: "EDIT CUSTOM LESSON" strip at the same place ✓.

### A.12 Re-checks on r10 2aa7606 (clean only; orig references from A.1–A.9)
- **RR3 / SH2 countdown — Fixed (r10).** No countdown before the first key; starts at the first key
  (Shark 02:58 2.5 s after it); Shark digits now palette green (23,154,33), no black box (Road Race:
  white digits on (8,0,8), no box). Digit face still thinner than orig's bold (**W?** font).
- **RR5 — Fixed (r10).** After a completed run nothing moves for 10 s behind the result box (0 changed
  pixels in 50 samples). **RR7 — Fixed (r10).** After the fail movie the dust-cloud frame stays
  behind the box and the countdown is hidden, as orig. RR6 (pace car while paused) not re-checked —
  the car was out of view during the pause.
- **CO1b caret — Partly fixed (r10).** Now blinks (on 0.66 s / off 0.44 s in 0.22-s samples); still
  solid rows y 366..369 instead of orig's 367..370 (1 px high).
- **CL4 — Fixed (r10).** All strands and words hidden when the run ends; the success movie and the
  creature play on an empty dish. **CL5 — Fixed (r10).** Pure-creature movie (zebra) frames changing
  21.2 → 23.9 s, box at 32.5 s (≈8.6 s after; orig 7.9–8.3 s). **CL3 — Still wrong (r10):** entry
  gauge diff unchanged (2263 px in (593,45)–(614,232)).
- **PR4 caption — Still wrong (r10).** Clicking the first or second row of an opened category shows no
  caption at (176,90) (orig: item name, ink x 176..222, y 92..100). The list's scroll bar now switches
  to the grey focused art after the click ✓ (round-3 L3).

### A.13 PR7 Practice list focus look (clean-side request) — r11 e23cd1f
Practice → OPEN (first category) → click on the second row of the opened category; screenshots 0.6 s after the
click, both sides.
- **Scroll bar of list 12143 — Fixed (r11).** All parts (up arrow, thumb, track, down arrow) switch to
  frame 1 in both: the dominant bar colours are identical pixel counts — (148,132,123) 1272 px and
  (123,90,74) 954 px in x 455..482, y 108..240 in orig and clean; up-arrow area identical colours.
  Remaining (minor): 295 px around the bar differ — the pixels outside the bar's rounded corners and
  a 1–3 px column at its left edge are white (255,255,255) in clean, while orig shows the panel/list
  frame colours there ((198,206,206), (206,214,214), (237,231,224), (123,115,132)); i.e. clean's list
  white area runs under the bar's transparent corners.
- **OPEN button — Still wrong (r11).** Orig drops OPEN to frame 0 after the click (flat (255,206,140)
  face with a thin outline, 891 px of the face colour in (160..220, 262..280)); clean keeps frame 1
  (rounded/shaded face: (247,181,115) and (198,148,115) gradient, only 354 px of the flat colour).
- **PR4 caption — Still wrong (r11):** orig shows the clicked item's name as caption above the
  list after the click; clean none.

### A.14 Re-checks on r11 e23cd1f (clean only; orig references from A.1–A.9, B.1)
- **CH5 win wait — Fixed (r11).** Last flower frame change 4.40 s → box 6.45 s (2.05 s; orig 1.9 s).
  **CH6 — Fixed (r11):** the last placard stays visible while the tongue reaches it.
- **CL3 — Fixed (r11):** entry gauge identical to orig (no diff in (593,45)–(614,232)).
  **CL6 — Fixed (r11):** after the success movie the swirl column shows the uncoloured look as in orig.
  CL5 still fine: creature frames end 8.2 s, box 16.2 s (8.0 s).
- **KF2 — Fixed (r11).** Line 1 ink x 120..493 with the key letter at 254..259, lines 2/3 at x
  144/303 — identical to orig; remaining: whole block 1 px higher (y 179..191 vs 180..192).
- **SH5 — Fixed (r11).** Box rim after `subfail.smk` (108,106,116) as orig.
- Held movie frame on REPLAY (FO3 class): after the Shark eaten box (box over the held `subfail.smk`
  frame) REPLAY draws the fresh game screen ✓ (FOA arrival REPLAY itself not re-run).
- **FO1 — rate fixed, crash still later (r11).** Same test as B.1: descent now ≈4.0 px/s (balloon top
  102 → 210 in 26.8 s, ≈4 px per second) ✓ as orig. But the crash box came 41 s after the last key
  (orig ≈26 s): at 26.8 s clean's balloon top was at y 210 and it kept flying for ≈10 s more, whereas
  orig crashed right after its balloon top reached y ≈211 (23.7 s). Clean's crash altitude threshold
  appears ≈40 px lower than orig's (06p2 §4.5 altitude formula / crash test `alt < 1`).
- **FO2 — Fixed (r10/r11):** typing strip stays visible behind the crash box.

### B.5 Credits (07 §5) — r11 e23cd1f
Quit box YES clicked on both sides in the same instant; 0.35-s bursts of both screens.
- **CR1 frame overlay — Fixed.** Background, logo, frame window and captions visible; frames at 4 s
  and 12 s after the click differ by 3 px only.
- Timeline identical within one sample: caption 2637 appears at 3.3 s in both; the roll starts moving
  at 6.5–7.0 s in both and its change areas match sample for sample up to ≥30 s; at ≈41 s clean's
  roll was ≈10 px behind orig (≈0.4 s), at ≈61 s aligned again. Both windows disappeared in the same
  sample, 78.9–79.2 s after the click (07 §5: 79.0 s) ✓; clean exited normally (exit status 0 under
  gdb). The 69–78 s part (caption 2638 and the name spelling) fell into a capture gap — not compared.

### A.15 Far Off Adventures landing re-check — r11 e23cd1f (clean only)
- **FOA3 — Fixed (r11).** Typing strip hidden at the arrival step (all tiles gone at 51.5 s in the
  burst while the machine is still visible); machine hidden and the full-screen arrival movie
  (`Nshd.smk`, title/menu bars covered) starts 3.5 s later (2-s landing flight + 1.5-s block ✓); box
  over the movie's last frame ✓.
- **FO3 — Fixed (r11).** REPLAY from the arrival box shows the new game scene normally.
- **FO4 — Fixed in r11.** Stored rotation (offset 5401) over four consecutive games in one session:
  2 → (landed at the stones, dest 0) 1 → (REPLAY game) 3 → (new game from the Hall) 2, i.e.
  destinations 0, 2, 1 as 06p2 §4.2. (The r9 sequence 1 → 2 → 1 of A.8 is not reproduced on r11.)

## Not done / not observable
- Penguin win path (auto-typist failed on words with `l`); Penguin PG3 on orig; Penguin pause.
- Progress window after completing new lessons (compared with an existing shared record instead);
  Progress tab switching on orig (Wine).
- Credits 69–78 s (caption 2638, name spelling) — capture gap.
- FOA text repetition (FOA1) — not reached; Road Race pause with the car visible on r10/r11.
- Registration pages 3–6 on orig (Wine radios); ergonomics AVI (Wine).
- Speed Test ST3 nuance (orig shows a small non-zero WPM while every key is wrong, clean 0) not
  re-checked on r11.
- Orig-side Wine copy: user `Zed` received normal game/lesson results and one custom lesson
  (`12160326.mcq`, deleted then undeleted) was added to `Run/MavUser/Custom`.
