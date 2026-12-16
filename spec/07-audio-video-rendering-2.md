# 07 — Audio, Video and Rendering

Status: draft for clean-room team. Facts are tagged **[confirmed]** (seen in original code/data), **[inferred]**,
or **[unknown]**. Related specs: 03 (UI shell / screen scripts: navigation, script grammar, paths), 05 (users & settings:
where the audio on/off flags are stored), 04 (lessons: lesson-type codes), 06p1/06p2 (games: per-game triggers),
08 (hub screens).

Display reference: 640×480 client area; original art is 8-bit palettized.

---------------------------------------------------------------------------------------------------
## 1. Audio assets

### 1.1 Containers and formats
All sound objects are RIFF/WAVE files stored as type-6 objects in the `.res` containers, plus loose WAV files on
disk. **[confirmed]**

| Source | Count | Formats present |
|---|---|---|
| `Sound.res` | 408 objects (66 by name, 342 by ordinal id) | 390 × MPEG-1/2 Layer III wrapped in WAVE (format tag 0x55), mono 22050 Hz; 14 × PCM 16-bit mono 22050 Hz; 4 × PCM 8-bit (3577 and 3601 mono 11025 Hz; 3604 and 3702 stereo 22050 Hz) |
| `CreatLab.res` | 23 | 20 × MP3-in-WAV mono 22050 (ids 3000–3901, creature voices); 2 × IMA ADPCM (tag 0x11) 22050 4-bit; 1 × PCM16 |
| `Chaml.res`, `Grocery.res`, `Space.res`, `sub.res`, `race.res`, `penguin.res` | 2–5 each | IMA ADPCM 22050 (one 11025), one PCM16 |
| `fly.res` | 13 | PCM16 mono 22050 |
| `Content/Music/*.wav` (disk) | 36 | MP3-in-WAV 22050 Hz, mostly stereo 128 kbps (a few 80 kbps or mono 64 kbps) |

Notes **[confirmed]**:
- WAVE chunk order is `fmt `/`fact`/`data` (most) or `fmt `/`data`[/`LIST`]. Do not trust the `fact` sample count on
  MP3 entries — on many files it is about double the real length. Use the decoder's actual output length.
- The MP3 payload is a plain MPEG audio frame stream inside `data`; any MP3 decoder works once the WAVE header is skipped.
- IMA ADPCM blocks are standard Microsoft IMA (block align 512 at 22050, 256 at 11025).

### 1.2 Identifier scoping
Ordinal ids are scoped **per container** — the same number may exist in two containers with different content
(e.g. 3300/3600 in both `Sound.res` and `CreatLab.res`). Every play request names a container plus an id or a name.
**[confirmed]** Name lookups are case-insensitive as in the rest of `01` **[inferred]**.

### 1.3 `Sound.res` naming conventions and feature ranges
Durations below are decoded lengths. Content of the voice clips must not be transcribed; reference them by id/name.

**Named objects** **[confirmed unless noted]**
| Name pattern | Purpose |
|---|---|
| `Roghw01`, `Rolsw01`, `Romcw01` | Rollover tips for the three classroom hotspots (Game Hall, Lessons, Media Center). PCM ≈2.2 s |
| `roclw01`, `foa01`, `rogsw01`, `rodw01`, `rocw01`, `rospw01`, `rosuw01`, `ropgw01` | Rollover tips for the eight game doors in the Game Hall (creature lab, fly, grocery, race, chameleon, space, sub, penguin) |
| `mce`, `Roprw01`, `mcv`, `mcld`, `mcws` | Rollover tips for Media Center hotspots (ergonomics, practice, VCR, lesson designer, web site) |
| `Ingaw01`, `Inprw01` | Screen voice-overs referenced by scripts (never actually played — see 2.7). Scripts also name `Inldw01`, `Invcrw01`, which do not exist |
| `GameHall01`, `GameHall02` | Game Hall entry greeting, one chosen at random |
| `tohlp`, `pace`, `utry`, `goals`, `class`, `game`, `prac`, `ufng`, `home`, `accu`, `mstr`, `type`, `conf`, `focus`, `mehelp`, `hair` | "Click on Mavis" tip deck (2.6). `hair` is a PCM easter-egg clip |
| `erg…` (ergobob, ergocong, ergoeval, ergoend, ergfoot, ergleg, ergwrist, ergmouse, ergchair, ergnlegs, ergbody, ergheight, ergtext, ergscreen, ergtable, ergkeybrd) | Ergonomics wizard narration (intro, per-question, evaluation, end) |
| `mcvv01`, `mcvv02` | Video viewer entry narration, one at random, once per session (key `VcrIntro`) |
| `mcld01`, `mcld02` (first visit, one at random, key `CustLessIntro`), `mcld03` (re-entry, key `CustLessRentry`) | Lesson designer narration |
| `STIntro01..03`, `STCong01..03` | Speed test intro / congratulations. Entry: standard test plays `STIntro01` (key `STIntro`), later `STIntro03` (key `STReentry`); custom-text test plays `STIntro02` (key `STCustomIntro`), later `STIntro03` (key `STCustomReentry`) |
| `spcust01..03` | Custom speed-test narration |

