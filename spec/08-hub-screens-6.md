# 08 — Hub Screens: Classroom, Media Center, Keys & Fingers, Lesson-Screen Chrome, Login/Quit Visuals

Scope: the behaviour of the feature modules that sit on the hub screens, beyond what the screen
scripts declare, plus the visual chrome of the lesson (Laptop) screen and the login/quit dialogs.
Cross-references: shell, scripts, widgets, message boxes, help — `03`; lesson engine, scoring,
feedback text and spoken reactions — `04`; users/registration/settings/custom lessons — `05`;
games — `06p1`/`06p2`; sound ids, voice rules, "once per session" keys, tours (generic) — `07`.

Fact marks: **[confirmed]**, **[inferred]**, **[unknown]**. Coordinates are 640×480 screen
pixels unless stated "dialog-relative". **show / hide / highlight / disable / enable** `X` are the
feature→shell operations on the named button or menu entry `X` (`03 §7.2`; *enable* also returns a
highlighted element to its normal frame). All bitmaps are
`mavis.res` unless stated `ctrl.res`.

---------------------------------------------------------------------------------------------------

## 1. Common conventions used below

- **Voice gate.** Every voice line below plays only if the user's "Mavis voice" option is on
  (`05 §3.3` S13; `07 §2.3`); playback is on the voice channel (`07`). **[confirmed]**
- **Once-per-session keys.** A set of string keys (`07 §2.5`). **The set is cleared every time
  the Login screen is entered**, so after signing in as another user (or returning to Login) all
  intros/tours play again; otherwise it lives for the whole run (it is not saved). **[confirmed]**
  Complete list of keys used by the program **[confirmed]**: `ClassIntro`, `ClassRentry`,
  `MediaIntro`, `MediaRentry`, `LessonIntro`, `LessonReentry`, `FingerPosition`, `GameHall`,
  `PreviousLesson`, `CustomSelectDlg`, `CustomSpeedTest`, `CustomWizard`, `CustLessIntro`,
  `CustLessRentry`, `SettingsWizard`, `ProgressIntro`, `UserManIntro`, `VcrIntro`, `STIntro`,
  `STReentry`, `STCustomIntro`, `STCustomReentry`. Keys are matched exactly (case-sensitive).
- **Tour tick rates differ per screen** **[confirmed]**: classroom 500 ms (§2.2), Media Center
  100 ms (§3), lesson screen 200 ms (§5.3). A tour step only advances on a tick, so a step can
  run up to one tick longer than its listed duration.
- **Left mouse press** anywhere on a feature screen is first offered to the active feature (used
  below to abort tours), then the shell fades the voice (500 ms) — `03 §10.1`. **[confirmed]**
- **Deactivation** of a feature (application loses focus or a modal opens over it) is treated like
  an abort for the classroom and media-center tours. **[confirmed]**
- **Graphic dialogs** (`03 §9.1`): background bitmap defines the size, centred, buttons are
  4-frame bitmap buttons whose bitmap id = control id in `ctrl.res`; frame height = bitmap
  height ÷ 4. Dialog-relative coordinates below are client coordinates of that bitmap.

---------------------------------------------------------------------------------------------------

## 2. Classroom (screen `MAIN`, feature `Main`)

The screen itself (background 11022, menu, the four hotspots, the whiteboard button) comes from
the script (`03`). The feature adds: entry voice, a "guided highlight" tour, and the live
whiteboard text. There is **no Mavis animation** in the classroom: Mavis is the 4-frame script
button `IDC_MAVIS_BUTTON` (`ctrl.res` 1152, 128×173 frames, normal/hover/pressed/disabled) whose
action is `PlayWave` (`03 §7.3`). No FLC/Smacker is played by this feature. **[confirmed]**

### 2.1 Entry **[confirmed]**
1. enable `IDC_SETTNGS`.
2. If voice is on:
   - key `ClassIntro` not yet set → play Sound.res **3272** (≈18.3 s), set the key immediately,
     start the **tour** (§2.2);
   - else key `ClassRentry` not yet set → play **3266**, set the key.
3. Start a repeating **1500 ms whiteboard refresh** timer (§2.3).

### 2.2 Classroom tour (highlights synchronised with 3272) **[confirmed]**
*Highlight* makes a hotspot look exactly as it does under the mouse pointer: frame 1 (hover art)
**and** its POPUP label are shown. *Enable* returns it to frame 0 and hides the label
**[confirmed at runtime]** (seen in the classroom and Media Center tours; no hover sound or TIP clip).
A 500 ms repeating timer; t = ms since the intro voice started. On each tick (first matching row):

| Condition | Action |
|---|---|
| voice option now off | stop timer (highlights are left as they are) |
| t > 15000 | enable `IDC_MEDIA_CTR`; stop |
| t > 12000 | highlight `IDC_MEDIA_CTR`; enable `IDC_FUN_AND_GAMES` |
| t > 8500 | highlight `IDC_FUN_AND_GAMES`; enable `IDC_LESSON_AREA` |
| t > 5000 | highlight `IDC_LESSON_AREA` |

So the Lesson Area glows 5–8.5 s, Fun & Games 8.5–12 s, Media Center 12–15 s.
**Abort** (left press anywhere, or deactivation): stop the timer, fade voice 500 ms, enable
`IDC_MEDIA_CTR`, `IDC_FUN_AND_GAMES`, `IDC_LESSON_AREA`. Clicking Mavis therefore cuts the intro
and plays a PlayWave clip instead.

