# Round 6 test report — QwertyEngine r12 (b91941e) and r13 (d84211b) vs. original

Suspected spec corrections from this round are being verified against the original and will arrive as spec updates.

Method: clean build r12 (staging head b91941e) on Xvfb :78 (`--run-dir` = disc Run folder,
`--user-dir /tmp/qe-users-r12`), original under Wine on Xvfb :77, same steps driven side by side,
640×480 client screenshots compared pixel by pixel / by bounding boxes. Original-side caveats (marked
**W?** where they may matter): Wine at 24 bpp, Liberation fonts substituted for MS fonts, no audio
device, AVI playback fails, custom radio/tab buttons ignore clicks under Wine. Coordinates are
640×480 client coordinates. "orig" = original, "clean" = r12 b91941e for A.1–A.2, **r13 d84211b** from A.3 on (lead's instruction mid-round). Written incrementally; sections not
filled were not reached.

---------------------------------------------------------------------------------------------------

## 0. Crashes / console
- **No crash** in r12 b91941e or r13 d84211b this round (r12: registration, Practice, Progress; r13:
  everything from A.3 on, two full program runs ending through the credits; exit normal).
- Console (`round6-console.log`): empty apart from my start markers — no warnings or errors printed.

## A. Re-test of round-5 "Still wrong" items (r12 b91941e)
Same user record on both sides (orig's `Zed.rec` and its `Custom` folder copied into the clean
user folder); a new clean user was also created through the wizard (A.5).

### A.1 Practice (08 §5.9) — Media Center front monitor → Practice
- **PR4 caption — Fixed.** OPEN (first category) → click on the second row: caption above the list
  dark ink x 176..233 / 176..232, y 92..100 in orig / clean (same text, same place).
- **PR7 OPEN frame after the list click — Fixed.** OPEN drops to frame 0 in both (962 px of the flat
  face colour (255,206,140) in (160..220, 262..280) in both; directly after OPEN both show the focused
  frame, 354 px).
- **Scroll-bar corners (list white area under the bar) — Fixed.** No white pixels around the bar's
  rounded corners (x 456..481, y 100..112 and 226..239) in clean, as orig.
- **PR8 (new, minor) list white area 6 px too tall.** Orig's white list area ends at y 230; rows
  231..235 show the panel's frame stripe ((206,214,214)/(198,206,206), as at the list's left edge) and
  236.. the panel colour (237,231,224). Clean's white runs down to y 236 (rows 231..236 white, x
  176..455). Same at the top level and inside a category. Nine rows visible in both. (Possibly the
  original list box is shrunk to a whole number of rows — standard list-box "integral height"
  behaviour — while clean uses the full control height.)
- **PR9 (new, minor) scroll-bar look at screen entry.** On entering Practice orig draws the list's
  scroll bar in the grey focused art (frame 1; e.g. (148,132,123) at (460,150)) — the list has focus at
  entry; clean draws it orange (frame 0, (255,206,140)) until the list is clicked. After OPEN both show
  the orange art with OPEN focused (identical).
- r13 re-check (Practice entry, same steps): PR8 and PR9 unchanged (white to y 236 / orange bar at
  entry).
- Text: list item text starts at x 179 in clean vs 177 in orig (2 px right) and clean's glyphs are
  anti-aliased (grey edge pixels (215,215,215)/(131,131,131)); orig draws solid black, non-antialiased
  text (1292 vs 94 pure-black pixels in the top-level list). Glyph shapes **W?** (font substitute), but
  the original renders list text without anti-aliasing.

### A.2 Progress window (05 §7) — r12 b91941e
Same record (`Zed.rec`, goal 40, AWPM 22, one history record). Orig opened per tab through the Progress
menu (Wine), clean the same way.
- Summary text (wording, values, wrap) identical ✓; PRINT / PRINT CERTIFICATE / CLOSE identical ✓.
- **PG-S1 scale/plot box — Fixed.** Labels 0..36 step 6 in both, label rows identical (tops 157/158,
  171/172, … 243), no white plot box, bars x 144..188 in both, goal bar top 151 in both ✓.
  Remaining **PG-S2 (new, small)**: (a) clean draws a grey (166,166,166) vertical axis line at x 135,
  y 151..246 and a horizontal baseline at y 246, x 135..226; orig draws **neither** — only 4-px ticks
  at x 132..135 on the label rows (y 161, 175, 190, 204, 219, 233, 247). (b) Clean's ticks are at y 161,
  175, 189, 204, 218, 232, 246 (zero 1 px higher) and its bars end at y 245 (orig 246; AWPM top 194 vs
  195). (c) Label digits: orig 8 px tall (ink x 119..129), clean 6 px tall (x 122..128) — smaller face
  (**W?** for the face, but the size difference is 2 px).
