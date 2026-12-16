# Round 9 test report — QwertyEngine r16 (543fdee) vs. original

Suspected spec corrections from this round are being verified and will arrive as spec updates.

Method: clean build r16 (staging head 543fdee) on Xvfb :78 (`--run-dir` = disc Run folder,
`--user-dir /tmp/qe-users-r16`, seeded with byte copies of the original's current user records and the
`Custom` folder), original under Wine on Xvfb :77, same steps driven side by side, 640×480 client
screenshots compared pixel by pixel / by bounding boxes. Original-side caveats (marked **W?** where they
may matter): Wine at 24 bpp, Liberation fonts substituted for MS fonts, no audio device, AVI playback
fails, custom radio/tab buttons ignore clicks under Wine. Coordinates are 640×480 client coordinates.
"orig" = original, "clean" = r16 543fdee. Written incrementally; sections not filled were not reached.

---------------------------------------------------------------------------------------------------

## 0. Crashes / console
- **BLOCKER (new, regression in r16): no keystroke is accepted in any lesson.** INTRO lesson 1 of a new user
  (`Nine`, after BEGINNER TYPIST; also after re-login and after a program restart) and Zed's INTRO lesson
  (`j`): the key shown by the guide (`a` / `j`), wrong keys (`x`), digits, keypad keys, Return — nothing
  changes on screen (no advance, no "Try again.", no counter start); Esc still opens the pause box. Keys sent
  with xdotool and with XTest alike; the same keys work in the games (Check-Out Time). The original advanced
  on every correct key. Cause visible in the clean source (`src/core/features/LessonRunner.cpp:386-389`):
  the round-10 Tab change put two statements under the final `else` without braces, so
  `return e->key() == Qt::Key_Tab;` now runs for **every** key that reaches that point and the keystroke
  is never processed. Everything that types through the lesson runner (course lessons, designer lessons,
  dictation typing, practice, speed test — see C) is affected.
- No crash, no hang during the runs. Console (`round9-console.log`): only FFmpeg's stream-info lines for
  `BODY05.AVI` (ergonomics Video) and one `Failed to open VDPAU backend libvdpau_nvidia.so` line (second run,
  VCR screen entry; harmless, no visible effect). Program ended normally through quit box YES → credits →
  Space in all runs.

## A. Re-test of round-8 "Still wrong" items and round-10 spec items
User `Zed` (Beginner, goal 31) on both sides unless stated; both started from byte-identical records.

### A.1 Start 12031 focus per entry path, tour rows (08 §5.2, §5.3) — 0.25-s sampling of the red Start text
| Entry | orig | clean |
|---|---|---|
| classroom monitor, first lesson-screen visit (long tour) | frame 1 from 0.5 s; Custom 2.75–6.5, Repeat 6.75–14.0, History 14.25–18.0, ◄/► rows (no red, not measured), Start from 26.0 s | identical sequence shifted −0.25 s (Custom 2.5, Repeat 6.5, History 14.0, Start 25.75) ✓ |
| classroom monitor, second visit (no tour) | frame 1 from 0.5 s for 6 s | frame 1 from 0.5 s ✓ |
| designer BEGIN (pointer resting on BEGIN) | frame 1 from 0.5 s for 8 s | frame 1 from 0.5 s ✓ (**LD9c Fixed**) |
| designer list double-click | frame 1 from 0.25 s | frame 1 from 0.25 s ✓ |
| END LESSON from the lesson pause box (course INTRO lesson, pointer resting on the button, then moved away) | frame 0 for 9 s | frame 0 for 9 s ✓ |
| placement prompt BEGINNER TYPIST | see A.3 | |
- **LT1 Fixed:** during the tour exactly one panel button is red at any sample in both (never Custom and
  Start together) ✓.
- Screen after END LESSON: 0 px difference outside the Mavis text glyphs ✓ (hands at rest in both).

### A.2 Dictation lesson (designer sample dictation lesson, no tour running) — **Fixed except the hands after the first Start**
- BEGIN → description, Start frame 1 in both ✓.
- **First Start (STR 53 panel):** Custom Lesson **disabled (frame 3) in both** ✓ (round 8: clean frame 1).
  **Still wrong (DIC-H):** orig shows the guide hands **at rest** on the keyboard (diff (145,360)–(448,459),
  ≈19 300 px), clean shows **no guide hands** at this point.
