# Round 3 test report — QwertyEngine 13be132 vs. original

Note: spec corrections found during this run are being verified and will arrive as spec updates (03, 04, 05, 07, 08); items below that cite "spec correction S…" refer to those.

Method: clean build on Xvfb :78, original under Wine on Xvfb :77, same steps driven side by side,
640×480 client screenshots compared pixel by pixel. Original-side caveats (marked **W?** where they
may matter): Wine at 24 bpp (not 8-bit), Liberation fonts substituted for the MS fonts (regular
weight for "Courier New Bold"), no audio device, Wine draws standard edit borders/focus rectangles.
For pixel comparison the clean window was resized to 640×480 (see G1).
Coordinates are 640×480 client coordinates unless stated. "orig" = original, "clean" = this build.

---------------------------------------------------------------------------------------------------

## 0. Cross-cutting issues (affect several screens)

**G1 Window scaling.** The clean main window opens at 644×484 and the 640×480 stage is scaled into
it with smooth filtering (every pixel blurred, factor ≈1.006). Expected: a 640×480 client area drawn
1:1 (03 §4; 644×484 is the original's *outer* size with a 2-px border).

**G2 Transparency key on shell UI sprites (03 §4, §8.4, §8.6; 07 §4.2).** Clean keys out the colour
of the bitmap's first stored pixel. For many shell bitmaps that pixel is not index 0, and orig draws
those colours opaque (only index 0 / magenta is transparent there). Visible consequences in clean:
- Title bar 12159 and menu bar 3160 (first pixel = index 232): rows 0–19 and 460–479 show magenta
  (255,0,255) on the classroom and lesson screens; expected (41,90,132) blue across the full width.
- Menu titles (12017, 12158, 12024, 9, 1277, 1001; index 232) and menu items: blue backing missing,
  and the **hit area is only the glyph pixels** — pressing on the blank part of a 100×20 title
  neither highlights nor opens it (e.g. press at (50,470) on "Go To" does nothing; (37,467) on a
  letter works). Open sub-menu shows only floating text, no blue panel.
- Rollover popups (classroom 1290/1291/12153 index 234) and lesson rollover labels 12149/12150
  (index 232): orig shows an opaque navy box (e.g. 1291 at (277,275), 105×20, fill (41,33,57)) with
  white text; clean shows only the text.
- List scroll up-arrow 20 (index 238): its orange body is transparent (white list shows through) and
  its magenta corners are drawn (60 magenta pixels at (424..447,139..147)).
- Correct in clean (pixel-identical to orig): whiteboard board 2633 and overlays, hotspot frames
  (classroom hotspots including the laptop 12015), Mavis button 1152, dialog boards and buttons.

**G3 Line height of font slot 2.** Clean wraps identically to orig but uses a 13-px line pitch;
orig uses 14 px. Seen in: login help text 1007 (line tops 334/348 orig vs 334/347 clean), wizard
text panel 1027, lesson Mavis panel (orig line tops 67/81/95/109, clean 69/82/95/108), Mavis-says
boxes (orig 176/190/204, clean 157/170/183). (08 §6 row height 14, 05 §5.3 "≈14 px".)

**G4 Hover gives keyboard focus; focus frame persists.** In orig, moving the pointer onto a
control-panel button gives it focus: frame 1 stays after the pointer leaves (e.g. login: hover EXIT,
then move to the list or empty background → EXIT stays in frame 1 until another button is hovered).
Clean returns to frame 0 as soon as the pointer leaves. Related: on the lesson screen orig draws
Start Lesson 12031 in its focused frame (red text) whenever idle (08 §5.2 "shown + focused"); clean
draws it in frame 0 in every idle state observed.

**G5 Wrong colours in some control-panel bitmaps.** Level indicator 12172 (frame 0) and the focused
frame of Start Lesson 12031 / Custom 1020 render several palette entries with wrong RGB in clean;
orig shows the bitmap's own colours exactly (which here equal the lesson background 11001 palette at
the same indices, so the result would be the same at 8 bpp). Examples (index: expected → clean):
149 (237,63,57) → (190,114,49) (the red "Beg"/"Start Lesson" text becomes brown-orange);
13 (230,252,247) → (239,255,239); 35 (198,231,222) → (189,222,222); 24 (210,242,222) → (217,235,233);
38 (189,233,222) → (189,222,222). Entries 207/209 are correct. Other control-panel buttons in frames
0/3 and the menu titles' frames match exactly.