- **PG-O1 Over Time — scale fixed, ZOOM fixed.** 0..36 step 6 in both; bar x 198..249, goal top 127 in
  both; **ZOOM disabled** (frame 3) in both with one record ✓.
  Remaining **PG-O2 (new)**: orig axis line x 192 (y 126..224), ticks x 188..191 at y 137, 152, 166,
  181, 195, 210; baseline y 224 from x 192 to 504; 4-px slot ticks below the baseline (y 225..228) at
  x 224, 286, 348, 410, 472; record label "1" ink x 223..227, y 232..239. Clean: axis x 187, ticks
  x 184..186 (3 px wide) at y 137, 151, 166, 180, 195, 209, 223; baseline y 223 from x 177 to 513;
  **no slot ticks** below the baseline; AWPM bar bottom 222 (orig 223); label "1" ink x 222..224,
  y 226..231 (6 px higher, smaller).
- r13 re-check (same `Zed.rec`, goal now 30): PG-S2 unchanged (axis x 135 / baseline y 246, bars end
  245); PG-O2 unchanged (axis x 187, baseline y 223 x 184..513, no slot ticks; orig axis 192, baseline
  224 x 192..504, ticks at 224/286/348/410/472); ZOOM disabled in both ✓.
- **PG-K1 SHIFT buttons — Fixed.** Both present, label ink x 96..129 / 511..544, y 204..211 in both.
  Minor: at window entry clean draws the left SHIFT in its frame-1 (shaded) look, orig frame 0 (diff
  1041 px in (77,176)–(157,217)); also with the pointer resting over PRINT orig shows PRINT's hover
  frame, clean did not (pointer had not moved since the window opened — clean may only update hover on
  motion).
