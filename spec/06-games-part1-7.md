# 06 — Typing games, part 1: shared game framework, Game Hall, Chameleon Picnic, Check-Out Time, Road Race, Space Junk, Shark Attack

Status: draft. Markers: **[confirmed]** seen in code/data, **[inferred]** deduced, **[unknown]** not determined.
Coordinates are screen pixels in the 640×480 game area (origin top-left). "Rate" is an animation speed percentage (100 = authored speed).
Resource references: `anim.res#2386` = object with ordinal id 2386 in container anim.res, etc. Other specs referenced:
lesson engine / typing window / result formulas (04), users & progress (05), UI shell & screen scripts (03),
FLC/SMK formats (01, 07), Penguin Crossing / Far Off Adventures / Creature Lab (06p2).

---------------------------------------------------------------------------------------------------
## 1. Engine model shared by all games

### 1.1 Main loop and timing
- The original drives games from the application idle loop with no throttling: every pass it (1) updates every registered game
  object, (2) dispatches the events they return to the game, (3) advances sprite animations whose frame delay has elapsed,
  (4) runs sprite collision tests, (5) redraws dirty rectangles. **[confirmed]**
- All motion and timers are wall-clock based (millisecond tick counter); only a few "per-update" steppers (pace car, gauges,
  bug-hop wait) depend on the update frequency. The original update rate was machine dependent and its millisecond counter had
  ~10–16 ms granularity. **[confirmed]**
- Reimplementation rule (reproduces the original feel) **[inferred]**: run object updates at a fixed 60 Hz; advance sprite frames
  by elapsed time (frame delay, §1.2); per-update steppers move one frame per update (so pace car and gauges slew at 60 frames/s);
  movers step only when both their step interval has elapsed and their sprite frame changed since their last step (§1.3).
  Resulting step period of a mover ≈ max(step interval, frame delay), quantised up to the next frame change (and to the 16.7 ms
  update). Speeds this gives (major axis):

  | Mover | Step | Interval | Frame delay | Speed |
  |---|---|---|---|---|
  | Check-Out Time item to scanner (item rate 120–190) | 6 px | 18 ms | 56–35 ms | ≈ 0.9 × item rate px/s (107–170 px/s) |
  | Check-Out Time item to bag (rate item+60) | 10 px | 18 ms | 37–27 ms | 270–370 px/s |
  | Check-Out Time bag drop (rate 400) | 5 px down | 18 ms | 16.75 ms | 2 frames per step → ≈150 px/s |
  | Space Junk junk (rate 3·Gk′+100, §1.7) | 2 px | 17–23 ms | 6700/rate ms | Gk 20: ≈48 px/s (≈5.5 s to the ship from the left); Gk 40: ≈66 px/s (≈3.9 s); Gk 60: ≈83 px/s (≈3.1 s) |
  | Space Junk laser (rate 1000) | 2 px | abs(T·1000/dx) ms | 6.7 ms | whole path in ≈ T/2 s (T = ShotTime, default 6 → ≈3 s), limited by the interval |

- Intro voice: when a game screen is first painted, a one-shot 100 ms timer fires; the game then plays its intro voice clip once
  (if the "voice" preference is on). **[confirmed]**

### 1.2 Stage, background, palette, sprites
- Each game screen has a sprite stage whose backdrop is a 640×480 8-bit bitmap from mavis.res (per game, below). The stage
  palette is the background bitmap's 256-entry palette. **[confirmed]**
- Game sprite animations are FLC objects in anim.res (type 1 data starting with u32 size + u16 0xAF12). For every game in this
  part, the sprite FLC palettes are byte-identical to that game's background palette; palette index 0 is (255,0,255) and pixel
  value 0 is transparent. Header/chunks are standard (07 §3.5); no custom frame markers are used by these games.
  **[confirmed]**
- Full-screen/overlay "movie" FLCs in Run/Content are played through the same sprite mechanism (file loaded by name from the
  Content folder). `REWARD.FLC`, `SPACRWRD.FLC`, `SPACFAIL.FLC` share their game's palette; `rfgrass.flc`, `rfdesert.flc`,
  `rfsnow.flc` carry their own palette; like all game FLC sprites they are colour-matched to the current screen palette
  (`07-audio-video-rendering.md` §4.2.1) and the screen palette does not change while they play. **[confirmed]**
- Sprite properties: position (x, y), depth z (higher draws in front), visible/hidden, current frame, frame delay, loop flag,
  "held" flag (no automatic frame advance; frames set by code), collision category and collision mask, hit flag. **[confirmed]**
- Frame delay = FLC header speed (ms) × 100 / rate. Almost all game FLCs have speed 67 ms. anim.res#2451–2454 contain a bogus
  speed (34464) but are only ever stepped manually. **[confirmed]**
- Non-looping sprites stop on their last frame. **[confirmed]**
- Collision: after animation, for each sprite A whose mask ≠ 0 and every other sprite B whose category shares a bit with A's mask
  and whose bounding rectangle overlaps A's, A's hit flag is set. Game code polls and clears hit flags. **[confirmed]**
- Bitmap-cell sprites: a type-0 bitmap can be sliced into a grid of equal cells (row-major frame order). When such a sprite is
  created its transparent key is set to the value of the first pixel stored in the DIB (the bottom-left pixel), not index 0;
  the creator may then switch transparency off. The only bitmap-cell sprite in these games is the Chameleon placard sheet
  mavis.res#3200 (first pixel 235), and Chameleon switches its transparency **off**: placard tiles are drawn fully opaque
  (tan tile with dark 1-px border) **[confirmed]**. (Sheet palette = the Chameleon background palettes, so colours are exact.)

### 1.3 Animated game objects
Every game object has: started flag, visible flag, disabled flag, pause nesting counter, position (x, y, z), a sprite, a
timestamp, and an `update()` that returns an event code (0 = nothing). Objects are updated only when started, not disabled and
not paused. Non-zero codes are delivered to the game's event handler together with the object. Common operations:
start (mark started, reset timestamp, let sprite animate unless held), stop (unstarted, sprite held), show, hide, set x/y/z,
pause/unpause (nesting), and a class-specific "set value". Child objects move with their parent. **[confirmed]**

Object kinds used by these games **[confirmed unless noted]**:

