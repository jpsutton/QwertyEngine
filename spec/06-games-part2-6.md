# 06 — Typing games, part 2: Penguin Crossing, Far Off Adventures, Creature Lab; FLC sprite format; anim.res

Scope: the three remaining typing games, the embedded FLC animation format used for every
animated sprite, and the role of `anim.res`. The shared game framework is specified in
`06-games-part1.md` §1 and is not repeated here:
- main loop, wall-clock timing, intro voice — §1.1;
- stage, sprites, z order, frame delay = FLC speed × 100 / rate — §1.2;
- object kinds **One-shot**, **Loop**, **Single frame**, **Mover**, **Countdown timer** (names used
  below exactly as defined there) — §1.3;
- audio categories (music / effects / voice preferences) — §1.4;
- typing core, outcome codes (2 quit, 3 time expired, 4 too many errors, 5 completed), pause dialog,
  end-of-game dialog and navigation — §1.5;
- `random(a,b)` (end points half as likely) — §1.6.
"Base game" below means that framework. Official game names (Game Hall popups `Ctrl.res` 1297,
1299, 1296 and help texts STRINGTABLE 51906–51908): **Penguin Crossing**, **Far Off Adventures**,
**Creature Lab**. Internal/type labels also exist: STRINGTABLE 63751 "Penguin game",
7242 "Flying Machine game" (custom-lesson type label), 7247 "Creature Lab game"; the profile
section of Far Off Adventures is named `Flyinggame`.

Terms used below **[confirmed]**:
- **Typing mode** = the user's typing-mode setting (`05 §3.3`, CSettings field 4: 0 Standard,
  1 10-key). Speeds are in WPM in Standard mode and KPM in 10-key mode; "KPM mode" below means
  typing mode 1.
- **Measured speed P** = the user's measured/placement speed for the current typing mode
  (`05 §3.2`, CUser field `10+5m`). It is *not* the user's speed goal (field `13+5m`).
- **Skill level** = CUser field `9+5m` for the current typing mode (0/1/2).
- **Profile** = the INI file `MAVIS10.INI` (`03 §1.2`). All game tunables in this document are
  read with the ordinary profile-integer/profile-string lookups, i.e. from that INI file, never
  from the Windows registry. The shipped INI contains none of these sections, so the listed
  defaults are what the game uses.

Conventions: coordinates are screen pixels on the 640x480 canvas, origin top-left, and give the
top-left corner of a sprite. "z" and "rate" as in `06p1 §1.2`. Resource references are `container : id` (numeric ordinal id)
or `container : NAME` (named entry). "Content/" is `Run/Content/`, music lives in
`Run/Content/Music/`.

---------------------------------------------------------------------------------------------------

## 1. Embedded FLC animations (all games)

### 1.1 Where they are
- Every type-1 object whose bytes 4..5 are `12 AF` is a complete Autodesk FLC file (standard
  "FLC" variant, magic 0xAF12) **[confirmed]**. FLC sprites live only in `anim.res`, `penguin.res`,
  `fly.res` and `CreatLab.res` (every type-1 object there); the per-game containers `Chaml.res`,
  `Grocery.res`, `race.res`, `Space.res` and `sub.res` hold sounds only (`02 §1`). The `.flc` files
  in `Content/` are the same format.
- The engine can also read classic FLI (magic 0xAF11); none ship **[confirmed]**.

### 1.2 Header (128 bytes, little-endian) — what is actually used
| off | size | field | notes |
|----:|-----:|-------|-------|
| 0 | u32 | file size | equals object length in every shipped file **[confirmed]** |
| 4 | u16 | magic | 0xAF12 (FLC) / 0xAF11 (FLI) — anything else is rejected **[confirmed]** |
| 6 | u16 | frame count N | the file holds N+1 frame chunks; the last is the standard "ring" frame that transforms frame N-1 back into frame 0 **[confirmed]** |
| 8 | u16 | width | |
| 10 | u16 | height | |
| 12 | u16 | depth | always 8 |
| 14 | u16 | flags | 3 in almost all files (1 in two) — ignored **[confirmed]** |
| 16 | u32 | speed | FLC: milliseconds per frame; FLI: 1/70 s units (engine converts ×100/7); 0 → 50 ms default **[confirmed]** |
| 26 | 4 bytes | creator | ASCII `BABL` in every file — **not checked** by the engine **[confirmed]** |
| 34 | 4 bytes | updater | ASCII `BABL` in every file — not checked **[confirmed]** |
| 38/40 | u16 | aspect x/y | always 1/1, ignored |
| 80 | u32 | offset of frame 1 | seek target for the first frame; 0 means "immediately after the header" **[confirmed]** |
| other | | reserved / timestamps | all zero in every shipped file; ignored **[confirmed]** |

There are **no custom markers, hotspots, labels or transparency fields** in the header or in
the frame chunks: the 8 "reserved" bytes of every frame chunk are zero, and the only sub-chunk
types present in the shipped data are 4 (COLOR_256), 7 (DELTA_FLC / SS2), 15 (BYTE_RUN) and
16 (FLI_COPY) **[confirmed, full survey of all files]**. The decoder must also accept 11
(COLOR_64), 12 (DELTA_FLI) and 13 (BLACK), and skips 18 (PSTAMP) silently. Any other sub-chunk
type is reported as a non-fatal warning and skipped by its size; decoding of the frame continues
(consistent with `07 §3.5`) **[confirmed]**. A frame chunk whose type is not 0xF1FA is a fatal
error for that animation **[confirmed]**.

Observed speeds: 67 ms (most sprites, all Content movies except Blnc), 33 ms (all `fly.res`
2700–2922 and 4340, `Content/Blnc.flc`), 71, 100, and a nonsensical 34464 in `anim.res`
2451–2454 (those are driven frame-by-frame by their game, so the value never matters) **[confirmed]**.

### 1.3 Composition
Composition rules (pixel value 0 transparent, top-left positioning, no hotspot, frame delay =
speed × 100 / rate, non-looping sprites stop on the last frame) are those of `06p1 §1.2`.
Additions for these games:
- Rate is not cumulative: each time a frame starts, its delay is recomputed from the FLC speed and
  the *current* rate; changing the rate only rescales the frame already in progress. The last rate
  set wins **[confirmed]**.
- `Pgfailnw.FLC` is a true overlay (mostly index 0); the other full-screen Content movies have no
  index-0 pixels **[confirmed]**.
- Palettes: unlike the part-1 games, some sprites here carry a palette that differs from their
  game's background palette in all but the 20 system colours: the glyph sets of Penguin Crossing
  and Creature Lab, Creature Lab 1100, 1202–1204, 1300–1304, and Far Off Adventures 2610–2616
  (`Pg_twmv.flc` differs slightly). Drawn with the background palette these sprites come out as
  noise. The original never draws them raw: game FLC sprites are colour-matched to the current
  screen (background) palette as described in `07-audio-video-rendering.md` §4.2.1; the result is
  visually the same as drawing them with their own palette **[confirmed]**.

---------------------------------------------------------------------------------------------------

## 2. Glyph-sprite words (used by all three games)

All three games draw the words to be typed with per-character sprites:

- A **glyph set** is 95 consecutive one-frame FLC sprites: glyph id = base + ASCII code, for codes
  32..126 **[confirmed]**. Two sets exist per game: "untyped" (base B) and "typed" (base B+200).

| game | container | untyped ids | typed ids | look |
|------|-----------|-------------|-----------|------|
| Penguin | penguin.res | 2032–2126 (base 2000) | 2232–2326 (base 2200) | white / orange, ~9×17 |
| Far Off Adventures | fly.res | 4032–4126 (base 4000) | 4232–4326 (base 4200) | black letter on parchment tile / red letter, 28×31 |
| Creature Lab | CreatLab.res | 4032–4126 (base 4000) | 4232–4326 (base 4200) | white / yellow, ~7×14 |

- **Word widget (Penguin, Creature Lab)** [confirmed]: lay out the word's glyphs left to right; the
  next glyph's x = previous x + previous glyph width + spacing. Spacing = 5 px (Creature Lab: 2 px
  when the word is longer than 9 characters). The whole run is horizontally centred inside a
  given box width (offset = (boxWidth − margin − runWidth)/2, clamped ≥ 0; Penguin details and
  exceptions: §3.6). All glyphs of a word share the same top y (no baseline alignment).
  (The original contains a rule that lowers an upper-case first glyph by 5 px, but it only takes
  effect on the glyph's very first update and is undone by the next update, so it is never
  visible; omit it **[confirmed]**.)
- When a correct key is typed, the glyph at that position is replaced by the "typed" glyph of the
  same character (base+200). Wrong keys do not change the display. The word is complete when the
  typed string equals the word.
- **Two-row scrolling widget (Far Off Adventures)**: see §4.6.

---------------------------------------------------------------------------------------------------

## 3. Penguin Crossing

### 3.1 Purpose and entry
- Screen script `mvPeng.fsc` (extension `PENGUINGAME`, help string 52500). Reached from the Game
  Hall button, from a course lesson of type "Penguin", or from a custom lesson
  **[confirmed]**. There is no level select or difficulty menu: difficulty adapts while playing.
- Background bitmap: `mavis.res : 3153` (snowy far bank, river, snowy near bank with a wooden
  sign at the bottom right) **[confirmed]**.
- Music: `petheme.wav`, looping, starts at setup **[confirmed]**.
- Intro voice (`06p1 §1.1`): `Sound.res : 3265` **[confirmed]**.
- The spawn clock (§3.5) is started when the game screen is first shown — the same moment the
  100 ms intro-voice timer (`06p1 §1.1`) is armed. It is **not** delayed by the intro voice; the
  voice plays concurrently. The first iceberg therefore spawns exactly one spawn interval after the
  screen appears: 2000, 2500 or 3000 ms (§3.4 step 2) **[confirmed]**. (The base class has a
  "start after a lead-in clip" path, but no game enables it.)