**G6 "Mavis says" boxes (03 §9.4).**
- Text: orig centres **each line** horizontally and centres the **block vertically** in the text
  rectangle (Mavis board: client x 180..463, y 155..236; a 3-line block has line tops 176/190/204).
  Clean draws left-aligned and top-aligned (first line top 157, all lines start x 180).
- Button rows: clean is 1 px lower. Pause box (style 2) button tops: orig y 245/284/333, clean
  246/285/334 (x 186 both). Orig uses floor((rowHeight − buttonHeight)/2) for the vertical offset
  (e.g. row C 33 px, button 22 px → +5).
- What stays visible behind the box: orig keeps the underlying window visible (the registration
  wizard behind the USE DEFAULTS box; the typing/key-guide window content behind the pause box).
  Clean hides the wizard (login screen shows behind the box) and blanks the key-guide window.
- Initial focus: USE DEFAULTS box — orig focuses ENTER CLASSROOM (2nd button), clean CONTINUE.
  Pause box — RESUME focused in both ✓.

---------------------------------------------------------------------------------------------------

## 1. Start → login screen, quit dialog

- Login background, list frame, help strip, Enter Classroom (disabled), User Manager, Exit:
  pixel-identical except the list scroll bar and text rendering. Quit dialog (board 3010 at
  (115,99), Yes/No/Start As a Different User, No focused): **pixel-identical** ✓.
- Hover help strings (list, Exit, User Manager) appear in the same place, same wrap ✓ (pitch: G3).
- **L1 Scroll bar x position (03 §8.6).** Orig bar occupies x 421..444 (outline), y 139..240; the
  3 px at x 445..447 show the background board. Clean draws it at x 424..447. Consequently the
  selection bar is x 191..420 in orig vs 191..423 in clean.
- **L2 Up-arrow transparency:** G2.
- **L3 Scroll bar focus look.** In orig, once the list has focus (after clicking a row) all scroll-bar
  parts (up, down, thumb, track) switch to their frame 1 (dark brown art). Clean keeps frame 0.
- **L4 Hover over the disabled Enter Classroom button:** orig clears the help text (empty strip);
  clean keeps showing the previously hovered control's text.
- L5 Selection row: navy (0,0,128) fill, white text in both ✓; orig's dotted focus rectangle is an
  XOR pattern ((255,255,127) dots on navy), clean's is white dots (minor).
- **L6 No user record is written.** After registration via NEXT…FINISH the `--user-dir` stays empty,
  and after "Start As a Different User" the login list shows only `<Create New User>`. Orig writes the
  `.rec` at the end of registration (05 §5.1 "on Finish save the new record").
- **L7 Stale lesson sprites on the login screen.** Lesson screen → menu Exit → "Start As a Different
  User": the login screen is drawn with the lesson's Mavis panel (112,27)–(523,295) and the keyboard
  strip (from y≈310) still on top of the login background; persists after hovering/redraws.

---------------------------------------------------------------------------------------------------

## 2. Create New User — registration wizard (05 §5.3)

Orig under Wine can only show pages 0, 1, 2 and the USE DEFAULTS box (radio buttons ignore input in
Wine), so pages 3–6 were checked against the spec only.