### 2.3 Whiteboard text **[confirmed]**
Overlay sprites drawn above the whiteboard button (`IDC_WHITEBOARD`, `ctrl.res` 12163,
NO_HIGHLIGHT, 176×140 at (164,138), action `Progress`). The overlay is not clickable; clicks in
that area reach the button **[inferred]**.

Not drawn while the signed-in user's record state is "created with defaults" (`05 §3.2` CUser
field 8 = 2) **[confirmed in code]**. In practice that state lasts only during registration:
after registration completed via Use Defaults → Enter Classroom, the overlay showed immediately
("Test User." / Beginner / Words / "0.") **[confirmed at runtime]**. The record is saved, the user
is logged out and the just-saved file is loaded again as the sign-in step, which sets the state to 3
(`05 §5.1`) **[confirmed in code]**. The full
Next…Finish registration path was not testable under Wine. A reimplementation should simply
show the overlay for every signed-in user. Rebuilt from scratch on creation and on every 1500 ms tick
(so it reflects the latest data).

| Element | Bitmap | Position (x,y) | z |
|---|---|---|---|
| board with printed template text | 2633 (113×122) | (199,147) | 110 |
| level word: level 0 / 1 / 2 (current mode) | 2628 / 2629 / 2630 (74×13) | (200,201) | 120 |
| unit word: 10-key mode / typing | 2631 / 2632 (36×13) | (206,236) | 120 |
| user name line | glyphs | start (x0,160) | 120 |
| speed number | glyphs | start (280,252) | 120 |

Glyph font: bitmap id = **2533 + (code − 32)** for character codes 32–126 (2533…2627), 17 px
high, advance = bitmap width; palette index 0 transparent. Characters outside 32–126 are not
expected (behaviour unspecified) **[inferred]**.

Name line: text = user's full name truncated to 25 characters, then "." appended.
x0 = 163 + (179 − 6 × L) / 2 (integer division, L = length including the "."). Place glyphs left
to right. Overflow rule: if the running x after placing a glyph exceeds 337, stop; then remove
glyphs from the last placed one backwards while that glyph's (x − width) is still > 337.

Number: adjusted speed of the rolling "recent results" sum for the current mode (`05 §3.5` CStats
`recentSum[mode]` = errors, ms, keystrokes):
```
speed = ms == 0 ? 0 : floor(keystrokes * 60000 / (ms * (mode == 10-key ? 1 : 5)))
acc   = keystrokes == 0 ? 0 : (keystrokes - min(errors, keystrokes)) / keystrokes
n     = trunc(speed * acc + 0.5)
text  = decimal(n); if length > 3 keep the last 3 characters; append "."
```
Resulting board (template + overlays): "Welcome. / <Name>. / You're typing at the / <Level> level /
with an Adjusted / <Words|Keys> Per Minute / speed of <n>."

### 2.4 Lesson Area click (`TryLesson`) and the placement prompt **[confirmed]**
- Placement-pending flag (`05 §3.2` #7). Who sets it **[confirmed]**: whenever the course position
  is (re)initialised (new-user defaults before registration, and course re-initialisation for a
  typing-mode switch **[inferred for the switch case]**), the flag := 1 if the current mode's chapter is 0 and its level is 0,
  else 0. It is also changed by the prompt below, by §5.8 Re-Evaluate and by the lesson
  engine (`04 §7`).
- Flag clear → set app mode 0 *course* (`03 §7.5`), go `mvLesson.fsc`.
- Flag set → modal **placement prompt** (note: it appears on this click, not automatically on
  classroom entry):
  - background 3012 (415×265, text baked into the bitmap), template DIALOG 129;
  - buttons (dialog-relative): 1224 "Test Typing Level" at (24,175) 174×22; 1226 (bitmap reads
    "Beginner Typist", template says "Go to First Lesson") at (210,175) 174×24; Cancel (id 2,
    bitmap `ctrl.res` 2) at (315,225) 76×22;
  - on open: voice **3281** (every time, no once-key). 1224/1226 fade the voice 500 ms.
  - initial keyboard focus on 1224 "Test Typing Level" (drawn in frame 1), so Enter = test
    **[confirmed at runtime]**.
  - 1224 → keep flag (placement test runs, `04 §7`), go `mvLesson.fsc`; 1226 → clear flag, go
    `mvLesson.fsc`; Cancel → go back to the previous history entry (`03 §7.1` `TryLesson`).

---------------------------------------------------------------------------------------------------

## 3. Media Center (screen `MEDIACENTER`, feature `MediaCenter`)

Beyond the script hotspots, the feature only adds voice and a guided tour; no animation.
**[confirmed]**
- Wait cursor while initialising.
- Voice on: key `MediaIntro` not set → start the **tour**; else key `MediaRentry` not set → play
  3747 and set that key.
- Tour table (voice, highlighted hotspot, row duration ms): (3747, –, 2158), (3748,
  `IDC_ERGONOMICS`, 3062), (3749, `IDC_PRACTICE`, 3528), (3750, `IDC_VCR`, 3430), (3761,
  `IDC_LES_DESIGN`, 3390), (3762, `IDC_GLOBE`, 4128). A 100 ms timer: when the current row's
  duration has elapsed, enable its hotspot, advance, play the next voice, restart the clock,
  highlight the next hotspot. After the last row the tour ends.
- End/abort (end of table, left press, deactivation, voice turned off): stop timer, fade voice
  500 ms, set key `MediaIntro`, enable the current row's hotspot. (Unlike the classroom, the key
  is set only when the tour ends or is aborted.)
- Settings menu enabled (`03 §7.2`).

---------------------------------------------------------------------------------------------------

## 4. Keys & Fingers (extension `KEYPOSITIONS`, feature `KeysNFingers`, full screen)