**Ordinal ids** (all MP3 voice unless marked SFX) **[confirmed from code constants]**. "pool N" means one of N
consecutive ids is picked uniformly at random.
| Ids | Use |
|---|---|
| 3258, 3259, 3260, 3261, 3263, 3264, 3265 | Game intro voice: Sub, Creature Lab, Chameleon, Grocery, Race, Space, Penguin. Far Off Adventures' intro is the Sound.res pool 3713–3716; `fly.res` 3262 is an unused orphan (06p2 §8) |
| 3266 | Classroom re-entry greeting (once per session) |
| 3271 | Quit-confirmation dialog voice |
| 3272 | Classroom first-entry introduction (once per session) |
| 3281 | Pre-test dialog voice |
| 3282, 3746 | Lesson-intro pool for lesson-type code `PRW` (pool of these two) |
| 3287–3295 | Placement-test result voices, chosen by result index 0–7 and typing/10-key mode (04 §9.6) |
| 3296–3356, 3389–3400, 3563–3571, 3578–3580, 3594–3595, 3763–3765 | Lesson-intro pools keyed by lesson-type code (table 1.4) |
| 3311–3321 | Also used as slots in the "click on Mavis" tip deck |
| 3330 | Keys-and-Fingers intro (once per session) |
| 3340–3349, 3357–3367, 3389–3400, 3578–3592 | End-of-lesson reaction pools incl. the detour pool 3587–3592 (04 §9.6 owns the selection rules) |
| 3374 | Settings wizard intro (once per session, key `SettingsWizard`). The custom-lesson wizard asks for id 3375 (key `CustomWizard`), which does not exist in Sound.res → silent |
| 3377 | Custom-lesson selection dialog (once per session) |
| 3378 | "Previous lesson" dialog (once per session) |
| 3402–3410, 3419–3486, 3488–3552 | Dictation clips (1.5) |
| 3577 | SFX: very short click (PCM 8-bit 11025 Hz) used by typing/lesson windows |
| 3600 | SFX: push-button click |
| 3601 | SFX: hotspot hover ("rollover") |
| 3602 | SFX: menu opens (pull-down roll-out, 03 §8.4); also the ergonomics wizard plays it when an answer is chosen (it fires on every other check-state change, i.e. once per click that moves the selection) |
| 3604, 3605, 3606, 3607, 3608, 3609, 3700, 3701, 3702 | SFX: hotspot click by hotspot name (2.6) |
| 3710–3712 | "Goal achieved" dialog (pool 3) |
| 3713–3716 | Far Off Adventures (Fly) intro voice (pool 4) |
| 3721–3722 | Progress window intro (pool 2, once per session) (`05 §7.2a`) |
| 3723–3737, 3744 | Registration wizard pages (pools of 2; last page pool 3: 3736, 3737, 3744); page → voice map in `05 §5.3` |
| 3738–3739 | Registration related (pool 2) |
| 3740–3741 | Login dialog greeting (pool 2) |
| 3745 | User manager intro (once per session) |
| 3747–3750, 3761–3762 | Media Center guided tour (2.6); 3747 alone is also the Media Center re-entry line (once per session) |
| 3766, 3767, 3769–3772 | Lesson-screen guided tours (08 §5.3) |
| 3329, 3572–3576, 3603, 3773, 3774 | Present but not referenced by any code path **[confirmed]**; never played |

### 1.4 Lesson-intro pools by lesson-type code **[confirmed]**
The lesson engine passes a short type code; the intro clip is `base + random(0..count−1)`.
| Code | Base | Count | Code | Base | Count |
|---|---|---|---|---|---|
| PRW | 3282 or 3746 (pick one of two) | – | SPW | 3331 | 3 |
| KIW | 3296 (3 clips); if the user has a certain lesson-progress condition, the code is rewritten to REV and 3569 (3 clips) is used (`04`) | | NUW | 3334 | 3 |
| KDW | 3299, 3300, 3301, 3763, 3764, 3765 (pick one of six) | – | ADV | 3337 | 2 |
| KPW | 3302 | 3 | RGW | 3389 | 12 |
| GDW | 3305 | 3 | EW | 3340 | 10 (dead: no record uses EW, 04 §9.6) |
| COW | 3308 | 3 | DIW | 3350 | 3 |
| ERGW | 3311 | 11 | ADW | 3353 | 4 |
| QUW | 3322 | 4 | REM | 3563 | 2 |
| KPEW | 3326 | 3 | PBW | 3565 | 4 |
| IDW | 3578 | 2 | SPDTST | 3594 | 2 |
| GOALTST | 3322 | 4 | any other | 3311 | 11 |

### 1.5 Dictation clips **[confirmed]**
A dictation lesson names its clip set (`DICT1.WA1` … `DICT10.WA1`, compared case-insensitively). Segment *k* (0-based)
plays `Sound.res` id `base + k`:
| Set | Base | Clips present | Set | Base | Clips present |
|---|---|---|---|---|---|
| DICT1 | 3402 | 3402–3410 | DICT6 | 3455 | 3455–3466 |
| DICT2 | 3538 | 3538–3552 | DICT7 | 3467 | 3467–3486 |
| DICT3 | 3419 | 3419–3429 | DICT8 | 3488 | 3488–3500 |
| DICT4 | 3430 | 3430–3442 | DICT9 | 3501 | 3501–3519 |
| DICT5 | 3443 | 3443–3454 | DICT10 | 3520 | 3520–3537 |

### 1.6 Game containers **[confirmed]**
Game sound effects live in the game's own container (ids or names as listed in 1.1, e.g. `BUGZAP`, `FOODSCAN`,
`PGPWATER`, race 3368–3370, sub 3558–3562, space 3284–3286/3371–3372, fly 4401–4411). Triggers are in `06p1`/`06p2`.

### 1.7 Music files (disk, `[Paths] music`) **[confirmed]**
- Game themes (looped): `Chtheme.wav` (Chameleon), `dnagame.wav` (Creature Lab), `Grtheme.wav`, `petheme.wav`,
  `Ratheme.wav`, `Sptheme.wav`, `Sutheme.wav`, `fgbackbeg/int/adv/adv2.wav` (Fly, by level).
- Win/lose stingers (play once): `CHWIN`, `Dnafail`, `GRWIN`/`GRLOSE`, `pewin`/`pelose`, `SPWIN`/`SPLOSE`,
  `SUWIN`/`SULOSE`, fly `fgcrlndg`/`fgshadow`/`fghiergp`/`fglotus`.
- `Credits.wav` (credits screen, plays once).
- Background-music choices: the files listed in `MUSICBKG.vcf` (1.8).
File names are matched case-insensitively (the code uses mixed case, disk names differ). **[confirmed]**

### 1.8 `MUSICBKG.vcf` format **[confirmed]**
Plain text in the data directory, CRLF lines, one entry per line:
```
"<display name>" <filename>
```
Display name is the text between the first pair of double quotes; filename is the remainder of the line after the
closing quote and one space. Implementations should trim whitespace/CR from the filename. Entries are shown in file
order (9 entries on the disc). No comments, no categories.