- Window/board 527×456 at (57,12), frame buttons, welcome panel text position, finish page: match ✓.
- **W1 CRASH (100 % reproducible).** Create New User → NEXT → type name → NEXT → USE DEFAULTS →
  ENTER CLASSROOM → segmentation fault (exit code 139). Same from page 5. No console output. gdb
  backtrace of the clean build (top frames): `std::function` manager of the
  `qe::runRegistration(...)::{lambda(int)#1}` (SIGSEGV) ← `qe::GraphicDialog::close(int)` ←
  `qe::(anonymous namespace)::finish(...)` ← `qe::dialogs::showMavisSays(...)::{lambda(int)#1}` ←
  `qe::GraphicDialog::close(int)` ← `qe::StageView::mouseReleaseEvent`. (Looks like the wizard's
  dialog and its callback are destroyed while the Mavis-says box's close callback is still running.)
  Only the NEXT…FINISH path reaches the classroom.
- **W2 Goal below minimum aborts registration.** Page 5, goal 30 (minimum 40) → NEXT: clean shows a
  Mavis-board box over the *login* screen (wizard hidden); after OK the wizard is gone, the login
  screen is shown and no user exists. Expected (05 §5.3): plain system message box with OK, wizard
  stays on the goal page.
- **W3 Name lost.** After FINISH the classroom whiteboard name line shows only "." at x 249 (the
  formula's result for an empty name, L = 1). Orig shows the typed name starting at x 240 (formula
  with L = 4 for a 3-letter name ✓). Together with L6: the typed name does not reach the user record.
- **W4 USE DEFAULTS after clearing the name.** Type a valid name, then delete it all: clean disables
  USE DEFAULTS; orig keeps it enabled (05 §5.3: "clearing it disables NEXT again (USE DEFAULTS stays
  enabled)"). NEXT disabled in both ✓.
- **W5 First keystroke on the name page.** Enter page 1 with NEXT and type one letter without
  clicking: orig replaces the placeholder (the edit then holds just that letter); clean inserts the
  letter before the placeholder text. (See spec correction S4.)
- **W6 Page-control x offset.** Orig page controls are 2 px further right than spec/clean: name edit
  x 289..480 (clean 287..478), choice radios x 354 (clean 352), side pictures at (117,87) (clean
  (115,87) on pages 1–5). y positions match (edit y 234..262, radios y 213/234/253) ✓. See spec
  correction S3.
- **W7 Prompt 1025 vertical alignment.** Orig: top-aligned, horizontally centred (name page first
  line top ≈98 in rect starting y 94; line pitch 20). Clean: vertically centred (first line top 122
  on the name page, 112 on the age page). On page 4 the 6-line prompt is taller than the 109-px rect
  and clean clips both the first and the last line; with top alignment only the bottom would clip.
- **W8 Option labels 1026/1028/1029:** clean text 4 px lower (ink tops 220/241/260 vs orig
  216/237/256), x ✓.
- **W9 Focus look of frame buttons.** Clean draws USE DEFAULTS in frame 1 after typing into the name
  edit and on entering the goal page; orig draws all three frame buttons in frame 0 there.
- W10 Edit border: orig (Wine) draws a bevelled 2-colour frame around the 192×29 edit (outer
  light grey, inner dark grey); clean draws a 1-px black rectangle. **W?** (system-drawn border).
- Pages 3–6 (clean only): radio counts (2 options on pages 3/4), radio checked/hover frames, NEXT
  enabling on radio choice, goal edit default 40 for age group 2, FINISH replacing NEXT, USE
  DEFAULTS disabled on page 6, side pictures 63655/63656/63653 present ✓ (positions: W6).

---------------------------------------------------------------------------------------------------

## 3. Classroom (08 §2, 03 §8)

- Background, all hotspot frames (normal/hover/pressed), Mavis button, whiteboard board, level word,
  unit word and speed number: pixel-identical ✓ (name line: W3). Title/menu bands: G2.
- **Hover/popup timing ✓:** popup appeared 1.31–1.51 s after pointer entry in both (0.22-s
  sampling); hotspot frame 1 within one sample ✓. Popup look: G2. Tip voice: not observable.
- **Intro tour ✓:** clean highlights Lesson Area at +5.25 s, Fun & Games +8.59 s, Media Center
  +12.1 s (frame 1 + popup label); orig +5.6/+8.9 s (5-fps sampling) ✓.
- Mavis click: identical frames (hover/pressed), no other visible change ✓.
- **Menu bar.** Sub-menu item positions identical (Go To: four items, glyph rows 387–392, 407–415,
  427–435, 446–452) ✓; title hover frame 1 ✓. Differences:
  - hit area / missing panel: G2;
  - while a sub-menu is open orig draws its title in frame 0 (white text); clean frame 1 (orange);
  - closing: in this run orig kept a click-opened sub-menu open when the pointer left it (moved
    straight up out of the items, or warped onto the whiteboard); the last hovered item stayed
    highlighted; the menu closed on the next click outside. Clean closes it as soon as the pointer
    leaves. (Earlier runtime notes said "leaving closes it" — see spec correction S12.)
- Lesson Area → placement prompt: board 3012 at (113,108), three buttons, TEST TYPING LEVEL focused:
  identical ✓ (orig additionally shows a Wine dotted focus rectangle inside the focused button).

---------------------------------------------------------------------------------------------------

## 4. Lesson screen

### 4.1 Chrome and states
- Background, keyboard strip, control-panel buttons (frames 0/3), level indicator position,
  Mavis panel board, pie position and frames during a quiz: identical ✓ (colour issue G5).
- **Menu states (03 §7.2).** Idle: orig Pause **disabled** (frame 3), Go To enabled; clean Pause
  enabled. Typing: orig Go To **disabled**, Pause enabled; clean Go To enabled. Progress, Settings,
  Help disabled in both, frames exact ✓.
- **Mavis panel text** ✓ same wrap, same horizontal centre (≈317), block vertically centred; pitch G3.
- **Rollover labels 12149/12150:** clean leaves the label visible after the pointer moves off ◄/►
  (seen after clicking ► and ◄, pointer then moved to (600,420)); orig hides it. Look: G2.
- **► after skipping onto Quiz 1 (6004):** orig shows ► disabled (frame 3), ◄ enabled; clean ►
  enabled. Rule not known (spec correction S10).
- **Long lesson tour (08 §5.3).** Orig: each row's control is shown in frame 1 (red text) — including
  Repeat Audio, which is disabled before the tour: it is drawn enabled+highlighted during its row and
  returns to disabled (frame 3) when the row ends. After the tour History, ◄ and Repeat Audio have
  their normal states. Clean: rows for the disabled controls (Repeat Audio, History, ◄) switch them to
  frame 0 (enabled, not highlighted) and **they stay enabled after the tour** — Repeat Audio enabled,
  History enabled with no history, ◄ enabled on sub 0 (also explains History being enabled after the
  placement test and the INTRO lesson). Start Lesson highlight colour: G5.

### 4.2 Placement test
- Start Lesson → typing window, text identical ✓; pointer warp: orig (519,295) (spec ✓), clean
  (518,294) (1 px short in x and y).
- **No pie, no speed digits in the placement test** in orig for its whole duration; clean shows the
  pie at (574,79) from the start and a speed value.
- **Checkpoint timing.** Typing the last character of section 1 at the checkpoint: clean ends the
  test immediately (result panel). Orig keeps the typing window and evaluates the checkpoint only on
  the **next keystroke** (the character at the checkpoint position, here the space); then shows the
  result. Same result text and wrap in both (index 0 case) ✓.
- **End state.** Orig: Repeat Audio slot empty (hidden), History disabled, Start focused, guide hands
  still visible at rest (frame 0). Clean: Repeat Audio visible-disabled, History enabled, both guide
  hands removed.
- **Start after a result.** Orig: the first press loads the next lesson and shows its description in
  the Mavis panel (Start still shown and focused); the second press starts typing. Clean: the first
  press immediately starts typing the next lesson.

### 4.3 INTRO lesson (key guide, 04 §6.4)
- Pointer warp: orig (519,299) — the key-guide window's white area extends to y 303 (x 114..523 at
  y 250); clean white area 112..523 × 22..299, warp (518,294).