A free "press any key" finger-position explorer. Reached from Help ▸ Finger Positions.
**[confirmed unless marked]**

- Background: 10-key mode → 11010; typing → 3161.
- Full-screen overlay picture (0,0)–(640,480): standard keyboard + typing → 3250; standard +
  10-key → 3251; natural keyboard + typing → 3252; natural + 10-key → 3251. (They contain the
  title "Learn your finger positions", the instruction text, the blue result box and the keyboard
  picture.)
- Key-guide text box: rect (108,173)–(535,231), i.e. top-left (108,173), size 427×58 (inside the
  blue box) **[confirmed]**; same key-guide window as INTRO lessons (`04 §6.4`) but it shows the
  key **the user pressed** (no expected text). It uses the **Keys & Fingers wording** of
  `04 §6.4` (part 1 = 9005[2] + label + exe 41258 + "," + " " + exe 16; the Laptop uses the
  lesson wording) and always font slot 0. Colours: text black, key label blue (0,0,255),
  "Try again" red, background white **[confirmed]**.
- Guide hands are always shown (independent of the Hands setting): typing, standard keyboard:
  anim 2504 at (109,315) and 2505 at (230,315); natural keyboard: 2507 at (40,315) and 2508 at
  (213,315); 10-key: 2506 at (286,336). Frame per key from the same tables as the lesson screen
  (`04 §14.2`). (Note y differs from the lesson screen: 315/336 vs 310/329.)
- Key press: in 10-key mode Enter is converted to Space first; the character is sent to the
  key-guide box and to the hands. The key-guide box itself converts Space back to Enter in 10-key
  mode, so pressing Enter (or Space) in 10-key mode is labelled **`Enter`** (9005[17]) with
  Enter's finger/hand text — never `Space`. The 10-key hand receives the Space code, which has
  the same frame as Enter (25, `04` Appendix B), so it shows the Enter pose **[confirmed]**.
- Menu state: disable `IDC_PAUSE`, enable `IDC_GOTO`, disable `IDC_SETTNGS`. (The original also
  issues enable on the names `IDC_GOBACK` and `IDC_INFO`. No shipped script defines elements with
  those names, so these operations find nothing and do nothing. A reimplementation should do
  the same: an operation on an unknown name is ignored, `03 §7.2`.) **[confirmed]**
- Voice: key `FingerPosition` not set → 3330, set key.
- Esc / pause: no dialog (immediately resumes). The user leaves via the menu bar.
- If the feature's "lesson finished" path is ever reached it navigates `mvToCls.fsc`
  (practically unreachable) **[inferred]**.
- Context help: points with y < 309 → STRINGTABLE 63670; elsewhere the screen help 63669.

---------------------------------------------------------------------------------------------------

## 5. Lesson (Laptop) screen chrome

Typing window geometry, meters, hands, scoring, feedback texts and spoken reactions: `04`
(§6, §8.5, §9). This section covers layout and UI state only.

### 5.1 Static layout **[confirmed]**
- Background **11001** (desk with left control panel and right info panel; rows 0–19 and
  460–479 left for title/menu bars).
- Keyboard strip sprite at (0,310)–(640,463): standard keyboard + typing → 2489; natural +
  typing → 2490; 10-key (either keyboard) → 2491 (640×170 each).
- Control panel (from the `mvLesCtl` script, `w,h x,y`): Custom Lesson 1020 (23,72); Start Over
  1164 (23,118) and Repeat Audio 1161 (22,118) **share the slot**; Start Lesson 12031 (23,163);
  History 1178 (23,208); ◄ Previous 1019 (38,250) 14×16; ► Skip 1165 (52,250) 14×16; rollover
  labels 12150 "previous lesson" / 12149 "next lesson" (3,267) 113×20 (hidden); level indicators
  12172/12173/12174 at (557,234) 58×41 (hidden).
- Right panel: progress pie (574,79), countdown (561,167), level indicator (557,234); speed
  gauge (25,346) typing / (494,345) 10-key (`04 §6.3`).
- Mavis panel / typing window occupy (112,22)–(524,300) (§5.4).

### 5.1a Meter visuals **[confirmed unless marked]**
Behaviour (when shown, what value) is in `04 §6.3/§6.6`; this is the drawing.
- **Countdown** at origin (X,Y) = (561,167), all sprites z 10, `mavis.res`:
  minutes tens digit at X, minutes units at X+11, colon **2642** (5×15) at X+22, seconds tens at
  X+27, seconds units at X+38, all at y = Y. Digit d uses bitmap **2494 + d** (11×15, the same
  digits as the speed gauge). The minutes-tens digit is omitted when it is 0 (no blank sprite).
  If the minutes or seconds value would exceed 60, all digits are removed (nothing shown).
  The colon is created with the first update and stays.
- **Progress pie**: always `anim.res` **2492** (7 frames). `anim.res` 2493 (8 frames) is never
  used. Let N = frame count, T = lesson text length, c = progress counter (starts 0; +1 for each
  keystroke that advances the lesson, −1 for an accepted Backspace). Target frame
  f = floor(N·c / T); if f = N−1 while c+1 < T, use N−2 (the full pie appears only at the very
  end). On each keystroke the displayed frame moves one step towards f. Initial frame 0
  **[inferred]**.
- **Level indicators** 12172/12173/12174: NO_HIGHLIGHT 4-frame buttons; the current level's
  button is made visible and drawn with frame 0; the others are hidden. (The "state 5" in
  `04 §6.3` is the "show" command, not a frame index.)
- **Practice / Speed Test**: no on-screen stopwatch exists. A timer object is created without a
  position or digit sprites; its only visible effect is the once-per-second refresh of the
  speed counter **[inferred]**.