---------------------------------------------------------------------------------------------------
## 2. Audio playback behaviour

### 2.1 Mixer model **[confirmed]**
The original used the Miles Sound System with a single digital output opened as 16-bit stereo 22050 Hz, preferring
DirectSound and falling back to waveOut if the DirectSound device is an emulated one; 21 software mixer channels.
MP3 decoding came from the Miles MP3 codec plug-in shipped next to the executable. A reimplementation only needs a
mixer able to play ≥16 voices with per-voice volume.

Logical channel groups:
| Group | Slots | Source | Notes |
|---|---|---|---|
| VOICE | 3 (round-robin, but only one audible) | in-memory sample from a container (by id or name) | Starting a new voice **stops the current voice immediately**. No ducking of music or effects (the hook exists but does nothing) |
| MUSIC | 3 (round-robin) | streamed from disk file, or in-memory WAV from a container | Starting different music stops (or fades) the previous one. Requesting the same file/id that is already current just resumes/continues it |
| SFX | 10 | in-memory sample from a container | Picks the first idle slot starting from a moving cursor; if all 10 are busy, the next slot in rotation is stolen (its sound is cut) |
Movies play their own audio through the same output (2.8).

Looping: music requests carry a `loop` flag (loop forever vs. play once). Effects and voices play once. **[confirmed]**

Fades **[confirmed]**: any music/voice play or stop request may carry a fade time in ms. Fade-in starts at volume 0 and
rises linearly to full over the fade time; fade-out falls linearly from current to 0 then stops. Updates at 50 Hz.
In practice: music changes are always hard cuts (fade 0); voice is commonly faded out over **500 ms** (screen change,
left-button press, toggling voice off); voice is stopped instantly (fade 0) before a video plays.

Volume: there is **no user volume control**; full-scale playback only, plus on/off toggles. **[confirmed]**

### 2.2 Global enable / failure
- INI `[Digital] status`: value `0` or `OFF` (exact strings) disables all digital audio (no device opened, movie audio
  off); anything else / missing (`1` default) enables. **[confirmed]**
- If the audio device cannot be opened, the program continues silently; it retries on the next audio request. **[confirmed]**
- While an AVI plays through the OS video player the program releases the audio device and re-acquires it afterwards
  (up to 10 attempts, 100 ms apart). A reimplementation that plays AVI in-process can ignore this. **[confirmed]**
- INI `[Undocumented] Voice/Background/Effects` are read at start-up into variables that no code ever consults, so they have no effect (they are *not* master switches). `[Midi] status` is only written (2.3),
  never read. **[confirmed]**

### 2.3 User toggles (Audio preferences page) **[confirmed]**
Per-user flags (storage: `05`): **Voice** (Mavis instructions), **Music** (background and game music),
**Sound effects** (also gates movie audio), plus the chosen background-music file name.

Gating:
| Request type | Gate |
|---|---|
| Voice (any narration, tips, tours, intros) | Voice on |
| Music (background list and game themes/stingers, credits music) | Music on |
| SFX (button/hotspot clicks, game effects) | Sound effects on |
| Movie (Smacker) soundtrack | Sound effects on AND digital audio enabled |

Audio preferences page layout (controls inside a 640×480 settings window; dialog-unit-free pixel positions):
| Control | Position (x,y,w,h) |
|---|---|
| Music list box | 11,99,200,191 |
| Help text strip | 40,305,450,30 |
| Voice On / Off radio | 392,104,25,55 / 444,104,25,55 |
| Music On / Off radio | 394,149,25,45 / 443,149,25,44 |
| Effects On / Off radio | 395,196,22,45 / 443,197,20,46 |
Hover help texts: exe STRINGTABLE 7428 (page), 7429 (list), 7430/7431 (voice on/off), 7432/7433 (music on/off),
7436/7437 (effects on/off) **[confirmed]**. Ids 7434/7435 (game-music on/off) exist but no control uses them.

Behaviour:
- On open: list filled from `MUSICBKG.vcf`; current user file is selected by comparing base names case-insensitively.
- Clicking a list entry immediately plays that file (looped) as background music (preview).
- Music Off: stops music and disables the list. Music On: re-enables the list and plays the selected file.
- Voice Off: fades the current voice out over 500 ms.
- OK/apply: store the three flags and file into the user record; if Music on and a file is selected, (re)start it.
- On logout/save the program writes `[Midi] status=1|0` (music flag) and `[BackgroundMusic] file=<name>` to the INI.
- At startup `[BackgroundMusic] file` (default `Easy.wav`, max 12 characters) is the default when a user has no choice.