- **PG-K2 blank keycaps — Fixed.** `` ` `` and `\` keys unlabelled in both.
- **PG-K3 legend — Fixed.** Legend dark ink x 134..550, y 257..281, 1281 px in both (identical).
- Key colours (green/red sets) identical ✓.

### A.3 Lesson Designer and Custom Lesson wizard (05 §6) — **r13 d84211b** from here on
Same `Zed.rec` + `Custom` folder on both sides (folder spelled `Custom` in clean's user folder).
- **LD1 `Custom` folder — Fixed (r13).** Designer list filled from `<user-dir>/Custom`; list contents and
  order identical ✓.
- **LD2 label 1174 — Fixed (r13).** Selected title above the list: ink x 91..156 / 92..152, y 138..146
  (orig/clean; glyph widths **W?**).
- **LD3 description 1176 — Fixed (r13).** Description, blank line, start of the lesson text: ink
  y 152..303 in both, x 300..459 / 300..456 (wrap differences **W?**: orig text clips ≈7 px early under
  Wine).
- **LD-M (new) Progress menu item on the designer screen.** Orig shows the menu bar's Progress item
  **disabled** (orange, frame 3) on the designer screen and while the wizard is open; clean shows it **enabled** (white)
  there (on the lesson screen both disable it ✓) (diff (136,466)–(178,475)). Settings disabled in
  both ✓. (In Practice both disable it ✓.) 03 §7.2's "common state" does not say when `IDC_TO_PROGRESS`
  is disabled for the designer; see SC-LDM.
- **LD-F (new, minor) focus frame at designer entry.** Orig draws CREATE in its focused frame (frame 1)
  on entering the designer screen (and after returning from a designer lesson); clean frame 0 (diff
  (489,130)–(589,151), 1424 px).
- **LD-L (new, minor) designer list height.** Orig list white area ends at y 329 (13th row only partly
  visible, cut at y 329); clean's white area runs to y 335 and shows the 13th row fully (same +6 px as
  PR8 in Practice).
- Wizard page 1:
  - **LD6 help text — Still wrong (r13).** On entry both show the same text (STR 41225) at the same
    place (ink x 104/105..269/265, y 337..345) ✓. But in orig the text then **follows the pointer**:
    pointer on radio Standard → one-line text ink to x 357 (STR 7498); Dictation → two lines to x 531,
    y 362; Speed Test → to x 470; Transcription → two lines to x 514; list 1192 → to x 345 (7501);
    OTHER TEXT… → two lines to x 507; pointer on an empty part of the page, on NEXT, or on the
    description panel → panel **blank**. Clean (r13) never changed the text for any of these positions
    (identical panel for all 11 pointer positions, also with stepwise pointer motion).
    Orig detail: the **title edit 1319 never changed the text** — pointer on the edit at entry leaves
    STR 41225; after the panel had been blanked, moving the pointer onto the edit (4 positions, 1 s
    each) left the panel **blank** (no STR 7497). **W?** (hover detection on the system edit control may
    be Wine-specific) — see SC-LD6.
  - **LD10 (new) label 1109 position.** Orig: "selected source name" ink x 93..171, y 153..161 (cap top
    at y 153), inside the list's header band, left-aligned, same serif face/size as the list rows,
    transparent background. Clean: ink x 87..162, y 146..154 — **6 px left and 7 px higher**, so it sits
    on the header band's top frame line. The ink tops equal the rectangle tops in both, so orig's static
    rectangle is at screen (93,153) = page-relative **(21,93)** with the page origin at screen (72,60) —
    exactly the spec's 1109 rectangle 21,93,177,16 (05 §6.6); clean's (14,86) guess is wrong. Glyph
    height 9 px in both.
  - **LD11 (new) source list 1192 rows.** Orig selection bar x 88..260, y 175..188, row pitch 14,
    4 full rows + the top 3 rows of pixels of the 5th (text clipped at y 235); white below it to y 251 is
    frame art. Clean: bar x 86..262, y 173..186 (2 px higher, 2 px wider each side), 5 full rows
    (5th row to y 239). I.e. orig's list client area ≈ x 88..260, y 174..235.
  - Title edit: orig caret at the start of "Untitled", sunken border; clean 1-px black border, caret
    at the end (**W?**, unchanged from round 5).
- **LD5 page-2 10-key picture — Fixed (r13).** No difference in the picture area (diff only help-text
  glyphs and buttons). Minor: with the pointer resting on NEXT orig shows NEXT in frame 1 and BACK in
  frame 0; clean shows BACK in frame 1 and NEXT in frame 0 (pages 2, 3, 4).
- **LD4 spin buttons — Fixed in principle (r13), look differs.** Present on pages 3 and 4. Page 3:
  orig edit x 332..358 + spin x 359..388 (30 px wide), y 152..171 / 189..208 / 225..244, light face
  (227,227,227), small arrows, value **left-aligned** (ink from x ≈337); clean edit 332..357 + spin
  358..375 (18 px wide), darker face, value **centred**. Page 4: orig edit+spin x 345..410 (spin ≈372..410),
  clean 345..388. The page templates (DLG 123/125) give the numeric edits `ES_LEFT` + `WS_BORDER` +
  `ES_AUTOHSCROLL`; the up-down controls have auto-buddy + arrow-keys + set-buddy-int and **no**
  align-left/right flag, template size 10×14 dialog units (System font). The 30/39-px widths are
  **W?** (Wine's dialog-unit conversion), but left alignment of the value is not Wine-dependent.
- **LD7 generated text — Fixed (r13).** New Common Words lesson: 23 (orig) / 24 (clean) distinct letters.
  Remaining file differences: u16 at file offset 0x41 (= L15, the last option flag) orig 1, clean 0 —
  **every** orig custom file (13 disc samples + 3 wizard files) has L15 = 1; trailing u16 (field 18) orig
  0x0018 in two wizard files and 0x0020 in one earlier file, clean 0x0020 (value never read — harmless).
- **LD12 (new, W?) order of equal titles.** After FINISH (second lesson titled "Untitled") orig listed the
  new file in the **first** of the two "Untitled" rows and selected it there (list scrolled by one row);
  clean put the new file in the **second** row. Same description shown (the new lesson) in both.
- **LD8 Yes/No board — Fixed (r13).** DELETE confirmation and the ASK box (End Lesson in designer mode)
  use board 13100 in both ✓. Remaining:
  - **LD8b behind the ASK box — Still wrong.** Orig keeps the typing window with its text visible above
    the box (y 22..105); clean blanks it (empty window). Guide hands now visible in both ✓.
  - **LD8c (new) initial focus of the DELETE confirmation:** orig **NO** in frame 1 (pointer elsewhere);
    clean YES. For the ASK box orig focuses **YES** (clean YES ✓). Clean also showed DELETE (under the
    modal box) in its hover frame while the box was open; orig frame 0.
- **LD9 Start Lesson frame — Still wrong (r13).** On the lesson screen entered by BEGIN orig draws Start
  Lesson in frame 0 (blue text); clean in the focused frame (red text).
- **LD13 (new) designer lesson countdown.** (a) Before the first key orig shows **no** countdown (slot
  empty after Start Lesson); clean shows 59:59 already. (b) Orig decrements once per second also while
  no key is pressed (59:57 → 59:45 with no typing in between); clean's display **does not tick** while
  idle — it stayed 59:59 for >5 s after typing began, and after RESUME stayed 59:30 for 6 s, then jumped
  to 59:19 on the next keystroke. 04 §6.6: decrement once per second. (c) Clean shows an extra red
  arrow-like icon in the right-panel top slot (≈x 577..588, y 91..103) from Start Lesson on; orig
  shows that slot empty in the designer lesson.

### A.4 Ergonomics (05 §8) — r13 d84211b
Same `Zed.rec` both sides (orig's record holds an earlier answer for question 1).
- **ER1 selected-answer frame — Fixed (r13).** Question 1, picture 3: thin black frame around slot 3,
  picture visible inside, no magenta, identical in both; no magenta fragment before the click ✓.
- **ER2 help text at entry — Fixed (r13).** STR 63612 shown in the help panel at window open (ink x
  354..603, y 342..381 in both, glyph differences only); Evaluation pages show STR 63613 ✓.
  Help-panel position identical (no diff outside the glyphs) ✓ (scope item ER2 position).
- **ER3 Video button — Fixed for i = 0..12 (r13).** Present on every Evaluation page 0..12 with the same
  enabled/disabled state as orig (enabled on i = 3, 5, 6, 8, 9, 10, 11, 12) ✓. Remaining:
  - **ER3b page i = 13 ("Finished"):** orig still shows the Video button (disabled, frame 3, ink area
    (532,280)–(605,297)); clean draws **no** Video button there.
  - **ER3c focus frame:** whenever the button is enabled clean draws it in frame 1 (shaded; 283 px of the
    flat face colour (255,206,140) in (525..611, 275..299)), orig frame 0 (967 px) — pointer resting on
    NEXT in both; orig shows NEXT in frame 1.
- **ER4 (new) help text on i = 13 of the Evaluation page:** orig keeps STR 63613 in the help panel;
  clean shows an **empty** panel on that page.
- **ER5 (new) stored answers at window open.** Orig opens with Bob's feet in the red "bad" part
  (`mavis.res` 11521 at (44,308)) — the rating stored in the user record by an earlier session;
  clean opens with no coloured part. After answering question 1 both are identical (Bob area 0 px
  diff). I.e. orig loads the record's ergonomic ratings when the window opens and draws Bob from them
  (05 §8 only says CLOSE stores them) — see SC-ER5. (Orig did **not** pre-draw the 12588 frame on
  question 1 from the stored answer: no frame before the click.)
- Bob art (all parts, every page compared) identical ✓. Evaluation feedback strings: orig chose 63615,
  clean 63616 for question 1 (coin flip, both valid) ✓.
- Minor **W?**: on question/evaluation pages orig leaves the previous Welcome/Review panel's white rim
  visible (rows y 137..139 and columns x 348..351); clean repaints the page cleanly.

### A.5 System-style dialogs — r12 (registration) / r13 (disclaimer, settings)
- **W2b registration goal-minimum box — Fixed (r12).** New clean user through the wizard (ages 16+,
  101 keyboard, Standard), goal 30 → NEXT: the system-style box (navy caption with the program title,
  grey body, OK) is drawn **above** the wizard's picture and the goal edit; nothing of the wizard
  overlaps it (box (170,177)–(469,304)); OK returns to the goal page with the value kept ✓. Orig cannot
  reach this page under Wine (**W?** radios). Settings > User on orig accepts goal 30 with **no**
  message box (both sides) — so no orig comparison for this box was possible.
  Look (no orig reference): text top-left at (190,209) with ≈50 px of empty body below it before the OK
  button; a Windows message box sizes itself to the text (one text line + icon-less body + button row).
- **VCR1 disclaimer (r13) — size fixed, text alignment and buttons still wrong.**
  - Outer window (79,118)–(560,361) = **482×244** ✓ (spec); caption bar y 121..137 (orig under Wine has
    no caption: client (79,143)–(560,362) = 482×220, **W?**).
  - **Font:** sans-serif now ✓ (template font is **MS Sans Serif 10 pt**, not 8 pt: orig glyph cap height
    ≈ 10 px / line pitch **16 px** (lines at y 156, 172, 188, 220, …); clean line pitch **14 px**, smaller
    glyphs (ink rows 11 px vs 13 px).
  - **Alignment — still wrong:** orig centres every line (line centres x 316.5..321, i.e. on the client
    centre ≈319); clean draws every line **left-aligned** at x 100. The static (id 1002, rect 14,5,213,80
    dialog units) has style `SS_CENTER` in the template.
  - **Buttons — wrong size/position:** orig OK (179,327)–(278,354) and Cancel (369,327)–(468,354), i.e.
    **100×28 px** at client (100,184) and (290,184) = template (50,92) / (145,92), 50×14 dialog units ×
    base units (8,16)/(4,8); clean OK (238,326)–(314,350) and Cancel (326,327)–(400,349) — 77×24 / 75×23,
    centred as a pair. Clean should place the buttons from the template with the same dialog-unit
    conversion it uses for the window (482×244 ⇒ base units 8×16 at this font).
  - Body colour orig (245,245,245) vs clean (192,192,192) — **W?** (Wine theme colour).
  - Cancel returns to an identical Media Center (0 px diff) ✓.
- **ST-S1 (new) Settings > User spin control (r13).** Orig shows an up/down control with two arrow buttons
  right of the Typing Speed Goal edit (ink ≈(519,222)–(550,246)); clean draws an **empty white box**
  (≈x 518..550, y 222..246) with no arrows. Same control class as LD4.
- **ST-S2 (new, r13, W?)** After changing only the goal on Settings > User and pressing OK, clean shows a
  Mavis box with the screen-mode-changes-on-restart notice (full-screen radio drawn as "on" in clean; the Wine
  original draws neither radio checked and showed no box). Clean runs windowed; check that this box is
  only shown when the full-screen value actually changed.
- **Hover after a window opens (r13, minor, several places):** with the pointer resting on a button
  when a window opens (Progress PRINT, Settings USE DEFAULTS, wizard NEXT) orig shows that button in its
  hover frame and the hover help text (Settings: USE DEFAULTS help); clean shows neither until the
  pointer moves.

### A.6 Check-Out caret, Keys & Fingers — r13 d84211b
- **CO1b caret — Fixed (r13).** 16 samples 0.1–0.2 s apart before the first key: on-phase rows
  y 367..370, x 483..490 in both ✓; blinking in both (clean off-phase blank; orig off-phase shows rows
  366 and 370 only — Wine XOR artefact **W?**).
- **KF2 guide block — line 1 Fixed (r13), line 2 off by 1 px.** After `P`: line 1 ink x 120..493,
  y 180..192 in both ✓. Line 2: orig x 196..454, y 196..208; clean x 195..454, **y 197..209** (1 px lower,
  first glyph 1 px left; line pitch 17 instead of 16). Glyph weight differs (clean bold, orig regular —
  **W?**, the Wine prefix maps the bold Courier to a regular face). Entry screen 0 px diff ✓.

## B. Areas not covered before

### B.1 Penguin Crossing win path (06p2 §3.7, §3.9) — r13 d84211b
Auto-typist reading the current iceberg's word from the screen with the game's own glyph shapes
(0.12 s/key, one read per word), same user record. Wins: orig 2 (runs "o1", "o2"), clean 1; plus
several crash runs on both sides (reader errors). Frame capture 0.2 s (orig o2), ≈0.22 s (clean).
- Both reach the end of the text and show the base result box (rating-2 opener, 100 % accuracy) over the
  success movie's last frame, default board after REPLAY ✓.
- **PG5 End sequence timing — differs from orig (and from the spec).** Orig o2 (t from capture start):
  last key ≈51.0; penguin dive animation visible 51.02 → 51.62 (4 samples: lean, leap, head-first into
  the water); **success movie starts at 51.82** (title/menu bar covered) — ≈0.8 s after the last key,
  **no 3-s pause** after the dive; box at 57.22 (5.4 s after the movie start). Orig o1 (coarser
  capture): last key ≈58.8, movie already running at 59.87 (≤1.1 s); box 65.06.
  Clean: last key ≈44.5; from 45.65 the penguin is shown in **one static dive pose** (leaning, on the far
  bank above the water, x ≈540..600, y ≈20..90) that does **not change for 3.4 s** (16 samples
  45.65 → 48.79); movie starts at 49.04 (≈4.5 s after the last key); box 55.04 (6.0 s after the movie
  start). So: (a) clean's dive animation does not play (single frame held), (b) clean waits ≈3 s after
  it; orig plays the full dive and starts `pgsucd.flc` right after it. See SC-PG5.
- **PG4 (new) completed words stay on the old icebergs.** In orig, after a word is completed and the
  penguin jumps on, the finished word stays drawn on the iceberg it was typed on, in the typed (gold)
  colour, and drifts with it to the rock (e.g. three earlier words visible on three icebergs while the
  penguin rides the fourth). Clean removes the word from the iceberg when the penguin leaves it (old
  icebergs blank). 06p2 §3.6/§3.7 do not say the word is hidden.
- Word glyph layout on the current iceberg (letters 5 px apart, gold typed colour, capitals and `.`
  used by the text) looked the same in both; the last word of a clean text was a 2-letter fragment —
  the original texts also contain fragments, not compared further.
- Speed number on the sign at a crash end: orig 29 / 56, clean 21 / 35 in two crash runs with similar
  but not identical keystrokes — not a controlled comparison; flagged only.

### B.2 New user, first course lessons, Progress window (04, 05 §7) — r13 d84211b
New user "Pat" on both sides (name page → USE DEFAULTS → ENTER CLASSROOM), classroom monitor →
placement prompt → BEGINNER TYPIST, then lessons 1–4 of the course. Lessons 1–2 had identical content
on both sides and were typed with identical keystrokes (0.5 s / 0.2 s per key); lessons 3 (drill lines)
and 4 (quiz) had different random text per side and were typed from each side's own screen at the same
rate (0.2 s/key, no errors, same lengths ±1 character).
- **New record:** `Pat.rec` identical on both sides (5437 bytes) except one u16: the CScript block's
  `savedQuizSub[0]` (05 §3.4; file offset 170) is **3** in orig, **0** in clean, for a brand-new user.
  See SC-REC.
- **REG-N (W?)** In orig the first key in the name edit replaces the placeholder but the caret then sits
  at position 0, so typing "Pat" produced "atP"; clean produced "Pat". Possibly Wine-specific.
- **LS1 (new) clean lesson 3 needed an extra space at the end.** After the last character of the last
  line clean did **not** end the lesson: caret blinking one cell after the last word (at x 320..327,
  y 101..104), keyboard highlight on the space bar; only an extra space ended it (≈10 s later in this
  run, so clean recorded 22 WPM instead of 60). Orig ended the lesson on the last character (lesson 3
  and quiz 4 on both sides ended on the last character otherwise). Looks like clean's generated drill
  text keeps a trailing space on its last line.
- **LS2 (new) right-panel icon.** From Start Lesson on, clean shows a small red arrow-like icon in the
  right panel's top slot (≈x 577..588, y 91..103) during typing (designer lessons and course lessons);
  orig shows that slot empty while typing; after a scored lesson both show a red circle icon there.
- **LS3 (new) History button after lesson 1.** On the intro of lesson 2 (lesson 1 just finished) orig
  draws History (1178) **disabled**; clean enabled. After the first scored lesson (3) both enabled ✓.
  Orig also hides the Repeat Audio slot there while clean shows Repeat Audio disabled (**W?**, no audio
  device in Wine). On the quiz intro orig shows the guide hands over the keyboard, clean none.
- **LD9 also in the course:** on entering the lesson screen from the placement prompt orig draws Start
  Lesson in frame 0 (blue), clean frame 1 (red). After a finished lesson both show it red ✓.
- Lesson 1 key prompts: the blue key letter in the guide line is at y 144..150 in orig, 143..149 in
  clean (1 px higher; same x 233).
- Results text: identical numbers for quiz 4 (100 %, 60 WPM, 0 errors, 60 AWPM); opener sentence
  differs (orig entry 26-type, clean the other rating-2 opener) — random choice per 04 §9.3 ✓.
- **Progress after the lessons:**
  - Summary: orig "60 WPM, 100 %, AWPM 60; 0 h 1 min; 150 % of goal 40"; clean "33 WPM, 100 %, AWPM 33;
    0 h 2 min; 82 %". The difference follows from LS1 (clean's lesson 3 at 22 WPM: time-weighted average
    of lessons 3+4 = 33) — not comparable; orig's lessons 3 and 4 were both 60. Chart: orig scale
    0..60 step 10, single AWPM bar to 60 (goal 40 below it); clean scale 0..36 step 6 for AWPM 33 / goal
    40 — consistent with the values. Training-time minutes 1 vs 2 (clean had ≈10 s more typing time).
  - Over Time: one record (the quiz) in both, bar to 60, scale 0..60 step 10 in both ✓; ZOOM disabled ✓.
    Axis/tick geometry differences as PG-O2.
  - Key Proficiency: `a s d f` green, all others neutral in both ✓; legend/SHIFT identical; left SHIFT
    frame difference as in A.2.

### B.3 Far Off Adventures — entry, crash timing (06p2 §4.5, §4.7, §4.8) — r13 d84211b
User Pat (Beginner, 50 BPM). Texts differ per side (random); keys typed from each side's own strip.
- **FO5 (new) compass and altimeter before the first key.** Orig shows the compass (left, ≈(10..90,
  370..450)) and the altimeter 4340 at (500,360) **from screen entry**, before any key (also after
  REPLAY), machine static at ≈(260,90). Clean shows neither until the flight has started; in the
  measured run (13 keys at 0.4 s from t = 1.0 s) clean drew them only at **t = 6.5 s** (≈ at the 13th
  key), in another run by t = 3.0 s. 06p2 §4.7 step 1 says "shown and started" at flight start — the
  original evidently shows them at setup (see SC-FO5).
- **FO1 crash timing (main agent's method: machine top y and altimeter at equal elapsed times).** Same
  input on both sides (13 correct keys at 0.4 s, then nothing), 0.25-s capture, t = 0 at capture start,
  keys t ≈ 1.0–6.0. Visible balloon top y (dark-red balloon pixels):
  | t (s) | 9.0 | 10.25 | 12.0 | 13.0 | 15.0 | 40.0 | 42.0 | 44.0 | 45.0 | 46.0 | 47.0 | 48.0 |
  |---|---|---|---|---|---|---|---|---|---|---|---|---|
  | orig | 92 | 100 | 108 | 112 | 120 | 220 | 229 | 237 | 241 | 245 | 292 (crashed) | 293 |
  | clean | 92 | 100 | 100 | 104 | 112 | 213 | 220 | 228 | 233 | 233 | 237 | 241 |
  - Both start descending at t ≈ 9.25 and step **+4 px once per second** (orig steps on the x.00/x.25
    phase throughout: ≈4.1 px/s from 96 at 10 s to 245 at 46 s).
  - Clean deviates twice: at t = 11.25 the balloon goes **up 3 px** (100 → 97) and returns to 100 at
    11.75, after which clean's steps fall on the x.75 phase (one step lost); and at 45.0–46.0 clean
    **misses another step** (233 for 1.25 s). Net clean is 12 px behind orig at 46 s (≈3.8 px/s
    average). No key was pressed after t ≈ 6.0, so the climb at 11.25 has no keystroke cause.
  - Crash: orig reaches 241 at 45.01, falls at 46.26 (next tick) and lies at y ≈293; clean reaches 241
    at 47.26 and falls at 48.26 — same "first tick after y ≥ 239" behaviour ✓, but ≈2 s later because of
    the two lost steps. Crash box: orig 50.26, clean 52.26 (both 4.0 s after the fall ✓).
  - Altimeter frame changes: orig at 10.25, 12.25, 14.25, 17.25, 20.26, 23.26, … (≈ every 3 s,
    4 px × 3 ≈ one 12-px band); clean 10.25, 13.25, 16.25, 19.26, 22.26, … (same cadence, phase
    shifted by the lost step).
  - **FO6 (new) crash fall repeats in clean.** After the crash clean replays the fall each second:
    balloon top 258 → 280 → 290 (48.26–48.76), then 256 → 279 → 289 (49.26–49.76), 259 → 279 → 289
    (50.26–50.76) … until the box; orig falls once and stays at y ≈293.
  - Crash box text (out-of-rhythm crash) and board same; typing strip (upper + lower rows) visible
    behind it in both ✓ (FO2 stays fixed).
- **FO7 (new) too-many-errors end.** 13 wrong keys at 0.45 s: orig plays the machine's fall at
  t ≈3.0–4.0 s and **hides the typing strip** at that moment (no tiles from t = 4.0); clean falls ≈1 s
  later (sea level at 5.0, bobbing 6–7, sinking 8.0) and keeps both strip rows visible behind the box.
  Too-many-errors box: orig 8.0 s, clean 8.75 s after capture start. (The altitude-crash path keeps
  the strip in orig — only the error path hides it.)
- **FOA1 text repetition — OK in both (r13).** Typing correct keys fast (0.25 s/key, reading the strip's
  newest tile; out of rhythm, so the machine descends slowly and ≈200 keys fit before the end): after
  the last character of the item text both strips continue with **one space and the item text again**
  from its first character ✓ (06p2 §4.7 step 8).
  - **TX1 (new) item text length/end.** Orig's item text was 154 characters, 24 whole words, ending on a
    complete word; clean's was 150 characters (reader-corrected) ending in a 1-letter fragment. Together
    with Penguin (orig texts ended on the complete words in both orig wins; clean's ended on a
    2-letter fragment) this suggests orig's Game Hall random-word texts are **not** cut to exactly the
    target length (04 §5 "cut to exactly target length") but end after the word that reaches it. See
    SC-TXT.

### B.4 Credits name phase (07 §5) — r13 d84211b
User "Maximilianus Long" (17 characters) on both sides; quit box YES clicked on both at the same
instant; 25-fps lossless screen capture of both. Skip input: clean got a key press 5.12 s after YES;
the original under Wine ignored the key (credits window had no keyboard focus without a window manager,
**W?**) and was skipped with a mouse click 35.5 s after YES instead. Times below are relative to the
skip moment's visible effect (roll/logo removed, caption 2638 shown = "phase start").
- Clean: caption 2637 appears 3.12 s after YES ✓ (t = 31).
- **CR2 (new) first letters come one burst too early in clean.** Orig: phase start → no letters for
  0.40 s; then bursts of 5 letters at +0.40, +0.88, +1.40, +1.88 s (letters ≈40 ms apart inside a
  burst: "Maxim", "ilian", "us Lo", "ng"). Clean: the **first 5 letters appear in the same frame as the
  caption** (phase start), then bursts at +0.40, +0.88, +1.44 — so the whole name is complete at
  +1.44 instead of +1.92. 07 §5: nothing happens on the tick t = 723; caption from t > 723, letters on
  ticks with (t − 723) mod 5 = 0 → the first letters at t = 728 (0.5 s after the skip), as orig does.
  Clean apparently draws a burst on the t = 723 tick (or treats the skip tick as a qualifying tick).
- Letter placement identical (name ink starts x ≈268, same row; centred) ✓; letters inside a burst one
  capture frame (40 ms) apart in both ✓.
- End: both windows close **6.60 s** after the phase start ✓ (t 723 → 790); clean exit status normal,
  nothing on the console.

## Not done / not observable
- Registration goal-minimum box and wizard pages 3–6 on orig (Wine radios); orig Settings > User
  accepts a goal below the minimum without any box, so no orig reference for the message-box look.
- Progress Summary with truly identical input: lessons 3+ have random text per side, and clean's LS1
  (extra space) changed its lesson-3 speed; Over Time and Key Proficiency compared, Summary values only
  explained.
- Penguin immediate-spawn (PG3) on orig, Penguin pause; Road Race pause with the pace car visible;
  Speed Test ST3 nuance (orig non-zero WPM while all keys wrong).
- Wizard "Other Text…" path (label 1109 = STR 7155) — file dialog not driven.
- Credits skip by **key** on orig (Wine: no keyboard focus) — the orig skip was done by mouse click.
- Ergonomics AVI (Wine).
- Original-side Wine copy changed this round: `Zed` goal set to 30 (Settings > User), new users `Pat`
  and `Maximilianus Long`, new custom lesson `12165636.mcq`, extra game/lesson results for Zed/Pat.
  Clean user folder `/tmp/qe-users-r12` holds the same users plus `Wz`.
