# 03 — Application Shell, Screen Scripts and UI Framework

Scope: everything between process start and the hand-off to a "feature" module (lesson engine,
games, user management, …): configuration, resource containers, the main window, the
screen-script (`.fsc`) language, navigation, the widget set (screen buttons, rollover popups,
tips, menu bar, title bar, custom list boxes/buttons), help mode, the "Mavis says" message boxes,
global input handling and idle processing.

Cross-references (other specs): resource container format (TRC) — `01`; users/settings/progress
— `05`; lesson/typing engine; games; audio/video playback (WAV/MP3, Smacker, FLIC, AVI).

Fact marks: **[C]** confirmed in code/data, **[I]** inferred, **[U]** unknown.

---

## 1. Process startup

1. **Single instance [C].** Create a named mutex `Mavis Beacon Instance`. If it already exists,
   try to find a top-level window titled `Mavis Beacon` (STRINGTABLE 57344), restore it if
   minimized, bring it to the front, and exit. (The real main window is titled
   `Mavis Beacon Teaches Typing 10` — first line of STRINGTABLE 36 — so this lookup normally fails
   and the second instance simply exits **[I]**.)
2. **Profile file [C].** The per-machine profile is `MAVIS10.INI` (STRINGTABLE 6006) in the
   *executable's* directory; all "profile integer" settings below come from it.
   Read `[Undocumented]`: `SwitchMode` (default 1 if absent; shipped INI: 0), `Voice`, `Background`, `Effects`
   (default 1 each). These three values are stored but **never consulted** by any code path, so
   they have no effect **[C]** (07 §2.2 agrees).
3. **File handles [C].** Original requests 70 file handles and warns with STRINGTABLE 5160 if
   fewer are available (irrelevant for a reimplementation).
4. **Locate the INI used for paths [C].** Try `<current dir>\MAVIS10.INI`, then
   `<exe dir>\MAVIS10.INI`. If neither exists: message STRINGTABLE 7528 (`Cannot find file %s !`)
   and abort. Read the keys in §2, then change the working directory to the `exe` path.
5. **Fonts [C].** Seven fonts are created once and shared (slot: face, height, width, weight):
   0 Courier New Bold, 16, 8, normal · 1 Courier New Bold, 18, auto, normal ·
   2 Times New Roman, −12 (12 px character height), normal · 3 Times New Roman, −18, normal ·
   4 Arial, −12, normal · 5 Arial, −12, bold (700) · 6 Courier New Bold, 14, 8, bold.
   Heights 16/18/14 are cell heights; −12/−18 are character heights. Slots 0 and 1 are the small and
   large typing fonts: for substitute fonts use fixed-pitch bold cells of 8×16 and 10×18 (large width
   inferred); characters-per-line and visible-line rules are in 04 §6.2.
   Slot 2 is the standard text font of all Mavis dialogs (§9); slot 3 is used for numeric edit
   fields. All seven are requested with weight "don't care" (0) except slots 5 and 6 (700), default
   charset and quality, and pitch/family "variable pitch, any family". Slots 0, 1 and 6 use the face
   name `Courier New Bold`, which is not a family name; the original relied on Windows resolving it
   to bold Courier New. **A reimplementation must map these three slots explicitly to a bold
   fixed-pitch font** (Courier New Bold or equivalent) — generic font matching may pick a
   proportional sans (observed under Wine) **[C; runtime]**.
6. **Open resource containers [C]**, in this exact order (file names from STRINGTABLE
   7530, 7517–7527, 7531, 7532, 7533):
   `mavis.res, ctrl.res, lesson.res, sound.res, anim.res, practice.res, chaml.res, grocery.res,
   sub.res, fly.res, penguin.res, race.res, space.res, scripts.res, creatLab.res`.
   Each is searched for along the `data` path (§2.2). Any failure aborts start-up
   (STRINGTABLE 7529 `Cannot open File %s !` if the file exists but cannot be opened).
7. **Colour depth check [C].** If the desktop has fewer than 8 bits per pixel show
   STRINGTABLE 41220 ("runs best in 256 color mode") and continue.
8. Seed the random generator from the clock.
9. **Create the main window (§4)** and the view; when the view is painted for the first time,
   navigate to the *first script* (§2.1 `FirstScript`, default `mvLogo.fsc`).