- **Second Start:** Repeat Audio in the shared slot (enabled, frame 0) in **both** ✓; hands at rest with no
  key-cap highlight in **both** ✓.
- **Ctrl+R before any other key:** both start the lesson clock at once — 3.3 s later both show **59:56** and
  WPM 0 ✓.
- Lesson pause box during dictation: caret sampled every 0.15 s — before the pause both blink an 8×4 caret
  (32 px in 4–5 of 10 samples), during the pause **0** caret pixels in 14 samples in both ✓ (**PR-C / SC-CARET
  behaviour now matches on the lesson screen**).
- END LESSON → ASK → YES → designer ✓.

### A.3 Check-Out Time result speed (CO-S1) and item cycle (CO-S2)
Game Hall → Check-Out Time (user `Zed`), new typist: reads each price from the box by bitmap templates
(cells 8 px wide from x 484, rows 338..346 on both sides), polls the box every ≈2 ms, waits a fixed reaction time
R after the box becomes visible, then sends the digits + space with XTest at a fixed interval K and logs
box-visible / first-key / last-key / box-hidden times (ms resolution). Runs ended by the text end (21–22 prices,
90–91 characters) on both sides.
- **CO-S2 Fixed:** separator key → next price box visible: orig 2.73–3.27 s (means 2.96, 3.05 s in two runs),
  clean 2.73–3.38 s (means 3.15, 3.18, 2.97 s in three runs) ✓. Box hidden 0.100 s after the separator in both.
- **CO-S1 — much closer, still too high in clean.** Expected value per 04 §9.1 computed from the log:
  ms = (price 1: separator − first key) + Σ(price i ≥ 2: separator − box visible); KPM = chars·60000/ms.

  | run | R / K | chars | spec ms from log | spec KPM | reported KPM | ms implied by report |
  |---|---|---|---|---|---|---|
  | orig | 0.35 / 0.10 | 90 | 13.93 s | 388 | **385** (89 %, OCR misreads) | 14.03 s |
  | orig | 0.60 / 0.10 | 91 | 19.53 s | 280 | **278** (93 %) | 19.64 s |
  | clean | 0.35 / 0.10 | 91 | 14.03 s | 389 | **451** (100 %) | 12.11 s |
  | clean | 0.60 / 0.10 | 91 | 19.03 s | 287 | **319** (100 %) | 17.12 s |
  | clean | 0.35 / 0.25 | 91 | 24.52 s | 223 | **281** (100 %) | 19.43 s |

  Orig matches the spec formula within 1 %. Clean times **≈1.9 s too little at K = 0.10 s and ≈5.1 s too
  little at K = 0.25 s**, i.e. 20 gaps × 0.096 s and 20 gaps × 0.254 s: the extra exclusion per price equals
  the interval between the **last digit and the separator**, independent of R. So clean's excluded interval
  starts at the keystroke **before** the separator (looks like W is taken from the last-key stamp before the
  separator updates it), not at the separator itself (04 §9.1: W = the tick while handling the separator).
  The time from the box becoming visible to the first key (R) **is** counted correctly by clean now.
- Requested delays (clean, R = 0.35 run, 21 prices): box visible → first key 0.350 s (±1 ms, set by the
  typist), first → last key of a price 0.10–0.40 s (2–5 keys incl. separator), separator → box hidden
  0.100–0.101 s, separator → next box visible 2.89–3.38 s (mean 3.15 s).
- **W? note:** after REPLAY the original accepted keys without a click this time.

### A.4 Lesson Designer / wizard
- **LD6b Fixed:** wizard opened by CREATE (pointer resting on the description panel): STR 41225 shown from the
  first frame in both (ink x 104..269, y 337..345 orig) ✓.
- **OT-P Fixed:** after double-clicking the text file in the open dialog the pointer is at client (145,271) in
  **both** (orig screen (225,331) = client (145,271)); help 7502, label 7155, description 41224, list selection
  removed in both ✓. Open dialog starts in the `Custom` folder with filter "Text Files (*.txt)" in both ✓.