- **Sentence layout.** Orig: line 1 top y 141, line 2 top y 157 (pitch 16 = cell height); block
  vertically centred in the window; line 1 spread over x 127..481 with uneven, enlarged word gaps
  (justified to the width; gaps 15–33 px); line 2 centred (x 198..448); glyph advance ≈9 px (8 + 1).
  Clean: line 1 top 124, line 2 top 156 (pitch 32), both lines simply centred with normal single
  spaces (line 1 x 157..468, line 2 x 175..457), glyph advance ≈10 px. Key label blue (0,0,255) ✓.
- **"Try again."** orig ink x 271..347, y 80..92; clean x 265..349, y 64..76 (16 px too high).
  Cleared after the next correct key in both ✓. Wrong key: cursor stays (stop on error) in both ✓.
- **Guide hands in INTRO:** orig shows both hands with the pose for the expected key (e.g. `a` → left
  frame 3, `j` → right frame 9; the pose art includes the highlighted key cap). Clean shows no hands.
- **INTRO completion.** Orig: advances to the next lesson (the drill) and immediately shows its
  description; ◄ and ► enabled, History disabled. Clean: shows the INTRO's own description again and
  Start replays the same INTRO (sub not advanced; 04 §8.2 non-quiz → sub += 1). ► from there jumps
  over drill/practice to Quiz 1 per 04 §8.5 ✓.