### 2.4 Background music lifecycle **[confirmed]**
- Starts (looped, user's file or the INI default) when a user logs in successfully.
- Stopped once when the first screen script of the main view is loaded (so the title/logo sequence is silent apart
  from movie soundtracks), and when the main view is destroyed.
- Each full-screen feature that has its own music (games, credits) replaces it; when such a feature is left, the
  user's background music is restarted. Credits explicitly clears the music flag before leaving to avoid this
  (the program is exiting).
- Changing screens does **not** restart or stop background music by itself.

Music name resolution: a name containing `.` is a disk file in the music directory; a name without `.` is a WAV
object looked up by name in containers in this order: sound, chaml, grocery, sub, fly, penguin, race, space,
creatLab; if none, disk. **[confirmed]**

### 2.5 Voice rules **[confirmed]**
- One voice at a time; a new voice cuts the old one.
- Any user action that navigates or runs a script action first fades the current voice over 500 ms.
- "Once per session" lines: the program keeps a set of string keys; a keyed line plays only if its key is not yet in
  the set (the key is then added). **The set is emptied every time the Login screen is entered** (right after the
  login greeting 3740/3741 is started), so after signing in again all intros play again (08 §1). The complete list of
  keys (22): `ClassIntro`, `ClassRentry`, `MediaIntro`, `MediaRentry`, `GameHall`, `FingerPosition`, `LessonIntro`,
  `LessonReentry`, `CustomSelectDlg`, `PreviousLesson`, `ProgressIntro`, `UserManIntro`, `CustLessIntro`,
  `CustLessRentry`, `CustomSpeedTest`, `CustomWizard`, `SettingsWizard`, `STIntro`, `STReentry`, `STCustomIntro`,
  `STCustomReentry`, `VcrIntro`. Where each is used: 1.3 and 08 §2–§5.
  (Classroom: first entry plays 3272 under `ClassIntro`; later entries play 3266 once under `ClassRentry`; same pattern
  for Media Center tour vs. 3747.)

### 2.6 Specific triggers
**Push-button click** **[confirmed]**: shell push buttons (and property-page buttons) play SFX 3600 on mouse-up when
the button has focus, unless the button is one of the page-tab buttons, which click silently: 1320 "Key Proficiency", 1321 "Summary",
1322 "Progress Over Time" (progress wizard tabs), 12530 "Checklist", 12531 "Evaluation" (ergonomics tabs), 12580
"Typing", 12581 "Audio", 12582 "User" (settings tabs). (Ids are the `ctrl.res` button bitmap ids.) For 1265 "Cancel",
12584 "Use Defaults" and 12585 "OK" the active settings page first shows that button's help text (03 §9), then the
click sound plays. A "control hover" variant playing 3601 exists with the same rules.

**Hotspots** (script BUTTONs drawn as animated hotspots) **[confirmed]**: entering hover plays SFX 3601; clicking plays an
SFX chosen by the button's name:
| Hotspot name | SFX |
|---|---|
| IDC_LESSON_AREA | 3604 |
| IDC_FUN_AND_GAMES | 3605 |
| IDC_SUB_GAME, IDC_SPACE_GAME, IDC_CHAMELEON_GAME, IDC_RACE_GAME, IDC_SUPERMARKET_GAME, IDC_FLY_GAME, IDC_PENGUIN_GAME, IDC_CRTRLAB_GAME | 3606 |
| IDC_GLOBE | 3607 |
| IDC_VCR | 3608 |
| IDC_LES_DESIGN | 3609 |
| IDC_MEDIA_CTR | 3700 |
| IDC_ERGONOMICS | 3701 |
| IDC_PRACTICE | 3702 |
| anything else | 3600 |

**Rollover tips** (script `TIP "name"` after a `POPUP`) **[confirmed]**: hover time is measured from entering the
hotspot. A 500 ms repeating timer checks it: after more than 1000 ms the popup appears (≈1.0–1.5 s); at 2000 ms or more
the named `Sound.res` clip plays once (voice gate) and the timer stops (≈2.0–2.5 s). If there is no clip, the timer stops
once the popup is shown. Leaving hides the popup and resets the clock; it does **not** stop or fade the voice (only a
left-button press fades voice over 500 ms). See `03-…` §8.3. (`RES_TIP id` is the by-id variant; unused by shipped scripts.)

**Click on Mavis** (classroom action `PlayWave`, voice gate) **[confirmed]**: a deck of 27 slots is shuffled (81 random
pair swaps) when first needed; each click plays the next slot; after slot 27 the deck is reshuffled.
Slots: 0 `tohlp`, 1 `pace`, 2 `utry`, 3 `goals`, 4 `class`, 5 `game`, 6 `prac`, 7 `ufng`, 8 `home`, 9 `accu`,
10 `mstr`, 11 `type`, 12 `conf`, 13 `focus`, 14 `mehelp` (replaced by `hair` when Random(0, 10000) — inclusive bounds, 04 §12 — returns 777 — 3 of the 32768 possible rand15() values, ≈3/32768; 03 §7.3),
15–21 ids 3311–3317, 22 silent, 23–26 ids 3318–3321.

**Guided tours** **[confirmed]** — voice narration with synchronised control highlights. Full rules, timings and
tables live in 08: classroom tour (500 ms tick, 08 §2.2), Media Center tour (100 ms tick, 08 §3), lesson-screen long and
short tours (200 ms tick; in the long tour a row whose voice equals the previous row's voice — 3772 — does not
restart it, so 3772 plays once; 08 §5.3). Common pattern: rows {voice, control, row time ms}; when a row's time has
elapsed the next row's voice plays and its control is highlighted; a left press, deactivation or voice turned off
aborts with a 500 ms voice fade and records the session key.

**Other voice lines**: see id table 1.3; trigger conditions belong to the owning feature specs (04, 05, 06p1, 06p2, 08).

### 2.7 Script `VOICEOVER` **[confirmed]**
Grammar: `VOICEOVER "name" FIRST|EVERY` or `VOICEOVER_RES id FIRST|EVERY`. Intended behaviour: on entering the screen,
play on the first visit of the session; on later visits play again only for `EVERY`. However the original only accepts
the name if a **disk file** of that name exists relative to the working directory, which is never the case on the
shipped disc, so shipped screen voice-overs are silent. A faithful reimplementation should keep them silent (or make
this a documented option). No shipped script uses `VOICEOVER_RES`.

### 2.8 Movie audio
Smacker soundtracks (logo, title "entry", sub reward) play through the same output; on/off follows the Sound effects
toggle (2.3). No background music runs during the startup movies (2.4). AVI audio is independent (3.4).

---------------------------------------------------------------------------------------------------
## 3. Movies

### 3.1 Inventory **[confirmed]**
| File (Content dir) | Size | Rate | Audio | Use |
|---|---|---|---|---|
| `logo.smk` | 640×480 | 10 fps | 44.1 kHz stereo | startup transition INTRO |
| `Entry.smk` | 640×480 | 15 fps | 22.05 kHz stereo | transition TITLE |
| `toclass.smk` | 640×480 | 10 fps | – | transition TOCLASS (login → classroom) |
| `Elot.smk`, `Nshd.smk`, `Shgl.smk` | 640×480 | 10 fps | – | Fly game destinations |
| `grocrwrd.smk`, `grocfail.smk` | 640×480 | ~15 fps | – | Grocery result |
| `subrward.smk` / `subfail.smk` | 552×240 | 15 / 10 fps | stereo / – | Sub result |
| `*.flc` / `*.FLC` | 640×460 (creature lab `*-all`), 640×480, 640×396, 640×294, 640×144, 360×356, 382×355, 320×221 | 15 fps (67 ms), `Blnc` 30 fps | – | game animations and reward/fail sequences (`06p1`/`06p2`) |
| `\AVIs\BODY01..24.AVI` (disc) | 320×240 Indeo 3.2 | 12 fps | IMA ADPCM 11.025 kHz mono | Video viewer / ergonomics |
| `credname.BMP` | 488×3000 8-bit BMP | | | credits scroll (5) |

### 3.2 Smacker playback **[confirmed]**
- Resolve the file in the anim/content directory.
- Open with all audio tracks enabled; audio on/off per 2.3.
- Blit each frame at a caller-given top-left position into the main view (transitions and full-size movies use (0,0);
  the Sub result movies use (46,97)). Native size, no scaling, drawn directly over whatever is on screen.
- Apply the movie's palette whenever a frame carries a new palette — **to the movie's own pixels only**
  **[confirmed in code]**: the palette is handed to the Smacker blitter's private buffer; the game's
  screen palette (the one used by the stage, sprite remapping and §4.2.1) is **not** changed, not saved and
  not restored, and nothing else on screen is redrawn during or after the movie. On a true-colour display
  (and in a reimplementation) this means: the movie rectangle shows the movie in its own colours, everything
  outside it keeps its colours, and when the movie ends its last frame simply stays on screen until something
  repaints that area (Shark Attack: 2-s busy wait, then the end box is drawn over it; Check-Out Time: the box
  is drawn over the full-screen last frame) **[consistent with the runtime comparison: after `subfail.smk` the
  original and a non-recolouring implementation differ only in the end box's rim, see §4.3]**. (Only on a real 8-bit palette display would the blitter realise the movie palette as the
  window's hardware palette and thereby temporarily recolour the rest of the screen — a device artefact, not
  to be reproduced **[inferred]**.) The partial-screen Sub movies therefore need no palette rim handling and
  no palette restore step.
- Run frames at the file's frame rate until the last frame. Playback is blocking (no other UI updates).
- **Skippable mode** (transitions): a key press, a left mouse button press, or the application being
  activated/deactivated ends the movie immediately. **Non-skippable mode** (game result movies) ignores input.
- Result codes: failed to open → caller proceeds as if finished; finished; skipped.
- The script word after the file name (`NORMAL`/`MAXIMUM`) has no observable effect. **[inferred]**

### 3.3 Transitions (screen script type TRANSITION) **[confirmed]**
```
TRANSITION <name>
FLIC "<file.flc>"                       | SMACKER "<file.smk>" NORMAL|MAXIMUM
[WAVE [FROMDISK] "<music>" LOOP|<other>]   (optional music; unused by shipped scripts)
RESULT "<next>.fsc"
```
- Smacker transitions are skipped entirely (go straight to RESULT) on 386-class CPUs; a reimplementation may ignore this.
- FLIC transitions play the FLC as a full-screen sprite animation (frame period from the file; see 3.5), then RESULT.
- When the movie ends or is skipped, navigate to RESULT.
- Startup chain: `mvLogo.fsc` (INTRO, logo.smk) → `mvTitle.fsc` (TITLE, entry.smk) → `mvLogin.fsc`; after login
  `mvToCls.fsc` (TOCLASS, toclass.smk) → `mvClsRm.fsc` (`03` owns the first-script INI override).

### 3.4 Video viewer (VCR) and AVI **[confirmed]**
**`VCRAVI.vcf`** (data directory, CRLF text). Exact parser behaviour:
- Leading whitespace (spaces, tabs, CR/LF) before each line is skipped. Comment rule as implemented: if the text from
  the current line start **to the end of the file** contains `//` anywhere, the current line is discarded. (The shipped
  file has a single comment on line 1, so this behaves like "lines starting with `//` are comments"; put comments only
  at the top.)
- First token = text up to the first space or TAB. If it is `CATEGORY`: skip whitespace, skip one character (the
  opening quote), title = text up to the next `"`; the rest of the line, after skipping any whitespace, is an optional
  file name. → a category row (title shown as-is) owning a new playlist; if a file is given it becomes the playlist's
  first movie.
- Otherwise the line must start with `"`: title = text between the quotes; rest of the line after any whitespace
  (space or TAB — the shipped file uses TABs) = file name. → a movie row, displayed as 5 spaces + title, and the movie is
  also appended to the current category's playlist.
- File names should be trimmed of trailing whitespace/CR. Rows appear in file order.

**Screen** (script `mvVCR.fsc` → feature `VCR`, controls in `mvVCRCtl.fsc`): list box 12147 at (187,88) size 249×104
(font slot 2, 03 §1 step 5 / §4.5; rows **white text on a black background**, selection in the system highlight colours, `08 §6` **[confirmed in code and at runtime]**), buttons 12012 Play (396,394), 12013 Pause (436,394), 12014 Stop (476,394), each 39×25.
- Entry: voice on and key `VcrIntro` not set → play `mcvv01` or `mcvv02` at random, set the key. Menu: Progress
  disabled (re-enabled on exit), Pause disabled, Go To enabled, Settings disabled (03 §7.2). Pause and Stop buttons
  disabled. The first list row is selected.
- **Title display**: whenever the list selection changes (and whenever a movie of a playlist starts) the title is
  spelled with glyph bitmaps `mavis.res` **12032 + (c − 32)** for each character c (printable ASCII), placed left to
  right starting at x = 136, y = 352, each glyph advancing by its own width, drawn behind other sprites; the previous
  title's glyphs are removed first. For a movie row the 5-space indent is stripped first. Then the list regains focus.
- **Play** (button, or double-click on a row = select + play): if a movie is paused → resume. Otherwise: a movie row
  plays that single movie; a category row plays its playlist from the first movie, each next movie starting
  automatically when the previous one ends successfully (its title is shown as it starts). While playing: Play
  disabled, Pause and Stop enabled; menu Pause, Go Back, Go To disabled.
  The list is hidden and these states are applied **even if the AVI fails to open**: the original then shows the
  video subsystem's error box(es) and stays in this "playing" state until the user presses Stop **[confirmed at
  runtime]**.