On exit: fonts are released; `[Undocumented] SwitchMode` is written back as 1/0 from the
"desired screen mode" preference (changed by a settings page; message STRINGTABLE 7554 "Screen
Mode will change on restart") **[C]**.

### 1.1 Normal script chain at start-up [C]
`mvLogo.fsc` (TRANSITION, `Logo.smk`) → `mvTitle.fsc` (TRANSITION, `entry.smk`) →
`mvLogin.fsc` (SCREEN LOGIN, background 11024, then feature *Login*) → user clicks
"Enter Classroom" (handled by the Login feature) → `mvToCls.fsc` (TRANSITION, `toclass.smk`) →
`mvClsRm.fsc` (SCREEN MAIN, classroom, then feature *Main* via `mvIntro.fsc`).

---

## 2. Configuration (`MAVIS10.INI`)

All string reads use standard Windows private-profile semantics (case-insensitive section/key).

### 2.1 Keys used by the shell
| Section | Key | Default | Meaning |
|---|---|---|---|
| `Paths` | `exe` | current dir | program directory; becomes the working directory. If empty → INI's directory **[C]** |
| `Paths` | `user` | current dir | user data root (`05`); `<user>\custom\ToDelete` is purged on exit (§6.4) **[C]** |
| `Paths` | `data` | current dir | where the `.res` containers are searched **[C]** |
| `Paths` | `class` | current dir | **[U]** not used by the shell |
| `Paths` | `music` | current dir | music / loose WAV files (07 §1) **[C]** |
| `Paths` | `anim` | current dir | movies: `.smk`, `.flc`, credits bitmap **[C]** |
| `Paths` | `avi` | current dir | video viewer AVIs (`07`) **[C]** |
| `BackgroundMusic` | `file` | `Easy.wav` | background music file name (≤12 chars) (07 §2) **[C]** |
| `Mavis Beacon 10` | `FirstScript` | `mvLogo.fsc` | first script run **[C]** |
| `Mavis Beacon 10` | `ExitScript` | `mvExit.fsc` | script run when the window is closed (§6.3) **[C]** |
| `Mavis Beacon 10` | `compact` | 0 | "slow machine" hint; affects screen black-out only (§5.5) **[C]** |
| `Digital` | `status` | `1` | `0` or `OFF` disables digital audio (movie sound etc.) **[C]** |
| `Undocumented` | `SwitchMode` | 1 (when key absent) | non-zero = run full-screen with a display-mode switch (§4). The shipped INI sets `0` → windowed by default **[C]** |
| `Undocumented` | `Voice`/`Background`/`Effects` | 1 | read at start-up, never used — no effect **[C]** |
| `Undocumented` | `MenuRollupTime` | 20 | ms per menu item when a menu opens (§8.4) **[C]** |
| `Undocumented` | `DblSpdItemCount` | 3 | menu opening speed-up threshold (§8.4) **[C]** |
| `Undocumented` | `DblSpdNumItems` | 3 | items revealed per step in fast mode (§8.4) **[C]** |
`Mavis Beacon 10` `LessonReq…` keys belong to `04` (04).

**Game tunables [C].** The games read integer tuning values from the same `MAVIS10.INI`, using the
profile-integer mechanism of §1 step 2 (i.e. the copy in the executable's directory): sections
`[PenguinGame]` (e.g. `IceBergTime`), `[Flyinggame]`, `[Grocgame]`, `[Spacegame]`, and
`[Undocumented]` `MoveDelayTime`. None of these keys are present in the shipped INI, so the
built-in defaults apply; the key lists and defaults are in 06p1/06p2. (When the INI found in the
current directory differs from the one in the executable's directory, path keys come from the
former and all profile-integer keys from the latter.) `[Midi]`, `[Demo]` are not read by the shell
**[I]**.

### 2.2 Path values and file search [C]
- A path value starting with `\` is prefixed with the drive (first two characters) of the
  current directory.
- A value may contain several directories separated by `;`. To find file *F* for path
  category *P*, try `<dir>\F` for each directory in order; first existing wins.
- If nothing is found, a modal "cannot find file / insert CD" dialog appears with Retry, Ignore
  (give up: the caller gets "not found") and Exit (terminate the process immediately). Retry
  repeats the search.

---

## 3. Resource lookup across containers [C]

- Every resource is addressed by *(type, numeric id)* or *(type, name)*; type 0 = bitmap
  (DIB), 1 = data/text, 6 = WAV (see `01`).
- A lookup either targets one specific container or "any container". "Any" searches the open
  containers **in the opening order of §1 step 6** and returns the first match.
- Name comparison is **case-insensitive**.
- Shell usage:
  - screen backgrounds, menu bar, title bar, help and "Mavis says" boards → `mavis.res`;
  - screen buttons, rollover popups, menu/sub-menu/menu-item bitmaps → `ctrl.res`;
  - control-panel buttons, list-box parts, dialog buttons → "any container" (in practice
    `ctrl.res`; bitmap ids do not collide between `mavis.res` and `ctrl.res`);
  - scripts → `scripts.res`, type 1, by name (see §5.1);
  - voice clips and tip clips by name → `sound.res`; effect sounds by id → `sound.res`.

---

## 4. Main window and display

- **Window [C].** Borderless popup window (no caption, no system frame, no menu).
  - If the desktop is exactly 640×480: window at (0,0), size 640×480.
  - Otherwise: size 644×484, centred: x = screenW/2 − 322, y = screenH/2 − 242 (a 2-pixel
    margin around the 640×480 client area).
- **Full-screen mode [C].** If `SwitchMode` is on, when the application becomes active it
  takes exclusive full-screen control and switches the display to **640×480, 16 bpp**. If that
  fails it shows "Unable to initialize DirectX 6. Starting in windowed mode" and runs windowed.
  The switch is re-done on every activation; the original contains no reachable code that
  explicitly restores the desktop mode on deactivation (restoration is left to the system)
  **[C]**. With the shipped INI (`SwitchMode=0`) the program runs windowed.
  (A reimplementation may simply offer full-screen 640×480 scaling.)
- **Rendering model [C].** The client area is a 640×480 8-bit palettized compositing surface
  ("stage") holding z-ordered sprites; changed rectangles are recomposed (*implementation note:* the original
  tracks up to 50 dirty rectangles per pass; any redraw strategy is acceptable). The stage palette starts all-black and is replaced by the palette of
  the current screen background (§5.3 BACKGROUND). Custom controls (push buttons, lists, edit
  fields) draw raw palette indices; screen sprites (hotspots, popups, menu bitmaps) are colour-matched
  once to the screen palette when added (`07-…` §4.2.1), which changes nothing in practice because they
  are authored against the background's palette (verified: indices used
  by classroom buttons, popups, menu bitmaps and list-box parts have identical colours in the
  classroom background palette). **Sprite transparency is fixed per sprite class** — the table in
  07 §4.2 is authoritative; for the shell it gives **[C; confirmed at runtime]**:
  | Shell sprite class | Transparency |
  |---|---|
  | screen background (`BACKGROUND`) | opaque |
  | `MENUBAR` and `TITLEBAR` bitmaps (e.g. 3160, 12159) | **opaque** (drawn like a background: every pixel, whatever its index) |
  | rollover popup labels (`POPUP`, e.g. 1290, 1291, 12153, 12154, 12175, 1294) | **opaque** (the whole frame rectangle, e.g. 1291's navy 105×20 box) |
  | screen buttons / hotspots (`BUTTON`, incl. the lesson rollover-label buttons 12149/12150 and the Mavis button), sub-menu titles (`SUBMENU`), menu items (`MENUITEM`), title-bar buttons | key = **index 0** (never the first stored pixel) |
  | control-panel buttons, radios, list scroll-bar parts (`CONTROLS`, §8.5–8.6) | key = **index 0** |
  Index 0 is magenta (255,0,255) in these palettes. Most of this art contains no index-0 pixel at all
  (e.g. menu titles 12017/12158/12024/9/1277/1001, popups, 12149/12150, scroll track 1293, scroll part 23),
  so it is drawn as a full opaque rectangle; scroll arrow 20/21 have magenta corners that are transparent.
  Do **not** use the bitmap's first stored pixel as key for any of these classes — that rule belongs only
  to the "sheet sprites" of 07 §4.2 (whiteboard, credits, digit sprites…). The classroom (11022) and media center (11005)
  backgrounds leave rows 0–19 and 460–479 entirely index 0, where the title and menu bars are
  drawn (the opaque bars cover them completely); the game hall (11023), login (11024) and user manager (11025) backgrounds are fully
  painted **[C]**. Areas of the window not covered by any sprite show black **[I]**.
- **Z-order (higher = on top) [C]:** screen background lowest; menu bar & title bar 20;
  screen buttons and rollover popups 100 (popups are added later than buttons **[I]**);
  the Mavis button (`IDC_MAVIS_BUTTON`) 110; sub-menu buttons and menu items 120; full-window
  black blanking rectangle 400. Hit testing picks the top-most sprite under the cursor; objects
  with z < 31 count as "background" for context help.
- **Title-bar dragging [C].** Pressing on the title-bar sprite and dragging moves the whole
  window by the mouse delta (meaningful only in windowed mode).
- Child controls created by scripts (CONTROLS section) are real child windows placed over the
  stage (§8.6).

---

## 5. The screen-script language (`.fsc`)

### 5.1 Storage and naming [C]
- Scripts live in `scripts.res` as type-1 text objects. The object name is the script file name
  without directory and extension, matched case-insensitively (e.g. `"mvGmHl.fsc"` → object
  `MVGMHL`). Missing script → message `Cannot find script (%s) in Resource File!`.
- The 34 shipped scripts and their names are listed in §12.

### 5.2 Lexical rules [C]
- Text lines terminated by CR LF. A line is read up to the CR; CR and LF are both consumed.
- **An empty line ends the script** (it is indistinguishable from end-of-file for the reader).
  All shipped scripts only have blank lines at the end.
- Lines are limited to 255 characters.
- Tokens are separated by spaces and/or tabs. Keywords are matched **case-sensitively**.
  Keyword tokens are at most 24 characters.
- A token beginning with a double quote is a *quoted string*: the value is the text between the
  first and second `"` (no escapes; since splitting happens first, quoted strings cannot contain
  blanks).
- Numeric pairs are written `a,b` (no blanks), triples `a,b,c`; only decimal digits.
- **Comments:** there is no comment syntax. The parser reads exactly the tokens each keyword
  needs and ignores the rest of the line, so `// …` or `\\ …` after the last argument are
  ignored. A line that *starts* with `//` would be read as an unknown keyword and end the
  current section (do not support/expect it).
- **Fixed order with optional sections.** Each script type is a fixed sequence of sections; an
  optional section reads the next line's keyword and, if it is not the expected keyword, "pushes
  the line back" for the next section. A keyword appearing out of order is therefore not
  recognised (typically ends parsing of the script silently).
- Symbolic names such as `IDC_FUN_AND_GAMES` are **not resolved to numbers**: they are kept as
  strings and used as identifiers (sounds, help, enable/disable by name, special cases). Numeric
  ids are separate tokens.

### 5.3 Script types and grammar [C]

The first keyword selects the type: `SCREEN`, `TRANSITION`, `EXTENSION` (and `DIALOG`, which is
recognised but unsupported → load error). `MENU` files are only ever loaded through the `MENU`
keyword. Notation: `[ ]` optional, `{ }*` repetition, `|` alternatives.

```
screen-script :=
  SCREEN name
  [HELP helpStringId [helpBitmapId]]
  [MAVSAYSBKG bitmapId]
  [BACKGROUND bitmapId | "file"]
  [MENU "menuScript.fsc"]
  [VOICEOVER "clipName" (FIRST|EVERY) | VOICEOVER_RES clipId (FIRST|EVERY)]
  { BUTTON button-args  [POPUP popup-args]  [TIP "clipName" | RES_TIP clipId] }*
  [EXTENSION "extensionScript.fsc"]

extension-script :=
  EXTENSION name
  [HELP helpStringId [helpBitmapId]]
  [MAVSAYSBKG bitmapId]
  FEATURE featureName
  SIZE (FULLSCREEN | PARTSCREEN)            -- anything other than FULLSCREEN = part screen
  [MENU "menuScript.fsc"]
  [CONTROLS { control-line }*]

transition-script :=
  TRANSITION name
  [HELP …] [MAVSAYSBKG …]
  (SMACKER "movie.smk" (NORMAL|MAXIMUM) | FLIC "movie.flc")
  [WAVE [FROMDISK] "sound" (LOOP|other)]
  [RESULT "nextScript.fsc"]                 -- at least one further line must exist after the movie line

menu-script :=
  MENU name
  MENUBAR name bitmapId x,y
  { SUBMENU name bitmapId x,y w,h action
      { MENUITEM name bitmapId w,h action }* }*      -- items only if action is POPUP
  [TITLEBAR name bitmapId x,y
   { BUTTON button-args [POPUP …] [TIP …] }* ]       -- e.g. minimize / close boxes

button-args  := name bitmap w,h x,y (YES_HIGHLIGHT|NO_HIGHLIGHT) action [SHOW|HIDE]
popup-args   := bitmapId w,h x,y
control-line := BUTTON button-args
              | RADIOBUTTON button-args
              | LISTBOX id [COLOR r,g,b] x,y w,h (SORT|UNSORTED)
              | TEXT id [COLOR r,g,b] x,y w,h
              | EDIT id [COLOR r,g,b] x,y w,h
```

**Coordinate order — important [C]:**
- `BUTTON` (screen buttons and control buttons): **width,height first, then x,y**
  (e.g. `BUTTON IDC_MAVIS_BUTTON 1152 128,173 117,170` → 128×173 at (117,170); bitmap 1152 is
  128×692 = 4×173).
- `POPUP`: **w,h then x,y** (`POPUP 1290 124,20 418,109`; bitmap 1290 is 124×80 = 4×20).
- `SUBMENU`: **x,y then w,h** (`SUBMENU IDC_GOTO 12017 0,460 104,20 POPUP`).
- `MENUITEM`: only **w,h** (position is computed, §8.4).
- `MENUBAR`, `TITLEBAR`: only **x,y**.
- `LISTBOX`, `TEXT`, `EDIT`: **x,y then w,h**.

**Argument details [C]:**
- `name` (BUTTON): free identifier string. For control-panel lines (`CONTROLS`) the name must be
  a number: it is the control id and also the id of its bitmap.
- `bitmap` (BUTTON): a token starting with a digit is a bitmap id (screen buttons: `ctrl.res`);
  otherwise a file name (quotes stripped). For control-panel buttons this token is **ignored**
  (bitmap id = control id).
- Highlight word: `YES_HIGHLIGHT` or `NO_HIGHLIGHT`; anything else makes a screen button fail
  (script error). Ignored for control-panel buttons.
- `action`: quotes are optional and stripped. Semantics in §6. Ignored for control-panel buttons
  (features react to control ids instead). May be absent.
- `SHOW`/`HIDE`: `HIDE` creates the element invisible (and not clickable); anything else or
  absent = shown.
- **Line structure [C]:** `POPUP`, `TIP` and `RES_TIP` are separate lines, never on the BUTTON line
  (extra tokens on a line are never read, so they would be lost). Order is always BUTTON, then optional
  POPUP, then optional TIP; a TIP never appears without a preceding POPUP in the shipped scripts, and many
  BUTTONs have neither (e.g. the Mavis and whiteboard buttons, title-bar boxes, all control-panel buttons).
  `RES_TIP` does not occur in shipped scripts.
- **Positional arguments [I]:** BUTTON arguments are taken strictly by position: the token after the
  highlight word is the action, the next one is the visibility word. A line ending in `SHOW`/`HIDE` with no
  action would therefore have `SHOW`/`HIDE` taken as the action name (and default visibility). This never
  occurs in shipped scripts: every line with `SHOW`/`HIDE` has an action before it; control-panel buttons
  without an action simply end after the highlight word.
- `COLOR r,g,b` is parsed but **not used** by the framework.
- `SORT` → sorted list; anything else → unsorted.
- `HELP a b`: `a` = STRINGTABLE id of the screen's help text; a value ≤ 0 means "leave the current
  value unchanged"; `b` = help board bitmap (missing or ≤ 0 → 13107).
- `MAVSAYSBKG b`: "Mavis says" board bitmap (missing or ≤ 0 → 13100).
- Defaults when the keyword is absent: for SCREEN/TRANSITION scripts help text = none,
  help board 13107, Mavis board 13100. For EXTENSION scripts the decision depends on a
  **"layered" flag** left behind by the previously loaded script **[C; confirmed at runtime]**:
  - the flag is cleared when a SCREEN or TRANSITION script starts loading;
  - a SCREEN script that ends with an `EXTENSION` line sets it (all shipped SCREEN scripts that
    have such a line, e.g. Lesson, Game Hall, Designer, Practice, Login);
  - an EXTENSION script sets it when its `SIZE` is part-screen and clears it when its `SIZE` is
    `FULLSCREEN`; this happens on the `SIZE` line, i.e. **after** the same script's `HELP` /
    `MAVSAYSBKG` lines were evaluated.
  An EXTENSION script without `HELP` / `MAVSAYSBKG` keeps the current values while the flag is set
  and resets them to the defaults while it is clear. It does not matter how the extension script
  was reached (chained `EXTENSION` line, button action, REPLAY, …). Consequence for the typing
  games (all are full-screen EXTENSION scripts without `MAVSAYSBKG`): a game entered from the Game
  Hall keeps the Hall's board **13114** (portrait board) for all of its boxes; every re-load of the
  game script (end-box REPLAY; Check-Out Time's START OVER, which also re-loads its script, 06p1 §4.3)
  finds the flag cleared by the game's own `FULLSCREEN` line and uses **13100**. Leaving to the Hall
  reloads the Hall script, so the next game again gets 13114. Nothing else changes the board — in
  particular not a game's modal movie (a first-game Shark Attack eaten box shown right after
  `subfail.smk` uses 13114 **[confirmed at runtime]**).
- `VOICEOVER`: `FIRST` = play only on the first visit of this SCREEN *name* during the
  application session; `EVERY` = every visit; any other word = error. **Original quirk:** a named
  voice-over is only accepted if a file of exactly that name exists in the working directory;
  the shipped data has no such files, so these voice-overs never play in the original
  (`VOICEOVER_RES` ids would play from `sound.res`, but no script uses them). A faithful
  reimplementation plays nothing; optionally, the clips `Ingaw01` and `Inprw01` do exist in
  `sound.res` (`Inldw01`, `Invcrw01` do not) **[C for data; the decision is the lead's]**.
- `TIP`: clip name played from `sound.res` (by name) after a long hover (§8.3). `RES_TIP id`
  = same by numeric id.
- `SMACKER … NORMAL|MAXIMUM`: no observable difference in playback **[I]** (both play at the
  movie's own rate). `FLIC` transitions are supported but unused.
- `WAVE`: optional background sound during a transition; unused by shipped scripts and
  effectively disabled in the original **[I]**; may be ignored.
- At most **20** screen buttons per screen including those defined in the menu script.

### 5.4 What a script does when loaded [C]

**SCREEN / TRANSITION**: replaces the current screen:
1. Blank the window to black (z-400 rectangle) — *except* when leaving a screen/transition named
   `TITLE`, and when leaving `LOGIN` on a "fast machine" (§5.5).
2. Tell the active feature to shut down and destroy it.
3. Destroy all screen buttons, popups, control-panel controls, the menu, the background (or the
   finished transition object).
4. Parse the new script, creating background (its palette becomes the screen palette), menu,
   buttons (`SHOW` ones are added to the stage).
5. If the screen has an `EXTENSION` line, immediately load that extension script (below).
6. Remove the black rectangle and redraw; if this is a transition, run it now (§5.6).
7. Voice-over (§5.3) if applicable.

**EXTENSION**: layered on top of what is there (nothing is destroyed first):
- `SIZE FULLSCREEN`: stop sounds (500 ms fade), destroy the screen's buttons, controls and menu;
  build the extension's own `MENU` and `CONTROLS`; then destroy the screen background too.
  The feature owns the whole window; mouse clicks that do not hit menu objects go only to the
  feature.
- `SIZE PARTSCREEN`: keep the screen's background, buttons and menu; add the extension's menu
  (if any — a `MENU` line replaces the current menu) and controls; the shell keeps handling its
  screen buttons.
- Then the feature named by `FEATURE` is created (§7) and receives an initial draw.

### 5.5 "Fast machine" flag [C]
`fast = (CPU class is Pentium or better) AND (32-bit Windows) AND (compact == 0)`.
Effects: leaving `LOGIN` does not black out on fast machines; the `TOCLASS` transition is shown
over a black screen only on fast machines; the `EXIT` transition (if any) always is. A
reimplementation may treat the machine as always fast.

### 5.6 Transitions [C]
- The movie is located along the `anim` path and played **modally** at (0,0) over the window
  (the three shell transition movies `logo.smk`, `Entry.smk`, `toclass.smk` are 640×480; other
  movies used by features, e.g. the sub game's 552×240 ones, are positioned by those features — 07 §3.1). It is skippable: a key press, a left click or an application
  activation change stops it immediately.
- Movie sound follows the user's sound settings and `[Digital] status`.
- After the movie ends (or is skipped), on the next idle cycle the shell navigates to `RESULT`.

---

## 6. Navigation and actions

### 6.1 Navigate(target) [C]
Called for button/menu actions, for feature requests and at start-up.
1. Discard all pending mouse and keyboard input.
2. If *target* contains `.fsc` anywhere → load that script (§5.4). If loading fails, show
   STRINGTABLE 41219 ("Cannot continue to the next screen.").
3. Otherwise *target* is a **named action**:
   | Action | Effect |
   |---|---|
   | `POPUP` | nothing (used as a SUBMENU action to mean "has items") |
   | `PAUSE` | ask the active feature to pause (lesson/game pause dialog; 04, 06p1, 06p2) |
   | `HELP` | nothing |
   | `EXIT` | stop sounds, destroy the feature, close the application |
   | `MINIMIZE` | minimize the main window |
   | anything else | stop sounds (500 ms fade) and run the **feature** of that name (§7); unknown names do nothing. Afterwards the active feature is told it has been re-activated |
4. Every SCREEN/TRANSITION name loaded is appended to a session list (used only to suppress a
   repeated `mvSpeedTst.fsc` click while already there).

### 6.2 Click history and `GOBACK` [C]
When a button or menu item is clicked, its action is recorded in a 7-entry back-history
(oldest dropped) unless it is one of: `POPUP`, `PAUSE`, `mvExit.fsc`, `MvLogin.fsc`, `PlayWave`,
`MINIMIZE`, `Disclaimer`, `AboutMavis`, `LaunchBrowser`, `TrySpeedTest`, any of the eight game
scripts (`mvFly`, `mvSub`, `mvGroc`, `mvCham`, `mvPeng`, `mvCreLab`, `mvRace`, `mvSpace` `.fsc`, compared
case-sensitively — so the Game Hall's `"mvFLY.fsc"` *is* recorded),
or a `…Prefs` action following another `…Prefs`. The action `GOBACK` navigates to the previous
history entry. (No shipped script uses `GOBACK`; features may.) The "current" history entry also
decides whether the Settings menu is enabled (§7.2).

### 6.3 Closing the window [C]
Close requests (window close, or command id 1001) → if the current script name is `CREDITS` or
`TITLE`, perform `EXIT`; otherwise stop sounds and navigate to `ExitScript` (`mvExit.fsc` → feature
*ExitMavis*, i.e. the quit dialog).

### 6.4 Deferred navigation [C]
Features and dialogs request navigation by posting a target string; it is executed on the next
idle cycle (§10.3). Examples below use this.

---

## 7. Features (FEATURE names and named actions)

The same name table serves both `FEATURE` lines and unquoted/quoted non-`.fsc` actions.
Behaviour beyond navigation level belongs to the respective feature specs (04, 05, 06p1, 06p2, 08).

### 7.1 Name table [C]
| Name | What happens |
|---|---|
| `ExitMavis` | Quit dialog. *Yes* → purge `<user>\custom\ToDelete` files, then navigate `mvCredit.fsc` (credits, then quit). The dialog's other confirm button (id 2070, "sign in as different user") → purge, navigate `mvLogin.fsc`. Cancel → back. Skipped (treated as Yes) when Windows is shutting down. |
| `AboutMavis` | modal About dialog (§9.5) |
| `TypingPrefs` / `AudioPrefs` / `UserPrefs` | settings dialog opened on tab 0 / 1 / 2. If settings changed: on the Game Hall re-evaluate the Space game button; on the classroom re-navigate `mvClsRm.fsc` |
| `SystemPrefs` | defined but does nothing |
| `Progress`, `Summary`, `KeyProf`, `OverTime` | progress report dialog on tab 0, 0, 1, 2 (dialog layout differs for 10-key users) |
| `Ergonomics` | modeless ergonomics dialog |
| `QUICKHELP` | toggles help mode (§9.3) |
| `PlayWave` | Mavis says a random clip (§7.3) if voice is enabled |
| `LaunchBrowser` | §7.4 |
| `TryLesson` | sets app mode *course* (§7.5). If the user's *placement pending* flag (05; set for a new user) is **clear** → `mvLesson.fsc` directly. If it is **set** → pre-test choice dialog (08 §2.4, 04 §7): "Test typing level" keeps the flag set and goes to `mvLesson.fsc` (placement lesson); "Go to first lesson" clears the flag and goes to `mvLesson.fsc`; Cancel (or the dialog's back choice) returns to the previous history entry, re-entering the Media Center if that was it **[C]** |
| `Disclaimer` | video-viewer disclaimer dialog (§9.6), shown until accepted once per session; OK → `mvVCR.fsc`; Cancel → stay |
| `Main` | classroom feature (animations, Mavis) |
| `Login`, `UsrMan` | sign-in feature, user manager feature (`05`) |
| `LapTop` | lesson feature (`04`) |
| `LessonDesigner`, `PracticeArea`, `SpeedTestArea`, `VCR`, `MediaCenter`, `GameHall`, `Credits`, `KeysNFingers` | respective features |
| `Chameleon`, `Grocery`, `FLY`, `Race`, `Space`, `Sub`, `Penguin`, `Laboratory` | games (`06p1`/`06p2`) |
| `TrySpeedTest` | (game menu) not a feature → nothing happens in the original **[I]** |

Script ↔ feature map: CHAMGAME→Chameleon, CREDITS→Credits, LESSONDESIGNER→LessonDesigner,
EXIT→ExitMavis, KEYPOSITIONS→KeysNFingers, GROCGAME→Grocery, INTRO→Main, LESSON→LapTop,
LOGIN→Login, PENGUINGAME→Penguin, CREATUREGAME→Laboratory, FLYGAME→FLY, PRACTICEAREA→PracticeArea,
RACEGAME→Race, SPACEGAME→Space, SUBGAME→Sub, VCR→VCR, USRMAN→UsrMan, SPEEDTESTAREA→SpeedTestArea.

A SCREEN's trailing `EXTENSION x` line is passed to Navigate (§6.1) right after the screen is
built, so it may name either an extension script (`"mvIntro.fsc"`) or directly a feature: the
game hall and media center screens end with `EXTENSION GameHall` / `EXTENSION MediaCenter`, which
create those features without an extension script (they stay "layered" on the screen like a
PARTSCREEN extension) **[C]**. Quotes never matter; only the presence of `.fsc` does.

### 7.2 Menu enabling per feature [C]
Features change named screen buttons and menu entries with five operations: show, hide,
highlight, disable, enable (*implementation note:* the original passes (name, op) with op
0 show, 1 hide, 2 highlight, 3 disable, 4 enable). The name is looked up among the current screen
buttons, then sub-menu titles, then menu items; **a name that matches nothing is silently
ignored** **[C]**. *Highlight* puts a screen button into its hover look: frame 1 **and** its POPUP
label shown, exactly as when the pointer rests on it (used by guided tours) **[confirmed at
runtime]**.

Names that exist in the shipped menus (`mvMnMen`/`mvGmMen`): sub-menu titles `IDC_GOTO`,
`IDC_TO_PROGRESS`, `IDC_SETTNGS`, `IDHELP`, `IDC_PAUSE`, `IDC_EXIT`; items `IDC_TOCLSRM`,
`IDC_SPEEDTEST`, `IDC_TOGAMES`, `IDC_TOMDCTR`, `IDM_SUMMARY`, `IDM_KEY_PRO`, `IDM_PROGRESS`,
`IDC_TOTYPSET`, `IDC_TOAUDSET`, `IDC_TOUSRSET`, `IDM_QUI_HEL`, `IDC_ABOUT`, `IDC_FINGRF`;
title-bar buttons `IDC_MINIMIZE`, `IDC_SHUT_DOWN`. **`IDC_GOBACK` and `IDC_INFO` are referenced
by feature code (06, 08 and the common state below) but no shipped script defines them, so every operation on them
is a no-op** — implement them as no-ops (or omit) **[C]**.
- When the shell creates any of the eight games or the lesson feature (LapTop) it first disables
  `IDC_SETTNGS`, `IDC_TO_PROGRESS`, `IDHELP` (the game menu has the same titles). The feature
  then applies its own states: game initialisation enables `IDC_PAUSE` and `IDC_EXIT` and disables
  `IDC_GOTO` (06p1 §1.5); the lesson screen's states follow below.
- Lesson screen (LapTop) and games share one state rule, applied whenever the feature's run state
  changes **[C; confirmed at runtime on the lesson screen]**: while **running** (typing in progress / game
  playing): `IDC_PAUSE` enabled, `IDC_GOTO` disabled (and the no-op `IDC_INFO`/`IDC_GOBACK` disabled);
  otherwise (idle: lesson description, results, placement result, paused box closed back to idle):
  `IDC_PAUSE` **disabled**, `IDC_GOTO` enabled. The lesson screen additionally keeps `IDC_SETTNGS`
  disabled in both states; `IDC_TO_PROGRESS` and `IDHELP` stay disabled from the creation step above.
  Result on the lesson screen: idle — Go To enabled, Pause/Progress/Settings/Help disabled (frame 3);
  typing — Pause enabled, Go To/Progress/Settings/Help disabled.
- Common state for non-game features (classroom, game hall, VCR, designer, practice, speed test,
  keys&fingers): disable `IDC_PAUSE`; `IDC_GOBACK` (no-op); enable `IDC_GOTO`, `IDC_INFO` (no-op); `IDC_SETTNGS` enabled only when the
  current history entry is one of `mvClsRm.fsc`, `mvmedctr.fsc`, `mvGmHl.fsc`, `mvFLY.fsc`,
  `mvSpeedTst.fsc`, `Ergonomics`, `QUICKHELP`, else disabled. All comparisons are exact
  (case-sensitive). Note: `mvFLY.fsc` *can* match — the history exclusion list (§6.2) names
  `mvFly.fsc`, while the Game Hall's Fly button action is `"mvFLY.fsc"`, so a Fly click is recorded;
  replicate this exactly (case-sensitive) **[C]**.
- **Progress menu (`IDC_TO_PROGRESS`) on non-game features [C; confirmed at runtime]:** the common state
  above does not touch it. Three features disable it themselves when they are set up and enable it again
  when they are destroyed (the screen is left): the **Lesson Designer** (`05 §6.4`; so it is also disabled
  while the Custom Lesson wizard, opened from the designer, is up), the **video player** (`mvVCR.fsc`)
  and the **Practice area** (`04 §13.2`). The Ergonomics window disables it while open (`05 §8`). All
  other non-game features leave it as it is (enabled).
- Game hall: `IDC_SPACE_GAME` disabled for users in 10-key mode **[I: user mode value 1]**.

### 7.3 PlayWave (click on Mavis) [C]
A 27-slot play order is shuffled (81 random swaps of slots 0–26) and consumed one per click;
after the last slot the order is reshuffled. Slot meanings: 0–13 voice clips by name
`tohlp, pace, utry, goals, class, game, prac, ufng, home, accu, mstr, type, conf, focus`;
14 `mehelp`, except that `hair` is played instead when Random(0,10000) (04 §12) equals 777
(≈3/32768); 15–21 sound ids 3311–3317; 22 nothing;
23–26 ids 3318–3321 (all `sound.res`).

### 7.4 LaunchBrowser [C]
File = `<exe dir>\` + STRINGTABLE 13 (`mavis.htm`). If missing, create it with the HTML of
STRINGTABLE 9 (failure: STRINGTABLE 14). Open it with the system's associated program
(no association: STRINGTABLE 10; launch failure: STRINGTABLE 11).


### 7.5 App mode [C]
A single global "app mode" records which area the user is in; features read it to decide where to
return and how to behave (04, 06, 08 reference these names). It is set as follows:
| Mode | Name used in other specs | Set when |
|---|---|---|
| 0 | *course* (lesson plan) | entering the classroom (feature Main), `TryLesson`, and by lesson/other features returning to the course |
| 1 | *practice* | entering the Practice Area |
| 2 | *game hall* | entering the Game Hall (games started from there run in "Game Hall mode") |
| 3 | *designer* | entering the Lesson Designer (lessons tested from it run in "designer mode") |
| 4 | *sign-in* | entering Login or the User Manager |
Initial value at start-up: 0.
---

## 8. Widgets

### 8.1 Four-frame bitmap strips [C]
Every button-like bitmap is a vertical strip of **4 equal frames** (frame height = declared
height for screen/menu buttons, or bitmap height ÷ 4 for control-panel buttons and list parts):
frame 0 = normal, 1 = highlighted (hover/focus), 2 = pressed, 3 = disabled. Frame *i* is the band
of rows `[i·h, (i+1)·h)` counted from the top of the image, columns `[0, w)` (clipped to the
bitmap). Extra rows below 4·h are ignored. Transparency per sprite class (§4 table): buttons, menu
titles/items and control-panel art use key index 0; `POPUP` labels are opaque **[C]**.

### 8.2 Screen buttons [C]
- Hit test: the pixel under the cursor in the current frame must be non-transparent, i.e. its index
  ≠ 0. For art without index-0 pixels (menu titles, menu items, 12149/12150) the whole frame
  rectangle is hot — e.g. pressing on the blank part of a 100×20 menu title opens it **[C; confirmed at
  runtime]**.
- `YES_HIGHLIGHT` state machine: normal →(enter)→ highlighted, plays effect **3601**;
  highlighted →(leave)→ normal; normal/highlighted →(press)→ pressed;
  pressed/any non-disabled →(release over button)→ normal, plays the click sound and performs the
  action; disabled buttons ignore everything.
- `NO_HIGHLIGHT`: frame never changes, no sounds; release over the visible part performs the
  action.
- Click sound by button name: `IDC_LESSON_AREA` 3604, `IDC_FUN_AND_GAMES` 3605, any
  `IDC_…_GAME` (sub, space, chameleon, race, supermarket, fly, penguin, creature lab) 3606,
  `IDC_GLOBE` 3607, `IDC_VCR` 3608, `IDC_LES_DESIGN` 3609, `IDC_MEDIA_CTR` 3700,
  `IDC_ERGONOMICS` 3701, `IDC_PRACTICE` 3702, everything else (incl. menu items) 3600.
- Effect sounds play only if the user's sound-effects option is on (`05`).
- Only the left button activates; pressing the left button first stops any playing voice
  (500 ms fade).

### 8.3 Rollover popups and tips [C] [confirmed at runtime]
- `POPUP` = a label sprite (4-frame strip, normally shown with frame 0) at its own position.
- Hover time is measured by the button's rollover object, not by the timer: when the pointer
  enters a non-disabled button that has a popup and/or tip, and its popup is not currently
  shown, the current time is recorded as *hoverStart* and the shell (re)starts a single shared
  repeating **500 ms** timer (one timer for the whole screen; entering another such button
  restarts it).
- On each timer tick the shell asks the *currently hovered* object (none → nothing happens),
  with *t* = now − hoverStart (strict comparisons):
  - t ≤ 1000 ms → nothing;
  - 1000 < t < 2000 ms → show the popup; if the button has no tip clip, stop the timer;
  - t ≥ 2000 ms → show the popup if not yet shown; if the button has a tip clip, play it once
    (from `sound.res`, by name or id, voice-gated) and stop the timer.
  With 500 ms ticks this means: popup at the first tick after 1 s (≈1.0–1.5 s), clip at the
  first tick after 2 s (≈2.0–2.5 s).
- Leaving the button (or pressing, releasing, or the button becoming disabled) hides the popup
  and marks it not shown, so a re-entry restarts the 1 s / 2 s clock. Leaving does **not** stop
  or fade a tip clip that is already playing (the timer simply finds no hovered object); the
  voice is only cut by the usual left-button-press stop (500 ms fade, §10.1) or by the next
  voice played.

### 8.4 Menu bar, sub-menus, menu items [C]
- `MENUBAR`: a 640×20 bitmap sprite at (x,y) (always 0,460). `TITLEBAR`: same at 0,0; it is the
  window-drag handle (§4). Buttons following `TITLEBAR` (minimize 1057, close 1154, 13×13 strips
  in the classroom menu, 14×14 in the game menu) belong to the menu and live as long as it does.
- `SUBMENU`: a highlightable menu-title button. With action `POPUP` its `MENUITEM`s are hidden
  until opened; with any other action it behaves like a plain button (e.g. `PAUSE`, `"mvExit.fsc"`).
- Item layout: item *k* (0-based, in script order) has y = submenu.y − itemH × (k+1) (items stack
  **upwards** from the bar); x = submenu.x if widths are equal; if the item is wider, it is
  centred: x = submenu.x − (itemW − submenuW)/2 (if negative, x = 15); if narrower, the item reuses
  the x of the previous item of the same sub-menu (for the first item: submenu.x) **[C]**. In the
  shipped menus this gives: all items of a sub-menu share one x (100-wide items under 100/104-wide
  titles → title x; 134-wide items under 104/109-wide titles → centred).
- Opening (pressing on the sub-menu title, or keyboard): play effect **3602** (the same id is also used by the ergonomics dialog — 07 §1.3); reveal items one at
  a time with `MenuRollupTime` ms between items (redrawing after each); if the menu has more than
  `DblSpdItemCount` items, reveal `DblSpdNumItems` items per step with `MenuRollupTime/2` ms
  between steps. While open, the sub-menu's hot area extends upward over its items; items
  highlight under the pointer; releasing over an item performs its action and closes the menu.
  While a sub-menu is open its title is drawn in frame 0 (normal), not frame 1 **[confirmed at runtime]**.
- **Closing / hover hand-over [confirmed in code; confirmed at runtime where noted]** — the shell keeps
  two references: the **hovered object** and the **pressed menu part** (the menu part — sub-menu title,
  menu bar, title bar or title-bar button — that accepted the most recent press; see "Press" below).
  "Leave" sent to an object means: button → frame 0 and popup hidden; for a sub-menu title with its
  sub-menu open → the sub-menu **closes**. The rules apply to every screen button, menu title and item.
  - **Pointer movement:** the shell finds the top-most stage object whose bounding rectangle contains
    the pointer. **The screen script's `BACKGROUND` picture and its `SMACKER` animation are stage objects**
    and count as non-button objects. Screens with a script `BACKGROUND` (classroom, Game Hall, Media
    Center, login, User Manager) are fully covered by it, so on them "no object" happens only off the
    background picture. Then, in this order:
    1. *Full-screen feature screens only* — a `FEATURE` is active and the feature's script is **not**
       `SIZE PARTSCREEN` (lesson, practice, speed test, VCR, Lesson Designer, Keys & Fingers, credits,
       all games): if the object is **not a menu part** (menu bar, title bar, a sub-menu title, a
       title-bar button), or there is no object, the hovered object gets "leave" — **even if it is the
       pressed menu part, so a click-opened sub-menu closes here** — and nothing is hovered; stop. (On
       these screens screen buttons outside the menu are never offered the hover by the shell.) This
       step does not apply to the classroom (`Main` is PARTSCREEN), login, User Manager (PARTSCREEN), the
       Game Hall or the Media Center (no feature).
    2. No object → the hovered object gets "leave" **unless it is the pressed menu part**; nothing is
       hovered afterwards.
    3. The script background, the screen's `SMACKER`, or the title-bar sprite → **nothing changes**.
    4. A button-type object (screen button, menu title, popup-carrying button) → it is offered the
       hover; if it **accepts** (enabled and the pixel under the pointer is not transparent), the
       previously hovered object gets "leave" **unless it is the pressed menu part** (or the same
       object), and the new one becomes hovered. If it does not accept, nothing changes.
    5. Any other sprite (e.g. the classroom whiteboard pieces) → nothing changes.
  - **Press (left button down):** if there is a pressed menu part and it is **not** the hovered object,
    it gets "leave" (its open sub-menu closes now) and is forgotten. A press on a button-type object
    first forgets the pressed menu part in any case; if that object accepts the press and is a menu
    part, it becomes the new pressed menu part. A press on no object / the background keeps the pressed
    menu part when it is the hovered object.
  - **Release over no object / the background:** the hovered object gets "released outside"; if that is
    a sub-menu title with its sub-menu open, the sub-menu closes.
  - **Consequences (normative):** opening a sub-menu by pressing its title makes that title the pressed
    menu part *and* the hovered object. On every screen where step 1 does not apply, **no pointer movement
    closes a click-opened sub-menu**: not leaving it for "no object", not moving over the background or
    the whiteboard, **not a screen button taking the hover, and not another menu title taking the
    hover** (that title just shows frame 1; the open sub-menu keeps its items and its last highlighted
    item). It closes only by: choosing an item; a press anywhere once the hover has moved to another
    object (it closes at that press — e.g. pressing another title closes the first sub-menu and opens
    the other); a press-and-release on the background/no object while its title is still the hovered
    object (closes at the release); the keyboard. **[confirmed at runtime: classroom, Progress opened by
    a click; pointer moved to the upper wall (450,60), the whiteboard button (250,200) and the GAMES
    door (600,300) — the door took the hover (frame 1 + its popup) and the sub-menu stayed open in all
    three cases]**. On the full-screen feature screens of step 1 moving off the menu closes it at once.
    The same rules mean a hotspot's frame 1 / popup can persist while the pointer rests on a non-button
    sprite.
- Disabled sub-menus/items show frame 3 and ignore input.
- Keyboard (screens only): ←/→ select the previous/next enabled sub-menu (wrapping; the first
  press selects the first enabled one); ↓/↑ open the selected sub-menu and move the item
  highlight (↑ = visually up, wrapping); Enter activates.

### 8.5 Control-panel buttons (`CONTROLS … BUTTON`) [C]
Real child windows sized to the bitmap width × (height/4). Bitmap id = control id (any
container). Frame: disabled → 3, pressed → 2, focused/hovered → 1, else 0. Drawn transparently
(key index 0, §4) over the background. Only non-transparent pixels are clickable. Pointer movement over the
visible part notifies the active feature (hover with control id). Clicks are delivered to the
active feature as "control id clicked"; the feature may answer with a script name to navigate
to. Radio buttons (and the tab buttons of the wizard windows, which are radio buttons) are analogous
but use **5-frame** strips (height ÷ 5): disabled → 3; checked + focused → 4; checked → 2; focused → 1;
else 0 **[C]** (05 §5.3).
- **Hit test detail [C; confirmed at runtime]:** the test always uses the pixel of **frame 0** (the
  normal frame) at the pointer's button-relative position, whatever frame is currently drawn; index 0
  = transparent. Over a transparent pixel the button reports "nowhere": the press, release and hover
  are **swallowed** — neither the button nor the window behind it reacts (no click, no frame change,
  no hover/focus, no help text). This applies to every program push button (control panels, the
  speed-test panel buttons of `08 §5.9`, Mavis-box buttons, dialog buttons). Runtime: a click on the
  top-left (transparent) corner pixel of the speed-test CUSTOM button was ignored.
- **Keyboard activation [C; confirmed at runtime]:** these push buttons are standard system push
  buttons (owner-drawn) without keyboard overrides, so the button that holds the keyboard focus
  (frame 1) is activated by **Space** exactly like a click: Space down shows the pressed frame 2,
  Space up delivers "control id clicked". Runtime: on the lesson screen with Start 12031 focused,
  Space pressed Start (after a placement result: advanced to the chapter-1 INTRO description).
  Enter acting on a focused/default push button follows standard dialog-navigation rules
  **[inferred]** (see `08 §5.2`, END LESSON: Enter does not press Start when the focus is elsewhere).
- **Hover gives keyboard focus [C; confirmed at runtime]:** on feature screens (lesson screen, login,
  and the other control-panel screens) the hover notification for an enabled push button moves the
  keyboard focus to it (push buttons only — not radios/tabs). Frame 1 therefore means "has focus": it **stays after the pointer leaves**
  (onto the background, a list, …) until focus moves elsewhere (another button hovered, Tab, a click
  into a list/edit, or the feature setting focus, e.g. the lesson screen focusing Start 12031 —
  which is why Start is normally seen in frame 1 while idle). Disabled controls receive no hover.
  When an edit field or list holds the focus, no push button is in frame 1 (e.g. the registration
  wizard's frame buttons are all frame 0 while the name or goal edit has focus).
- **Hover after a window opens / closes [C; confirmed at runtime]:** all hover reactions (frame 1,
  keyboard focus of §8.5, hover help texts, rollover popups) are driven by pointer-movement messages
  only; there is no timer polling. But the original relies on the Windows rule that when a window
  appears, disappears or moves under a **stationary** pointer, the system sends a synthetic
  pointer-move message to the window now under the pointer. Effect: when a dialog, wizard page, message
  box or screen opens with the pointer resting on one of its controls, that control reacts at once
  (e.g. Progress PRINT, Settings USE DEFAULTS with its help text, wizard NEXT were seen in frame 1 with
  their help immediately). A reimplementation must re-run hover hit-testing with the current pointer
  position whenever a window/box/screen is opened or closed (or a screen is rebuilt), exactly as if the
  pointer had moved by 0 px.
- Only the program's own controls (push/radio buttons, custom lists, custom statics and custom
  edits) report hover to their parent. **Plain system edit controls do not** (e.g. the Custom Lesson
  wizard's title edit, `05 §6.6`): the pointer over them neither shows a help text nor blanks it
  [C].

### 8.6 List boxes, text and edit fields [C]
- `LISTBOX`: owner-drawn list with a custom vertical scroll bar made of 4-frame strips:
  up arrow = *base*, down arrow = *base*+1, thumb = *base*+3, track = the bitmap whose id equals
  the **list's own control id**. *base* = 12145 when the current screen is named `VCR`, else 20.
  On setup the list's height is forced to `2 × arrowFrameHeight + trackFrameHeight`
  (e.g. login list 1293 → 19+64+19 = 102 px; designer 1175 → 184; practice 12143 → 130;
  VCR 12147 → 179). Item height = font height + external leading. Text and selection colours are
  set by the owning feature **[I]**. Notifications (selection change, double click) go to the
  feature.
- **Scroll-bar placement [C; confirmed at runtime]:** the bar lives in a 27-px-wide non-client strip
  at the list's right edge: the parts are drawn 24 px wide at list-relative x = listWidth − 27 …
  listWidth − 4, starting at the list's top (up arrow at the top, down arrow at the bottom, track
  between, thumb on the track); the last 3 columns (listWidth − 3 … listWidth − 1) are not painted
  by the list and show whatever is behind it. The list's item area is therefore listWidth − 27 wide
  (the selection bar ends at list x + listWidth − 28) and 6 px shorter than the list (non-client
  bottom strip). Login list 1293 at x 191, width 257: bar x 421…444, selection bar x 191…420.
  The item area height is exactly **list height − 6** and is **not** rounded to a whole number of
  rows: a partially visible last row is drawn clipped at the item-area bottom (Practice 12143: 130 →
  124 px, white y 107..230 with the frame stripe from y 231; designer 1175: 184 → 178 px; wizard list
  1192 shows 4 full rows plus the top 3 pixel rows of the 5th) **[C; confirmed at runtime]**.
- **Scroll-bar frames [C; confirmed at runtime]:** all four parts use the same frame at once:
  frame 1 while the list has keyboard focus (e.g. after clicking a row), frame 3 when the list is
  disabled, else frame 0. Transparency key index 0 (§4). In the shipped strips (part base 20 /
  12145) frame 0 is the orange look and frame 1 the grey-brown look, so a focused list shows a
  **grey** bar.
- **What gives the list focus, and the repaint [C]:** the only input is "is this list the window
  with keyboard focus". A left-button press on the list's item area **or** on any part of its scroll
  bar moves the keyboard focus to the list (standard list behaviour for the item area; the bar's
  press handler sets focus explicitly if the list does not have it). On gaining focus the list
  immediately redraws all four bar parts in frame 1; on losing focus it redraws them in frame 0;
  every other bar repaint (scrolling, range change) re-evaluates the same rule. While an arrow is
  held down, that arrow alone shows frame 2. Taking the focus away from the previously focused
  push button makes that button repaint in frame 0 (§8.5) — so after clicking a row on the
  Practice screen, OPEN 12140 (which had focus from hovering) shows frame 0 and the bar turns grey
  **[C; confirmed at runtime]**. There is no separate "default button" look: a push button's frame
  depends only on disabled (3) / pressed (2) / has keyboard focus (1) / else (0).
- `TEXT`: a static picture/text area controlled by the feature. `EDIT`: a custom edit field.
- Fonts/colours of these controls are the feature's business (`04`, `05`, `08`).

### 8.7 Ids that are special by name [C]
`IDC_MAVIS_BUTTON` (z 110), `IDC_SPACE_GAME` (may be disabled; skipped by Tab when so),
`IDC_WHITEBOARD`/`IDC_WBOARD_LOGO` (help text), names used by §8.2 click sounds and §9.2 help.

---

## 9. Help, "Mavis says" and modal dialogs

### 9.1 Graphic dialogs (common behaviour) [C]
Modal dialogs whose background is a bitmap from `mavis.res`: the dialog is sized to the bitmap,
captioned "Mavis Beacon Teaches Typing", centred on the 640×480 client area: top-left =
(320 − floor(w/2), 240 − floor(h/2)) in client coordinates, e.g. 415×265 → (113,108), 411×282 →
(115,99) **[confirmed at runtime]**; texts use font slot 2; buttons
are four-frame bitmap buttons (§8.5) with standard ids: **OK = 1, Cancel = 2, Yes = 6, No = 7**
(bitmaps `ctrl.res` 1, 2, 6, 7). Pending key presses are discarded when a dialog opens. When it
closes the main window is fully redrawn and the voice channel is stopped (500 ms fade) on cancel.

### 9.2 Help dialog [C]
- Background = the screen's help board (`HELP` second argument, default 13107).
- Text = a STRINGTABLE string (or a direct string). Layout: on the generic board 13107 the text
  occupies (67,59)–(340,163) and the 66×22 OK button is centred in (8,209)–(407,258); on any
  other board the text is (67,53)–(349,125) and OK is centred in (9,215)–(247,260).
- Exe DIALOG template 135 can be used for reference (OK id 1, text id 1273).
- Help text sources:
  - screen help: the `HELP` string id; 0 → STRINGTABLE 63530;
  - screen buttons: by name — IDC_MEDIA_CTR 51201, IDC_WHITEBOARD 63711, IDC_WBOARD_LOGO 63712,
    IDC_MINIMIZE 63708, IDC_SHUT_DOWN 63710, IDC_ERGONOMICS 63673, IDC_MAVIS_BUTTON 51204,
    IDC_LESSON_AREA 51202, IDC_FUN_AND_GAMES 51203, IDC_VCR 51401, IDC_LES_DESIGN 51402,
    IDC_PRACTICE 51404, IDC_GLOBE 51405, IDC_SUB_GAME 51905, IDC_SPACE_GAME 51901,
    IDC_CHAMELEON_GAME 51904, IDC_RACE_GAME 51902, IDC_SUPERMARKET_GAME 51903, IDC_FLY_GAME 51908,
    IDC_PENGUIN_GAME 51906, IDC_CRTRLAB_GAME 51907 (decimal STRINGTABLE ids);
  - menu titles, menu items, control-panel controls: map numeric id → string id with the table
    in §12.3 (ids not in the table map to themselves).
- After the help dialog closes, help mode (§9.3) ends.

### 9.3 Context help and help mode [C]
- **Right-click** (on button *release*): first offered to the active feature; otherwise:
  on a menu object in the bar area (y ≥ 461) → help for that menu entry's numeric id; on a screen
  button → that button's help; on empty background (or objects with z < 31) → the screen help.
- **Help mode** ("Quick Help" menu item, the F1 key, or the context-help command): toggles a mode
  in which the cursor is the standard "arrow with question mark" and the next left click on a
  hotspot shows its help instead of acting (screen buttons and menu entries; a click on a control
  shows the control's help; a click on nothing shows the screen help). Leaving help mode restores
  the arrow cursor. Toggles closer than 60 ms apart are ignored.

### 9.4 "Mavis says" message boxes [C]
Every application message box (OK, OK/Cancel, Yes/No/Cancel, Yes/No) is shown as a graphic
dialog whose background is the current screen's `MAVSAYSBKG` board (default 13100), provided that
bitmap exists; other box types fall back to the system message box. Message text = the message.
"Current board" = the Mavis-board value kept by the script loader (§5.3, including the "layered"
flag rule for EXTENSION scripts), read when the box opens; the games' pause and end boxes use the
same value (06p1 §1.5) **[C; confirmed at runtime]**.
Layout (default board 13100 vs. Mavis boards 13102–13114 which show Mavis at the right):
| Area | Board 13100 | Mavis boards |
|---|---|---|
| text | (67,59)–(340,163) | (65,48)–(348,129) |
| button row A (bottom) | (9,209)–(407,258) | (9,215)–(253,260) |
| button row B | (9,170)–(408,205) | (9,166)–(253,211) |
| button row C | (9,170)–(408,205) | (9,133)–(253,166) |
Buttons are vertically centred in their row: top = row top + floor((rowHeight − buttonHeight)/2)
(integer division; e.g. row C on a Mavis board is 33 px high, a 22-px button gets +5) **[C; confirmed at
runtime]**. One button: centred in A. Two buttons: if they fit
side by side in A with ≥10 px between them, place them with three equal gaps (gap =
(rowW − w1 − w2)/3); otherwise button 1 centred in B and button 2 centred in A. Three buttons: if
row A width ≥ w1 + 2·w2 + 20, place all three in A with four equal gaps; otherwise, if
w2 + 10 + w3 fits in row B, buttons 1 and 2 share row B (three-gap rule) and button 3 is centred
in A; else 1 → C, 2 → B, 3 → A, each centred. On board 13100 rows B and C coincide, so that last
case would overlap; it cannot occur with the standard buttons (Yes 74 + No 74 + Cancel 90 px always
fit row A), so no special handling is needed **[C]**. Yes/No boxes use DIALOG 209 layout (Yes/No buttons,
text id 2074) and **always board 13100**, even on screens with their own `MAVSAYSBKG` (e.g. the
designer's 13113): unlike the other three box types it does not take the screen board **[C; confirmed at
runtime]**.
- **Yes/No box geometry [C: confirmed in code; confirmed at runtime]** — it does **not** use the
  table above nor the "three equal gaps" rule. Its own fixed rectangles (box-relative, board 13100):
  button row R = (7,207)–(407,257) (W = 400, H = 50), text rectangle (72,56)–(339,157). With
  third = W div 3 = 133: Yes (74×22) is centred horizontally on x = R.left + third = 140 and No (74×22)
  on x = R.left + 2·third = 273, i.e. left = centre − (buttonWidth div 2): **Yes at (103,221), No at
  (236,221)**; top = R.top + (H − 22) div 2 = 221. Text layout inside its rectangle as in the text-layout
  bullet below. Runtime check (board at client (113,108)): Yes ink x 217..288, No ink x 349..422.
- **Text layout [C: template style "centred + vertically centred"; confirmed at runtime]:** font slot 2
  (line pitch 14 px, 07 §4.5), black, transparent background; word-wrap to the text rectangle's width,
  centre **each line** horizontally, centre the **block** vertically in the text rectangle (e.g. a
  3-line message in a Mavis-board box at client (180,155)–(463,236) has line tops 176/190/204).
- **Behind the box [confirmed at runtime]:** the box is modal over whatever was showing; the
  underlying window stays fully visible and unchanged (e.g. the registration wizard behind the
  USE DEFAULTS box; the typing or key-guide window, with its text, behind the lesson pause box).
  Nothing is hidden or blanked while the box is open.
  The box itself does not repaint the window underneath: whatever is on screen when it opens stays
  there. Where the typing games open their end box in the same step as the event that ended the
  game, or straight after a modal movie, the screen therefore still shows the last drawn game frame
  or the movie's last frame (06p1 §1.5) **[C; confirmed at runtime]**.
- **Initial focus [C: confirmed in code; confirmed at runtime]:** the Mavis-says choice boxes
  (08 §5.8) create their buttons in a fixed **creation order** that differs from the layout order, no
  code moves the focus, and the system focuses the first-created (first tab-stop) button. Creation
  order per style: 0 Replay, End Game → **Replay**; 1 (game pause) Start Over, End Game, Resume →
  **Start Over**; 2/3/4 (lesson / speed-test / practice pause) Resume, Start Over, End … →
  **Resume**; 5 Start Over, End Practice → **Start Over**; 6 Cancel, Pass Me, Re-Evaluate and 7
  Cancel, Pass Me → **Cancel**; 8 Enter Classroom, Continue → **Enter Classroom**. So every game
  pause box (all eight games, including Far Off Adventures) opens with START OVER in frame 1 and
  RESUME in frame 0, while the lesson, speed-test and practice pause boxes open with RESUME focused
  (seen at runtime for all of these). The Tab order follows the same creation order. The quit dialog
  → No (08 §7).
  **Yes/No boxes** (DIALOG 209; e.g. the designer's DELETE confirmation STR 7513 and the designer ASK box
  of `05 §6.4`) → **No** [C; confirmed at runtime for DELETE]: the template lists No before Yes and the
  box lets the system focus the first tab-stop control; no code moves the focus. A push button under a
  resting pointer then takes the focus through the hover rule (§8.5, "hover after a window opens") —
  this explains why the ASK box was seen with **Yes** focused at runtime (the pointer rested where Yes
  appeared) **[I]**. Without a pointer over a button: No. Only one button of a box can have the focus:
  when the hovered Yes takes it, No repaints in frame 0 (never both in frame 1).
- **Focus around modal boxes and dialogs [confirmed at runtime; mechanism I]:** opening any modal box or
  dialog moves the keyboard focus into it, so the control-panel button that opened it (e.g. the
  designer's DELETE, the registration USE DEFAULTS) repaints in **frame 0** while the box is open, and
  so does a menu title. When the box/dialog closes the focus does **not** return to that button: it
  stays in frame 0 (designer CREATE after the wizard's CANCEL, DELETE after the confirmation's NO).
  Afterwards only the usual rules apply: the hover re-evaluation of §8.5 (a button under the resting
  pointer takes the focus) or an explicit focus set by the feature (e.g. the lesson screen's pause box
  hands the focus to the typing window when it closes — even after END LESSON, when that window is
  hidden, so Start 12031 stays in frame 0, `08 §5.2`).


### 9.5 About dialog [C]
Graphic dialog (§9.1) on board `mavis.res` 3023 (335×313; the title art and copyright line are
part of the bitmap — no text is drawn). Single OK button (id 1, bitmap `ctrl.res` 1) placed at
(135,283), 74×22. OK or Esc closes it. (Exe DIALOG 201 for reference.)

### 9.6 Video-viewer disclaimer dialog [C]
*Not* a graphic dialog: a standard Windows-style dialog (exe DIALOG 11510, caption "Please Read
This Important Information", 241×110 dialog units), centred on the screen, with a centred static
text = STRINGTABLE 65 and two ordinary push buttons OK (id 1, default) and Cancel (id 2).
**Template [C, read from the exe]:** style popup + caption + system menu + modal frame + "set font";
font **MS Sans Serif, 10 pt**; controls (dialog units x,y,w,h): OK 50,92,50,14 (default push
button, tab stop); Cancel 145,92,50,14; static 1002 at 14,5,213,80 with **centred** text (`SS_CENTER`;
every line centred, top-aligned).
**Dialog-unit rule (Windows):** the base units of a dialog with its own font are measured from that
font: baseX = (width in pixels of the 52-character string `A…Za…z` ÷ 26, integer division, + 1) ÷ 2
(integer division), baseY = the font's character-cell height (text-metric height). Then
px = dlu × baseX ÷ 4 horizontally and px = dlu × baseY ÷ 8 vertically (multiply first, rounded).
**MS Sans Serif 10 pt at 96 dpi** (the original's 640×480 display): 10 pt = 13 px em → the bitmap
face with cell height **16 px** (ascent 13, internal leading 3, average char width 7); the `A…Za…z`
string is **405 px** wide → baseX = (405 div 26 + 1) div 2 = (15 + 1) div 2 = **8**, baseY = **16**.
(Cross-check: the same font file's 8-pt face gives 323 px → 6×13, the well-known MS Sans Serif 8
base units.) **[I: metrics taken from a metric-compatible copy of the MS Sans Serif bitmap font,
whose 8-pt face reproduces the Windows 98 values exactly]**
Resulting pixel geometry: client area **482 × 220** px; OK at client (100,184) and Cancel at
(290,184), each **100 × 28** px; static at (28,10), 426 × 160 px; text line pitch 16 px. Outer window =
client + modal-frame borders (3 px each side with the classic metrics) + caption bar (19 px with the
classic metrics) ≈ **488 × 245** px **[I: system metrics]**. The Wine run of the original measured
exactly this client (482 × 220), button rectangles 100 × 28 at (100,184)/(290,184) and a 16-px line
pitch — consistent with the rule, i.e. not a Wine artefact **[confirmed at runtime]**; Wine drew no
caption bar (W?). Body colour: system button-face colour (Wine showed 245,245,245; classic Windows
192,192,192 — W?). OK → accepted for the rest of the session (later `Disclaimer` actions go straight to
`mvVCR.fsc`); Cancel → nothing happens.
---

## 10. Input handling, timing, idle

### 10.1 Mouse [C]
- Move: hover handling (§8.2/8.3), title-bar drag.
- Left press: stop voice (500 ms fade), feature first, then press handling (menus, buttons,
  title bar). In full-screen features only menu objects are handled by the shell.
- Left release: click handling (§8.2, §6.2) unless help mode (§9.3).
- Right press: feature only. Right release: context help (§9.3).

### 10.2 Keyboard [C]
- **Enter**: activates the currently highlighted/focused screen button or menu entry (simulates
  press + release at its centre; this path does not record back-history).
- **Tab**: moves the highlight to the next `YES_HIGHLIGHT` screen button (wrapping, skipping
  specially-disabled ones); if the screen has none, focus goes to the first child control.
  (While a feature has set the "typing" mode, Tab key-downs are swallowed globally.)
- **Esc**: asks the active feature to pause and restores a visible arrow cursor.
- **Arrow keys**: menu navigation (§8.4) on screens.
- **F1**: help mode toggle **[I: standard accelerator]**.
- Other keys go to the active feature.
- System screen-saver activation is suppressed while a feature requests it (e.g. lessons) **[I]**.

### 10.3 Idle loop and timers [C]
- The application runs an idle hook continuously whenever no input is pending. Each idle pass:
  feature idle processing; check whether a transition has finished (→ navigate to its RESULT);
  execute a pending deferred navigation (§6.4).
- Timers: tip timer 500 ms (§8.3); each feature may start its own frame timer at its first draw
  with a feature-specific interval (04, 06p1, 06p2, 08); credits use 20 ms. There is no global shell
  frame rate — the shell redraws on events.
- Application deactivation: the active feature is paused and audio is paused; on reactivation
  audio resumes and the screen is redrawn (the feature stays paused until the user resumes).

---

## 11. Shell resource map

### 11.1 Bitmaps
| Container / id | Size | Role |
|---|---|---|
| mavis 11022 | 640×480 | classroom background (SCREEN MAIN) |
| mavis 11023 | 640×480 | game hall background |
| mavis 11005 | 640×480 | media center background |
| mavis 11024 | 640×480 | login background |
| mavis 11025 | 640×480 | user manager background |
| mavis 3160 | 640×20 | menu bar |
| mavis 12159 | 640×20 | title bar |
| mavis 13107 | 415×265 | generic help board (default HELP bitmap) |
| mavis 13100 | 415×265 | default "Mavis says" board |
| mavis 13103 / 13104 / 13105 / 13106 / 13109 | 411×266 | help boards: login & user manager / media center / classroom / lesson, keys & fingers, practice, speed test / game hall |
| mavis 13102 / 13110 / 13111 / 13112 / 13113 / 13114 | 411×266 | "Mavis says" boards: classroom / lesson, practice, speed test / media center / login / lesson designer / game hall |
| mavis 13101, 13108 | — | unused by scripts |
| ctrl 1151, 12015, 12016, 1152, 12163 | see scripts | classroom: Fun & Games door, lesson area (laptop), media center door, Mavis, whiteboard |
| ctrl 1290, 1291, 12153 | 4×20 high | classroom rollovers |
| ctrl 1225, 1221, 1219, 1222, 1223, 1220, 1218, 12011 | | game hall doors: creature lab, fly, supermarket, race, chameleon, space, sub, penguin |
| ctrl 1294–1301 | 128×80 | game hall rollovers |
| ctrl 12171, 12007, 12008, 12009, 12010 | | media center: ergonomics, practice, video viewer, lesson designer, globe |
| ctrl 12154–12157, 12175 | | media center rollovers |
| ctrl 12017, 12158, 12024, 9, 1277, 1001 | 100×80 | menu titles: Go To, Progress, Settings, Help, Pause, Exit |
| ctrl 12018, 12161, 12021, 12020, 1359, 1360, 1361, 12025, 1153, 12027, 1362, 1033, 12030 | 100×80 | menu items (classroom, speed test, games, media center, summary, key proficiency, over time, typing/audio/user settings, quick help, about, finger positions) |
| ctrl 1057, 1154 | 13×52 | minimize / close boxes |
| ctrl 1, 2, 6, 7 | 66/90/74/74 × 88 | OK / Cancel / Yes / No dialog buttons |
| ctrl 20, 21, 23 | 24×76, 24×76, 24×52 | list scroll up / down / thumb (standard) |
| ctrl 12145, 12146, 12148 | 24×76, 24×76, 24×52 | list scroll up / down / thumb (VCR) |
| ctrl 1293, 1175, 12143, 12147 | 24×256 / 584 / 368 / 564 | list tracks for the login, designer, practice, VCR lists |
| ctrl 22 | 24×132 | generic track, not referenced by the shell |
| ctrl (control panels) | | ids as in the CONTROLS lines of §12 |

### 11.2 Sounds (`sound.res`)
| Id / name | Use |
|---|---|
| 3600 | default button click |
| 3601 | button highlight (hover enter) |
| 3602 | menu opens (also used by the ergonomics dialog, 07 §1.3) |
| 3604, 3605, 3606, 3607, 3608, 3609, 3700, 3701, 3702 | named clicks (§8.2) |
| 3311–3321 and named `tohlp … mehelp, hair` | PlayWave (§7.3) |
| tip clips by name: `Roghw01, Rolsw01, Romcw01, roclw01, foa01, rogsw01, rodw01, rocw01, rospw01, rosuw01, ropgw01, mce, Roprw01, mcv, mcld, mcws` | TIP lines |

### 11.3 STRINGTABLE ids used by the shell
36 window title; 57344 app title; 66 INI section name; 6006 INI file name; 5160; 7517–7527 and 7530–7533
container file names; 7528/7529 file error messages; 7534–7548 script names used by features (`mvLesson, mvVCR, mvCredit,
mvLogin, mvSpace, mvFly, mvDesign, mvGmHl, mvPeng, mvCreLab, mvToCls, mvGroc, mvCham, mvRace,
mvSub .fsc`); 7552–7554; 41219 cannot continue; 41220 256 colours; 41222 voice-over
failed; 63530 default help; 63569 `MenuRollupTime`; 9, 10, 11, 13, 14 browser; help text ids
listed in §9.2 and §12.3.

---

## 12. Reference data

### 12.1 Shipped scripts (object name → type, name, purpose)
MVLOGO T INTRO · MVTITLE T TITLE · MVLOGIN S LOGIN · MVLOGCTL E LOGIN(Login, part) ·
MVUSRMAN S USRMAN · MVUSRCTL E USRMAN(UsrMan, part) · MVTOCLS T TOCLASS · MVCLSRM S MAIN ·
MVINTRO E INTRO(Main, part) · MVMNMEN M MAINMENU · MVGMMEN M GAMEMENU · MVGMHL S GAMEHALL ·
MVMEDCTR S MEDIACENTER · MVLESSON S LESSON · MVLESCTL E LESSON(LapTop, full) ·
MVDESIGN S LESSONDESIGNER · MVDESCTL E LESSONDESIGNER(LessonDesigner, full) ·
MVPRACTI S PRACTICEAREA · MVPRACTL E PRACTICEAREA(PracticeArea, full) · MVVCR S VCR ·
MVVCRCTL E VCR(VCR, full) · MVSPEEDTST S SPEEDTESTAREA · MVSPEEDTSTCTL E SPEEDTESTAREA(full) ·
MVFINPOS E KEYPOSITIONS(full) · MVEXIT E EXIT(ExitMavis, part) · MVCREDIT E CREDITS(full) ·
MVCHAM, MVGROC, MVPENG, MVCRELAB, MVFLY, MVRACE, MVSPACE, MVSUB E games (full, game menu).
(S = SCREEN, T = TRANSITION, E = EXTENSION, M = MENU.) The scripts themselves are loaded from the
original `scripts.res` at runtime.

### 12.2 Control-panel ids and the feature commands they represent
(The action words in the scripts are documentation; features react to the ids.)
- Lesson (LapTop): 1178 history, 1020 custom lesson, 1019 previous lesson (◄), 12031 start
  lesson, 1164 start over, 1165 skip lesson (►), 1161 repeat audio, 12149/12150 next/previous
  lesson rollover labels (hidden), 12172/12173/12174 beginner/intermediate/advanced level
  indicators (hidden).
- Lesson designer: list 1175, texts 1174, 1176; 12000 create, 12001 start, 12002 edit (modify),
  12003 import, 12004 export, 12005 delete, 12006 undelete.
- Login: text 1007, list 1293, 12129 enter classroom, 12511 exit (→ credits), 12164 user manager.
- User manager: text 1007, list 1293, 12165 import, 12166 export, 12162 remove student,
  2202 close (→ login).
- Practice area: list 12143, text 12144, 12140 open, 12142 import content, 12141 all categories.
- Video viewer: list 12147, 12012 play, 12013 pause, 12014 stop.

### 12.3 Numeric id → help string id (decimal; unlisted ids map to themselves)
9→52806, 1001→52805, 1019→51305, 1020→51301, 1161→51302, 1164→63705, 1165→51306,
1175→51601, 1176→51600, 1178→51304, 1277→52801, 1293→51100, 5006→52803, 5010→52804,
12000→51604, 12001→51605, 12002→51606, 12003→51607, 12004→51608, 12005→51609, 12006→51610,
12012→51504, 12017→52802, 12024→52803, 12031→51303, 12129→51100, 12143→51701, 12147→51501,
12158→52804, 12162→51100, 12164→51100, 12172→63702, 12173→63702, 12174→63702, 12176→63745,
12178→63747, 12179→63749, 12511→51100, 63755→63757. **[C]**
Ids 5006 and 5010 are in the original table but no shipped script or dialog uses them (presumably
retired Settings/Progress bar ids **[I]**); keep them for completeness.

### 12.4 Open questions
- Whether the reimplementation should "fix" the dead voice-overs (§5.3) — default: replicate
  (silent).
- Exact list-box item colours and fonts (set by features) **[U]**.
- Behaviour of `TrySpeedTest` in the game menu (no-op in the original) **[I]**.