- Start Over during INTRO: both restart at the first key ✓. Esc → pause box → RESUME continues ✓
  (layout G6). End Lesson: both return to the lesson description; orig keeps the hands visible in
  the last pose, clean removes them.

### 4.4 Normal lesson (Quiz 1, 6004 — random BASIC text, so texts differ per run)
- **Typing window.** Rect identical (white x 112..523, y 22..299) ✓; row pitch 48 (3 × 16) ✓; wrap
  limit identical ✓; colours: text black, typed correct (0,0,255), wrong (255,0,0) ✓.
  **Left margin:** orig column 0 starts at x 120/121 (one 8-px cell inside the window); clean at
  112/113 — all text and the caret are 8 px too far left.
  **Caret:** orig 8×4 at y 53..56 for line 1 (typed row cell y 38..53 → caret on the cell's last row
  and 3 rows below), under the next character, and it **blinks** (on/off alternating at ≈0.25–0.5 s in
  0.13-s samples). Clean: y 50..53, never blinks.
  Font: clean bold anti-aliased; orig Wine substitute regular (**W?**).
- **Guide hands — doubt settled: clean is off by one.** Orig shows exactly the table value (0-based)
  for the character at the cursor, other hand at rest: `s` → left 21, `a` → left 3, `d` → left 9,
  space → right 3, `f` → left 13, `j` → right 9; after a wrong key on a normal item the pose follows the
  advanced cursor (e.g. left 13) ✓. Clean showed a resting pose on both hands for every one of these
  characters (consistent with using value − 1, which is always an even rest frame). Use the table
  value directly as the frame index (04 §6.3 / Appendix B as corrected).
- **Speed counter.** Orig (Beginner, untimed): counter blank during typing; the final value appears
  at lesson end. Clean: live value after the first word (e.g. 87) and blank at the end.
- **Pie:** identical frames during typing ✓; orig shows the full pie at the end.
- **End of lesson.** Orig: results text (04 §9.3) in the Mavis panel right after the last key, Start
  focused, History enabled, hands at rest, full pie, final speed shown; the next lesson is loaded on
  the next Start press. Clean: **no results text** — within 0.1 s the panel shows the *next* lesson's
  description (next chapter's INTRO), speed counter blank.
- **Dead end on a game item.** In clean, ► after Quiz 1 reaches the Chameleon reward item: the
  lesson screen is drawn with black instead of the background/control panel/right panel, black
  title/menu bars, no Start button; Go To → Classroom → Lesson Area returns to the same state, so the
  course cannot continue. (Games are out of scope, but a fallback is needed.)

### 4.5 Console
`round3-console.log` contains no messages from the build in any run; only exit codes (139 = the W1
crash; 143 = runs terminated by the tester).

---------------------------------------------------------------------------------------------------

## Not done / not observable
Audio (tip clip at ≈2 s, voices), registration pages 3–6 and their radio frames on orig (Wine),
lesson-tour row timings in clean (order only), typing-window scrolling (lessons too short), timed
lessons/countdown, whiteboard speed after a scored lesson. Orig side: a user "Zed" was added to the
Wine game copy's user folder during this run.