### 3.2 Text
- The text is the lesson/game text supplied by the base game. At setup **all spaces are removed
  from the text the player must type**; the original text (with spaces) is kept and split on single
  spaces into the word list **[confirmed]**. So the player types word after word with no space
  key. Word *n* = the n-th space-separated token (0-based).
- Words per iceberg: one word per iceberg.

### 3.3 Static layout (penguin.res unless noted)
| element | resource | pos | z | rate | behaviour |
|--|--|--|--|--|--|
| moving water overlay | `Content/Pg_twmv.flc` (640×294, 11 frames) | (0,186) | 1 | 40 | Loop, delay 0 |
| rock with splash | 2398 (180×170, 12 frames) | (0,275) | 2 | 50 | Loop, delay 0 |
| speed label "WPM" or "KPM" | glyphs 2200+ch | first glyph at (418,389); each next glyph x = previous x + previous glyph width (no spacing) | 100 | 100 | one frame each; label = STRINGTABLE 54 "WPM" (typing mode 0) or 63 "KPM" (typing mode 1) |
| speed number | glyphs 2200+digit | starts at (label end x + 10, 389), label end x = 418 + sum of the 3 label glyph widths | 100 | 100 | see 3.8 |
| penguin | 2394 idle (137×192, 22 frames) | (470,51) | 350 | 100 | One-shot idle on the far shore |
- Ambient sound: `penguin.res : PGPWATER` played looping if sound effects are on **[confirmed]**.

### 3.4 Difficulty parameters (computed at setup) [confirmed]
Let:
- `A` = number of spaces removed from the text + 1 (= word count for single-spaced text),
  `C` = number of remaining (non-space) characters + 1.
- `goal` = the measured speed P for the current typing mode (see terms above; WPM or KPM).
- `unitKPM` = typing mode is 1 (10-key, KPM).

Steps:
1. `speed = unitKPM ? goal × A / C : goal` (converts KPM to an equivalent WPM).
2. Initial spawn interval: `speed ≥ 51 → 2000 ms`, `50 ≤ speed < 51 → 2500 ms`, `speed < 50 → 3000 ms`.
3. `target = speed × 1.1` (the adjusted speed the player must beat to make the game harder).
4. `maxBergs = 3` (initial number of icebergs allowed on the river at once).
5. `k = unitKPM ? 220 : 170`;
   `travel = k × maxBergs × C / (speed × A)`;
   `v = 500 / (travel − interval/1000)` (500 = distance from spawn x 550 to rock x 50).
6. Iceberg velocity per movement step: `vx = −v`, `vy = +0.2 × v`.

### 3.5 Spawning [confirmed]
- Spawn clock: a Countdown timer (`06p1 §1.3`, no display) started with period = `interval` ms and
  count 10; it is restarted with the current interval on every tick, so in effect it ticks every
  `interval` ms and never expires. On every tick:
  - Refresh the speed number (3.8).
  - Adapt: let `adj` = the base game's current adjusted speed (speed × accuracy, rounded) and
    `T = trunc(target)`.
    - if adj > T: interval −= 500 when interval > 1000; maxBergs += 1 when maxBergs ≠ 7;
    - else if adj < T and maxBergs > 3: maxBergs −= 1.
  - If the number of live icebergs `< maxBergs`, spawn the iceberg for the next unspawned word
    index; otherwise just re-arm the timer.