### 5.2 Button state rules **[confirmed at runtime; mechanism see note]**
Two kinds of change apply. **enable/disable**: the button stays visible; when disabled it is
drawn with frame 3 (greyed) and ignores input. This applies to History 1178, Custom 1020,
◄ 1019 and ► 1165. **show/hide**: the button appears or disappears. This applies to Start
12031, Start Over 1164, Repeat Audio 1161 (once typing has started, see below), the rollover
labels 12149/12150 and the level indicators. In the tables below, "shown"/"hidden" for
1178/1020/1019/1165 therefore means enabled/disabled.
The runtime observation is authoritative for the visible result (the behaviour is decided by the
original program's own logic, not by the platform). Let *diag* = placement test,
*hasHistory* = the user's **recent-lesson list** (`05 §3.1`, the list shown by the History dialog §5.6)
holds at least one lesson whose mode field equals the current typing mode — not the progress history of
`05 §3.5` **[confirmed in code; confirmed at runtime]**. Since INTRO/DRILL lessons (types 0/1) that end
normally, custom/practice/Game Hall/speed-test items (L15/type 11) and replays (F20) are never added to
that list (`04 §9.2`), a new user still has History **disabled** on the intro of course lesson 2 (lesson 1
was an INTRO lesson); it becomes enabled after the first lesson of type ≥ 2 has ended (lesson 3 in the
Beginner course). The state is evaluated whenever the §5.2 states are applied, *normal* = the current lesson record's **normalFlag**
(`04 §2` field 14: 1 for regular lessons, 0 for quizzes, extra practice and the placement lesson),
*sub0* = first lesson of the chapter, *profPending/detour* per `04 §8`.
**► 1165 is governed by *normal*, not by "is there a next lesson" [confirmed in code; confirmed at
runtime]:** on a quiz (e.g. Beginner Quiz 1, 6004, normalFlag 0) ► is disabled (frame 3) while idle,
even though ◄ is enabled and a next lesson exists. Exception: right after a lesson ends with a result
(§5.4) ► is enabled regardless (it then does the same as Start: go to the next lesson).

On first display:
- Level indicators: exactly the one for the current level (0→12172, 1→12173, 2→12174) shown.
- Show 12031; hide 12150, 12149, 1164; enable 1020, 1165. Repeat Audio 1161 is visible but
  **disabled** (frame 3) until there is audio to repeat **[confirmed at runtime]**.
- 1019 enabled iff not diag and level ≠ Advanced; 1178 enabled iff hasHistory.
- Testing a lesson from the Lesson Designer (app mode 3 *designer*, `03 §7.5`): disable 1020, 1019, 1178, 1165.
- Otherwise: sub0 → disable 1019; *normal* = 0 → disable 1165 (no focus change).
- Placement test: also disable 1020, 1165, 1019.

**Start 12031 focus — rule [confirmed in code; confirmed at runtime]** (frame 1 = the button holds the
keyboard focus, `03 §8.5`). Keyboard focus belongs to one window at a time, so at most one
control-panel button is drawn in frame 1; Start's frame simply shows whether Start holds the focus
right now. The lesson screen gives Start the focus explicitly at these moments, and at no others:
1. **Screen entry:** during screen setup when the app mode is 0 *course* (every course lesson, normal
   or quiz, also the placement test), and at the screen's first display when the app mode is 3
   *designer*. Every way of reaching the screen therefore shows Start in frame 1 from the first frame:
   classroom monitor hotspot, placement prompt buttons (the prompt is a modal box that has closed
   before the lesson screen is built, so nothing takes the focus back afterwards), designer BEGIN 12001
   and designer list double-click. The *normal* flag plays no part.
2. **Idle states of the screen's own flows:** after Previous/Skip/advance, after a result (§5.4), after
   an INTRO/DRILL auto-advance, after END TEST of the speed test returns here, while waiting for the
   second Start of a dictation/transcription lesson (§5.4), at the tour's Start row and at the tour's
   end/abort (§5.3).
Things that take the focus away (Start drops to frame 0 and stays there until one of the moments
above, or until the pointer moves onto Start — hovering a push button gives it the focus):
- **A tour row** (§5.3): the row's control receives the focus, so Start is frame 0 from the tour's
  first control row until its Start row.
- **A modal box**, while it is open (`03 §9.4`).
- **END LESSON in the lesson pause box (course mode):** the END LESSON handling returns the screen to
  the idle state and focuses Start, but once the pause box has closed, the pause logic hands the focus
  to **the typing window** — exactly as after RESUME / START OVER, where that is the right target —
  although the typing window is now hidden behind the Mavis panel. Net result: idle screen, **Start in
  frame 0**, keyboard focus on the invisible typing window (so Enter does not press Start)
  **[confirmed in code; confirmed at runtime: frame 0 for ≥ 4 s, pointer resting on or moved away from
  the box's button]**. (END LESSON on a designer lesson asks YES/NO first, §5.8.)
Observed entries (original, 0.25-s sampling) **[confirmed at runtime]**:
| Entry | Start |
|---|---|
| classroom monitor hotspot | frame 1 from the first frame |
| designer BEGIN 12001 / designer list double-click | frame 1 from the first frame |
| placement prompt BEGINNER TYPIST (first visit → long tour) | frame 1 from the first frame; frame 0 from the tour's first control row (≈2 s) to its Start row (§5.3) |
| END LESSON in the lesson pause box | **frame 0** (focus on the hidden typing window, above) |
| END TEST back to the lesson screen; INTRO lesson finished → auto-advance | frame 1 |

Idle (not typing) vs. running:

| Button | Idle | Running |
|---|---|---|
| 1178 History (enable) | hasHistory | disabled |
| 1020 Custom (enable) | enabled | disabled |
| 1165 Skip (enable) | *normal* (but enabled after a result, §5.4) | disabled |
| 1019 Previous (enable) | not sub0 and no proficiency/detour flag and level ≠ Advanced | disabled |
| 12031 Start | shown + focused | hidden while typing; shown while waiting for a second Start (§5.4) |
| 1164 Start Over | hidden | shown while typing |

Then: non-dictation lesson → once typing starts, 1161 Repeat Audio is truly hidden (1164 shows in
the shared slot), and it stays hidden after the lesson ends **[confirmed at runtime]**. Dictation
lesson → 1164 hidden; Repeat Audio takes the shared slot and is shown **enabled (frame 0)** while the
dictation runs **[confirmed at runtime]**.

**Shared slot 1161/1164 per idle transition [confirmed in code; confirmed at runtime]** (non-dictation
items; "empty" = both hidden, "disabled" = Repeat Audio visible in frame 3). Every application of the
Idle column hides Repeat Audio (and Start Over) for a non-dictation item; only the "load a lesson by
press" paths then show it again, disabled:
| Transition | Slot |
|---|---|
| First display of the screen | disabled |
| Lesson end with a result text / failure text (§5.4) | **empty** |
| INTRO/DRILL completed → auto-advance to the next lesson's description | **empty** |
| ► Skip, or the first Start press after a result (both load the next lesson) | **disabled** |
| ◄ Previous | **empty** (disabled only when the current item is a dictation item) |
| END LESSON from the pause box | empty |
For a dictation item the lesson end and ◄ show Repeat Audio disabled. Runtime: after the INTRO and DRILL
auto-advances and with every PROF/quiz result text the slot was empty; on the quiz description reached
by Start-after-result it showed Repeat Audio disabled.

**► after the "load next lesson" press [confirmed in code; confirmed at runtime]:** ► and the first
Start after a result load the next lesson and then apply the Idle column for **that** lesson, so ► is
enabled only if the newly loaded lesson has normalFlag = 1. The "► enabled after a result" exception
ends with that press: on the description of a quiz reached this way (e.g. Beginner Quiz 1, 6004, or
Quiz 2, 6012) ► is **disabled (frame 3)**.

**Waiting for the second Start (dictation / transcription, §5.4) [confirmed in code; confirmed at
runtime]:** the first Start press applies the **Running** column to History, Custom, Skip and
Previous (all disabled — Custom Lesson shows frame 3 even if a tour row had just enabled/focused it),
keeps Start shown and focuses it, and poses the guide hands **at rest** (no key highlighted). The second
Start press shows the typing window and focuses it but does **not** pose the hands for the first
character either: for hidden-text lessons the hands stay at rest until the first keystroke, and from
then on follow the next expected character as usual (posing them earlier would reveal the dictated text).
Normal lessons pose the hands for the first character when Start is pressed.

Rollover labels: hovering 1019 shows 12150 (and hides 12149); hovering 1165 shows 12149 (hides
12150); hovering anything else or moving off the hovered button hides both.

### 5.3 Entry voice and tour **[confirmed]**
- Voice on, not placement: key `LessonIntro` not set → **long tour**; else key `LessonReentry`
  not set → **short tour**; else the lesson's intro voice (`04 §9.6`). Placement test: random
  3282 or 3746 instead.
- Tours tick every **200 ms** (the Media Center tour of `07 §2.6` uses 100 ms; see §1). Rows
  (voice, control, ms): long = (3766, –, 1960), (3767, 1020,
  3885), (3769, 1161, 7250), (3771, 1178, 3987), (3772, 1019, 3676), (3772, 1165, 3976),
  (3770, 12031, 5721); short = (3766, –, 1960), (3770, 12031, 5721).
- When a row's time has elapsed: advance; play the row's voice (long tour: only if it differs
  from the previous row's voice, so 3772 plays once across ◄/►); give the row's control keyboard
  focus (its focused frame = highlight). The focus is **exclusive**: the control that had it — at the
  first control row that is Start 12031 — loses it and returns to frame 0, so exactly one panel button
  is drawn in frame 1 during each control row (never Custom and Start together). Start regains frame 1
  only at its own row (or when the tour is aborted/ends) **[confirmed in code; confirmed at runtime:
  long tour rows Custom 2.25–6.0 s, Repeat Audio 6.25–13.5 s, History 13.75–17.5 s, ◄ 17.75–21.5 s,
  ► 21.5–25.25 s, Start from 25.5 s (0.25-s sampling); Start frame 0 from 2.25 s to 25.5 s]**.
  Long tour only **[confirmed in code; confirmed at runtime]**:
  if the row's control is hidden it is shown for the row and hidden again when the row ends; if it is
  **disabled** it is **enabled** for the row — so it is drawn enabled and focused (frame 1) — and
  **disabled again** (back to frame 3, still visible) when the row ends. This happens with the shipped
  controls: Repeat Audio 1161 is disabled on entry (§5.2), and History 1178 / ◄ 1019 are disabled when
  there is no history / on sub 0. After a complete tour every control is back in its §5.2 state.
  Quirk: an abort (below) does not restore the current row's control — if the tour is aborted during
  such a row, that control stays shown/enabled until the next state update of §5.2.
- End/abort (table end, left press, any panel button, voice off): fade voice 500 ms, set the key,
  focus 12031 — Start then **keeps** frame 1 (nothing takes the focus away when the tour ends)
  **[confirmed in code; confirmed at runtime: long tour, Start focused from its row on and after the end]**.

### 5.4 The Mavis panel ("Mavis says" on the lesson screen) **[confirmed]**
A child panel replacing the typing window: rect (112,27)–(523,295), background **3154**
(411×268: blue rounded text area at the top, Mavis portrait bottom-right). Text box
panel-relative (39,20)–(372,113), font slot 2 (Times New Roman 12 px), centred horizontally,
word-wrapped and vertically centred, transparent background. Text colour **black (0,0,0)** **[confirmed at runtime]**. (Under Wine,
long lines were clipped about 7 px before the right edge of the text box. This is a probable
Wine artefact (W?): wrap at the full box width.) Static picture — no lip-sync or animation; any voice is started separately.
There is only **one** panel look. The original passes a small "kind" code with each message
(0 intro/notes, 1 lesson title, 3 results, 6 too many errors, 7 time expired), but nothing reads
it, so it has no visible effect. The "style" numbers of §5.8 are a different thing: they belong
to the modal choice boxes, not to this panel. **[confirmed]**

Shown (typing window hidden) with:
| Situation | Text |
|---|---|
| Entering the screen / after Previous or Skip | app mode 0 *course* (`03 §7.5`): remedial detour active → STRINGTABLE 6272; "repeat this lesson" → 6273; else the lesson's description text. Any other app mode: the lesson's description |
| Start pressed on a dictation lesson | STRINGTABLE 53, and voice 3350 + Random(0..2); a second Start press removes the panel and starts the first dictation clip |
| Start pressed on a transcription lesson | the lesson record's field #16 (`05 §6.2`, previously "unknown"; empty in the disc samples, so the panel may be blank); second Start as above |
| Lesson end | feedback/results text (`04 §9.3`), goal-achieved text (§9.5), placement result (§7), 7303 too many errors, 7300 time expired |
| INTRO or DRILL lesson completed (window type 0/1, not ended by too many errors) | **no results**: the course advances immediately and the **next** lesson's description is shown (with its intro voice); idle state, Start focused **[confirmed in code; confirmed at runtime]** |

**After a result [confirmed in code; confirmed at runtime]:** when a lesson (or the placement test) ends
with a result text, the screen goes idle with that text in the panel, **Start shown and focused**, ►
enabled, History per hasHistory, Repeat Audio's slot empty (it stays hidden after typing, §5.2), guide
hands visible at rest, full pie and the final speed shown (`04 §6.3`). The course position is **not yet
advanced**. The **first** Start press (or ►) then does exactly what ► does: advance to the next lesson
and show **its description** in the panel (Start still shown and focused); only the **second** Start
press begins typing. (Previous ◄ and History behave as usual from that state.)

Pressing Start on a normal lesson removes the panel, shows the typing window, focuses it, and
moves the mouse pointer to 5 px inside the typing window's bottom-right corner (out of the text)
unless the lesson's "keep pointer" flag (`05 §6.2` lesson flag F19) is set.

There are **no end-of-lesson Mavis animations or sprite "ender" animations** on the lesson
screen; the reaction is the panel text plus the spoken pool of `04 §9.6`. (A single-shot
"lesson ender" animation object exists only in the Creature Lab game — `06p2 §5`.)

### 5.5 Context-help hot areas **[confirmed]**
Right-click/help-mode on empty screen areas: typing mode — (562,161)–(611,190) → 63703 (timer);
(562,78)–(611,106) → 63704 (pie); (134,313)–(640,480) → 63669 (keyboard); (31,333)–(80,367) →
63406 (WPM). 10-key — (1,313)–(410,457) → 63669; (488,329)–(548,367) → 63407 (KPM). Start Over
on a non-dictation lesson → 63714. Elsewhere the screen help (63717).

### 5.6 History ("Previous Lesson") dialog — button 1178 **[confirmed]**
Background **3011** (517×422), template DIALOG 131. Dialog-relative layout: lesson title text
1174 (46,55) 159×15 (it receives the title, but nothing is visible there at runtime: that
spot shows the board's "Please Select a Lesson" art, **[confirmed at runtime]**. A
reimplementation need not draw it); description text 1176 (310,85) 165×175; list 2217 (32,100) 192×80 (list
track `ctrl.res` 2217); help text 1105 (46,301) 419×64; Start Lesson 1139 (290,380) 119×22;
Cancel (415,380) 76×22. Texts font slot 2.
- List = the user's recent lessons (≤10, most recent first, `05 §3.1`). An item with an empty
  name in the first position is shown as STRINGTABLE 41235 ("Typing Diagnostic"). Empty list →
  Start disabled. Otherwise item 0 is selected and its title/description shown; changing the
  selection updates both.
- Help line: default 7508; hovering list 7509, Start 7510, Cancel 1369.
- Voice: key `PreviousLesson` not set → 3378.
- Start: the selected recent lesson becomes the current lesson with its "replayed from history"
  flag set (`05 §6.2` F20); voice fades; the dialog closes and the lesson **starts immediately**.

### 5.7 Custom Lesson dialog — button 1020 **[confirmed layout; semantics `05 §6`]**
Background **3013** (13115 when used as the speed-test chooser), template DIALOG 119. Layout:
label 1174 (23,96)–(222,116); description 1176 (260,96)–(475,322) — content = the lesson's description, a blank line, then
the lesson text (as much as fits), left-aligned and vertically centred in the box (the History
dialog's 1176 in §5.6 and the Lesson Designer's description are top-aligned)
**[confirmed in code and at runtime]**; list (23,118)–(223,328);
Start Lesson 1139 (284,385) 119×22; Open Other 1169 (60,335) 84×22; Cancel (418,385) 76×22;
speed-test chooser: OK at (284,385) 119×22. Voice once `CustomSelectDlg` 3377 (speed test:
once `CustomSpeedTest`, random of named clips `spcust01/02/03`). OK → the chosen lesson starts
immediately.
**Contents [confirmed in code; confirmed at runtime for the speed-test chooser]:**
- **List:** one row per readable custom-lesson file in the user's custom folder, row text = the
  lesson's title (05 §6.2 #11). In speed-test mode only lessons with window type 11 are listed; in
  normal mode all. The speed-test chooser uses a second list control of the template (id 63755) with
  **exactly the same rectangle** as the normal list 1175 — (23,118)–(223,328), 200×210 px, with the
  scroll bar over the full list height; the two are never shown together.
- **On open:** if the list is not empty, row 0 is selected, that lesson is loaded, and both texts below
  are filled at once (no click needed). Empty list → Start Lesson 1139 disabled (the speed-test
  chooser's OK is not disabled by this rule).
- **Label 1174:** the text of the **selected row** (the lesson title), drawn like the description
  below (word wrap at spaces) but centred horizontally and vertically in its box; text that does not
  fit is clipped at the box edges (runtime: the selected speed-test sample's title filled the label and
  was cut at its right edge). Updated on every selection change. Same in both modes.
- **Description 1176:** the lesson's description (#12), then **two LF characters**, then the lesson
  text (#13). Drawn with standard multi-line text output with word wrap: every CR, LF or CR LF in the
  string ends a line, so the lesson text's own CR line breaks are shown as line breaks and the two LFs
  give "description, blank line, text"; left-aligned, vertically centred, clipped to the box.
  Runtime: a speed-test sample shows its first line alone, a blank line, then the paragraph.

### 5.8 Mavis-says choice boxes (pause, failure, game end) **[confirmed]**
A "Mavis says" message box (`03 §9.4` board and layout rules) with one of these button sets
(order = button 1, 2, 3 for the layout rules; return value = id pressed):

| Style | Buttons (ctrl.res id) | Used by |
|---|---|---|
| 0 | Replay 1271, End Game 1145 | game end (`06`) |
| 1 | Resume 1274, Start Over 1275, End Game 1145 | game pause |
| 2 | Resume, Start Over, End Lesson 1146 | lesson pause (text STRINGTABLE 41216) |
| 3 | Resume, Start Over, End Test 1147 | speed-test pause |
| 4 | Resume, Start Over, End Practice 1148 | practice pause |
| 5 | Start Over, End Practice | practice end |
| 6 | Cancel 2, Re-Evaluate 1280, Pass Me 1281 | lesson "too many failures", chapter ≥ 4 (`04 §8.2`) |
| 7 | Cancel 2, Pass Me 1281 | same, chapter < 4 |
| 8 | Continue 1114, Enter Classroom 12513 | registration DEFAULTS prompt (`05 §5.3`) |

Return value **[confirmed]**: the id of the pressed button, with these exceptions: Enter
Classroom (12513) and OK (1) return 1; Continue (1114) and Cancel (2), and closing the box any
other way, return 2. (Button 1265 "ResumeLesson" returns 1265 but is not in any style.)
Button bitmap labels can differ from the dialog-template captions. Draw the bitmap:
12513 reads "ENTER CLASSROOM" (template caption "To Class"), 1114 reads "CONTINUE".

**Too-many-failures box (styles 6/7)** **[confirmed]**. Text = STRINGTABLE 41261 followed by
41262 (chapter ≥ 4, style 6) or 41263 (chapter < 4, style 7). When reading the chapter for this
test, a chapter of 0 is first bumped to 1 unless the placement test is pending. Outcomes
(the three choices of `04 §8.2`):

| Button | Outcome |
|---|---|
| Re-Evaluate 1280 (style 6 only) | "retake placement": chapter := 0, fail counter := 3, set the user's placement-pending flag, set app mode 0 (`03 §7.5`), advance past any intro/drill lessons, then run the action `TryLesson`. Because the flag is set, the placement prompt of §2.4 appears. |
| Pass Me 1281 | "skip ahead": chapter += 1, reload the course position, stay on the lesson screen |
| Cancel 2 | "continue": fail counter := 3, reload the current course position, stay |

So chapters 1–3 offer only skip/continue; there is no retake option there.

Initial keyboard focus = the first-**created** button, which is not button 1 of the layout order:
style 1 (game pause) → **Start Over**; styles 2–4 → Resume; style 0 → Replay; style 5 → Start Over;
styles 6/7 → Cancel; style 8 → Enter Classroom. Full creation-order table: `03 §9.4` "Initial focus"
**[confirmed in code; confirmed at runtime]**. The window behind the box stays visible (`03 §9.4`).

**DEFAULTS box (style 8)**: text STRINGTABLE 84. Enter Classroom (returns 1) fills the
unanswered registration pages with defaults and finishes the wizard (→ classroom). Continue
(returns 2) goes back to the wizard. (`05 §5.3`'s "OK/Continue" means these two buttons.)
Voice: random 3738/3739.

Pending key presses are discarded when the box opens.

### 5.9 Speed Test panels (`04 §13.3`) **[confirmed]**
Both are the Mavis panel of §5.4: same rect, board 3154 and text box. Each adds bitmap
push-buttons (bitmap = control id in `ctrl.res`) laid out in the panel's lower-left button
column, panel-relative x 13..215, y 128..261. Buttons are centred horizontally in the column.
Vertically, the free height (133 − sum of button heights) is split into equal gaps above,
between and below the buttons (integer division).

| Panel | Buttons (top to bottom) | Panel-relative positions |
|---|---|---|
| Entry | Speed Test 12176 (132×22), Custom 12179 (90×22), Cancel 12178 (90×22) | (48,144), (69,182), (69,220) — 4 gaps of 16 |
| End of test | Print Certificate 7514 (178×22), End Speed Test 7518 (88×22; its bitmap reads "FINISH", **[confirmed at runtime]**) | (25,157), (70,208) — 3 gaps of 29 |

A click on a button is forwarded to the Speed Test feature as "control clicked" with that id.
The panel buttons are the program's ordinary push buttons (`03 §8.5`): only pixels that are
non-transparent in the button's frame 0 are hot; a click on a transparent pixel of the button's
rectangle (e.g. the top-left corner of CUSTOM, which shows the panel background) is **ignored**
**[confirmed in code; confirmed at runtime: two clicks at the corner pixel did nothing, a click at the
centre opened the chooser]**. At the end panel the guide hands are hidden and the speed counter is
blank (`04 §13.3` step 6).
Help strings for 12176/12178/12179: `03 §12.3`.

---------------------------------------------------------------------------------------------------

## 6. Login screen visuals (complements `05 §5.1`) **[confirmed unless marked]**
- Background 11024 (panel "Class Sign In", list frame captioned "Click on your name", "Help
  Description" strip). Controls from the script: list 1293 at (191,139) 257×102 (height forced,
  `03 §8.6`); help text 1007 at (176,332) 285×42; Enter Classroom 12129 (230,256) 178×22
  (starts disabled); User Manager 12164 (155,402) 120×22; Exit 12511 (407,402) 76×22.
- List and help text use font slot 2. **List colours** **[confirmed in code and at runtime]**: rows are
  drawn by the system list control (the original's own row-painting code is not used, and its
  red-ish constants have no visible effect). Text colour and background come from the owning
  screen's colour answer for list boxes. The default for every feature screen is **black text on
  white**; the only override is the video viewer list, **white text on black** (`07 §3.4`).
  (For edit fields the answer is black on white; static texts are black on a transparent
  background.) The selected row uses the system highlight colour (Win98 default navy 0,0,128)
  with highlight-text colour (white) and a dotted focus rectangle. Row height **14 px** with font
  slot 2. This was verified at runtime on the login, practice, history and music lists by changing
  the system highlight colour. A reimplementation may use fixed colours. Custom scroll bar per `03 §8.6`.
- On entry: voice random 3740 or 3741; then the once-per-session key set is cleared (§1).
- New-user flow visuals: `<Create New User>` → registration wizard (`05 §5.3`) →
  `mvToCls.fsc` → classroom (whiteboard overlay shown, §2.3; the placement prompt
  appears when the Lesson Area is clicked, §2.4).

## 7. Quit dialog visuals **[confirmed]**
Background **3010** (411×282; text "Are you SURE you want to leave?" is part of the bitmap),
template DIALOG 208. Dialog-relative: Yes (6, 74×22) at (101,195); No (7, 74×22) at (237,195);
"Start As a Different User" (2070, `ctrl.res` 2070, 213×22) at (99,241). (Derivation: Yes/No
are spread with equal gaps of 62 px across x 39..373 and vertically centred in y 183..229; 2070 is
centred in the band (8,229)–(403,275).) On open: voice 3271 if a user is signed in and voice is
on. (With nobody signed in, the original plays it only when digital audio is disabled by
`[Digital] status` = `0`/`OFF`, `07 §2.2`, so in practice it is never heard; a reimplementation
may simply skip it.) Yes/No fade the voice 500 ms. Initial keyboard focus: **No** (7), so Enter =
No **[confirmed at runtime]**.
Results: `03 §7.1` / `05 §5.1`.

---------------------------------------------------------------------------------------------------

## 8. Asset index (this spec)
| Id | Container | Use |
|---|---|---|
| 2533–2627 | mavis | whiteboard handwritten glyphs, ASCII 32–126 |
| 2628/2629/2630 | mavis | whiteboard level words |
| 2631/2632 | mavis | whiteboard "Keys"/"Words" |
| 2633 | mavis | whiteboard template board |
| 3010 / 3011 / 3012 / 3013 / 13115 | mavis | quit / previous-lesson / placement prompt / custom lesson / speed-test chooser dialogs |
| 3154 | mavis | lesson-screen Mavis panel |
| 3161 / 11010 | mavis | Keys & Fingers background typing / 10-key |
| 3250 / 3251 / 3252 | mavis | Keys & Fingers overlays (std typing / 10-key / natural typing) |
| 2489 / 2490 / 2491 | mavis | lesson-screen keyboard strip (std / natural / 10-key) |
| 11001 | mavis | lesson-screen background |
| 1224, 1226, 2, 6, 7, 2070, 1139, 1271, 1274, 1275, 1145–1148, 1280, 1281, 1114, 12513 | ctrl | dialog buttons |
| 3272, 3266, 3281, 3747–3750, 3761, 3762, 3330, 3766–3772, 3378, 3377, 3271, 3740, 3741, 3282, 3746, 3350–3352 | Sound | voices named above |
| 11003 (640×170) | mavis | not referenced by code (unused) **[inferred]** |
| 11026 (640×316) | mavis | Speed Test area background (set by the speed-test feature) **[confirmed]** |

## 9. Open questions
- Mavis-panel right-edge clipping (§5.4): re-check on real Windows 98 (possible Wine artefact).
- Lesson-screen button states (§5.2): the runtime observation (enable/disable, frame 3) is authoritative —
  the original program's own logic decides it, so Wine cannot change it.
- Whether the classroom whiteboard overlay can ever be intercepted by clicks (assumed not).