- **Pause**: pause; Pause disabled, Play and Stop enabled; marks "stopped by user" (no auto-advance).
- **Stop**, or end of the last movie: stop, rewind, close the video, restore the screen palette, show the list again,
  forget the playlist; Pause and Stop disabled, Play enabled; menu Go To enabled (Go Back per 03 §7.2).
- App deactivation pauses a playing movie and re-activation resumes it.

**Playing a movie**:
1. Movie number N = integer value of the two digits before `.avi` in the file name (`body05.avi` → 5).
2. Stop the current voice immediately.
3. Set the screen palette from the palette carried by `mavis.res` bitmap id **2508 + N** (ids 2509–2532 are 8×8
   bitmaps used only as palette carriers) and redraw the screen with it; the video is shown through the same palette.
4. Locate the AVI via the `avi` path (`[Paths] avi=`; the shipped INI points at a developer path, so the files are
   found on the disc `\AVIs` folder via the usual missing-file search — 03). If not found: message box and nothing plays.
5. Show the video, unscaled 320×240, in a child area at view coordinates (148,52)–(468,292); hide the movie list
   while playing.
6. Transport primitives: play, pause, stop (stop rewinds to start), play from/to frame.
Decode: Indeo 3.2 video + IMA ADPCM audio (e.g. via libavcodec). The ergonomics wizard plays `BODY%02d.AVI` the same way.
The disclaimer dialog shown before the viewer is specified in 03 §9.6.