- Spawning iceberg for word *i* (no word → nothing):
  - Plate type `t = random(0,4)` (`06p1 §1.6`; 0 and 4 half as likely); plate sprite id =
    2389 + t (plates 2389–2393, 9-frame gentle bobbing loops, 128–168 px wide).
  - Lanes alternate, starting with lane A: lane A y = 175, lane B y = 230. z: lane A =
    180 − 2·(number of lane-B spawns so far); lane B = 220 − 2·(number of lane-A spawns so far).
  - Start position: x = 550, y = lane y (175 / 230). **Every** y assignment made by the game to an
    iceberg (at creation, by the spacing rule below, and by the word-complete nudge in 3.7) is
    clamped to **y ≥ 165**; the per-step movement (vx, vy) is not clamped (it only goes down
    anyway) **[confirmed]**. So no iceberg ever starts above y = 165 — at most 10 px above lane A.
  - "Stop target" x: the very first iceberg stops-notifies at x 470 (the penguin's shore position);
    all others at x 50 (the rock).
  - Spacing **[confirmed, float operands checked in the disassembly]**: after the iceberg has been
    created at (550, lane y), look up the **live** iceberg of word *i − 1* (none, e.g. already
    smashed → no spacing). If `550 − prev.x < 100` (prev.x = its current integer x, i.e. prev.x >
    450):
    ```
    newX  = prev.x + 100                      # > 550
    p     = trunc(vx * vy)                    # product of the two float velocity components,
                                              # computed in floating point, then truncated toward 0
    raise = (newX - 550) div abs(p)           # signed 32-bit integer division (both operands > 0)
    x = newX
    y = max(165, laneY - raise)               # clamp of the y setter
    ```
    Before computing p, if vy is exactly 0.0 it is replaced by 1.0 (the replacement is stored in
    the game's vy, so it persists for later spawns); vy = 0.2·v is never 0 in practice.
    vx and vy are **not** truncated separately. Worked examples:
    - v = 4.02 (vx = −4.02, vy = 0.804): vx·vy = −3.232 → p = −3 → |p| = 3; prev.x = 520 →
      newX = 620, raise = 70 div 3 = 23 → lane A: y = max(165, 152) = **165**; lane B: y = **207**.
    - vx = −1.3, vy = 0.3: vx·vy = −0.39 → p = 0 → the original divides by zero (integer
      divide fault; nothing catches it, so the original would terminate) **[inferred]**. With the
      real velocity pair for vx = −1.3 (vy = 0.26) the product is −0.338 → also 0. This needs
      |vx·vy| < 1, i.e. v < √5 ≈ 2.24, which needs a goal speed below roughly 11 WPM (Game Hall
      goals are ≥ 20, §3.4: v ≈ 4 at 20 WPM). Recommendation for a reimplementation: if
      |p| = 0, use 1 — the y clamp then gives y = 165 (lane A) or 230 − (newX − 550) clamped at
      165 (lane B) **[recommendation]**.
    - When the divisor is 1 the raise is the full newX − 550 (up to 100 px), but the clamp still
      keeps y ≥ 165 — an iceberg ≈85 px above lane A (y ≈ 90) never happens in the original.
  - Immediate spawn (word completed before the next word's iceberg exists, 3.7) uses exactly the
    same routine: x = 550, y = next lane's y, then the spacing test against the iceberg of the
    word just completed (its position **after** the −50 px word-complete nudge). So the spacing
    rule applies only if that iceberg is still at x > 450 after the nudge (i.e. it was > 500);
    otherwise the new iceberg starts exactly at (550, 175) or (550, 230) **[confirmed]**. The
    immediate spawn advances the "next unspawned word" index to i + 1 and re-arms the spawn
    timer like a timed spawn.
  - The plate is created at rate 50 % and immediately set to 80 %; since rates do not compound
    (§1.3) it plays at 80 %: 67 × 100 / 80 = 83 ms per frame.
  - Re-arm the spawn timer.
- The plate is a **Mover** (`06p1 §1.3`) with travel-time parameter = profile `[PenguinGame] IceBergTime` (default 6) and the
  default target, so its step interval is |6000 / (280 − 550)| = 22 ms;
  its velocity is then set manually to (vx, vy). Because of the Mover's frame-change gate it moves
  exactly one step per animation frame, i.e. every 83 ms [confirmed]. The Mover's own "arrived"
  result is not used; the iceberg instead reports once when x drops below its stop target.
- Current damping (applied every update while inside the zone, cumulative):
  `x < 251 and y > 290 → vy ×= 0.125`; else `x < 301 and y > 240 → vy ×= 0.25`.

### 3.6 Word display on icebergs [confirmed]
- Each iceberg owns a word widget (§2, untyped base 2000, typed base 2200), z = iceberg z + 1.
- The word is laid out only once the penguin is on (or landing on) that iceberg (first boarding
  or jump landing flag, §3.7); until then nothing is drawn.
- Geometry (plate = the iceberg sprite; plate width W = 128–168 px, height 57–69 px, §3.5):
  - **Vertical**: every glyph's top y = plate y + **30** (fixed; not derived from the plate or
    glyph height). Glyphs are ~17 px tall, so they sit at plate rows 30–47.
  - **Glyph run**: glyph *i* x = glyph *i−1* x + its width + **5** px; runWidth = sum of the
    current glyph widths + 5 × (n − 1).
  - **Horizontal**, first glyph x = plate x + offset:
    - word length < 9: offset = (W − runWidth) / 2 (integer division, **no** margin); it is
      recomputed after every key, using the widths of the glyphs currently shown (typed glyphs
      replace untyped ones), and is not clamped;
    - word length ≥ 9: box B = W + (length − 9) × 11; offset = (B − 20 − runWidth) / 2, computed
      once when the word is laid out, clamped ≥ 0.
  - Number of glyphs created: n = min(length, B div 13 + 1) (B = W for short words). So n = length
    for words of up to 21 characters on the narrowest plate (W 128) and up to 41 on the widest
    (W 168); longer words would be cut off (the original does not handle this; such words are not
    expected in game texts) **[inferred for the last point]**.
- Every update the widget follows the plate's current position (same formulas), so the word
  moves with its iceberg.
- **Completed words stay [confirmed in code; confirmed at runtime]:** the "show word" state of an
  iceberg is set when the penguin first boards/lands on it and is **never cleared**. After the word
  is completed and the penguin jumps on, the finished word (all glyphs now in the typed set 2200+)
  stays drawn on its old iceberg and drifts with it to the rock; it disappears only when that
  iceberg is smashed (the smash hides the word widget together with the plate, §3.7). Only the
  current iceberg receives new keystrokes. Several earlier words can therefore be visible at once.

### 3.7 Play and penguin behaviour [confirmed]
States of the penguin (sprites in penguin.res; positions are recomputed from the current sprite):
| state | sprite | sound (penguin.res, only if sound effects on) |
|--|--|--|
| idle on shore, then first leap | 2394 one-shot at (470,51) z350: shown and held on frame 0 until the first boarding, then played once as the leap onto the first iceberg [confirmed in code] | PGPJUMP (at the leap) |
| crouch (ready to jump) | 2395, plays frames 0–3 then holds on frame 3; drawn 30 px higher if the penguin just squawked | — |
| jump | 2395 full | PGPJUMP |
| riding | (last jump frame) | — |
| squawk | 2397 at (iceberg x, iceberg y − 110) | PGPSQUWK |
| dive (fall in water) | 2396 at the penguin's position | PGPDIVE |
| success | `Content/Pgsucd.flc` at (0,0), rate 100 | — |
| fail | `Content/Pgfail.flc` at (0,64) rate 100, or the lighter `Content/Pgfailnw.FLC` at (0,64) rate 66 | — |

- **First boarding**: when the first iceberg reaches x ≤ 480 (its stop target 470), it gets the
  rock as its new target, the penguin jumps onto it, it becomes the current iceberg and typing is
  enabled.
- **Jump tracking** [confirmed in code]: during a jump, each update moves the jumping sprite
  toward the target iceberg (positions are sprite origins, i.e. top-left corners; "plate x/y" =
  the iceberg sprite's position). With N = frame count of the jumping sprite and k = its current
  frame: f = k / N (if k = 0: f = |trunc(vx) div 100| + 0.15, i.e. 0.15 in practice);
  x += trunc((plateX − x) · f); y += trunc((plateY − 145 − y) · f), and then y −= 16 more when the
  "from shore" flag is set and N − k ≤ 10. The new position is written back, so the correction is
  cumulative from update to update and converges within a few updates (truncation leaves at most
  1 px of lag behind the moving plate). With 3 frames remaining the landing is flagged (the word on
  the destination iceberg is shown and typing is re-enabled); with 1 frame remaining (k = N − 1)
  the penguin is "riding" and is attached where it is.
- **Riding height** [confirmed in code] — the resulting sprite position relative to the plate:
  - normal jumps (word completed; jump sprite 2395, 119×172, created fresh at the crouch position):
    the "from shore" flag is clear, so the penguin rides at **x = plate x, y = plate y − 145**
    (−146 when the 1-px truncation lag applies);
  - the first boarding from the shore: there is no separate jump sprite — the shore sprite 2394
    (137×192; shown but held on frame 0 while the penguin waits, started from frame 0 at the first
    boarding, so its frames are the leap) is the one that is moved, and the "from shore" flag is set, so during
    its last 10 frames the −16 term pulls it up until trunc(d · f) = 16 with d = plateY − 145 − y:
    with f = (N − 1)/N this gives d = 17, i.e. **y = plate y − 162**, x = plate x;
  - the crouch sprite (2395 frames 0–3) is created at the current penguin position, **+16 px lower
    when the penguin is still the shore sprite** (first iceberg: −162 + 16 = plate y − 146) and
    **30 px higher if the penguin had squawked** (squawk sprite 2397 sits at plate y − 110, so the
    crouch then appears at plate y − 140); the "from shore" flag is cleared by the first crouch;
  - the following jump sprite starts at the crouch position and converges to plate y − 145.
  The glyph row is at plate y + 30 (§3.6), so a riding penguin's sprite top is 175 px above the
  glyph top after a normal jump.
- **Riding** [confirmed]: on landing, the penguin sprite (holding the last jump frame) is
  attached to the iceberg. Whenever the iceberg moves, the attached sprite is moved by the same
  per-step displacement, so the penguin keeps exactly the offset it had relative to the plate at
  the landing moment (no re-centring, no snapping). The crouch sprite (created at the penguin's
  current position) and the squawk sprite are attached to the current iceberg in the same way.
  (Quirk: the original applies the displacement as "x decreases, y increases" by the absolute
  step amounts; icebergs only ever move left and down, so this equals the true displacement.)
- **Typing** (keys go to the current iceberg's word):
  - Correct key: count it; when the count reaches `len − 1`, the penguin crouches.
  - Wrong key: if the penguin is standing on an iceberg it squawks.
  - Word complete: the completed iceberg is nudged 50 px left and `50 div |trunc(vx)|` px down (vx truncated toward 0, signed integer division; y then clamped ≥ 165 by the setter, which has no effect here; vx is never in (−1, 1) for realistic goals — if it were, the original would divide by zero; use 1 **[recommendation]**); the next word's
    iceberg is found (or spawned immediately); typing is disabled; the penguin jumps to it; the speed
    number is refreshed. If there is no next word, the current iceberg is cleared, typing is disabled
    and the spawn timer is stopped (the run ends through the base game's end-of-text handling).
- **Smash**: when an iceberg reaches the rock (x < 50) it is replaced by a one-shot smash animation
  `2351 + random(0..2)` (180×170, 9 frames; plate breaking against the rock) at (0,275) z1, rate 25,
  hidden when done, plus sound `penguin.res : 3379` (if sound effects on). Only one smash animation
  plays at a time; further icebergs reaching the rock while one plays are simply hidden. Live
  iceberg count −1.
  - If the penguin was on that iceberg → **crash**: the run ends immediately (base end-of-lesson).

### 3.8 Speed display [confirmed]
Three digit slots for the base game's current speed (WPM or KPM, unadjusted), positioned after the
label. Starting at the number start x (§3.3): for slot i = 0, 1, 2 (hundreds, tens, units), if
the value is below 100 / 10 / 1 respectively the digit is skipped and x advances by **10** px;
otherwise the digit glyph is drawn at (x, 389) and x advances by **that glyph's width** (no
spacing). A value of 0 therefore shows nothing. Refreshed on every spawn-timer tick and every
completed word.

### 3.9 End of game [confirmed]
1. Base end-of-lesson runs (`06p1 §1.5`). The run ends this way when the text is finished, when the
   penguin crashes, or when a base limit (errors/time) is hit.
2. If the penguin is standing on an iceberg it dives into the water (2396, PGPDIVE) — this happens
   for wins and losses alike, in the same step as the base end-of-lesson. The dive is a **fresh
   one-shot sprite** `penguin.res` 2396 (209×216, 16 frames, 67 ms, rate 100) created at the penguin's
   current position and played from frame 0 through all its frames (lean → leap → head-first →
   splash), replacing the riding sprite; it is not a held frame of the jump sprite **[confirmed in
   code; confirmed at runtime: the dive image changed on every 0.2-s sample for ≈1 s]**. A one-shot is
   finished on the update where its frame index reaches frameCount − 1 (`06p1 §1.3`), i.e. ≈ 15 × 67 ms
   ≈ 1.0 s after it started. When the dive animation
   finishes (one-shot, played once), the penguin reports it and the game starts an end timer
   (Countdown timer, `06p1 §1.3`) with count 3 but a **period of 1 ms**; its first tick — i.e. the
   very next object update — already triggers step 3 (the game reacts to any tick, not only to
   expiry). So there is **no pause** after the dive: the success/fail movie starts as soon as the
   dive animation has ended **[confirmed in code; confirmed at runtime: two original wins showed
   the 0.6–0.8 s dive and then `pgsucd.flc` in the next 0.2-s sample, ≈0.8–1.1 s after the last
   key]**. (Earlier versions of this spec said "3-second timer"; the 3 is the count, the period is
   1 ms.)
3. When it fires: stop the water loop and every iceberg, stop the music; unless the user aborted:
   - **lose** if the outcome is 4 (too many errors) or the penguin crashed: play
     `pelose.wav` (once), penguin plays the fail movie, stop spawn timer;
   - **win** otherwise (including outcome 3, time expired): penguin plays `pgsucd.flc`, play
     `pewin.wav` (once).
4. When the win/fail movie finishes: show the end message. "Finishes" = the one-shot rule above: the
   update on which the movie's frame index reaches frameCount − 1 (its last real frame is on screen); the
   box opens in that same step, with no extra wait for that frame's own delay and without playing the
   FLC ring frame **[confirmed in code; confirmed at runtime]**. `Content/pgsucd.flc` has 81 frames ×
   67 ms (rate 100), so the box appears **80 × 67 ms ≈ 5.36 s** after the movie's first frame (orig
   runtime: 5.2 s at 0.2-s sampling; ≥ 6 s is too late). Text = STRINGTABLE 7303 if the outcome
   is "too many errors", STRINGTABLE 67 if the penguin crashed, else the base results text.
   Dialog and navigation: `06p1 §1.5` ("play again" reloads `mvPeng.fsc`).
- Fail movie choice (original): the large `pgFail.flc` was used only on Pentium-class CPUs; slower
  machines got `Pgfailnw.FLC` [confirmed]. A reimplementation may always use `pgFail.flc`
  **[recommendation]**.
- Nothing game-specific is saved beyond the base result record.
- **Result speed** **[confirmed in code; confirmed at runtime]**: base formulas (04 §9.1) with chars =
  letters advanced (the typed text has no spaces, §3.2) and ms = first → last keystroke minus pauses
  **minus every jump**: when a word is completed the time is noted; when the penguin has landed on the
  next iceberg (end of the jump, it becomes attached) the elapsed jump time is added to both the
  first- and last-keystroke stamps, so it does not count. Example (orig): 136 letters, first→last key
  40.4 s, 21 jumps → 55 WPM (≈29.7 s counted). Counting from game start, or counting spaces, is wrong.

### 3.10 Pause
As `06p1 §1.5`. Additionally, on resume the spawn clock is restarted with the current interval
[confirmed].

---------------------------------------------------------------------------------------------------

## 4. Far Off Adventures (flying machine)

### 4.1 Purpose
A rhythm game: the player types the text at a steady beat; typing in rhythm keeps the balloon
flying-machine high, errors blow it off course. Screen script `mvFLY.fsc` (extension `FLYGAME`,
help 52700). Background bitmap `mavis.res : 3164` (sky gradient over a parchment map strip)
**[confirmed]**.

### 4.2 Destination and level
- **Destination** [confirmed, re-verified]: the user's stats record holds a rotation value `r`
  (`05 §3.5` "gameRotation", default −1). Each time the Far Off Adventures screen is created:
  `dest = (r + 1) mod 3` (signed arithmetic, so −1 gives 0), then `r` is overwritten with
  **dest + 1** (1, 2 or 3), not with dest. Consequently the destinations cycle in the order
  **0, 2, 1, 0, 2, 1, …** — all three are visited, but not in index order. A reimplementation must
  store dest + 1 to reproduce this order and stay compatible with existing user files. Destinations:

| dest | landing image (fly.res) | land-at (x,y) | win music | arrival movie | sights (creatures) |
|--|--|--|--|--|--|
| 0 | 2750 standing stones | (535,150) | fgshadow.wav | Content/Nshd.smk | NordBoat 2900, NordWhale 2901, Raven 2902 |
| 1 | 2751 desert pyramids | (550,180) | fghiergp.wav | Content/Shgl.smk | CargBoat 2920, Fish 2921, Falcon 2922 |
| 2 | 2752 pagoda cliffs | (462,97) | fglotus.wav | Content/Elot.smk | Junk 2910, Crane 2911, Crab 2912 |

- **Level** = the user's skill level for the current typing mode (0 Beginner, 1 Intermediate,
  2 Advanced).
- Background music by level, looping: `fgbackbeg.wav`, `fgbackint.wav`, advanced:
  `fgbackadv2.wav` if `random(200..300) == 228` else `fgbackadv.wav` [confirmed].
- Intro voice (`06p1 §1.1`): one of `Sound.res : 3713..3716`, chosen with `random(0,3)`, played
  once. `fly.res : 3262` is **not** used (see §8) **[confirmed]**.
- Error sound for the base game: `fly.res : 3283`.

### 4.3 Tunables
All read from profile (INI) section `[Flyinggame]` (the name is STRINGTABLE 41268; a few readers
use the same name as a literal). `MoveDelayTime` is in section `[Undocumented]`.
Defaults (used when absent) **[confirmed]**; `<L>` = `Beg`/`Int`/`Adv` by level:

| key | default | meaning |
|--|--|--|
| `<L>BPM` | 50 / 130 / 200 | initial beat (beats per minute) |
| `<L>SlackWindow` | 150 | ± ms tolerance around the beat |
| `CharsBeforeAdjust` | 8 | keystrokes before the beat adapts |
| `WeightedCharCount` | 14 | keystrokes averaged for the beat |
| `<L>Correct` (string) | "0.25" / "0.10" / "0.05" | course recovery per correct key |
| `<L>InCorrect` (string) | "-1.00" / "-1.50" / "-1.50" | course loss per wrong key |
| `MaxCourseUnits` (string) | "7.0" | off-course limit |
| `PctBeforeLand` (string) | "1.00" | fraction of game time before landing approach |
| `<L>InSync`/`<L>OutSync`/`<L>NoSync` (strings) | Beg 2.0/−2.0/−1.0; Int 1.0/−6.0/−3.0; Adv 1.0/−6.0/−6.0 | altitude half-step (px, positive = climb); NoSync is scaled by `<L>Multipler` — see 4.5 |
| `<L>Multipler` (string; key spelled exactly so) | "2.0" (all levels) | converted to an **integer** (truncated, = 2) and used only to scale NoSync (4.5) **[confirmed]** |
| `SecInGames` | 90 | game length in seconds (0 → lesson time limit, else 90) |
| `StopSunSpeed` / `StopProgSpeed` | 50 (140 in KPM mode) | speed thresholds (see 4.7) |
| `StartOnFirstKey` | 1 | flight starts on the first keystroke |
| `SecBetweenClouds` | 20 | cloud period (s) |
| `WinWinLoseTime` / `LoseWinLoseTime` | 10 / 3 | delay (s) before the end dialog after landing / crash |
| `AltimeterHi` / `AltimeterLo` / `AltimeterUnits` | 15 / 280 / 23 | machine y range and altitude scale |
| `PauseSecBeforeDestAnim`, `FastMachineOpening`(8000), `ShowDebugAlt/Course/TypWnd` | 0 | unused/debug |
| `MachX`,`MachY`,`MachSpeedPct` | 260, 90, 100 | flying machine |
| `SunX`,`SunY`,`SunSpeedPct` | 78, 30, 100 | sun |
| `AltXPos`,`AltYPos` | 500, 360 | altimeter |
| `CompassXPos`,`CompassYPos`,`CompassSpeed` | 20, 360, 50 | compass |
| `LaunchX`,`LaunchY` | 24, 69 | launch animation |
| `DepartLandY`,`DepartLandSpeedPct`,`DepartLandTime` | 101, 100, 6 | departure cliff |
| `RiverSpeedPct`, `RiverY1..5` | 100; 309, 282, 258, 241, 222 | sea layers |
| `CrashYOffsetFromRiver` | 25 | |
| `CrashTime`, `LandTime` | 1, 2 | seconds |
| `UpperCloudY`,`LowerCloudY`,`CloudSpeed`,`CloudTime` | 40, 85, 100, 25 | clouds |
| `DestAnimSpeed`,`DestLandTime` | 100, 6 | destination approach |
| `CreatureSpeed`,`CreatureSoundDelay`,`ProgressTime` | 100, 2, 15 | sights |
| `<Name>X`,`<Name>Y`,`<Name>Z` per sight | X 640; Y: NordBoat 150, NordWhale 230, Raven 90, CargBoat 215, Fish 230, Falcon 90, Junk 150, Crane 90, Crab 265; Z 17 (NordWhale 13) | |
| `TypWndX`,`TypWndY`,`TypWndWidth` | 132, 364, 362 | typing strip |
| `NumPixelsBetweenRows`,`CharsLowerRow`,`CharSpacing`,`CharPixelWidth` | 45, 5, 1, 28 | typing strip |
| `ScrollOnCharNum`,`PreLetterY`,`PostLetterY` | 5, −10, +10 | typing strip |
| `[Undocumented] MoveDelayTime` (global) | 50 | ms per step of timed movers |

A reimplementation should treat these as constants with the listed defaults **[recommendation]**.

### 4.4 Scene (fly.res unless noted)
| element | resource | pos | z | notes |
|--|--|--|--|--|
| sea, 5 layers | 2705..2709 (640 wide, heights 36/63/81/104/123, 30 frames each) | (0, RiverY1..5) = y 309, 282, 258, 241, 222 | 18, 16, 14, 12, 10 | all loop at RiverSpeedPct |
| sun | 2710 (160×160, 30 f) | (78,30) | 2 | loops; may be stopped (4.7) |
| departure cliff | 2720 (270×217, 1 f) | (0,101) → (−500,101) over 6 s | 22 | removed on arrival |
| launch | `Content/Blnc.flc` (320×221, 21 f, 33 ms) | (24,69) | 28 | One-shot, hideWhenDone; plays from setup. The flying machine is **hidden until it ends** (sequence, not overlap) — 4.7 |
| flying machine | 2700 normal (82×93, 30 f) / 2800 turbulence (68×100, 30 f) | (260,90) | 28 | created hidden and stopped at setup; shown and started when the launch animation ends; see 4.5 |
| altimeter | 4340 (101×101, 23 frames = needle positions) | (500,360) | 24 | Single frame; frame = altitude. **Created visible at setup** showing altitude 12 (frame 12), stopped **[confirmed in code; confirmed at runtime]** |
| compass | 2600–2606 (needle swinging, 10 f) / 2610–2616 (static) | (20,360) | 25 | frame by course error. **Created visible at setup** showing 2600 (n = 0) held on its first frame, stopped **[confirmed in code; confirmed at runtime]** |
| typing strip | glyph tiles 4000/4200 sets | (132,364) | 30 | 4.6 |
| clouds | 2740..2745 (100–108 px wide) | (640,y) → (−500,y) over 25 s | 3 | 4.7 |

### 4.5 Flight model [confirmed]
- **Beat (rhythm detector)**: period = 60000 / BPM ms. On each keystroke at time t:
  1. Store t. Once more than `CharsBeforeAdjust` keystrokes have been stored, set
     period = average interval of the last `WeightedCharCount` keystrokes
     (= (t − t₋ₙ) div n, integer ms, n = `WeightedCharCount`). The stored count includes the
     n synthetic pre-fill entries (below), so with the defaults (14 > 8) the period adapts from
     the very first real keystroke **[confirmed]**.
  2. Classify against the expected beat E (window `[E − slack, E + slack]`, both ends inclusive):
     **in sync** if inside, **early** if before the window, **late** if after it **[confirmed]**.
  3. E = t + period.
  - Independently, on every object update while the detector is running (it is started when the
    flight starts and stopped at landing/crash/end), if `now > E + slack` (strictly) with no
    keystroke since E was set, a **missed beat** is reported and E = now + period (so while the
    player is idle a missed beat recurs every `period + slack` ms, plus update latency).
    The missed-beat check does **not** depend on the detector's history length (the
    `CharsBeforeAdjust` count only controls period adaptation); the only filter is the game's
    warm-up gate below (running keystroke count ≥ `CharsBeforeAdjust`) **[confirmed]**.
  - At start (only if the history is empty) the history is pre-filled with n =
    `WeightedCharCount` synthetic keystrokes at `start − n·period, …, start − 2·period,
    start − period` (start = time the detector is started), and they count as stored
    keystrokes. E is not set by the pre-fill (E and its window start at 0), so the keystroke that starts
    the flight is classified late and sets E = t + period; it is inside the warm-up gate anyway
    **[confirmed]**.
  - **Exact bookkeeping [confirmed in code]:** the history is a list H. The pre-fill writes
    H[1..n] = start − (n − j + 1)·period for j = 1..n (H[0] is an unused 0 entry), so the entry n places
    before a keystroke is always a real or synthetic time, never H[0]. Keystroke k (1-based) is appended as
    H[n + k]; once more than `CharsBeforeAdjust` entries have been counted (pre-fill included), period :=
    (H[n+k] − H[k]) div n (unsigned integer division). Classification of keystroke k uses the window set by
    keystroke k − 1 (E = t(k−1) + period(k−1), low = E − slack, high = E + slack): **in sync** iff
    low ≤ t ≤ high; **early** iff t < low; **late** iff t > high. Then E, low, high are re-set from t and
    the period just computed. Missed beat: on an update with now > high (strict) → report, E := now + period.
  - **Worked example (Beginner: BPM 50 → initial period 1200, slack 150, n = 14)** **[confirmed in code;
    confirmed at runtime]**: flight starts at the first key, t1 = 0, so the pre-fill is −16800 … −1200.
    Keys every 400 ms: key 12 at t = 4400 computes period = (4400 − H[12]) div 14 = (4400 − (−3600)) div 14
    = 8000 div 14 = **571**; E = 4971, window [4821, 5121]. Key 13 at t = 4800 < 4821 → **early → out of
    sync** (the machine keeps descending; the original showed no climb at key 13). A reimplementation that
    climbs here uses the wrong history (e.g. no pre-fill, the period from the previous key's window, or
    n − 1 differences).
- **Altitude** [confirmed, re-verified]: the machine's sync state is the last classification
  passed through the warm-up gate below (in sync / early or late = out of sync / missed beat = no
  sync); before the first such state y never changes. A missed beat **does** overwrite the state
  with "no sync" (it is not just counted) **[confirmed]**; the next keystroke overwrites it again
  with its own class.
  The three per-level half-steps, fixed at setup **[confirmed, float operands checked in the
  disassembly]**, each converted to an integer by truncation toward zero:
  - `dIn  = trunc(−InSync)`, `dOut = trunc(−OutSync)`,
  - `dNo  = trunc(−NoSync × M)` where `M = trunc(<L>Multipler)` = 2 by default.

  | level | dIn | dOut | dNo | px per second (2·d): in / out / no sync |
  |--|--|--|--|--|
  | Beginner | −2 | +2 | +2 | −4 / +4 / +4 |
  | Intermediate | −1 | +6 | +6 | −2 / +12 / +12 |
  | Advanced | −1 | +6 | +12 | −2 / +12 / +24 |

  (Positive = descend = larger y.) With the defaults, "no sync" therefore descends exactly as fast
  as "out of sync" for Beginner and Intermediate, and twice as fast for Advanced. Example
  (Beginner, player stops typing after ≥ 8 keys): within one beat + slack the state becomes "no
  sync" and the machine descends 4 px once per second (observed on the original: ≈4 px steps
  about once per second **[confirmed at runtime]**).
  Let `d` = the half-step of the current state. On an update where `now > nextChange` (strictly
  later; nextChange is reset to "now" whenever the sync state changes, so the first step of a new
  state happens on the next update at least 1 ms later):
  1. `y1 = y + d`; 2. `y2 = min(y1, AltimeterLo)`; 3. `y3 = y2 + d`;
  4. if `AltimeterHi < y3 < AltimeterLo` (strict) then `y = y3`, else y is unchanged;
  5. `nextChange = now + 1000 ms`.
  **Step clock — exact rules for a reproducible step sequence [confirmed in code; matches the
  original's runtime phase]:**
  - The clock is the millisecond tick count read **at the update that performs the step** (not a
    1-s game timer, no fractional-pixel accumulator: d is an integer and is applied whole). There is
    no catch-up: one update performs at most one step, and `nextChange` is re-based on that update's
    own time, so every late update shifts all later steps.
  - Steps 1–5 run only when the current state has a half-step (in / out / no sync); before the first
    state nothing runs and `nextChange` is not touched.
  - `nextChange := now` happens **only when the state value actually changes** (e.g. out → no sync).
    A missed beat while the state is already "no sync", or a keystroke of the same class as the
    current state, leaves `nextChange` alone. A state change therefore produces a step on the very
    next update (≥ 1 ms later) and re-phases the following steps.
  - In the original, updates run back-to-back (≈ every 1 ms), so steps follow each other every
    ≈1001 ms (`now + 1000`, strict `>`, then the next update) and keep a practically fixed phase
    (drift ≈ 1 ms per step; over 40 s the runtime capture showed no visible phase change).
  - A reimplementation that updates every ≈16 ms must **not** evaluate this test once per frame
    with the frame time (each step would slip by up to one frame, ≈ 8 ms per step on average, and
    a reset-on-same-state bug or frame hiccup loses whole steps). Instead run the machine's update
    on a **1-ms virtual tick**: at each frame, process every elapsed virtual millisecond in order
    (the same loop that runs the position jitter test below), using the virtual ms as `now`; the
    step then happens at virtual time `nextChange + 1` and `nextChange := that time + 1000`
    **[recommendation]**. Sync-state changes (keystrokes, missed beats) must be applied at their own
    virtual ms before the step test of that ms.
  So the effective change is `2d` per second, and a move that would leave the band is dropped
  rather than clamped. Independently, **on every object update** (while the normal or turbulence
  animation is showing — i.e. from the **launch end**, when the machine is shown and started, **before
  any keystroke** and regardless of `StartOnFirstKey`; the flight start is not required **[confirmed in
  code; confirmed at runtime: the original's machine wandered ≈40 px in 8 s before the first key]**): if `random(0,100) < 6` (probability 5.5 % with `06p1 §1.6`) then
  `x += random(−2,2)` (−2 and +2 at 1/8, −1/0/+1 at 1/4; variance 1.5 px² per applied step). x is
  never clamped. Because the original updates objects on every pass of its unthrottled idle loop
  (`06p1 §1.1`), this random walk is rate-dependent: the observed drift is about ±130 px over a
  minute **[confirmed at runtime]**, which corresponds to roughly 800–1000 updates per second.
  At a fixed 60 Hz the drift would be only about ±35 px/min; to reproduce the original look, run
  this jitter test on a fixed 1 ms virtual tick (≈1000 tests per second) **[recommendation]**.
- **Altitude value** shown on the altimeter and used for the crash test, exactly as the original
  computes it (with Hi = 15, Range = Lo − Hi = 265, Units = 23):
  `alt = max(0, trunc(Units − Units × (y + Hi) / Range))` — note the **plus**: y = 15 gives 20,
  y = 250 gives 0. This is the original behaviour (probably meant `y − Hi`); reproduce it as is.
  The division is done in floating point and the result truncated toward zero **[confirmed, float
  operands checked in the disassembly]**.
  - `y` is the **top-left y of the machine sprite currently shown** (2700 normal or 2800
    turbulence; both always share one position) — the same y that the altitude step above moves.
    It is not an anchor or centre. The first opaque row of the 2700 frames is row 2, so the visible
    top of the balloon is at y + 2 **[confirmed in data]**.
  - Altitude bands (y → alt): 101–111 → 12, 147–157 → 8, 193–203 → 4, 204–215 → 3, 216–226 → 2,
    227–238 → 1, **y ≥ 239 → 0 = crash** (visible balloon top ≥ 241). Runtime check on the original:
    the altimeter showed frames 12, 8 and 4 with the visible balloon top at 108, 156 and 204, exactly
    as this formula gives **[confirmed at runtime]**; 24.5 s after typing stopped (Beginner, ≈4 px/s
    descent) the machine was still flying with its top at ≈206–208 and the altimeter on frame 4 —
    i.e. not crashed yet, consistent with the y ≥ 239 threshold.
  - The crash test runs **only** in the one-second game tick (4.7 step 2): the tick recomputes alt
    from the current y and crashes when alt < 1. Keystrokes also refresh the stored altitude but
    never test it, so the crash happens at the first tick after y reaches 239 (up to 1 s later).
    There is no other altitude-related crash: the altitude step never moves y to `AltimeterLo`
    (280) or beyond (such moves are dropped). The only other losing condition is "blown off
    course" (4.8) **[confirmed in code]**.
- **Course**: `course` starts at 0 (on course); correct key: if course < 0, course += Correct;
  wrong key: if course ≤ −MaxCourseUnits → blown off course (4.8), else course += InCorrect.
  Compass frame = `min(|trunc(course)|, 6)`; when the frame index grows, play the swinging
  animation `2600 + n`, when it shrinks show the static `2610 + n`; returning to 0 plays
  `fly.res : 4401`.
- **Wrong key reaction**: the machine switches to the turbulence loop 2800 (same position) and plays
  `fly.res : 4402` (at most once per 2 s); the next correct key switches back to 2700.
- Rhythm statistics: keystrokes classified in sync are counted.
- **Warm-up gate** [confirmed]: the beat detector classifies every keystroke, but the result is
  passed on (machine sync state, in-sync count, typing-strip offset) only for keystrokes whose
  running keystroke count (all keys, right or wrong) is ≥ `CharsBeforeAdjust` (8); missed-beat
  notifications are ignored under the same condition. So the altitude cannot change before the
  8th keystroke. The game timers of 4.7 step 2–3 also start at that keystroke.

### 4.6 Typing strip [confirmed]
- Upper row: glyph slot k (k = 0, 1, 2, …) at x = 132 + 29·k, y = 364 (tile width 28 +
  CharSpacing 1); 13 tiles are created (362 div 29 = 12, + 1). It shows text[s + k] where
  s = max(0, keystrokes − 5): after the 5th keystroke **every** keystroke (right or wrong)
  scrolls the row one tile left and appends the next unseen character at the right. Upper tiles
  always stay the untyped set (4000+ch).
- Lower row: up to 5 tiles at x = 132 + 29·k (k = 0..4), y = 364 + 45 = 409, plus a per-tile
  vertical offset. Tile k shows keystroke number s + k, i.e. the lower tiles sit **exactly under
  the upper tiles of the same text positions** (the upper tile is the expected character, the
  lower tile what was typed for it). New keystrokes enter at the right; once 5 are shown the row
  scrolls in step with the upper row.
- A **correct** key is shown as the normal tile of that character (4000+ch, black letter); a
  **wrong** key is shown as the red tile of the character actually typed (4200+ch) [confirmed in
  code; confirmed at runtime].
- Vertical offset of a lower tile: 0 (in sync), −10 px (early, `PreLetterY`), +10 px (late,
  `PostLetterY`), fixed when the tile is created. Quirk: the class used is the one stored from
  the **previous** keystroke (the new keystroke's class is stored only after its tile was
  created), and nothing is stored before the warm-up gate (4.5) — so tiles 1–8 always have
  offset 0 and tile n (n ≥ 9) uses the class of keystroke n − 1.

### 4.7 Time line [confirmed]
1. **Setup**: the scene is built; the flying machine is created hidden and stopped; the launch
   animation `Blnc.flc` (21 frames × 33 ms ≈ 0.7 s) plays at (24,69). The altimeter (frame 12 =
   altitude `23/2 + 1`) and the compass (n = 0) are created **shown but stopped** here, so both are
   visible from screen entry (and after Play Again), before the first keystroke **[confirmed in code;
   confirmed at runtime]**.
   **Launch end**: when the launch animation finishes it is removed and the machine (2700) is shown
   and started at (260,90) — the two are shown **in sequence**, never together. If
   `StartOnFirstKey` is 0 the flight also starts at this moment.
   **Flight start** (first keystroke when `StartOnFirstKey` = 1 — even if the launch animation is
   still playing; the machine then still appears only when the launch animation ends): altimeter
   started (it already shows altitude 12), compass set to frame |course| (0) and started (it is
   already visible), beat detector started, typing strip started, cloud timer started (step 5).
2. A one-second tick (Countdown timer, no display) updates altitude, compass, altimeter and the
   base speed. If speed > StopSunSpeed the sun animation stops. If altitude < 1 → **crash** (4.8).
   It is (re)loaded with SecInGames and started at the warm-up keystroke (step 3).
3. At the keystroke that passes the warm-up gate (4.5; the 8th keystroke with defaults) — **not**
   the first keystroke — the one-second tick and four one-shot timers start (game length
   L = SecInGames, seconds): at L/4, L/2 and 3L/4 a sight appears (sight 0, 1, 2 of the
   destination) — only if speed ≤ StopProgSpeed or the sun has been stopped; at L × PctBeforeLand
   the **landing approach** starts. These timers count whole seconds (1000 ms per unit).
4. Sight: moves from its (X,Y) to x = −500 over 15 s at CreatureSpeed, plays its sound
   (`fly.res` 4406/4407/4408, 4409/4410/4411, 4403/4404/4405 in table order) immediately and every
   2 s while visible.
5. Clouds: the cloud timer is a one-shot count of `SecBetweenClouds` (20) seconds started at
   flight start; the **first cloud appears 20 s after flight start**; each expiry spawns one cloud
   and re-arms the timer for another 20 s. Cloud id `round(random 2740..2745)`; y = 85 for
   2740–2743 and 40 for 2744/2745; travels 640 → −500 in 25 s, z 3. The cloud timer is not stopped
   by the game's stop routine (it keeps running until the landing or crash clean-up).
6. Landing approach: the destination image (`2750 + dest`) enters from x 640 to its stop x
   (dest 0: y 111 stop 350; dest 1: y 131 stop 280; dest 2: y 66 stop 370) over 6 s, z 15.
   **Arrival** = the update in which the destination image reports that it reached its stop x
   (≈6 s after the approach started). In that same step, if the machine has not crashed: stop the
   destination image, stop the beat detector and lesson timing, run the base end-of-lesson, start
   the machine's landing flight (sprite 2701, a timed mover to the destination's land-at point over
   2 s) and **hide the typing strip** — both rows, every upper and lower tile at once (hiding the
   strip hides its lower-row child as well). The strip is not shown again; it is therefore absent
   during the landing flight, the arrival movie and behind the end box [confirmed in code;
   confirmed at runtime].
7. Landed (the landing mover reached its land-at point; everything in this step is skipped if the
   user aborted the game): **block for 1.5 s** (a plain sleep — no updates, no redraws), hide the
   machine and redraw the stage once; music = `fgcrlndg.wav` if the base outcome is 3 (time expired)
   or 4 (too many errors), else the destination's win music (table above); start the end timer —
   `LoseWinLoseTime` (3 s) for outcomes 3/4, else `WinWinLoseTime` (10 s); then, unless the outcome
   is 4, play the destination's arrival movie — dest 0 `Content/Nshd.smk` (9.0 s), dest 1
   `Content/Shgl.smk` (9.2 s), dest 2 `Content/Elot.smk` (5.1 s); all 640×480, 10 fps — drawn at
   (0,0) of the game window, i.e. full screen over the title and menu bars. It plays **modally and
   cannot be skipped** (same player mode as the Check-Out Time / Shark Attack movies, 06p1 §1.4; keys
   and clicks are ignored) [confirmed in code]. After it: clean up the remaining objects and timers (clouds,
   sights, timers stopped/removed; sun, sea, beat detector stopped). The end timer counts wall-clock time, so the time spent in
   the movie is counted (its missed one-second ticks are caught up one per update afterwards): with a
   5.1-s movie the box appears ≈10 s after the timer started, and is drawn over the movie's last
   frame [confirmed at runtime]. When it expires: end dialog (4.8).
8. **Text finished before the landing approach** [confirmed code path; practically unreachable]:
   the game text is extended at setup to at least 45 × game-length characters (§6.2: 4050
   characters for the default 90 s), so finishing it before the approach needs a sustained rate of
   more than 45 characters per second (> 540 WPM). In normal play the strip simply continues with
   the repeated text (after the last character of the item text comes a space and the item text
   again from its first character) until the landing; the game always ends through steps 6–7 or
   4.8 [confirmed in code; repetition confirmed at runtime]. For completeness, if the text were
   finished: completing the text runs the base
   end-of-lesson immediately (outcome "text finished"): typing input stops (keys are no longer
   accepted), the one-second tick and the three sight timers are stopped, any voice clip is
   stopped. Nothing else happens yet — **no dialog is shown at this point**. The machine, sun,
   sea, clouds and beat detector keep running (altitude may still drift with missed beats, but
   there is no crash test any more), and the typing strip stays visible, frozen. The landing
   timer is not stopped: at L × PctBeforeLand (counted from the warm-up keystroke) the normal
   landing sequence 6–7 runs, and the end dialog is the **normal success dialog**: base results
   text + the rhythm line (4.8), shown after the arrival movie when the 10 s end timer expires.
   (The original runs the base end-of-lesson a second time on arrival; run it once
   **[recommendation]**.)

**Timed mover** (an object kind not used in part 1; departure cliff, clouds, sights, destination,
landing, crash): created hidden and looping like a Mover, but its velocity is derived from a travel
time T: it steps every `Undocumented\MoveDelayTime` ms (default 50), on every update — there is
no frame-change gate — by (dx, dy) / (T × 1000 / 50), so the whole path takes T seconds. Completion:
mode "leftward" reports 1 when x ≤ target x; mode "rightward" reports 2 when x ≥ target x
(the crash drop uses the latter with x unchanged, and its owner instead checks y ≥ target y)
[confirmed].

### 4.8 Losing [confirmed]
- **Blown off course** (course limit) or **crash** (altitude < 1): the game is stopped and the base
  end-of-lesson is forced [confirmed; that the base then records it as a failure is inferred],
  stop the departure cliff and machine; the machine plays crash sprite 2715 (30 f)
  falling straight down over 1 s to `crashY − 45` where crashY = RiverY1 − 25 (284) [the original
  uses the first sea layer]. The two paths differ in two details **[confirmed in code; confirmed at
  runtime]**:
  - **Blown off course** (the wrong keystroke that finds course ≤ −MaxCourseUnits; with Beginner
    defaults the 8th wrong key in a row): the typing strip is **hidden** — both rows, every tile —
    in that same step, i.e. when the machine starts to fall; it stays hidden behind the end box.
    The beat detector is not stopped here.
  - **Altitude crash** (one-second tick): the typing strip stays **visible** (frozen) during the fall
    and behind the end box; the beat detector is stopped. The crash sprite starts at the machine's current position; if the
  target y (239) is above the current y it is replaced by current y + 1 **[confirmed in code]**.
  Note that 239 is also the altitude-0 line (4.5), so after an altitude crash the drop covers only
  0–1 px: the crash sprite effectively plays in place for 1 s. After "blown off course" (machine
  usually higher) it visibly falls to y 239. When it lands: stop the sun, play `fgcrlndg.wav`, start the 3 s end
  timer, hide sights/clouds/timers.
- End dialog text: base results text followed by a rhythm line (format string with `%d` =
  trunc(in-sync keystrokes / keystrokes × 100), and `%c` = '%'); replaced entirely by one of two
  fixed messages for "blown off course" / "crashed (out of rhythm)". These three texts are not in
  the STRINGTABLE; each is a NUL-terminated ASCII string in `Mavis10.exe` that can be found by
  searching the file for its beginning (each beginning occurs exactly once) [confirmed]:
  - rhythm line: begins `You typed %d%c of the keys`;
  - blown off course: begins `You have made too many errors and`;
  - crashed: begins `You have typed too many letters out of`.
  Build these locators were verified on: `Mavis10.exe`, 1441792 bytes, SHA-256
  `b7052c1e4cc469e116ab225f983b575265b2ff273d9ffebbb167977dfcb58f83`. If the strings are not
  found, show neutral replacement text.
- Saved: base result + the destination rotation counter.

### 4.9 Pause / stop
Pause and resume: `06p1 §1.5`. When the game is stopped (crash, blown off course, or any
base stop) the one-second tick and the quarter/half/three-quarter timers are stopped as well
[confirmed].

---------------------------------------------------------------------------------------------------

## 5. Creature Lab (DNA lab)

### 5.1 Purpose and screen
Type words written on DNA strands floating in a petri dish; each completed strand votes for one of
five creatures; after five rounds a creature is assembled from the round winners.
Script `mvCreLab.fsc` (extension `CREATUREGAME`, help 52600). Background `mavis.res : 3155`
(large dish on the left, gauge panel top right, five "egg" rows bottom right). Music `dnagame.wav`
looping. Intro voice (`06p1 §1.1`) `Sound.res : 3259`. Error sound `CreatLab.res : 1050`.
[confirmed]

### 5.2 Text and timing [confirmed]
- The lesson text (CR and 0x1F characters removed) is split on spaces into a word queue.
- Strands needed per round `N = ceil(words / 5)` (the queue is padded with further words from the
  text so it is a multiple of 5).
- Time budget (seconds) from the measured speed `g` = P for the current typing mode:
  typing mode 0: trunc(trunc((chars / 5) · 60 / g) · 1.75); typing mode 1: trunc(chars · 60 / g) · 2,
  where chars = total length of all queued words.
- Gauge `CreatLab.res : 1100` (22×188, 20 frames, a filling tube) at (593,45), a Single frame
  driven by a Countdown timer (period 1000 ms) **[confirmed]**:
  - At entry the gauge sprite exists but is **hidden** — the background's own empty-tube art
    shows. Nothing changes until the first non-space key (even one that selects nothing).
  - At that key: `step = max(1, floor(budget / 20))` seconds (20 = frame count; computed as
    integer ms `budget·1000 div 20`, then integer `div 1000`, so it truncates — it is **not**
    rounded); `next = 0`; the timer is armed for `step` seconds. The sprite stays hidden.
  - Each time the timer expires: if `next > 19` → **time out** (the game is stopped and the run
    ends with outcome 3); otherwise set the gauge frame to `next`, show it, `next += 1`, re-arm
    for `step` seconds.
  - So frame k (k = 0..19) first appears at `t0 + (k + 1)·step` (t0 = first non-space key), and
    the time-out happens at `t0 + 21·step`. Advance is purely time-based (not per word or per
    round). Example: budget 78 s → step 3 s; frame 0 appears 3 s after the first key, frame 19 at
    60 s, time-out at 63 s.

### 5.3 Static elements [confirmed]
- Five creatures are drawn at random (distinct) from ten. Their icons (`1705..1714`, 45×31) sit in
  the five rows at (570, 255 / 294 / 333 / 371 / 410). Icon → creature number:
  1705→0, 1706→6, 1707→7, 1708→8, 1709→1, 1710→5, 1711→2, 1712→3, 1713→9, 1714→4.
- Each row has a colour: row 0..4 → colour 2, 1, 0, 4, 3.
- Round indicators, one per round r = 0..4, bottom to top (y = 194, 158, 123, 86, 45):
  swirl `1200 + r` (35 px, 6 frames) at x 507 and capsule `1300 + r` (34 px, 8 frames) at x 548,
  both single-frame displays. Round 0 starts with frame 0.

### 5.4 Strands [confirmed]
- Strand colours: pick `s = random(0..4)`; the five strands use strand sprites `1700 + ((s+k) mod 5)`
  (128×53, 4 frames). Strand sprite → colour: 1700→0, 1701→1, 1702→4, 1703→3, 1704→2. A strand
  votes for the creature in the row of the same colour.
- Nine dish slots `{strandX, strandY, wordX, wordY, wordBoxWidth}`:
  (171,52,171,105,132) (70,125,50,182,168) (238,125,218,182,168) (39,202,39,259,132)
  (171,202,171,259,132) (303,202,303,259,132) (69,279,49,336,168) (237,279,217,336,168)
  (171,356,171,413,132). Free slot: start at random(0..8), step +1 (wrapping) until unused.
- Strand sprite z 180; its word widget (§2) at (wordX, wordY) z 181, centred in wordBoxWidth.
- Word choice for a new strand: the next queued word whose first letter differs from the first
  letters of all visible strands (so the first key always identifies a unique strand).
- Animation: idle strands alternate frames 0/1, the selected strand alternates 2/3, each switch
  after `random(150..500)` ms.

### 5.5 Play [confirmed]
- The space key is discarded before it reaches the typing core (never counted, never an error).
- **Target text built on the fly** [confirmed]: the text the typing core checks keystrokes against
  is replaced whenever a strand is selected. It starts as a single space. On each selection:
  strip trailing spaces from it, append the selected word, append one space. So the target is all
  selected words **concatenated without separators**, followed by one placeholder space. After the
  last strand of the last round is selected the trailing space is stripped again, so finishing that
  word reaches the end of the text and the run completes (outcome 5).
  The placeholder is never typed: the typing position stops on it when a word is finished; the only
  key that reaches the typing core next is the selecting key, which arrives after the placeholder
  has been overwritten by the next word's first letter. Speed/accuracy therefore count only word
  letters. (The original lesson text is only used as the word source.)
- **Select mode** (no strand selected): the key must be the first letter of a visible strand's
  word; any other key is swallowed (not counted as an error). On a match: that strand becomes
  selected, the target text is extended as above, a replacement strand of the same colour (with
  its own new word) is created in another free slot and **shown immediately** (except for the very
  last strand of the last round), and the key is then processed by the typing core as the first
  character of the word. So while a word is being typed six strands are visible
  [confirmed in code; **confirmed at runtime**].
- **Typing**: keys go to the selected word. On completion: the strand's creature gets one vote,
  the round's completed count +1, the selected strand is removed (the already-visible replacement
  takes over its place in the set of five), back to select
  mode. Sound `CreatLab.res : 1051` if the round continues, `1052` if the round is complete.
- **Round progress**: while the round is incomplete the capsule shows frame 2 then 1 (pulse).
  When N strands are done: winner = creature with most votes (ties: first in order
  0,6,7,8,1,5,2,3,9,4); with the winner's row colour c the capsule shows frame 3+c and the swirl
  frame 1+c; the winner is recorded for the round; votes reset; next round's capsule shows frame 1.

### 5.6 End [confirmed]
- The run ends via the base end-of-lesson: text finished (5), time-out (3) or too many errors (4).
- At the end, in the same step and for every outcome, before any movie **[confirmed]**:
  1. Every object registered with the game is hidden and stopped: all strands (including the
     not-yet-shown replacement) with their word widgets, the five swirls `1200+r` and five
     capsules `1300+r`, timers. The strands are then deleted. With the swirls and capsules hidden
     the background's own art shows through: uncoloured swirl column and empty capsule tube
     (this is the "frame 0 look" seen behind the end movie and box — there is no separate end
     sprite for the swirl column). So the uncoloured swirl column after the success movie comes
     from this explicit hide, **not** from the movie: `DNASUCD.FLC` is hidden when it finishes and
     the stage (background art + creature) is drawn again; nothing resets the swirl frames
     **[confirmed in code; confirmed at runtime]**.
  2. Exception: the time gauge 1100 is **not** hidden — its wrapper object does not pass the
     hide on to the sprite — so the gauge sprite stays frozen at its last shown frame (if it was
     shown at all, §5.2) **[confirmed in code]**.
  3. The music is stopped; the time gauge's timer is stopped.
  No sleep, voice wait or other delay is inserted by the game here.
- Failure (outcome 3 or 4): `Content/DNAfail.flc` (640×480, 46 f) at (0,0), rate 100 (67 ms per
  frame), hide-when-done, with music `Dnafail.wav` (not looping). When it reaches its last frame
  it is hidden and stopped (so the dish/stage shows again, without strands), then a 2-s
  Countdown (2 ticks × 1000 ms) → end dialog.
- Success, step by step **[confirmed]** (no music during the sequence):
  1. `Content/DNASUCD.FLC` (640×480, 31 f) at (0,0), rate 100, hide-when-done: plays for
     30 × 67 ≈ 2.0 s until its last frame is shown; at the first update showing the last frame it
     is hidden and stopped.
  2. Immediately (same update) the **assembled creature** (5.7) is created, started and shown —
     all nine part sprites at once.
  3. Normal creature: every part except the head (part slot 0, `2c00`) is a single-frame image.
     The head animation (47–70 frames, rate 100 = 67 ms/frame) plays once; the creature
     reports "finished" on the first update after the head's frame counter reaches its last frame,
     i.e. (frames − 1) × 67 ms after the creature appeared (3.1–4.6 s). Pure creature: the
     full-screen `<xx>-all.flc` (65–91 frames, rate 100) plays instead and "finished" is reported
     when it reaches its last frame (4.3–6.0 s). Neither is hidden afterwards.
  4. At the first "finished" report a Countdown of **8 ticks × 1000 ms** starts (only once).
  5. When it expires: it is stopped and the end dialog opens — so the box appears **8 s after the
     creature's last frame appears** (observed on the original: 7.9–8.3 s **[confirmed at
     runtime]**), not 8 s after the creature first appears.
  Total from the run end: ≈ 2.0 s + (head frames − 1) × 0.067 s + 8 s (e.g. 49-frame head:
  2.0 + 3.2 + 8 = 13.2 s).