| Kind | Construction parameters | Behaviour |
|---|---|---|
| **One-shot** | anim, x, y, z, rate, hideWhenDone | Created stopped and hidden. *Trigger*: frame 0 + start. Update: at frame 0 advance one frame and show; when the last frame is reached → stop, hide if hideWhenDone, return 1. |
| **Loop** | anim, x, y, z, rate, visible, restartDelayMs | Delay 0: sprite loops forever. Delay > 0: plays once; parked on last frame and hidden; when `now > lastStart + delay` restarts from frame 0 (shown while playing). Initially parked on the last frame with lastStart = creation time. |
| **Single frame** | anim, x, y, z | Held sprite, rate 100, visible. *Set value(f)*: frame = max(f,0) and start. Update: show, stop, return 1 if frame = lastFrame. |
| **Gauge** | anim, x, y, z, rate, visible | Held sprite. *Set value(p)*: p clamped to 0..100, target frame = N·p/100 (integer), start if changed. Update (one step per update): if frame = target → stop; else show and move frame one step toward target; if frame ≥ N−1 → frame = N−1, return 1. "Fill" helper: step to N−1 redrawing every frame. |
| **Pace** | anim, x, y, z, rate | Held sprite with N frames. Initial target = N/2−1, initial frame = target−3. *Set value(speedPct, progressPct)*: dead zone = 3 if progress < 25, 2 if < 60, else 0; k = trunc((N div 2)·speedPct/100) (≥0; if k > N then k = N−1); target = N−k; if abs(target − frame) > dead zone → set target, start. Update: one frame step toward target per update; returns 1 when frame < target and frame = N/2−1; returns 2 when frame = N/2−4; stops at target or when out of range. |
| **Splat** | threshold T, anim, x, y, z, rate; random box (xMin, xMax, yMin, yMax, K) default (20, 550, 20, 230, 100) | Hidden, stopped. *Set value(correct)*: on an incorrect keystroke increment its counter; when counter = T pick a random point (x in [xMin,xMax], y in [yMin,yMax]) repeating until x ≤ K or y < K, move there, frame 0, show, play once (holds last frame). Reset: hide, counter = 0. |
| **Mover** | anim, x, y, z, rate, collision category, travelTime T | Created hidden, looping animation. Fields: start (x0,y0), target (tx,ty) (−1 → 280 / 180), position as reals, velocity (vx,vy), step interval. *Set path(x,y,tx,ty)*: unless a manual velocity was set, the major axis gets ±1 and the minor axis d_minor/abs(d_major); both are doubled (2 px per step on the major axis); stepInterval = abs(trunc(T·1000 / (tx − x))) ms (always based on the x distance). *Set velocity(vx,vy)*: manual velocity; keeps the last interval. Update (only if visible): a step happens only if the sprite's frame number changed since the previous step AND now > nextStep; nextStep = now + interval; position += velocity. Returns 2 if the sprite's hit flag is set; otherwise 1 if (vx>0 and x ≥ tx) or (vx<0 and x ≤ tx) or (vy<0 and y ≤ ty) or (vy>0 and y ≥ ty); else 0. A mover keeps moving (and keeps returning 1) until code changes its path. Note the frame-change gate: movement speed is also limited by the sprite's animation rate. |
| **Shuttle** (Space Junk) | anim, x, y, z, rate | Visible, looping. *Set value(targetFrame)*: start; update returns 1 and stops when (frame − 1) = targetFrame. |
| **Countdown timer** | mode (0 = countdown, 2 = unlimited), period (default 1000 ms), display position, two palette indices | Every period: remaining −= 1 s and elapsed += 1 s (unless frozen); returns 2 each tick; when remaining reaches 0 (countdown mode) it stops and returns 3. *Start(count)* sets remaining. Default remaining is "infinite" (−1). Display (games): when visible, every update draws the remaining time as `MM:SS` (minutes and seconds, each zero-padded to two digits, e.g. `04:07`; 5 characters) at (x,y) with the default GDI font, text colour = stage palette entry fg and opaque background = palette entry bg. |

### 1.4 Audio categories
- Music: game themes and win/lose stingers are files in `Run/Content/Music/` (names below; matched case-insensitively). Theme loops;
  stingers play once. Requires the "music" preference. **[confirmed]**
- Effects: short WAVs inside the game's own container (by name or id). Require the "sound effects" preference. **[confirmed]**
- Voice: Mavis voice clips in sound.res (by id or name). Require the "voice" preference. **[confirmed]**
- Smacker reward/fail movies (Check-Out Time, Shark Attack) play modally and cannot be skipped; their audio follows the effects
  preference. **[confirmed]**