### 3.5 FLC/FLI decoding **[confirmed]**
- Header magic 0xAF11 (FLI: speed field in 1/70 s → ms = speed×100/7) or 0xAF12 (FLC: speed in ms). Speed 0 → 50 ms.
- Frame chunk magic 0xF1FA. Sub-chunks: 4 COLOR_256, 11 COLOR_64, 7 DELTA_FLC, 12 DELTA_FLI, 13 BLACK, 15 BYTE_RUN,
  16 COPY; 18 (postage stamp) silently ignored. Any other sub-chunk type: a warning message box is shown and the chunk
  is skipped by its size; decoding continues. A frame chunk whose magic is not 0xF1FA is fatal for that animation
  (error, decoding stops). All 871 FLCs on the disc use only sub-chunk types 4, 7, 15 and 16, so neither case occurs
  with shipped data. (06p2 §1.2 agrees.)
- FLCs also appear embedded in container data objects (type 1, magic at offset 4).
- Palette chunks set the FLC's own palette (the palette of its frame buffer). What that palette does on screen depends
  on whether the sprite is in "remap" mode — see 4.2/4.3. Game animation sprites are always in remap mode.
- Palette index 0 is transparent when an FLC is used as a sprite over a background.

---------------------------------------------------------------------------------------------------
## 4. Rendering model

### 4.1 Window and display mode **[confirmed]**
- Main window client 640×480. Windowed by default.
- INI `[Undocumented] SwitchMode` (default 1 when absent; the shipped INI sets 0): when non-zero, the program switches
  the display to exclusive full-screen 640×480 at **16 bpp** whenever it becomes active (repeated on every activation; the
  original has no reachable code that explicitly restores the desktop mode — left to the system); on failure it shows "Unable to initialize DirectX 6. Starting in windowed mode." DirectDraw was
  used only for this mode switch — never for drawing.

### 4.2 Compositor **[confirmed]**
- One offscreen 8-bit indexed frame buffer the size of the client area, holding a z-ordered list of sprites (backgrounds,
  hotspot animations, text images, FLC players…). Its colour table is always the current screen palette (4.3).
- Changes mark dirty rectangles (the shell allows 50). Dirty rectangles are clipped to the buffer and widened
  horizontally to 4-pixel boundaries (left rounded down, right rounded up to a multiple of 4).
- An update redraws, for each dirty rectangle, every sprite intersecting it in z order, then copies the rectangles
  to the window. Window paint requests copy from the buffer.
- **Transparency** is a per-sprite *key value* (a raw pixel value, never an RGB colour) plus an on/off flag. The
  creating code fixes both per **sprite class**; this table is the single rule used by all specs
  **[confirmed in code; confirmed at runtime for the shell rows]**:

  | Sprite class | Transparency | Examples |
  |---|---|---|
  | Screen / game backgrounds | **off** (opaque) | 11001, 11022, 2634 |
  | Shell menu bar and title bar (`MENUBAR`, `TITLEBAR`) | **off** (opaque, drawn like a background) | 3160, 12159 |
  | Shell rollover popup labels (`POPUP`) | **off** (opaque; all four frames) | 1290, 1291, 12153, 12154, 12175, 1294 |
  | Shell screen buttons / hotspots, sub-menu titles, menu items, title-bar buttons (four-frame button sprites) | on, key **0** (set explicitly, independent of the image) | classroom hotspots, 12015, 1152, 12149/12150, 12017, 1277, 1057, 1154 |
  | Custom controls of the control library (push buttons, radios, list scroll-bar parts) | on, key **0** | 12031, 1020, 20, 21, 23, 1293 |
  | Game-layer FLC sprites | on, key **0** | glyphs, gauges, hands, pie |
  | "Sheet sprites": bitmap sprites built from a container DIB sliced into cells/frames by the sprite layer (classroom whiteboard board and its overlays/glyphs, credits pieces, speed/timer digit sprites, VCR title glyphs, game letter sheets) | on, key = the DIB's **first stored pixel** (bottom-left pixel of a bottom-up DIB); the creator may switch it off | 2633 → 33, 2635 → 223; 2494–2503, 2642, 2636–2638 → 0; 3200 → 235 but Chameleon switches transparency off (06p1 §1.2) |

  Only the last row uses the first-pixel rule. Many shell bitmaps have a non-zero first pixel (e.g. 3160, 12159,
  12017, 12149, 12150 → 232; 1290/1291/12153 → 234; 12154 → 196; 12175 → 183; 1294 → 184; 20, 23 → 238;
  1293 → 239); with the correct rule above they are drawn opaque (bars, popups) or with index 0 as key (buttons,
  menu art, scroll parts — most of which contain no index-0 pixel, so they appear as solid rectangles; 20/21
  have transparent magenta corners). Keying them on the first pixel is wrong (it punches out their backing
  colour and shrinks their hit area to the glyph pixels).
  - Remapped FLCs (4.2.1) test the key on the sprite's *raw* pixel before translation.
  - Bitmap sprites are permanently converted (4.2.1): the key is converted with the same table (new key =
    table[old key]) and afterwards a pixel is transparent iff its converted value equals the new key. In the normal
    case the key colour sits at the same index in the screen palette (magenta at 0 in both) and the key is unchanged;
    if another opaque colour of the sprite converts to the same screen index as the key colour, those pixels become
    transparent too (faithful edge case).
  By art convention index 0 is magenta (255,0,255) in 637 of 742 bitmaps, black in 100 (opaque full-screen art), white
  in 5.