- End dialog text: STRINGTABLE 7303 (outcome 4), 7300 (outcome 3), else base results. Dialog and
  navigation: `06p1 §1.5` ("play again" reloads `mvCreLab.fsc`).

### 5.7 Assembled creature [confirmed]
- Winners w0..w4 (rounds 0..4). Nine part slots i = 0..8 take creature
  `[w4, w3, w3, w1, w2, w3, w3, w1, w0][i]`; part sprite = that creature's part i; position from
  the **body creature w2's** table entry for slot i; z = 8 − i; one-shot at rate 100.
- Part ids for creature c (CreatLab.res, ids `2c0p` = 2000 + 100c + p): p0 head animation
  (379×387, 47–70 frames); p1/p5 a leg pair (257×184) — except creatures 2, 6, 9 which have
  wings p2/p6 (414×262) instead; p3/p7 legs (171×188); p4 body (247×138); p8 tail (149×155).
  A missing part (id 0) leaves the slot empty.
- Part positions per creature (x,y for p0..p8; "–" = part absent):
  - c0: (234,11) (188,232) – (94,222) (122,201) (188,232) – (94,222) (23,209)
  - c1: (245,35) (179,251) – (84,230) (122,201) (179,251) – (84,230) (22,216)
  - c2: (243,6) – (35,25) (129,234) (122,201) – (35,25) (129,234) (86,216)
  - c3: (252,16) (189,233) – (100,220) (122,201) (189,233) – (100,220) (46,190)
  - c4: (210,7) (148,223) – (130,247) (122,201) (148,223) – (130,247) (82,209)
  - c5: (268,13) (213,217) – (99,210) (122,201) (213,217) – (99,210) (30,199)
  - c6: (239,0) – (25,1) (156,237) (122,201) – (25,1) (156,237) (56,206)
  - c7: (291,28) (226,236) – (169,280) (122,201) (226,236) – (169,280) (77,225)
  - c8: (233,1) (156,195) – (126,228) (122,201) (156,195) – (126,228) (56,226)
  - c9: (232,16) – (16,23) (159,224) (122,201) – (16,23) (159,224) (68,216)