- **WZ-N Fixed:** NEXT to pages 2, 3, 4 with the pointer resting on NEXT: NEXT button area 0 px diff on every
  page ✓ (remaining diffs: radio art **W?**, edit digits, help glyphs).
- **LD-SB (new, minor) wizard list 1192 scroll bar position:** orange bar art bbox orig x 264..285, y 174..242;
  clean x **262..283**, y **176..244** (2 px left, 2 px lower; same in the round-7/8 shots). Inside the bar
  (column x 274) orig up arrow rows 179..186, thumb 195..204, down arrow 230..236; clean 183..188, 196..203,
  231..237. Designer list 1175 bar identical in both (x 245..266, y 153..334) ✓. With 03 §8.6 (bar at
  list-relative x = listWidth − 27 … − 4, from the list top) and 05 §6.6 (list 1192 at page 14,115, width 204)
  the original's bar starts at the list's top row; clean's list or bar is placed 2 px off.
- Title edit look (sunken border/caret vs clean's 1-px black frame) and radio art unchanged — **W?** as before.
- **LD11 still 1 px:** wizard list 1192 selection bar of row 1 y 175..188 (orig) vs 176..188 (clean); 5th row
  ink to y 235 (orig) vs 236 (clean); white area to y 251 in both. Designer list 1175 selection bar now
  152..165 in **both** ✓ (Fixed).

### A.5 User records (05 §3.2, §3.4)
- **SC-US / user state Fixed:** new user created through registration (name page, USE DEFAULTS → ENTER
  CLASSROOM; 4-letter name, so the field is at offset 38 = 32 + 6): record written at creation **2 in both**,
  byte-identical apart from the name (orig's name came out as `ineN` — Wine edit caret quirk, **W?**); after
  placement BEGINNER TYPIST, the INTRO lesson (orig typed to the end, clean could not type — see 0) and START
  AS A DIFFERENT USER: field **3 in both** ✓; placement-pending byte (offset 36) 1 → 0 in both ✓, chapter[0] = 1
  in both ✓. Only other difference: gameDrift (offset 152) orig −1, clean −2 (not required exact).
- **RS3 Fixed:** `Zed.rec` after four Check-Out Time runs: CScript chapter[1] (offset 174) = **0 in both** ✓.
  Differences after the session: totalTypingMs[1] (offsets 2836..2839; different Check-Out play time, expected),
  2802/2806 reserved (known), and **gameDrift (offset 150): orig 0, clean 6**. 05 §3.4: gameDrift is reset by
  every course (re)initialisation incl. the typing-mode switch — the original's 0 after the last Check-Out
  run fits that; clean apparently does not reset it on Check-Out's temporary mode switch (no visible effect).
- Typing mode byte unchanged in both after Check-Out ✓.

### A.6 Progress / menus / settings
- **OT-0 Fixed:** Progress Over Time (via the Progress menu): chart area 0 px difference — Y labels 0..36 incl.
  the "0", label x positions and slot label "1" identical ✓ (round-8 1-px/2-px offsets gone). Remaining diffs:
  tab art (**W?**) and help glyphs.
- **MN1 partly Fixed:** Progress sub-menu opened by a click on its title (menu verified open), pointer then
  warped (fresh program run, classroom):

  | pointer to | orig | clean |
  |---|---|---|
  | upper wall (450,60) | stays open | stays open ✓ |
  | crown logo picture (420,140) | stays open | stays open ✓ |
  | whiteboard (250,200) | stays open | **closes** |
  | GAMES door hotspot (600,300) | stays open **and** the door shows its hover popup "Game Hallway" | **closes**, door hover + popup shown |
  | Game Hall ceiling (300,100), floor (320,380), left wall (100,300) | stays open | stays open ✓ |

  (In the first, long run clean also closed over the wall; on a fresh run it stays open — not re-checked.)
  So clean now keeps the menu over the script background, but closes it when the pointer reaches a screen
  button (IDC_WHITEBOARD is a NO_HIGHLIGHT button, the GAMES door a normal hotspot), whereas the original keeps
  the click-opened sub-menu open while handing the hover to the screen button — see SC-MN2.
- **Settings > User unchanged (A.10 of round 8):** opened with the pointer resting where USE DEFAULTS appears:
  USE DEFAULTS in frame 1 in **both**, but orig shows its help (ink x 107..482, y 364..375) and clean's help
  panel stays **empty**; clean draws a caret after "31" in the goal edit at open (orig none; edit border/radios
  **W?**).
- Quit box: orig draws the "Exit" title in its hover colour while the box is open, clean white (diff
  (578,465)–(595,472)) — unchanged.

### A.7 Registration / placement prompt
- **Button under a modal box (unchanged):** USE DEFAULTS behind the USE-DEFAULTS box: orig frame 0, clean
  frame 1 (diff (110,422)–(228,443)).
- Placement prompt: identical except TEST TYPING LEVEL — orig draws it with an extra dark-blue outline along
  the bottom edge and through the label (default-button focus look, **W?**), clean frame 1 without it (same in
  the round-8 shots).

### A.8 Remaining 1–2 px items from round 8
- Login list scroll thumb (8+ entries, top): orig rows 161..170, clean 159..168 — **still 2 px higher**.

## B. Ergonomics (05 §8) — window opens on both sides again
Cause of round 8's "does not open": the clicks were sent while the Media Center's first-visit tour was still
running (the tour row highlighting IDC_ERGONOMICS is visible right after entry). After waiting ≈15 s for the
tour to end, one click on Bob's torso (95,250) opened the window on **both** sides. Same record on both
sides (`Zed`, stored ratings from earlier rounds: question 1 "bad").
- **Window at open:** Bob identical (stored red feet drawn from the first frame, 0 px diff in Bob's area) ✓;
  help panel shows STR 63612 in both ✓; BACK disabled, NEXT and CLOSE identical (pointer resting on Bob) —
  **ER7 Fixed** ✓. Remaining diffs: help glyphs (font **W?**) and the tab art (orig draws both tabs in the pale
  art under Wine, clean the selected tab green — known since round 5, **W?**).
- **Checklist pages i = 1..13 (NEXT ×13):** title strips, question texts (glyphs only), the three pictures,
  Bob's yellow current-part highlight identical on every page ✓. **ER6 Fixed:** the "Finished" page (i = 13)
  keeps STR 63612 in the help panel in both ✓.
- **Evaluation pages i = 0..13 (NEXT ×14 more):** title strips, Review/Congratulations panels, feedback text
  (question 1 = stored "bad" answer text, questions 2..12 = STR 85 unanswered) and help STR 63613 identical in
  position ✓. Video button present on every page 0..13 in the same frames (enabled pages and disabled pages
  pixel-identical) ✓; on i = 13 NEXT disabled in both ✓.
- **Answer + stored rating:** reopened, NEXT ×2 (question 2), clicked picture slot 1: 12588 frame around slot 1
  and Bob's legs in the "good" part identical in both ✓. CLOSE → `Zed.rec` saved by both at once; the two
  records differ only at offsets 2802/2806 (history reserved fields, orig non-zero, clean 0 — known, fine);
  the item-2 rating byte (offset 5441) = 0 in both ✓.
- **Video (clean only; AVI fails under Wine):** Evaluation i = 3 → Video plays `AVIs/BODY05.AVI` (05 §8 ✓),
  320×240 picture at (160,80)–(479,319); after the end the page returns, Video button drawn in its focused
  frame. Console: only FFmpeg's stream info lines (no errors).
- **ER8 (new) NEXT loses its focus frame after a click.** Orig: after a NEXT click NEXT is drawn in frame 1
  (shaded) on every following page — also after the pointer moved away (e.g. to (200,420)) and after a
  click on a picture slot (the pictures take no focus). Clean: NEXT in **frame 0** after each click while
  the pointer rests on it (diff (438,423)–(510,444), 1059 px on every checklist/evaluation page); it shows
  frame 1 only once the pointer moves over it again (hover). Round 7 had both in frame 1 after the first NEXT
  click (03 §8.5: a clicked push button holds the keyboard focus → frame 1). Same family as WZ-N (A.x).
- **ER9 (new, minor, W? possible) white frame around the question / feedback text.** Orig: a white
  (255,255,255) border around the text static — columns x 348..351 and 612..616, rows 137..139 — down to y 194
  on checklist question pages and to y 259 on Evaluation question pages; the inner area shows the pale panel
  colour (247,239,239). Clean: no white pixels there (panel colour to the edges). Present in every orig shot
  since round 5 (not reported before). Could be the Wine static-control erase colour; check whether the text
  statics are erased with the window colour on the original.

## C. Regression sweep
Path: login Zed → classroom → lesson screen (long tour, INTRO start / pause / END LESSON) → Media Center (tour,
Ergonomics ×3) → Lesson Designer (BEGIN, ASK box, list double-click, dictation lesson, wizard incl. Other Text,
pages 2–4, CANCEL) → Game Hall → Check-Out Time (5 runs) → classroom → Progress (Over Time, Summary, Key
Proficiency via the menu) → Settings > User → quit box → START AS A DIFFERENT USER → registration of `Nine`
(name page, USE DEFAULTS) → classroom → placement prompt → BEGINNER TYPIST → INTRO → logout / re-login →
Zed → Media Center → VCR disclaimer OK → VCR screen → Practice (category, item, typing, pause, END PRACTICE)
→ Speed Test (start, typing, pause, END TEST) → Game Hall: all other 7 games start / Esc / END GAME → Help >
Finger Positions (Shift+P) → classroom → quit → credits. Clean restarted once (to check the blocker on a fresh
process).
- **Lesson typing (blocker, see 0):** course INTRO lessons (two users), Practice ("ASTER": orig advanced 5
  characters, 47 WPM in the pause box; clean 0 characters, only the caret blinks) and Speed Test ("Whi"/"Did":
  orig advanced, clean nothing) all ignore keystrokes in clean. Keys & Fingers (Shift+P) and all games accept
  keys in clean ✓.
- Screens with 0 px difference: login (except the known 2-px thumb), Media Center, Game Hall after every game
  (END GAME → Hall 0 px for all 8 games), Help menu, Finger Positions entry, Go To menu, classroom (except Mavis
  animation frames).
- Game pause boxes (Esc, pointer outside the box): box button area (180..310, 240..360) 0 px diff for all 8
  games ✓ (GP1 still fixed).
- VCR disclaimer: text line tops 156, 172, 188, 220, …, 300 in **both** ✓ (round-8 1-px offset Fixed); box colours
  **W?**. VCR screen list white-on-white under Wine (**W?**, known).
- Practice list selection bar row 1 at x 300: orig y 107..119, clean 108..120 — **unchanged 1 px**.
- Key guide line 1 (INTRO `j`): ink rows 141..153 (orig) vs 141..152 (clean) — top now equal, 1 px shorter at the
  bottom (font **W?**); line 2 141..169 equal ✓.
- **PG-S5 (new, minor) Summary Y labels 1 px left:** ink x 119..129 (orig) vs 118..128 (clean), rows identical
  (151, 166, …, 243); also in the round-8 shots. (Over Time labels now match.)
- Key Proficiency: key colours identical ✓ (glyphs only).
- Speed Test entry box, pause box: identical apart from glyphs ✓. END TEST returned to the previous screen in both.

## Not done / not observable
- Lesson-typing content checks (INTRO / drill / quiz results, designer lesson results, practice/speed-test
  results, dictation typing) could not be compared: clean ignores all lesson keystrokes (blocker, section 0).
- Ergonomics tab switching by click and Evaluation feedback after a new answer (Wine tab buttons); ergonomics
  AVI on the original (Wine).
- Registration pages 3–6 (Wine radios); dictation audio / Ctrl+R sound (no audio device under Wine).
- MB-F (Practice: click on the disabled Progress title takes the list focus) not re-tested.
- Original-side Wine copy changed this round: new user `ineN` (the name typed as "Nine" came out as "ineN"
  under Wine), Zed's record updated (ergonomics answer for question 2 = good, Check-Out runs). Clean user
  folder `/tmp/qe-users-r16` holds the same users (clean's new user is `Nine`).