- Hit-testing of hotspot buttons also uses "pixel index ≠ 0" (`03`).

#### 4.2.1 How sprite colours reach the frame buffer
Every sprite image carries its own 256-entry palette (DIB colour table, or the palette loaded from FLC colour chunks).
The frame buffer only holds indices into the screen palette, so the original reconciles the two as follows:

| Sprite kind | What happens | Result |
|---|---|---|
| Screen / game **background** bitmap | Copied as raw indices; its palette *becomes* the screen palette (4.3) | exact |
| **Bitmap sprite** (container DIB used as a sprite or animation strip: buttons/hotspots, credits pieces, gauge digits, etc.) | When the sprite is added to the stage, its pixels are **converted once, permanently** to the screen palette with the nearest-colour rule below, and its palette is replaced by the screen palette. Afterwards it is copied as raw indices. The transparent key value is converted through the same table (see Transparency above) | ≈ own colours |
| **Game animation FLC** (all FLC sprites created by the game-object layer: letters/glyphs, gauges, capsules, compass, creatures, reward/fail animations, both from containers and from disk) | Put in **remap mode** with transparency on. At its first draw onto the stage (and again whenever the screen palette changes) a 256-entry translation table is built from the FLC's palette to the screen palette with the nearest-colour rule; every frame is copied through that table (pixels whose raw value equals the key, 0, are skipped). FLC colour chunks never change the screen palette | ≈ own colours |
| Other FLC sprites (only the FLIC screen-transition player; unused by shipped scripts) | Not in remap mode: copied as raw indices, and its colour chunks *request* a screen-palette change, which is honoured only if the screen palette is not locked (4.3) | depends on lock |
| Custom controls drawn by the control library (push buttons, lists, edit fields in CONTROLS / property pages) | Drawn by the OS as palette indices into the realized screen palette (identity index table) — no translation | raw indices |
| Smacker movies, AVI | Outside the compositor (3.2, 3.4) | own palette |

**Nearest-colour rule** (used for both the one-time conversion and the translation table):
- For source palette entry *i* with colour *c*: if the screen palette entry at the same index *i* has exactly colour
  *c*, map *i → i*.
- Otherwise search screen-palette entries 0…255 in order for the minimum squared RGB distance
  (ΔR²+ΔG²+ΔB²); the first entry reaching the minimum wins; stop early as soon as a distance² below 2 is found.
- A translation table that turns out to be the identity is not used (plain copy).

Caching / timing details: the translation table of a remap-mode FLC is rebuilt only when the screen palette changes
(not when later frames of the FLC load a new palette — such mid-animation palette changes have no visible effect).
Bitmap sprites are converted against the screen palette current at the moment they are added; if the screen palette
changes later while they stay on the stage they are *not* re-converted. Quirk: in the transparent remapped copy, a
non-transparent last pixel of a row that follows a fully transparent stretch can be written untranslated (minor
artefact; optional to reproduce).

Measured effect on the disc's art: sprites whose palettes differ from their game's background (Penguin glyph FLCs,
Creature Lab gauge/capsule/tube FLCs, Fly compass FLCs) translate with mean colour error ≤ 2.4 and maximum ≈ 30
(RGB units, Euclidean) — visually the same as drawing them with their own palette. Copying them as raw indices
(no translation) produces noise, which the original never does.

Recommended reimplementation (exact): keep the 8-bit indexed frame buffer and screen palette, implement the
conversion/translation above, and convert to true colour at present time. Acceptable approximation: draw every sprite
with its own palette in true colour (differences are at most a few RGB units except the rare ≈30 outliers), but
backgrounds must still define the screen palette for anything drawn as raw indices (custom controls, sprites in the
raw rows of the table).

### 4.3 Screen palette rules **[confirmed]**
- At start-up the screen palette is all black.
- Loading a screen's BACKGROUND bitmap (or a game view's / Game Hall's background) makes that bitmap's 256-entry
  palette the screen palette, then **locks** it: later palette *requests* (only issued by non-remap FLC sprites,
  4.2.1) just trigger a redraw and do not change colours until the next explicit screen-palette change.
- Explicit screen-palette changes: screen background loads (scripts, Game Hall, game views), credits (background
  2634), the video viewer (2508+N carrier), Smacker movies (their own palette for their own pixels only, §3.2 — the screen palette itself is not changed). No game sets the screen
  palette from a sprite; sprites never write colours into the screen palette (no merging into spare/reserved entries).
- Each palette change bumps a version that invalidates the FLC translation tables (4.2.1).
- Palette-device detail (only relevant when emulating 8-bit display): the original builds an identity palette where
  entries 0–9 and 246–255 keep the system's static colours and only entries 10–245 come from the art; on non-palette
  displays all 256 come from the art. The nearest-colour search runs over all 256 entries of whatever the screen
  palette holds. A true-colour reimplementation can use all 256 art entries.
- No palette cycling or fade effects exist; the "animate palette" mechanism is only used to set palettes.
- Dialogs and property pages: the graphic dialogs' background boards (e.g. 13100, 13114) are drawn with the
  **board bitmap's own colour table** (RGB colours, no palette-index remap) after the screen palette has been
  selected into the dialog's device context **[confirmed in code]**. On a true-colour display the board
  therefore shows its exact own colours regardless of the game palette — e.g. board 13114 index 133 =
  (108,106,116) appears as exactly that colour over Shark Attack (whose palette has no such colour; a
  nearest-colour remap would give (123,115,132)) **[confirmed at runtime]**. (On an 8-bit display GDI would
  map them to the nearest screen-palette colour; device artefact, not to be reproduced.) A reimplementation
  should draw dialog boards in their own colours, never remapped into the screen palette **[recommendation]**.