### 1.5 Typing core shared by the games
All five games are built on the lesson typing core (04: speed/accuracy formulas §9.1, result recording §9; game typing windows: §1.8). Game-relevant behaviour **[confirmed]**:
- The game text comes from the current lesson item (app mode *game hall*: an item generated for the game, §2.3; *course*: the
  course lesson's item, 04). Text preparation: control characters (<0x20) and bytes >0x7F become spaces; trailing spaces removed.
- Per keystroke (only while running): ESC is ignored; the first keystroke starts the clock and (if the game has a time-limited
  timer) starts the countdown; keystrokes are counted (not backspace); in 10-key items Enter and Space are interchangeable;
  speed/accuracy are recomputed after every keystroke; only printable characters, Backspace and DEL (0x7F) are accepted;
  backspace only if allowed and position > 0. The game hook receives (typed, expected) before the position is advanced.
- Error handling: a wrong key increments the error count and plays the game's error sound (if any). If the item has
  "restart word on error", the position goes back to the start of the current word. If the item has "must correct errors" the
  position does not advance on a wrong key; otherwise it does.
- The game ends when the position reaches the end of the text, or the error count exceeds the item's error limit, or the timer
  expires, or the player quits. Outcome codes: canonical table in 04 §9.2; games produce 2 (quit), 3 (time
  expired), 4 (too many errors) and 5 (completed) **[confirmed]**. Statistics: accuracy = (chars − min(errors, chars)) / chars; WPM = chars·60000 / (ms·5) (KPM: ·1 in 10-key
  mode; "adjusted speed" = round(WPM·accuracy). Results and goal adjustment are recorded by the common lesson code (04 §9, 05);
  the games store no game-specific score. **[confirmed]** The elapsed ms runs from the first keystroke (not from game start)
  to the last keystroke, minus paused time and minus the game-specific "typing disabled" phases of 04 §9.1 (Penguin Crossing
  jumps; Check-Out Time gaps between a finished price and the next price box) **[confirmed in code]**. Games never run the
  key analysis (04 §10.3).
- Time limit: loaded at the first keystroke by games that own a countdown timer (Check-Out Time, Road Race, Shark Attack; Space
  Junk's timer never takes a limit; Chameleon has none). Course items use the course rule of 04 §6.6. Game Hall items are custom
  items (§2.3) and use the limit stored in the item.
- **Timed** (used below) means the item's option flag L4 is set — L4 = the user's Timer setting (Typing tab) combined as in
  04 §16.3 (for Game Hall items: Timer setting On). Road Race and Shark Attack read L4; the other games in this part do not.
  In the Game Hall **[confirmed]**:
  - Road Race and Shark Attack, when timed: (textLength / (KPM unit ? 1 : 5)) / Gk × 2 × 60 s (factor 2, not the course factor 1.7;
    04 §16.4); expiry ends the game with outcome 3. With the Timer setting Off (L4 clear) they are untimed: Road Race creates no
    timer at all (no countdown display; pace car and gauges are then refreshed only on keystrokes); Shark Attack has no time-up
    and its shark never moves (both gauges stay at 25 for the whole game, so the player cannot be eaten), §7.2.
  - Check-Out Time stores 0, which 04 §6.6 turns into 3599 s when the Timer setting is on; the countdown is displayed but its
    expiry has no effect (Check-Out Time ignores the time-up event) — effectively untimed. With the Timer setting Off the loaded
    limit is 0 and the timer never ticks, which also switches off the per-item price countdown (§4.2) **[confirmed in code]**.
  - Chameleon Picnic and Space Junk are untimed. (Far Off Adventures and Penguin Crossing: 06p2.)
- Pause: from the game menu's PAUSE entry, when the window is deactivated (if enabled) or minimized. Pausing freezes the timer,
  stops object updates (each game may additionally stop/hide its objects), and shows a Mavis dialog (style 1, initial focus
  **Start Over** — 03 §9.4; typing caret hidden while it is open, §1.8) with exe string 6280 and
  three choices: Resume (time spent paused is excluded from statistics), Start Over (game restarts), End (stop music; then by app
  mode (03 §7.5): *game hall* → `mvGmHl.fsc`; *designer* → `mvDesign.fsc`; otherwise (*course*) → `mvLesson.fsc` with outcome 2).
  Music is faded/stopped (500 ms parameter) when the dialog opens **[inferred]**.
- Menu states during a game (game menu `mvGmMen.fsc`) **[confirmed]**: the shell disables `IDC_SETTNGS`, `IDC_TO_PROGRESS` and
  `IDHELP` when the game feature is created (03 §7.2). When the game initialises it additionally enables `IDC_PAUSE` and
  `IDC_EXIT` and disables `IDC_GOTO` (and `IDC_SETTNGS` again). It also issues disable operations for `IDC_INFO` and
  `IDC_GOBACK`, which exist in no game script, so they have no effect. These states are set once and are not changed by
  pausing/resuming. Net result while a game screen is up: Pause and Exit (and the title-bar Minimize / Shut-down buttons)
  enabled; Go To, Progress, Settings, Help disabled.
- End-of-game dialog (all games): Mavis dialog with a message (game-specific failure string, or the standard lesson result text).
  "Standard result text" **[confirmed in code]** = the lesson-end feedback text of 04 §9.3 built by the base end-of-lesson
  when the game ends: opener chosen by the accuracy rating (Lesson.res 9008 entries 14–31, or E6/E7) followed by the score
  sentences 9008[1], [2], [3] or [4], [5], formatted and concatenated exactly as in 04 §9.7 (accuracy %, mode label + gross
  speed + 3-letter unit, wrong-keystroke count, adjusted speed + 4-letter unit; the text ends with CR LF). Prefixed with E8 when a
  course detour is active, as in 04 §9.3. The same text is used by every game's success box (Chameleon Picnic,
  Road Race, Space Junk, Shark Attack, Check-Out Time, and 06p2's games, where Far Off Adventures appends its rhythm line).
  Buttons: leave → `mvGmHl.fsc` (app mode *game hall*) or `mvDesign.fsc` (*designer*); "play again" → reload the game's own screen
  script. In other app modes (*course*) a plain message box is shown and the app returns to `mvLesson.fsc`. **[confirmed]**
- Course position after a course game **[confirmed in code; confirmed at runtime]**: finished (outcome 5) → the course
  advances as after any lesson. Ended by too many errors (4) or time expired (3): **Chameleon Picnic** (window type 4) and
  **Flying Machine** (type 5) still advance the course (04 §8.2 run with that game's accuracy/speed; non-quiz → next lesson),
  every other game does not (the same lesson is offered again). Rule and conditions: 04 §9.2 "Course advance after a course
  game". Runtime: Chameleon course lesson 6010, too many errors → 7303 box → OK → lesson screen showed lesson 6011. Recent
  list: the outcome-3/4 ending inserts the item twice (04 §9.2); nothing else (return to the lesson screen, ►) inserts.
- Board of the pause and end boxes: the current Mavis board of 03 §5.3/§9.4. Game scripts have no `MAVSAYSBKG`, so a game
  entered from the Game Hall uses the Hall's board 13114 (portrait board) for every box of that game, also after its modal
  fail/reward movie; after any re-load of the game script (REPLAY; Check-Out Time START OVER) the boxes use 13100 until the player
  goes back to the Hall. **[confirmed in code; confirmed at runtime]**
- The pause/end boxes are modal and run while the game's update/redraw loop (§1.1) is not running. The stage is therefore not
  redrawn before or behind the box: objects a game stops/hides in the same step in which it opens the box stay visible as last
  drawn (Chameleon Picnic failure, §3.4), and a box opened right after a modal Smacker movie (Check-Out Time, Shark Attack,
  including Shark Attack's 2-s wait, which is a busy wait) sits on the movie's **last frame** —
  the game scene, title bar and menu bar are not repainted. Smacker movies draw straight into the game window and nothing
  invalidates it afterwards. **[confirmed in code; confirmed at runtime]** (Far Off Adventures' end box after its arrival movie
  was also seen on the movie's last frame, 06p2 §4.7 **[confirmed at runtime]**.)
- Debug feature (can be omitted): INI `[Undocumented] ForceEndEnable=1` makes Ctrl+C auto-type at `TargWPM` (default 100) with
  optional `ForceWrong`. **[confirmed]**

### 1.6 Random numbers
`random(a,b)` is the engine-wide generator of 04 §12 (result in [min,max]; end points half as likely as interior values).

### 1.7 Speeds, goals and units used by the games **[confirmed]**
Terms (same as 06p2):
- **Unit mode m** = typing mode, 05 §3.3 field 4 (0 = typing, speeds in WPM; 1 = 10-key, speeds in KPM).
- **P_m** = CUser measured/placement speed, 05 §3.2 field 10+5m (this is the value 04 §4.2 calls the lesson goal speed G).
- **L_m** = CUser skill level, 05 §3.2 field 9+5m (0 beginner, 1 intermediate, 2 advanced).
- **Gk** = goal speed stored in the game's lesson item, in unit m. Game Hall items (§2.3): Gk = P_m, or 20 if P_m ≤ 20 (in both
  units). Course items: the item's goal speed as built by the course (04).
- **S** = live raw speed and **Sa** = live adjusted speed, in unit m (04 §9.1).
- The user's own speed goal (05 §3.2 field 13+5m) is **not** used by any game in this part.

| Game | Uses |
|---|---|
| Chameleon Picnic | no speed value |
| Check-Out Time | difficulty row keyed by P_1 (10-key KPM) read from the user record, not Gk (§4.1); unit mode forced to 1 |
| Road Race | Gk (if ≤ 0 → 40); pace % = Sa·100/Gk; scenery rate Gk+60; speed gauge value S (÷5 when m = 1) |
| Space Junk | repetitions N = clamp(Gk div 10, 1, 6); junk animation rate = 3·Gk′+100 with Gk′ = Gk (m = 0) or Gk div 5 (m = 1); readout shows S |
| Shark Attack | Gk; shark formula uses Sa and Gk; threshold H = 10·L_m + 25; readout shows S |

### 1.8 Game typing windows **[confirmed unless tagged]**
Colour slots 0–4 are those defined in 04 §6.7 for the typing window; game windows use them as: 0 example text, 1 example text when
the item has "restart word on error", 2 correctly typed characters, 3 wrongly typed characters, 4 window background (the whole
window rectangle is filled with it and text is drawn with an opaque background of this colour). Every colour is drawn as the
nearest colour of the current screen palette. Font: always font #0 of 07 §4.5 (Courier New, 16-px cell, 8-px average width),
ignoring the Small/Large lesson-font setting; cw = average character width, lh = line height of that font.

**Single-line window** — created by Road Race, Space Junk, Shark Attack and Chameleon Picnic (empty rectangle, i.e. an invisible
key sink) in this part, and by Penguin Crossing, Creature Lab and Far Off Adventures (rectangles in 06p2) **[confirmed]**. The
scroll rule below is the authoritative one (04 §6.7 points here):
- Characters per line C = floor(width / cw) − 2; left margin cw. The whole item text is one line; CR, LF and TAB are shown as
  spaces.
- Example row drawn at window y = lh; typed row at y = 2·lh with the Standard typed-text display, or drawn over the example row
  with Overstrike (05 §3.3 field 8).
- Horizontal scrolling: p = characters typed so far, X = width div 2. First visible index s = 0 while p ≤ C div 2, else
  p − C div 2. Pixel offset o = X − (p + 2)·cw, plus cw when p = 0, clamped to ≥ 0. The example text from index s is drawn at
  x = cw + o (at most 50 characters) by the window itself (slot 0, or slot 1 with "restart word on error"); the typed characters
  from index s are drawn from the same x in runs, each typed character compared with the expected character at the same index:
  matching runs in slot 2, mismatching runs in slot 3. (A key is first echoed at the caret in slot 2; the window is then
  invalidated and the repaint applies the run colours, so a kept wrong character ends up in slot 3.) Effect: the text starts at the middle of the window and slides left so the next character stays near
  the centre.
- Caret: the underline caret of 04 §6.2 (a system caret that inverts the pixels under it; cw wide, 4 px high, top = typed-row
  top + lh − lh div 10, i.e. the typed-row cell's bottom pixel row and 3 rows below). Horizontal position **[confirmed in code;
  confirmed at runtime]**:
  - when the window is laid out (game start; nothing typed, p = 0): window x = X, i.e. under the first character, which starts
    at X because of the p = 0 shift above (Road Race and Shark Attack: screen x 300; Space Junk: 286);
  - every typed key is echoed at X − cw and the caret is then placed at window x = X − cw (Road Race: screen x 292 for X = 300),
    where it stays for the rest of the game (also after Backspace back to p = 0 — the caret returns to X only when the window is
    laid out again).
  Screen rows (Standard display): Road Race y 337–340, Shark Attack y 402–405, Space Junk y 403 only (rows 404+ are outside its
  window and clipped). Because the caret inverts the black slot-4 background it appears **white** in these windows (black in the
  white lesson window). Space Junk also clamps the caret to x ≥ 138 if it would fall left of 132 (so its caret stays at window
  x 138 = screen 286 before and after the first key). **[confirmed in code and at runtime]**
  The caret is shown only while the typing window has the keyboard focus (04 §6.2): it is **hidden while a pause or end box
  is open** (the box takes the focus) and shown again when the focus returns on Resume **[confirmed in code; confirmed at
  runtime: Space Junk and Shark Attack, no caret pixels while paused]**.
- Keys: Backspace removes the last typed character. Enter is displayed as the pilcrow unless the item has "restart word on error".
  With "restart word on error", a wrong key (when the expected character is not a space) erases the typed characters back to the
  start of the current word (the erased span is overdrawn with spaces in slot 3). With "must correct errors", a wrong character
  is echoed at the cursor but not kept.

**One-word window** (Check-Out Time): the multi-line window of 04 §6.2 with one visible line, where every space (and CR, LF, TAB,
form feed) ends a line and a word longer than C characters is broken, so only the current price is shown. C = 10 for its
100-px width. Rows follow the Standard/Overstrike setting as in 04 §6.2 **[inferred]**.
Look of the Check-Out Time price box **[confirmed in code; confirmed at runtime]**: font slot 0 (07 §4.5, Courier New, 16-px
cell, 8 px per character) — like the single-line windows it ignores the Small/Large font setting; the price is drawn
**left-aligned** with the 04 §6.2 geometry (no centring): column 0 at window x = cw (screen x 483), example row = row 0 at the
window top (cell y 335–350; digit ink ≈ y 338–349), in slot 0 (240,240,240) on the black slot-4 background which fills the whole
box; the typed row is row 1 (cell y 351–366) in slot 2 / slot 3. Caret: the 04 §6.2 underline caret, cw × 4 px, top = typed-row
top + 15 (screen y 366–369) at x = 483 + 8 × (characters typed in this price); it inverts the black background, so it shows as a
white bar, and blinks at the system caret rate while the box has the focus (the box is focused whenever it is open, §4.2).

| Game | Rectangle (screen) | C | Slot 0 | Slot 1 | Slot 2 | Slot 3 | Slot 4 |
|---|---|---|---|---|---|---|---|
| Road Race **[confirmed at runtime]** | (150,290)–(450,353) | 35 | 255,198,8 | 78,117,197 | 91,163,52 | 255,0,0 | 0,0,0 |
| Space Junk | (148,356)–(424,404) | 32 | 255,255,255 | 255,255,255 | 0,0,255 | 255,0,0 | 0,0,0 |
| Shark Attack | (150,355)–(450,408) | 35 | 162,164,231 | 82,91,132 | 239,255,239 | 53,106,162 | 0,0,0 |
| Check-Out Time | (475,335)–(575,375) | 10 | 240,240,240 | 240,240,240 | 240,255,240 | 255,128,0 | 0,0,0 |
| Chameleon Picnic | empty (invisible) | — | — | — | — | — | — |

(RGB triplets.)

---------------------------------------------------------------------------------------------------
## 2. Game Hall

### 2.1 Screen **[confirmed; layout confirmed at runtime]**
Screen script `MVGMHL` (Scripts.res): background mavis.res#11023, help string 51900, Mavis-says background mavis.res#13114,
menu `mvMnMen.fsc`. The script's first-visit voice-over line `Ingaw01` never plays in the original (03 §5.3, 07 §2.7,
99 A1) — treat it as dead. Eight highlightable buttons (bitmaps from Ctrl.res; size w×h at x,y),
each with a popup label bitmap (Ctrl.res, 128×20) and a spoken tip (sound.res name):

| Button | Bitmap | Size | Pos | Target script | Popup (id @ pos) | Tip |
|---|---|---|---|---|---|---|
| Creature Lab | 1225 | 103×63 | 5,207 | mvCreLab.fsc | 1296 @ 5,183 | roclw01 |
| Far Off Adventures | 1221 | 70×56 | 113,211 | mvFLY.fsc | 1299 @ 90,183 | foa01 |
| Check-Out Time | 1219 | 28×22 | 235,229 | mvGroc.fsc | 1295 @ 190,202 | rogsw01 |
| Road Race | 1222 | 30×23 | 285,228 | mvRace.fsc | 1298 @ 238,200 | rodw01 |
| Chameleon Picnic | 1223 | 33×25 | 340,227 | mvCham.fsc | 1294 @ 301,198 | rocw01 |
| Space Junk | 1220 | 37×27 | 400,226 | mvSpace.fsc | 1301 @ 352,197 | rospw01 |
| Shark Attack | 1218 | 45×31 | 469,224 | mvSub.fsc | 1300 @ 432,198 | rosuw01 |
| Penguin Crossing | 12011 | 57×36 | 553,221 | mvPeng.fsc | 1297 @ 509,196 | ropgw01 |

### 2.2 Behaviour **[confirmed]**
Title "Game Hallway". On entry the Settings menu is enabled; if the voice preference is on and the hall greeting has not been
played in this session, play sound.res `GameHall01` or `GameHall02` (random) and remember that it was played.
Each game screen script sets `MENU "mvGmMen.fsc"` (game menu with Go To / Progress / Settings / Help / PAUSE / Exit).

### 2.3 Lesson item generated for a game launched from the Hall **[confirmed unless tagged]**
When a game initialises in app mode *game hall* (03 §7.5) it asks the lesson-item builder (the same builder used for the Speed
Test item, 04 §13.3) for a fresh item. Unit mode m is the current typing mode (05 §3.3 field 4); Check-Out Time switches m to 1
before the item is built (§4.1). Parameters:

| Parameter | Value |
|---|---|
| Lesson kind passed to the builder | game id − 3, where the game id is the one each game registers: Chameleon 4 → 1, Far Off Adventures 5 → 2, Road Race 6 → 3, **Penguin Crossing 6 → 3** (Penguin registers the same id as Road Race), Shark Attack 7 → 4, Check-Out Time 8 → 5, Space Junk 9 → 6, Creature Lab 10 → 7 |
| Content source (04 §5.1 keyword) | Chameleon, Shark Attack, Check-Out Time, Creature Lab: `COMMON_WORDS` (numeric generator when m = 1); Road Race, Penguin Crossing, Far Off Adventures: `500_WORDS`; Space Junk: `PATTERN_WORDS` |
| Length | 30 units; +10 when L_m = 2 (advanced); ×3 when m = 1. The builder turns units into characters (×5 for m = 0, ×1 for m = 1): typing 150 / 200 characters, 10-key 90 / 120 digits |
| Goal speed Gk | P_m, or 20 if P_m ≤ 20 (§1.7) |
| Accuracy goal | 90 % |
| Error limit | built as 255, then replaced by (generated text length) div 2 |
| Time limit stored in the item | 0; for game ids 5, 6, 7 (Far Off Adventures, Road Race, Penguin Crossing, Shark Attack) it is then set to trunc((text length / (m = 1 ? 1 : 5)) / Gk × 2 × 60) seconds |
| Option flags | all 0 except (04 §16.4): Chameleon requests "stop on error / must correct errors" (the builder drops it; the game sets it again on the item, §3.1); Space Junk sets "restart word on error"; the builder always sets "custom lesson" (as for the Speed Test). Flag numbering: 04 flag table |
| Title | empty |
| Final builder parameter | same constant as the Speed Test item (04 §13.3) |

Consequences of the "custom" flag (04 §6.6, 05): the time-limit rule for custom lessons applies, the adaptive lesson goal
(04 §9.4) is not run, and a completed game is recorded only as elapsed time, not as a scored lesson **[confirmed code path;
record layout in 05]**. Note: in 10-key mode Road Race's `500_WORDS` source is not redirected to the numeric generator (04 §5.1),
so a 10-key Road Race from the Hall gets word text **[inferred from 04 §5.1]**. The Hall disables Space Junk for 10-key users
(03 §7.2).

---------------------------------------------------------------------------------------------------
## 3. Chameleon Picnic

Purpose: accuracy. Bugs carry placards with the upcoming characters; typing a character correctly makes the chameleon eat the
bug; wrong keys must be corrected. Screen script `MVCHAM` (EXTENSION CHAMGAME, help 52300, FEATURE Chameleon).

### 3.1 Setup **[confirmed]**
- Background: random(0,8) < 3 → mavis.res#3130, < 6 → #3131, else #3132.
- Music theme `CHTHEME.WAV`. Intro voice sound.res#3260.
- "Must correct errors" is switched on for the item (text does not advance on a wrong key).
- Typing window exists but is zero-sized (keyboard sink only); text is shown only on the bug placards.
- Art set: random(0,9) < 5 → set A, else set B:

| Role | Set A | Set B | Placement |
|---|---|---|---|
| Bug parade (12 bugs with placards, 5-frame walk) | anim#2356 | anim#2357 | x 600, y 348, z 10, rate 200 |
| Tongue (8 frames) | anim#2386 | anim#2387 | x 300, y 155, z 0, rate 100, hidden until first use |
| Bug jump (3 frames, one-shot, hides when done) | anim#2354 | anim#2355 | x 179, y 310, z 10, rate 30 |

- Chameleon eye: loop anim#2388 at (411,148), z 0, rate 2 (≈3.35 s per frame), always looping.
- Tongue, bug-jump and eye exist only if the "animations" preference is on.
- Sounds (chaml.res, only if effects on): correct `BUGZAP`, wrong `BUGJMP`.

### 3.2 Bug parade and placards **[confirmed; walk-in and placards confirmed at runtime]**
- Placards: up to 9 characters of the remaining text, drawn as tiles from mavis.res#3200 (font sheet, cells 21×23, 16 columns ×
  6 rows; tile index = character code − 32; drawn opaque — no transparency, §1.2). Tile i is drawn at (bugX + 60 + 38·i, 350), z 100.
- Walk-in: at game start the parade enters: every 100 ms x −= 42 (8 steps: 600 → 264), then stops.
- Advance ("hop"): when new text is given with a non-zero position, the parade jumps x += 36 (placards already shifted by one
  character), then walks back: 4 steps of x −= 9, each step taken when the walk animation reaches its second-to-last frame
  (first step immediately).
- The placards are refreshed with the text starting at the current position: at game start, at the tongue's middle frame
  (event 2 = frame N/2) and at the end of the tongue animation; if animations are off, immediately after a correct key.

### 3.3 Keystrokes **[confirmed]**
- Correct: play `BUGZAP`; trigger tongue (one-shot that reports its middle frame); placards update as above.
- Wrong: play `BUGJMP`; trigger the bug-jump one-shot; placards are refreshed with the unchanged text (or text from position−1
  after Backspace). If an item without "must correct" were used, the text would advance instead.
- No timer, no speed display.

### 3.4 End **[confirmed]**
- When the game ends (the ending keystroke, or the tongue animation finishing after it) the bug parade object is stopped and its
  bug sprite hidden; the placard tiles are separate sprites and are **not** hidden by this (they disappear only when refreshed
  with an empty remaining text). Then **[confirmed in code; confirmed at runtime]**:
  - Too many errors (4): stop (freeze, not hide) the bug-jump animation; the dialog with exe string 7303 opens **immediately, in
    the same step**, so the screen is never redrawn: the frozen bug parade **and** its placards stay visible behind the box
    (§1.5). Play again → `mvCham.fsc`.
  - Completed (5/6): the last correct key leaves an empty remaining text, so the placards are cleared at the tongue's middle frame
    (or at once when animations are off); together with the hidden bug the whole parade is gone once the stage redraws, before the
    flowers play. 24 grass/leaf one-shots and 4 flower one-shots play (all z 0, rate 10, not hidden afterwards) and
    `CHWIN.WAV` plays once. When the last flower finishes: wait 2 s (busy wait), then the result dialog with the standard result text (§1.5,
    04 §9.3/§9.7) — it is never empty.
  - Exact start of the 2-s wait **[confirmed]**: the last flower (#2361) is a One-shot (§1.3). Its "finished" event is returned
    by the **first object update after the sprite's frame counter has reached the last frame** (frame index = frame count − 1);
    it does not wait for that frame's display time (one frame delay at rate 10 ≈ 670 ms) to elapse. With the main-loop order of
    §1.1 the last frame is advanced and drawn in one pass and the event fires in the next pass, so the wait starts as the last
    flower frame appears (≤ 1 update later). Observed on the original: box ≈1.9 s after the last flower frame appeared
    **[confirmed at runtime]**.
  - The wait is a **busy wait** on the millisecond clock inside the event handler (spin until now ≥ start + 2000 ms)
    **[confirmed]**: it blocks the whole loop — no object updates, no sprite animation, no redraw, no input processing for 2 s
    (the screen stays exactly as last drawn; already-playing audio such as `CHWIN.WAV` continues because it plays
    asynchronously). After the wait: stop all sound effects and the music, then open the result dialog. A reimplementation may
    use a 2000 ms timer instead, provided nothing on screen changes and no input is processed during it **[recommendation]**.
  - Win animation table (anim ids; x; y):
    ids 2366,2363,2364,2363,2366,2363,2368,2369,2368,2369,2368,2369,2374,2375,2374,2375,2378,2379,2382,2383,2382,2383,2382,2383
    x   15,56,15,57,15,57,124,187,124,187,117,182,5,57,4,57,4,56,111,150,110,148,111,148
    y   172,169,130,128,87,87,159,158,113,110,60,67,350,349,317,314,286,281,371,372,336,343,301,310
    flowers: anim#2358 (12,25), #2359 (153,0), #2360 (3,212), #2361 (141,237) — the #2361 one is "last".
- Pause stops only the eye loop; resume restarts it. Start Over reloads text, music and placards in place.

---------------------------------------------------------------------------------------------------
## 4. Check-Out Time (grocery, 10-key)

Purpose: numeric keypad practice. Items ride a conveyor to the scanner; the player types the item's number (one word of the
text) before a countdown runs out. Correct → item is bagged; error or time-out → item splats. Script `MVGROC` (EXTENSION
GROCGAME, help 52200, FEATURE Grocery).

### 4.1 Setup **[confirmed]**
- 10-key mode is forced while the game runs (the user's keypad-mode preference is restored on exit). Backspace is disabled.
  **What the forced switch does to the course [confirmed in code; confirmed at runtime]:** before the item is built (Game Hall,
  game 8) the program remembers the user's placementPending flag (`05 §3.2` field 7) and the current typing mode, then performs
  the ordinary typing-mode switch of `05 §5.4` to mode 1 — set the mode, run course initialisation **without** resetting
  progress. That initialisation only re-evaluates placementPending, resets gameDrift and the session-only flags (`05 §3.4`) and
  refreshes its cached current-lesson position; it does **not** write any chapter/sub/counter of either mode. When the
  game is left and the remembered mode was not 1, the same switch is done back to the remembered mode and placementPending is set
  back to the remembered value. A Check-Out item is a custom item, so finishing it never advances the course (`04 §8.2` is not
  run). Net effect on the record: CScript chapter[1]/sub[1] (and everything else of both modes' course state) are unchanged —
  e.g. a user who never used the 10-key course keeps chapter[1] = 0 after any number of Check-Out runs; only the time is booked to
  mode 1 (`05 §3.5` totalTypingMs[1]) and gameDrift is reset as for any mode switch.
- Background mavis.res#3148. Music `GRTHEME.WAV`. Intro voice sound.res#3261. Effects (grocery.res): `FOODSCAN`, `FOODSPLT`,
  `PAPERBAG`.
- Text: prepared lesson text + one trailing space; each space-separated word is one item's price.
- Difficulty table, keyed by P_1 (the user record's 10-key measured speed in KPM, §1.7 — not the item goal) **[confirmed]**:

| P_1 < | belt rate | scanner rate | item rate | seconds to type |
|---|---|---|---|---|
| 100 | 50 | 100 | 120 | 5 |
| 130 | 70 | 110 | 140 | 5 |
| 160 | 80 | 120 | 150 | 4 |
| 190 | 90 | 130 | 160 | 4 |
| 230 | 140 | 140 | 150 | 4 |
| 250 | 150 | 150 | 160 | 3 |
| 280 | 160 | 160 | 170 | 3 |
| 310 | 170 | 170 | 180 | 2 |
| otherwise | 180 | 180 | 190 | 2 |

- Conveyor: loop anim#2411 at (29,183), z 0, rate = belt rate, starts immediately.
- Timer display at (281,440) (countdown mode, no colours, shows the item time limit if any; its 1-second ticks drive the price
  countdown).
- Price entry: one-word typing window (§1.8), rectangle (475,335)–(575,375), hidden and disabled except while a price is
  being typed.
- Item table (16 items; item animation, splat animation, belt y, scanner x, splat x, splat y):

| # | item | splat | y | scanX | splatX | splatY |
|---|---|---|---|---|---|---|
| 0 | 2407 | 2408 | 223 | 380 | 193 | 222 |
| 1 | 2409 | 2410 | 213 | 380 | 143 | 215 |
| 2 | 2412 | 2413 | 211 | 320 | 64 | 211 |
| 3 | 2437 | 2438 | 165 | 330 | 140 | 165 |
| 4 | 2414 | 2415 | 188 | 320 | 89 | 199 |
| 5 | 2441 | 2442 | 158 | 330 | 108 | 159 |
| 6 | 2443 | 2444 | 207 | 360 | 147 | 214 |
| 7 | 2422 | 2423 | 214 | 320 | 117 | 214 |
| 8 | 2445 | 2446 | 155 | 380 | 153 | 155 |
| 9 | 2447 | 2448 | 138 | 380 | 135 | 137 |
| 10 | 2426 | 2427 | 191 | 330 | 107 | 191 |
| 11 | 2428 | 2429 | 212 | 350 | 119 | 213 |
| 12 | 2449 | 2450 | 155 | 370 | 161 | 155 |
| 13 | 2431 | 2432 | 187 | 360 | 142 | 189 |
| 14 | 2433 | 2434 | 213 | 370 | 131 | 213 |
| 15 | 2435 | 2436 | 185 | 350 | 116 | 185 |

### 4.2 Item cycle **[confirmed]**
1. Spawn (first at screen start, then after each finished word unless at the end of the text): pick item random(0,15) different
   from the previous one. **Timing [confirmed in code; confirmed at runtime]:** the next item is spawned synchronously in the
   handling of the keystroke that finishes a price (the separator) — in the same step that hides the price box and starts the
   finished item's slide to the bag (step 5) — with no delay and without waiting for the slide, the bag drop or any animation.
   It appears at once at x = 600 and starts moving immediately (runtime: on the belt at x ≈ 580 0.1 s after the last key; the
   price box of the new item ≈ 2.7 s after that key in the runtime test). Two items are on screen at once (the bagged one
   and the new one); they never share a mover because consecutive items are always different kinds. Its mover is created once per item kind (reused later): start (600, y), z 2, rate = item rate,
   travel time T = INI `[Grocgame] GrocTime` (default 6) → step interval |T·1000/(280−600)| = 18 ms. Manual velocity (−6, 0);
   path (600,y) → (scanX, y); show and start.
2. Arrival at the scanner: stop; play the scanner flash one-shot anim#2430 at (341,222), z 0, rate = scanner rate (hides when
   done) and `FOODSCAN`.
3. Flash finished: show, enable and focus the price box; start the price countdown = "seconds to type".
4. Each 1-second timer tick decrements the countdown; at 0 the remaining characters of the word are auto-typed as wrong
   characters followed by the separator (counted as errors).
   The ticks come from the game's countdown timer (§4.1), which is created **unstarted** and is started by the base game at the
   player's **first keystroke** (time limit loaded then, §1.5). Before the first keystroke there are no ticks, so the first item's
   price box stays open indefinitely; from the first keystroke on every open price box counts down, also while nobody types.
   If the limit loaded at the first keystroke is 0 (Game Hall item with the Timer setting Off: 04 §6.6 gives 0, not 3599) the
   timer never ticks at all and prices never time out. **[confirmed in code; first-item behaviour confirmed at runtime]**
5. Word finished (expected character was the separator): hide the price box. In the same keystroke
   handling the game stores the time stamp **W = now** used by the speed-exclusion rule of `04 §9.1`: W is
   the tick of the **separator keystroke** (the key typed at the separator position after the last digit,
   or the auto-typed separator of a timed-out price), **not** of the last digit **[confirmed in code]**.
   - No error in this word: velocity (−10, +0.5), path to (48, y+65), rate = item rate + 60 (item slides to the bag).
   - Any error: splat one-shot (splat anim at splatX, splatY, z 2, rate 100, hides when done), hide the item, `FOODSPLT`.
6. Each later arrival of a bagged item: if x < 8 → stop and hide; otherwise velocity (−2, +5), rate 400, path to (x→0, y+40),
   play `PAPERBAG` (the item drops into the bag in 40-px stages until x < 8).
- Keys are ignored unless the price box is open; Backspace is always ignored.

### 4.3 End **[confirmed]**
When the text is finished or the error limit is exceeded the price box is hidden (a pending erroneous item splats) and the end
sequence runs at the next item event: stop and hide scanner and item; stop music; too many errors → `GrLose.wav` once + modal
`grocfail.smk` (640×480 at 0,0), otherwise `GrWin.wav` + `grocrwrd.smk`; then the end dialog (string 7303 on errors, else
standard result text). Play again / Start Over → reload `mvGroc.fsc`.
- Defect in the original (99 A8): besides the scanner flash and the item, the end sequence also tries to stop and hide a second
  companion object (apparently a bag animation) that Check-Out Time never creates — the reference is always empty, so the
  original would fault at that point. Reimplementation: skip that step; nothing else depends on it. **[confirmed]**

---------------------------------------------------------------------------------------------------
## 5. Road Race

Purpose: speed and accuracy. Keep ahead of the pace car; each error splats a bug on the windshield. Script `MVRACE`
(EXTENSION RACEGAME, help 52100, FEATURE Race).

### 5.1 Setup **[confirmed]**
- Background: random(0,8) < 3 → mavis.res#3103 (snow), < 6 → #3101 (grass), else #3102 (desert).
- Music `RATHEME.WAV`. Intro voice sound.res#3263. Effects (race.res): error #3368, pace events #3369 / #3370.
- Errors advance the text (no forced correction). In 10-key mode the speed label "KPM" (mavis.res#3104) is painted on the
  background at (42,432) and the speed gauge divisor is 5 (else 1).
- Typing window: single-line window, rectangle and colours in §1.8.
- Goal Gk (§1.7; if ≤ 0 → 40). Scenery rate R = Gk + 60.
- Objects:

| Object | Anim | Pos | z | Rate | Notes |
|---|---|---|---|---|---|
| Pace car (52 frames) | 2458 | 293,42 | 10 | 100 | pace object |
| Road lines loop | 2455 | 17,174 | 4 | R | visible, starts at first key |
| Speed-limit sign loop | 2459 | 309,114 | 4 | R | hidden, replays every 15 000 ms, starts at first key |
| Mirror road loop | 2456 | 529,54 | 3 | R | starts at first key |
| Accuracy gauge (10 frames) | 2451 | 505,349 | 0 | 100 | hidden until first value |
| Speed gauge (12 frames) | 2457 | 25,351 | 0 | 100 | only if the item shows speed; hidden until first value (like the accuracy gauge: a Gauge appears only once its target frame differs from frame 0, §1.3 — here once WPM ÷ divisor ≥ 9) **[confirmed in code; confirmed at runtime]** |
| 24 windshield splats (2 frames) | 2452, 2453, 2454 cycling | 200,121 | 20 | 100 | splat i has threshold i+1; box (20,550,20,230,K=100) |
| Timer | — | 278,420 | — | — | created only when timed (L4, §1.5); colours palette 0xCE (text) / 0xEB (back); visible only if a time limit exists |

### 5.2 Play **[confirmed]**
- First keystroke: if animations are on, start the three scenery loops; otherwise they stay disabled.
- After every keystroke and every timer second: pace update with speedPct = 100 while ≤ 10 keystrokes, else Sa·100/Gk,
  and progressPct = keystrokes·100/textLength. Visual meaning **[inferred from art]**: low frames show the car small in the rear-view
  mirror (you are far ahead), frame ≈26 is the car right in front of you, higher frames recede ahead; at Sa = Gk the
  target is frame 26.
- Pace events: 1 → play #3369 (car pulls ahead of you), 2 → play #3370 **[sound meaning inferred]**.
- Every keystroke: every splat receives "correct?" (so the n-th error shows the n-th splat); accuracy gauge = accuracy×100; speed
  gauge = WPM / divisor (if present).
- Timer expiry (only when timed, §1.5) → outcome 3. Untimed: no timer object; the per-second pace/gauge refresh is absent.

### 5.3 End **[confirmed]**
Stop all scenery, gauges, pace car; stop music. Time expired or too many errors: hide pace car and play the full-screen fail movie
matching the background (`rfsnow.flc` / `rfgrass.flc` / `rfdesert.flc`, at 0,0, z 5, rate 100, hidden when done). Otherwise play
`REWARD.FLC` (640×144) at (0,19), z 5, rate 100. When the movie ends: wait 2 s, then the end dialog (string 7303 for errors,
7300 for time, else result text). Play again → `mvRace.fsc`. Start Over in place resets splats, gauges and the pace car.
Pause hides/stops the pace car and stops loops and gauges; resume restarts them and shows the pace car **[confirmed in code]**.
What the player sees: the hide happens in the same step that opens the modal pause box, and the stage is not redrawn while
the box is up (§1.5), so the pace car stays **visible, frozen as last drawn** (as do the frozen scenery loops); on resume it is
shown again, so it never visibly disappears **[confirmed at runtime: a car in view stayed drawn for the whole pause]**. A
reimplementation that repaints the stage while the box is open must keep drawing the paused pace car (and the rest of the
frozen scene) instead of honouring the logical hide.

---------------------------------------------------------------------------------------------------
## 6. Space Junk

Purpose: letter-pattern drills. Each word must be typed several times to fire the ship's laser at the incoming junk; junk that
reaches the ship damages it. Script `MVSPACE` (EXTENSION SPACEGAME, help 52000, FEATURE Space).

### 6.1 Setup **[confirmed]**
- Background mavis.res#3149. Music `SPTHEME.WAV`. Intro voice sound.res#3264. Effects (space.res): error #3284, junk destroyed
  #3285, junk hits ship #3286, game lost #3371, game won #3372.
- Repetitions N = clamp(Gk div 10, 1, 6) (§1.7). The text is rewritten so each word appears N times in a row (space separated); the
  rewritten text is what the player types.
- Typing window: single-line window, rectangle and colours in §1.8.
- Speed readout: a small text field (58,342)–(90,360), initially "0", shows integer WPM (decimal, no padding). The field is
  filled black and the text drawn transparently at its top-left in **green (0,255,0)**: the game asks for white, but the readout
  only accepts colour values below 256, so the request is ignored and the defaults (text green, background black) remain
  **[confirmed in code and at runtime]**.
- Hidden 1-second ticker (no time limit in this game).
- Objects: ship (shuttle object) anim#2460 (60 rotation frames) at (290,180), z 2, rate 500; explosion one-shot anim#2470 at
  (210,125), z 99, rate 50, hides when done; laser shot mover anim#2461, z 10, rate 1000, collision category 1, travel time INI
  `[Spacegame] ShotTime` (default 6); health meter single-frame anim#2471 (21 frames) at (560,385), z 0, frame 0.
- Junk kinds (13): anim 2466, 2475, 2465, 2469, 2472, 2474, 2462, 2468, 2464, 2467, 2463, 2476, 2473.
- Spawn points p = 1..13: x 20,620,20,620,620,620,20,620,20,620,20,20,620; y 200,20,175,195,210,225,70,70,90,125,125,150,180;
  ship aim frame 40,9,42,17,17,18,44,10,43,12,41,42,17.

### 6.2 Play **[confirmed]**
- Spawn: choose a junk kind not currently active (random 1..13) and a spawn point random(1,13). The kind's mover (created once):
  z 5, rate = 3·Gk′ + 100 (Gk′ = Gk, or Gk div 5 in 10-key mode; §1.7), travel time INI `[Spacegame] JunkTime` (default 6), heading for the ship centre
  (280,180); collision mask 1; shown. The ship is told to rotate to the spawn point's aim frame. The first junk is created
  hidden and starts moving at the first keystroke. Because movers step only on animation frame changes, junk speed grows with
  the goal speed (animation rate).
- Firing: a word counts when its last character is typed correctly (end of text or next character is a space). After N counted
  words the counter resets and the shot flies from (280,180) to the junk's current position (shown, started).
- Shot hits junk (collision → event 2): explosion at (junkX−70, junkY−50), #3285, shot stopped/hidden/reset.
- Junk reaches the ship (event 1): explosion at (210,130), #3286, damage += 2, health frame = damage.
- In both cases the junk is deactivated, hidden, its hit flag and mask cleared and it is moved to a new random spawn point; when
  the explosion finishes (and the ship is not destroyed) a new junk is spawned and the ship re-aims.
- Health frame 20 reached (10 hits): ship destroyed → outcome forced to 4 and the game ends.
- If animations are off the shot is disabled **[confirmed; consequence: junk can never be destroyed]**.
- Every second tick (2 s) while the typing box is enabled and the item shows speed: recompute stats and the WPM readout.

### 6.3 End **[confirmed]**
Stop music; final stats; hide the typing box. Outcome 5 → `SPACRWRD.FLC`, otherwise `SPACFAIL.FLC` (Content; at 134,38, z 50,
rate 100, hidden when done) plus #3371 if outcome 4 else #3372. When the movie ends: `SPLOSE.WAV` (outcome 3/4) or
`SPWIN.WAV` (once, if music on), wait 2 s, end dialog (exe string 55 for destroyed/errors, 7300 for time, else result text).
Play again → `mvSpace.fsc`. Pause hides/stops ship (unless destroyed), junk, explosion and shot; resume shows ship and junk.

---------------------------------------------------------------------------------------------------
## 7. Shark Attack (sub)

Purpose: speed and accuracy under a time limit. A shark closes in as performance drops below target. Script `MVSUB`
(EXTENSION SUBGAME, help 52400, FEATURE Sub).

### 7.1 Setup **[confirmed]**
- Background mavis.res#3152. Music `SuTheme.wav`. Intro voice sound.res#3258. Effects (sub.res): error #3558; ambient bubble
  sounds #3559–#3562.
- 10-key mode: "KPM" label mavis.res#3147 painted at (303,70).
- Errors advance the text. Typing window: single-line window, rectangle and colours in §1.8.
- Sea creatures (6 one-shots, hidden when done): anim 2488 @ (348,230) z5 rate 50; 2483 @ (52,118) z6 rate 50;
  2484 @ (53,182) z7 rate 120; 2486 @ (207,204) z8 rate 25; 2482 @ (53,149) z9 rate 50; 2478 @ (207,110) z10 rate 60.
  One random creature plays at start; every 4000 ms another random one (≠ previous) is shown and played.
- Shark gauge anim#2487 (45 frames) at (354,24), z 2, visible; distance bar gauge anim#2485 (15 frames) at (126,48), z 0, visible;
  both start at value 25. Window loop anim#2477 at (56,252), z 0, rate 100, looping.
- 24 splats (anim 2479/2480/2481 cycling, z 20, rate 100) with thresholds 0..23 (threshold 0 never fires) and random box
  x 90–480, y 125–230 (always accepted).
- Timer at (305,26), colours palette 0x3E / 0xEB, created if timed (L4, §1.5) or the speed option (S5) is on — then it only provides the 1-second tick; visible only with a time limit.
- Speed readout (if the item shows speed): field (310,53)–(340,69), font #5 (07 §4.5), green (0,255,0) on black for the same
  reason as Space Junk's readout (§6.1); initially "00", then the integer WPM (decimal) every second **[confirmed in code and at
  runtime]**.
- Threshold H = 10·L_m + 25 (L_m = user level, §1.7). Goal Gk (§1.7); error budget E = item error limit + 1.

### 7.2 Play **[confirmed]**
- Every object event while the game is running plays one random ambient sound #3559–#3562 (effects on). (Effectively about once
  per second, driven by the timer tick.)
- Each wrong key: error counter + 1 and splats as in Road Race.
- Every timer second: stats and speed readout; after 5 seconds, and only when timed (L4, §1.5), the shark moves:
  s = (Gk ≠ 0) ? Sa·100 / Gk : 1; v = s − s·(errors·100 div E) / 100 − H; v = max(v,0); both gauges ← 100 − v.
  When the shark gauge reaches its last frame the player is eaten → game ends.
- Timer expiry (only when timed) → outcome 3. Untimed (Timer Off): the shark gauges never change from 25, so the game can end
  only by finishing the text or by too many errors **[confirmed in code]**.

### 7.3 End **[confirmed]**
Stop the creature timer and music. Outcome 5 and not eaten → `SUWIN.wav` + modal `subrward.smk` (552×240 at 46,97); otherwise
`SULOSE.wav`, both gauges run to their last frame, modal `subfail.smk` at (46,97). Wait 2 s, then the end dialog: exe string 56
(too many errors), 57 (time), 58 (eaten), else result text. Play again → `mvSub.fsc`. Start Over in place resets counters,
splats, readout and gauges (value 25). Pause hides/stops creatures, gauges and loop; resume shows gauges and the current creature.

---------------------------------------------------------------------------------------------------
## 8. Unknowns / notes
- Pace-car frame semantics and the meaning of pace sounds are inferred from the artwork. **[inferred]**
- Typing-window colour roles: §1.8 (slot definitions in 04 §6.7).
- Space Junk treats only outcome 5 as success (fine for games, which always produce 5 on completion). **[confirmed]**