- Sounds: when a part reaches frame 2, play `CreatLab.res : 3c01` of the head creature (c = w4).
- **Pure creature**: if all nine slots name the same creature, instead play the full-screen movie
  `Content/<xx>-all.flc` at (0,0) (c → xx: 0 zb, 1 tr, 2 pt, 3 rd, 4 lb, 5 ln, 6 fl, 7 fs, 8 cm,
  9 bt; 640×460, 65–91 frames) and play `CreatLab.res : 3c00` at its frame 1.
- `Content/Blnc.flc` is **not** a Creature Lab asset; it is the Far Off Adventures launch.

---------------------------------------------------------------------------------------------------

## 6. Game-end navigation, lesson item, typing window

### 6.1 Navigation
As `06p1 §1.5`. Own scripts for "play again": `mvPeng.fsc`, `mvFly.fsc`, `mvCreLab.fsc` [confirmed].

### 6.2 Game Hall lesson item [confirmed]
In Game Hall mode the common builder of `04 §16.4` / `06p1 §2.3` makes the item. Game ids used by
the builder: Far Off Adventures 5, Penguin Crossing **6** (the same id as Road Race; the builder
also has a branch for id 12, which no game uses), Creature Lab 10. Item kind passed = id − 3.

| | Far Off Adventures | Penguin Crossing | Creature Lab |
|--|--|--|--|
| kind | 2 | 3 | 7 |
| content source (`04 §5.1`) | `500_WORDS` | `500_WORDS` | `COMMON_WORDS` (numeric generator in 10-key mode) |
| length | 30 units, +10 at skill level 2, ×3 in 10-key mode (units → characters as in `06p1 §2.3`) | same | same |
| goal speed Gk | P, or 20 if P ≤ 20 | same | same |
| accuracy goal / error limit | 90 % / text length div 2 | same | same |
| builder time limit | trunc((text length / (5, or 1 in 10-key)) / Gk × 2 × 60) s | same | 0 (untimed) |
| extra builder flags | none | none | none |