### 4.4 Bitmap conventions **[confirmed]**
- Container DIBs: BITMAPINFOHEADER + 256-entry palette + bottom-up 8-bit pixels (4 one-bit DIBs exist). Rows padded
  to 4 bytes. All container bitmaps on the disc are bottom-up; a loader should still accept top-down (negative height) DIBs.
- Push-button art: vertical strip of equal frames (`03`).

### 4.5 Fonts **[confirmed]**
Global font set (created at start-up, default charset):
| # | Face as requested | Height | Width | Weight | Main users |
|---|---|---|---|---|---|
| 0 | "Courier New Bold" (→ Courier New) | 16 px cell | 8 | normal | typing text, normal size |
| 1 | "Courier New Bold" (→ Courier New) | 18 px cell | auto | normal | typing text, large size |
| 2 | Times New Roman | 12 pt-ish (char height 12) → **line pitch 14 px** (cell height incl. internal leading) | auto | normal | most dialogs, lists, prop pages |
| 3 | Times New Roman | char height 18 | auto | normal | numeric spin edits, some dialogs |
| 4 | Arial | char height 12 | auto | normal | misc |
| 5 | Arial | char height 12 | auto | bold | game text (Sub) |
| 6 | "Courier New Bold" (→ Courier New) | 14 px cell | 8 | bold | misc |
"Height" for 0, 1, 6 is a cell height (positive value); for 2–5 a character height (negative value). The face name
Creation parameters: weight 0 ("don't care") for slots 0–4, 700 for 5–6; default charset/precision/quality
(not proof quality); pitch/family = variable pitch, any family **[confirmed]**. "Courier New Bold" is not a family
name; on Windows it resolved to bold Courier New, but generic matching may fall back to a proportional sans
(observed under Wine), so **an engine must map slots 0, 1 and 6 explicitly to a bold fixed-pitch font** (03 §1 step 5).
Multi-line text in slot 2 (help strip, wizard panels, lesson Mavis panel, Mavis-says boxes, list rows) advances
**14 px per line** **[confirmed at runtime: login help 334/348, Mavis panel 67/81/95/109, boxes 176/190/204]**; a
substitute font must use this pitch even if its own metrics say 13.
Typing-font substitute metrics (small 8×16, large 10×18 — large width inferred) and characters-per-line rules: 04 §6.2.
Other fonts: bold Arial (requested as "Ariel", a typo → system substitute) sized to key-cap images for the keyboard
proficiency chart; bold Times New Roman sized to an image height for printed certificates/reports.

### 4.6 Cursors **[confirmed]**
- Default: system arrow. Wait cursor during long loads (screen/feature load).
- One custom cursor resource in the executable (group cursor id 30883): 32×32 monochrome pointing hand, hotspot (0,0).
  Used **only** by the ergonomics checklist over its selectable pictures (arrow elsewhere). Hotspots, buttons and
  menus do **not** change the cursor: the executable contains no other cursor-setting code, and the control library's
  per-button cursor option is never used.
- System "help" arrow shown in the Game Hall in help mode.

---------------------------------------------------------------------------------------------------
## 5. Credits screen **[confirmed]**
Reached from the login screen's Exit button (script `mvCredit.fsc`, feature `Credits`); ends by exiting the program.

Assets (`mavis.res` bitmaps unless noted):
| Id | Size | Role | Placement |
|---|---|---|---|
| 2634 | 640×480 | background; its palette becomes the (locked) screen palette | (0,0), bottom |
| 2635 | 640×480 | frame overlay, transparent window rows 33–445 | (0,0), top-most |
| 2636 | 488×228 | title logo | (89,117), scrolls |
| 2637 | 488×26 | caption above the credits | appears at (89,352), scrolls |
| 2638 | 415×29 | closing caption | (89,139) in the name phase |
| 2533 + (c − 32) | ~8×17 each | glyph for printable ASCII character c | name phase |
| `credname.BMP` (disk, anim dir) | 488×3000 | the credits roll | x = 89 |
Music: `Credits.wav`, play once (music gate). The user record and INI are saved when credits start.

Timeline: a 20 ms timer; t = elapsed time in tenths of a second (integer).
- t < 31: background, frame, logo only.
- 31 ≤ t < 65: caption 2637 shown at (89,352).
- t = 65 and t = 723 exactly: nothing happens on that tick (both boundaries are excluded by the original's
  comparisons; the state simply carries over to the next tick).
- 65 < t < 723: credits roll shown; its top y = 380 − (t − 65) × 3380 / 658 (integer math), i.e. from y=380 to y=−3000
  over 65.8 s (~51 px/s, moving in ~5 px steps each 0.1 s). Logo follows at y − 263 and caption 2637 at y − 28. The
  frame overlay masks everything outside rows 33–445.
- t > 723: roll, logo and caption are removed; if the current user name is empty → exit now. Otherwise caption 2638
  appears and the user name (max 30 characters) is spelled out with glyph bitmaps, centred horizontally
  (x0 = (640 − total glyph width)/2), at y = (480 − glyph height)/2 − 62. Letter rule (faithful): on every 20 ms
  tick whose tenths value t satisfies (t − 723) mod 5 = 0, the next letter appears. Because t is an integer in
  tenths, each qualifying 0.1 s window contains several ticks, so letters appear in quick bursts (nominally up to 5
  letters 20 ms apart) every 0.5 s; in practice a 9-letter name completes in about 1 s (letters ≈0.1 s apart as
  observed) **[confirmed; runtime]**.
- t ≥ 790 (79.0 s): end → exit the program.
Input: the first click or key press jumps the clock to t = 723 (skip to the name); a second one exits immediately.
On teardown the user's music flag is cleared so background music is not restarted during exit.

---------------------------------------------------------------------------------------------------
## 6. Open questions
- Whether the original actually failed to open background music whose name came from `MUSICBKG.vcf` with a trailing
  carriage return (the parser keeps it); the reimplementation should trim. Same for `VCRAVI.vcf` file names. **[unknown]**