What each game then does with the item (also in course play) [confirmed]:
- **Far Off Adventures** sets the item's "stop on error" flag F0 = 0 and "Backspace disabled"
  L9 = 1, replaces the time limit with `SecInGames` (90 s; if that key is 0 the builder's limit is
  kept), sets the error limit to "unlimited", and tells the base game **not** to run the
  time-limit countdown. Game length is enforced by the game's own timers (§4.7), so outcome 3
  never occurs.
  **Text extension [confirmed in code; confirmed at runtime]:** with G = the game length in
  seconds chosen above (`SecInGames`, else the item's limit, else 90), the game text is made at
  least 45 × G characters long (4050 for G = 90): starting from the item text, while the text is
  shorter than that, append one space and the item's whole text again. The usual text preparation
  (06p1 §1.5: control characters → spaces, trailing spaces removed) is then applied to the whole
  extended text. Start Over rebuilds it the same way from the item text. Effect: the typing strip
  runs through the Game Hall text (≈150 characters) and continues with its first word again, for
  as long as the flight lasts; the text is never finished in practice (§4.7 step 8).
- **Penguin Crossing** sets F0 = 1 (must correct errors) and L9 = 1. The base game would load the
  time limit into the game's timer slot at the first keystroke, but that slot holds the spawn clock,
  which the game re-arms on every tick (§3.5); so a non-zero time limit never expires in practice
  [confirmed code path]. Quirk: if the limit loaded there is 0, the clock stops ticking and no
  further icebergs spawn [inferred from the timer rules of `06p1 §1.3`; reproduce or avoid by
  never loading 0]. Errors are limited by the item's error limit.
- **Creature Lab** sets F0 = 1 and L9 = 1; time is governed by its own gauge (§5.2). The error
  limit applies.
- None of the three games reads L4 ("timed") [confirmed for these games].

### 6.3 Single-line typing window [confirmed]
All three games create the base game's single-line typing window (`04 §6.7`, `06p1 §1.8`) but
keep it hidden; it only receives keystrokes. Penguin Crossing and Creature Lab create it with
parameter 475, Far Off Adventures with 200 (shown only if `[Flyinggame] ShowDebugTypWnd` ≠ 0).
The visible text is drawn by the games' own glyph sprites (§2, §4.6).

---------------------------------------------------------------------------------------------------

## 7. anim.res (ids 2354–2508)
`anim.res` is **not** a set of Mavis/lesson character animations: it is the shared sprite
container for the part-1 games and a few lesson-screen widgets [confirmed]:

| ids | user |
|--|--|
| 2354–2388 | Chameleon game sprites |
| 2407–2450 | Supermarket (Grocery) game sprites |
| 2451–2459 | Race game sprites |
| 2460–2476 | Space game sprites |
| 2477–2488 | Submarine game sprites |
| 2492, 2493 | progress "pie" (25×25, 7 and 8 frames) on the lesson laptop screen at (574,79) |
| 2504, 2505 | animated hands over the keyboard (left / right), 45 and 59 frames — one frame range per key reach |
| 2507, 2508 | alternative left / right hand pair (47 / 59 frames) |
| 2506 | right hand on the numeric keypad (27 frames) |

The hands are used by the key/finger guide, the lesson laptop view, the Practice area and the
Speed test; their per-key frame tables are in `04 App. B`. Ids 2489–2491 and
2494–2503 are DIBs in `mavis.res`, not in `anim.res`.

---------------------------------------------------------------------------------------------------

## 8. Asset index for these games

**penguin.res**: WAV 3379 (iceberg crash), PGPWATER (ambient loop), PGPDIVE, PGPJUMP, PGPSQUWK;
FLC 2351–2353 (smash at rock), 2389–2393 (iceberg plates), 2394 (penguin idle), 2395 (jump /
crouch), 2396 (dive), 2397 (squawk), 2398 (rock & splash loop), 2032–2126 / 2232–2326 (glyphs).

**fly.res**: WAV 3262 (orphan, see below), 3283 (error), 4401 (back on course), 4402 (wrong key),
4403–4411 (sights); FLC 2600–2606 / 2610–2616 (compass), 2700 / 2701 / 2715 / 2800 (machine:
fly / land / crash / turbulence), 2705–2709 (sea layers), 2710 (sun), 2720 (departure cliff),
2740–2745 (clouds), 2750–2752 (destinations), 2753 (orphan: byte-identical copy of 2752),
2900–2922 (sights), 4340 (altimeter), 4032–4126 / 4232–4326 (tiles).

**CreatLab.res**: WAV 1050 (error), 1051 (strand done), 1052 (round done), 3000–3901
(creature sounds 3c00 / 3c01); FLC 1100 (gauge), 1200–1204 (swirls), 1300–1304 (capsules),
1700–1704 (strands), 1705–1714 (creature icons), 2000–2908 (creature parts), 4032–4126 /
4232–4326 (glyphs).

**Content/**: Pg_twmv.flc, pgsucd.flc, pgFail.flc, Pgfailnw.FLC (Penguin); Blnc.flc, Nshd.smk,
Shgl.smk, Elot.smk (Far Off Adventures); DNASUCD.FLC, DNAfail.flc, zb/tr/pt/rd/lb/ln/fl/fs/cm/bt-all.flc
(Creature Lab). `rfdesert/rfgrass/rfsnow.flc` and `REWARD.FLC` belong to other games (part 1).

**Music/**: petheme, pewin, pelose; fgbackbeg, fgbackint, fgbackadv, fgbackadv2, fgcrlndg,
fgshadow, fghiergp, fglotus; DNAGAME, DNAFAIL.

**Reachability** [confirmed]: every id above is reached, directly or through id arithmetic
(glyph = base + char, `2389 + type`, `2351 + random`, `2600/2610 + compass step`, `2740 + random`,
`2750 + dest`, `1200/1300 + round`, `1700 + colour`, part table `2000 + 100c + p`, sounds
`3000 + 100c (+1)`), except two orphans in `fly.res`:
- 3262: a 6.3 s voice-style WAV (22 kHz mono PCM). Its id falls in the series of per-game intro
  voices that live in `Sound.res` (3258 Shark Attack, 3259 Creature Lab, 3260 Chameleon Picnic,
  3261 Check-Out Time, 3263 Road Race, 3264 Space Junk, 3265 Penguin Crossing; `Sound.res` has no
  3262). Far Off Adventures instead plays `Sound.res` 3713–3716. Probably the original intro voice,
  superseded [inferred]. Not needed.
- 2753: duplicate of 2752. Not needed.
