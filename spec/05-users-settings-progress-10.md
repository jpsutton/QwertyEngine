# 05 — Users, Settings, Progress, Custom Lessons, Ergonomics

Scope: everything persistent and the non-typing features: user accounts and login, the per-user record
file, global system file, settings dialogs, progress reports and printing, the Custom Lesson Designer
and its lesson files, the ergonomics checklist, and web/registration leftovers.

Related specs (cross-reference, not duplicated here): `03` (shell, screen scripts, MAVIS10.INI, widgets),
`04` (lesson engine: lesson items, flags table, course progression, keystroke analysis), `06` (games),
`07` (audio/video: music list, voice-over ids, AVI playback, palettes), `08` (hub screens, Mavis panels).

Conventions: "u16"/"u32" little-endian unsigned. "STR n" = Mavis10.exe STRINGTABLE id n (decimal).
"DLG n" = Mavis10.exe RT_DIALOG id n. Colours given as Windows COLORREF 0x00BBGGRR and as RGB.
Facts are tagged **[confirmed]**, **[inferred]**, **[unknown]**.

---------------------------------------------------------------------------------------------------

## 1. Binary serialization format ("archive" format)

All persistent files use the binary object-archive format of the Microsoft Foundation Classes library
(32-bit, ANSI build). Below it is simply called "the archive format". The engine must read AND write it
byte-exactly to stay compatible with original files. **[confirmed]**

### 1.1 Primitive encodings
- Integers: little-endian. Most numeric fields are written as u16 even if they are ints in memory
  (truncate on write, zero-extend on read). **[confirmed]**
- Raw blocks: written verbatim with the given length. **[confirmed]**
- Timestamp: u32 = C `time_t` (seconds since 1970-01-01 UTC). **[confirmed]**
- String (ANSI, Windows-1252, no terminator; written `str` below):
  - length < 255: `u8 len` + bytes
  - length < 0xFFFE: `u8 0xFF`, `u16 len` + bytes
  - else: `u8 0xFF`, `u16 0xFFFF`, `u32 len` + bytes
  - Reader should also accept the Unicode marker form (`0xFF`, `u16 0xFFFE`, then a length in the same
    scheme, then UTF-16LE chars) and convert; writers never emit it. **[confirmed]** (standard MFC)
  - Line breaks inside lesson texts are a single CR (0x0D). **[confirmed from disc samples]**
- Element count (used by string arrays): count < 0xFFFF: `u16 count`; else `u16 0xFFFF`
  + `u32 count`. **[confirmed]**
- String array: element count (as above) followed by that many strings. **[confirmed]**

### 1.2 Object references
Polymorphic objects ("objects" below) are written with a tag that identifies their class. The writer keeps
a counter `nextIndex` starting at 1 and a table of already-written classes/objects; classes and objects
share this index space. **[confirmed]**

```
write_object(obj):
    if obj is null:                 write u16 0x0000
    elif obj already written:       write u16 objIndex            (index < 0x7FFF; else 0x7FFF + u32)
    else:
        cls = class_of(obj)
        if cls already written:     write u16 (0x8000 | clsIndex)  (big form: u16 0x7FFF + u32 0x80000000|idx)
        else:
            write u16 0xFFFF
            write u16 schema
            write u16 len(className) ; write className bytes (no terminator)
            clsIndex = nextIndex++
        objIndex = nextIndex++
        write the object's fields (see per-class layouts)
```
Reader mirrors this (index 0 = null; tag 0xFFFF = new class description; tag with bit 15 set = known
class index; otherwise back-reference). Class names and schemas used: **[confirmed]**

| Class name (on disk) | Schema | Used for |
|---|---|---|
| `CUser` | 50 | user identity & goals |
| `CSettings` | 90 | per-user preferences |
| `CScript` | 50 | per-user course position (NOT a screen script) |
| `CStats` | 60 | per-user statistics |
| `CErgonomicsSettings` | 50 | ergonomics checklist answers |
| `CLesson` | 50 | lesson definition (custom lessons, recent-lesson list) |

All schemas are "versionable": a schema mismatch must not reject the file. If the original failed with a
schema error it fell back to default-constructing the object and reading its fields anyway; any other
read error shows STR 41257 ("not a … user file") and the object stays at defaults. **[confirmed]**

---------------------------------------------------------------------------------------------------

## 2. Files on disk

User directory `U` = MAVIS10.INI `[Paths] user=` (default: current directory). Data directory `D` =
`[Paths] data=`. (INI: `03 §2`.) **[confirmed]**

| Path | Written | Format |
|---|---|---|
| `U\<Full Name>.rec` | yes | user record (§3) |
| `U\system.msy` | yes | system settings (§4); name from STR 7801 |
| `U\custom\*.mcq` | yes | custom QWERTY lesson (§6) |
| `U\custom\*.mct` | yes | custom 10-key lesson (§6) |
| `U\custom\ToDelete\*.mc?` | yes | deleted custom lessons awaiting undelete (§6.5) |
| `MAVIS10.INI` | yes (keys below) | INI |
| `D\MusicBkg.vcf` | read | music list (`07 §2.3`) |
| `<exe dir>\mavis.htm` | created if missing | start page for "LaunchBrowser" (§10) |
| exported `*.rec`, `*.mcq/*.mct`, imported `*.txt` | user-chosen paths | as above / plain text |

**Folder-name case [confirmed in code; confirmed at runtime]:** the original builds these paths with the
literal spellings `custom` and `ToDelete` and relies on the case-insensitive Windows file system. The disc
ships the folder as `MavUser\Custom` and original user folders use that spelling, so the lookup **must be
case-insensitive** (`custom`, `Custom`, `CUSTOM` … all name the same folder; likewise `ToDelete`). When no
folder of that name exists in any case, the original creates it spelled exactly `custom` (and `ToDelete`
inside it). A reimplementation on a case-sensitive file system should search the user directory for an
existing entry matching case-insensitively, use it as found, and create `custom` only if none exists.
INI keys touched by this subsystem: **[confirmed]**
- Read `[Digital] status`: value `0` or `OFF` means digital audio disabled (affects defaults of sound,
  music, voice).
- Read `[BackgroundMusic] file` (default `Easy.wav`) → default music file for new users.
- On logout write `[Midi] status` = `1`/`0` from the user's "music on" setting and
  `[BackgroundMusic] file` = the user's chosen music file.
- `[Undocumented] SwitchMode` (default 1): screen mode (full screen 640×480 = 1) for ALL users (`03 §4`).
  Read at start-up into "current mode" and "desired mode"; the User tab's Full On/Off (§5.4) changes only
  "desired mode" (and the per-user field of §3.3 #3); at program exit "desired mode" is written back to
  `[Undocumented] SwitchMode` (key/section names STR 7552/7553). So the INI value wins and a change takes
  effect at the next start (STR 7554). The per-user field is written but never read. **[confirmed]**

User filenames are `<full name>.rec`, where full name is the trimmed name typed at registration. Names may
contain letters, digits, spaces and hyphens only (any other punctuation → STR 63692). A name whose file
already exists is rejected (STR 75). Case-insensitive uniqueness in practice (Windows FS). **[confirmed]**

---------------------------------------------------------------------------------------------------

## 3. User record file (`*.rec`)

### 3.1 Top-level layout **[confirmed]**
```
str      signature            = "Mavis900"       (must equal exactly, else "not a user file")
object   CUser
object   CSettings
object   CScript
object   CStats
object   CErgonomicsSettings
u16      recentCount          (0..10)
recentCount × object CLesson  (most recent first)
```
With the object-tag rules of §1.2 a freshly written file therefore contains: new-class headers for the
first five objects (class/object indices 1/2, 3/4, 5/6, 7/8, 9/10); the first CLesson has a new-class header
(class index 11, object 12); each further CLesson is tagged `0x800B`. **[confirmed]**

Validity test used when listing users: file opens, first string == "Mavis900", the CUser object reads
without error. The display name is the CUser full name read from the file (not the filename). **[confirmed]**

### 3.2 CUser fields (in stored order) **[confirmed layout; meanings as tagged]**
| # | Type | Meaning | Default |
|---|---|---|---|
| 1 | u16 | keyboard style: 0 = standard 101-key, 1 = MS Natural (ergonomic) | 0 |
| 2 | str | first name = full name up to first space | "" |
| 3 | str | remainder after first space | "" |
| 4 | str | full name (identity, filename) | "" |
| 5 | str | unused (always empty) **[inferred]** | "" |
| 6 | u16 | age group: 0 = Youth, 1 = Teen, 2 = Adult (`04 §4.1`) | 2 |
| 7 | u16 | **placementPending** (`04 §7`, `08 §2.4`): 1 = the next Lesson-Area visit offers the placement test. Lifecycle below | 0 (new user: 1, see below) |
| 8 | u16 | user state: 2 = new-user defaults applied (set just before the registration wizard; reaches the disk only through the saves that end registration), 3 = user loaded from disk. Registration ends by re-loading the saved file (§5.1), so **every signed-in user — including one created in this session — has state 3**, and every later save writes 3 **[confirmed in code; confirmed at runtime: new user via USE DEFAULTS → record written at creation 2, record at logout 3]**. Effect: classroom whiteboard not drawn while 2 (`08 §2.3`) | 0 |
| then for mode m = 0 (typing) and 1 (10-key), five u16 each, interleaved per mode: |
| 9+5m | u16 | **level**[m] 0 Beginner / 1 Intermediate / 2 Advanced (`04 §2` tier, `04 §7`) | 0 |
| 10+5m | u16 | **lesson goal G**[m] (adaptive, `04 §4.2`, `04 §9.4`); never below the level's required speed | T[level][m] |
| 11+5m | u16 | **accuracy goal**[m] % (`04 §4.2`; no UI) | 90 |
| 12+5m | u16 | **known-keys count N**[m] (`04 §4.3`) | 0 |
| 13+5m | u16 | **user goal**[m] (WPM for m=0, KPM for m=1; registration wizard / User tab; "Goal achieved", `04 §9.5`) | T[level][m] |

Order on disk: …, level0, G0, acc0, N0, goal0, level1, G1, acc1, N1, goal1 (loop over mode, five fields
each). Fallback table T[level][mode]: level 0 → (20 WPM, 100 KPM); 1 → (30, 150); 2 → (45, 225).
**[confirmed]**
Not stored: the required speed / required accuracy per level are re-read from the INI
(`[Mavis Beacon 10] LessonReq…`, defaults speed 10/20/25 typing, 90/95/100 10-key, accuracy 50/60/70 —
`04 §4.1`) whenever age group or mode changes. **[confirmed]**
**placementPending lifecycle [confirmed]:** (1) *course initialisation* — run when a user is loaded, when
a new user is created (§5.1, before the registration wizard) and when the typing mode is switched (§5.4) —
sets it to 1 if the current mode's chapter = 0 **and** level = 0, else 0; a new user therefore starts with 1;
(2) placement prompt (`04 §7`): *Test Typing Level* → 1, *Go to First Lesson* → 0; (3) opening the lesson
screen when the level ≠ 0 → 0; (4) the end of any lesson played in course mode (including the placement
test itself) → 0 — **after** that lesson's end-of-lesson save, so the record written at the end of the
placement test still holds placementPending = **1** (CUser field #7 = 01 00; file offset 30 for a one-letter name); the next save writes 0
(`04 §7.1`) **[confirmed in code; confirmed in data: `A.rec`, `C.rec`]**; (5) "retake placement" after
too many failures (`04 §8.2`) → 1. The registration wizard
itself never writes it.

**New-user defaults [confirmed]:** CUser as in the tables (levels 0, G and user goal from T for level 0,
then the registration goal page overwrites the user goal); CScript all zero for both modes (chapter 0,
sub 0, all counters/flags 0) **except savedQuizSub**, gameDrift 0; CStats empty; ergonomics defaults (§3.6); no recent lessons.
**savedQuizSub of a new user [confirmed in code; confirmed at runtime]:** the course reset run for a new
user does not touch savedQuizSub, and the program never resets it on a user switch: it lives in one
program-wide object that is zeroed (mode-0 slot) only at program start and otherwise changes only when a
record is loaded or when the quiz-requirement check stores the current sub (`04 §8.2`). A new user
therefore gets **whatever value the previously loaded/created user of this program run left in memory**,
for each mode — 0 if no user has been loaded since start-up. Runtime: new users `Pat` and
`Maximilianus Long`, created after user `Zed` (savedQuizSub[0] = 3) had been loaded, were written with
savedQuizSub[0] = **3** (file offset 170 of `Pat.rec`), mode 1 = 0. For byte-identical records keep one
in-memory savedQuizSub pair across user switches (load overwrites it; creating a user keeps it). The value
has no visible effect for a new user: it is only read when leaving extra practice, which is always
preceded by the check that stores a fresh value **[inferred from the code paths]**.
Known-keys count on login: kept as loaded; for a brand-new user it is set per mode to the level reset value
(`04 §4.3`: 0/30/59 typing, 0/11/11 10-key). (The original only re-initialises when the in-memory value is
−1, which never happens after a load because the value is stored as u16.) **[confirmed]**

### 3.3 CSettings fields (in stored order) **[confirmed layout]**
| # | Type | Meaning | Default |
|---|---|---|---|
| 1 | u16 | unused (never read) | 1 |
| 2 | u16 | unused (never read) | 1 |
| 3 | u16 | full-screen choice from the User tab (written, never read; see §2 SwitchMode) | 1 |
| 4 | u16 | typing mode: 0 Standard (QWERTY), 1 10-key | 0 |
| 5 | u16 | unused (never read) | 1 |
| 6 | u16 | game frequency in course: 0 never, 1 sometimes, 2 often | 1 |
| 7 | u16 | feedback **strictness** (`04 §9.3`; no UI, never changed) | 0 |
| 8 | u16 | typed-text display: 0 below example line, 1 overstrike | 0 |
| 9 | u16 | lesson font: 0 small, 1 large | 0 |
| 10 | u16 | sound effects: 0 off, 1 on (no digital audio), 2 on (digital) | 2 if digital enabled else 1 |
| 11 | u16 | unused (never read) | 0 |
| 12 | str | background music file name | INI `[BackgroundMusic] file` |
| 13 | str | last folder used for custom-lesson text files | "" |
| 14 | 32 bytes | option flags S0..S15 (16 × u16) | see below |

Option flags S0..S15 (u16 booleans, stored in this order at byte offset 2·i of the 32-byte block).
Their meanings and how they combine with lesson-definition flags into the lesson option flags L0..L15
are defined in the single flag table of `04` (owner of S/L/F semantics). Storage facts here: **[confirmed]**
| Flag | UI (§5.4) | Default |
|---|---|---|
| S0, S1, S2, S6, S11, S14, S15 | none | 0 |
| S3 | none | 1 |
| S4 | Timer On/Off | 1 |
| S5 | none (speed-gauge option, `04 §11`) | 1 |
| S7 | Spacing One (1) / Two (0) | 1 |
| S8 | Hands On/Off | 1 |
| S9 | Backspace Off (1) / On (0) | 0 |
| S10 | EOL On (1) / Off (0) | 1 |
| S12 | Music On/Off | 1 if digital audio enabled else 0 |
| S13 | Voice On/Off | 1 if digital audio enabled else 0 |

### 3.4 CScript = per-mode course progress (`04 §8.1`) **[confirmed]**
```
i16  gameDrift                 adjusted ±1 each time a lesson is regenerated (Start Over / Skip);
                               only read by an unreachable game-weighting routine — keep, otherwise ignore.
                               Reset to 0 by every course (re)initialisation: loading the record at login,
                               creating a user, switching the typing mode [confirmed in code] — so the saved
                               value only counts regenerations since the last login (−1 when the regenerated
                               item's window type < 4, +1 otherwise). No visible effect; byte-exactness of
                               this field is not required.
for m in (0,1):                (all u16; booleans 0/1)
    reserved[m]                never initialised or read by the original (garbage); write 0
    chapter[m]                 04 §8.1 chapter
    sub[m]                     04 §8.1 sub
    failCount[m]               04 §8.2
    remedialStage[m]           0..3, 04 §8.2
    detourActive[m]            04 §8.4 (history kind 1 while set, §3.5)
    returnChapter[m]           04 §8.4
    proficiencyPending[m]      04 §8.2 (history kind 4 while set, §3.5)
    inExtraPractice[m]         04 §8.2
    savedQuizSub[m]            04 §8.2
```
Not stored (session only, reset at start-up): the "promoted to intermediate/advanced" flags, the
"too many failures" flag, and the **5-lesson goal-test counter** of `04 §2.1` (one counter for the whole
program run, not per user or mode, initial value 4). Placement pending, level, lesson goal G and known-keys
count N live in CUser (§3.2). **[confirmed]**
A typing-mode switch (User settings page §5.4, or the temporary switch of Check-Out Time, `06p1 §4.1`) never writes
chapter/sub/counters of either mode: course initialisation without reset only re-evaluates placementPending and resets
gameDrift and the session-only flags. In particular Check-Out Time leaves chapter[1] as it was (0 for a user who never
used the 10-key course) **[confirmed in code; confirmed at runtime]**.

### 3.5 CStats fields **[confirmed layout]**
```
for m in (0,1):
    u16  keyAnalysisCount[m]            number of analyses merged into the persistent key array
    u32  totalTypingMs[m]               all typing time in this mode, milliseconds
    u16  historyCount[m]                0..75
    u16  recentCount[m]                 0..5
    Triple last[m]                      most recent non-speed-test result
    recentCount × Triple                last ≤5 non-speed-test results, oldest first
    Triple recentSum[m]                 element-wise sum of the recent list
    2532 bytes keyProficiency[m]        1266 × u16 persistent key-statistics block, layout §3.9
    historyCount × HistoryRecord        oldest first
u32  gameRotation                        default 0xFFFFFFFF; Far Off Adventures destination rotation — the game
                                         reads r, uses dest = (r + 1) mod 3 and stores dest + 1, so destinations
                                         cycle 0, 2, 1, … (`06 part 2 §4.2`)

Triple        = u32 errors, u32 elapsedMs, u32 keystrokes          (12 bytes)
HistoryRecord = u32 errors, u32 elapsedMs, u32 keystrokes, u32 time_t,
                u32 kind, u32 reserved1, u32 reserved2, u32 goalAtTime,
                str lessonTitle, str lessonKeys
```
`reserved1/2` were never initialised by the original (garbage); write 0, ignore on read. **[confirmed]**
`lessonTitle` / `lessonKeys` are the title and `keys` field (`04 §2` #3, #13) of the **current course
lesson** at the time of recording — also for speed tests. **[confirmed]**
`last`, `recent` and `recentSum` cover every recorded result except speed tests (which result types are
recorded: §7.1). History records exist only for kind > 0. Record `kind`: 0 = not a course quiz (custom
lesson, replay, non-quiz course lesson — never stored in history), 1 = course quiz during a remedial
detour, 2 = speed test, 3 = course quiz, 4 = proficiency lesson (proficiencyPending set), 5 = quiz at
Advanced level. Precedence when several apply: speed test (2) > 5 > 4 > 1 > 3. **[confirmed]**

### 3.6 CErgonomicsSettings **[confirmed]**
14 items × 5 **bytes** (items 0 and 13 are placeholders):
`extra, rating, slotRating[0], slotRating[1], slotRating[2]` — **byte 1** `rating` = rating of the chosen
picture (0 = ergonomically correct, 1/2 = poorer, 3 = unanswered); **byte 0** `extra` default 3, copied in
and out by the wizard but never read or changed **[confirmed in code; confirmed in data: `Zed.rec` after
answering question 1 with picture 3 holds item 1 = 3,2,1,0,2]** (earlier versions of this spec had the
first two bytes swapped);
`slotRating[k]` = rating of the picture shown in slot k. Defaults (slotRating per item 0..13):
`333,102,012,201,021,120,201,120,012,210,102,012,120,333`; rating and extra default 3.

### 3.7 CLesson (also the custom-lesson file body) → §6.2

### 3.8 When the record is written **[confirmed]**
After registration completes; after each lesson/test that changed stats; on OK of the Settings sheet;
on logout (switching user, User Manager actions, exit). Saving is skipped if no user is logged in or the
name is empty. Files are written with create/truncate; read-only attribute is cleared first.
**Logout save only [confirmed in code; confirmed at runtime]:** right before a logout save, if the course's
current item has window type < 3 (INTRO/DRILL/PROF), sub[current mode] is set to 0 (`04 §8.2`), so a user
who leaves while the next lesson is an INTRO/DRILL/PROF lesson restarts the chapter at its INTRO lesson.
Example (user W, chapter 1, lessons 1–3 done, then START AS A DIFFERENT USER): saved chapter[0] = 1,
sub[0] = **0**.

### 3.9 Key-statistics block (`keyProficiency`, 1266 × u16 per mode) **[confirmed]**
The persistent block (and the in-memory "last analysis" and "session" blocks of `04 §10.3`, which have the
same layout) is an array `K[0..1265]` of u16. Merging (`04 §10.3` step 5) runs over `K[0..1264]`.
"Class index" = the keymap index of `04` Appendix A (letters a..z = 0..25, digits 0..9, punctuation
0..21). Typing mode:

| Index range | Count | Content (per key unless noted) |
|---|---|---|
| 0–25 | 26 | letter score (= letter speed × lower-case accuracy / 100) |
| 26–51 | 26 | letter speed (keys/min metric of `04 §10.3`, capped 255) |
| 52–61 | 10 | digit speed |
| 62–83 | 22 | punctuation speed |
| 84–109 | 26 | lower-case letter accuracy % (0 = no data) |
| 110–135 | 26 | upper-case letter accuracy % |
| 136–161 | 26 | unused (0) |
| 162–171 | 10 | digit accuracy % |
| 172–193 | 22 | punctuation accuracy % |
| 194–197 | 2×2 | hand accuracy %, index 194 + case·2 + hand (hand 0 left, 1 right) |
| 198–215 | 2×9 | finger accuracy %, 198 + case·9 + finger (finger 0–8 as numbered in `04` Appendix A) |
| 216–225 | 2×5 | row accuracy %, 216 + case·5 + (row − 1) (rows 1–5 as numbered in `04` Appendix A) |
| 226–329 | 4×26 | Shift-key mistakes |
| 330–433 | 4×26 | unused (0) |
| 434–537 | 4×26 | mistake latency, % of total |
| 538–641 | 4×26 | Dropped-key mistakes (incl. "doubled" quirk) |
| 642–745 | 4×26 | Doubled-key (never written, 0) |
| 746–849 | 4×26 | Transposition, % of total |
| 850–953 | 4×26 | Overlap (never written, 0) |
| 954–1057 | 4×26 | Wrong Row mistakes |
| 1058–1161 | 4×26 | Wrong Column mistakes |
| 1162–1265 | 4×26 | Mirror Image mistakes |

Every "4×26" counter group is indexed `base + slot·26 + classIndex`, slot 0 = lower-case letters,
1 = upper-case letters, 2 = digits (classIndex 0..9), 3 = punctuation (0..21). "case" for hand/finger/row
is 0 = unshifted, 1 = shifted. In 10-key mode the 11 keypad keys use the lower-case-letter positions at
their keypad class index (e.g. accuracy at 84 + index); only finger, mistake latency and transposition
are filled (`04 §10.3`). The Key Proficiency report (§7.5) reads accuracy from 84+/110+/162+/172+.

---------------------------------------------------------------------------------------------------

## 4. System file `system.msy` **[confirmed]**
Written WITHOUT any object tag — just the fields:
```
u16      unknown (0)
str      unknown ("")
str      speed-test content folder  = D + "\" + "SpeedTst"   (STR 7802)
str      this file's own path        = U + "\" + "system.msy"
```
Loaded when the login screen opens; if it cannot be opened it is created (STR 7803/7804 on failure).
None of the fields influence behaviour in this version besides the path. Safe to regenerate.

---------------------------------------------------------------------------------------------------

## 5. Login, user management, registration, settings

### 5.1 Login screen (script LOGIN / extension LOGIN) **[confirmed]**
Controls come from the screen script (`03 §5`, `08`): list 1293, text 1007, buttons 12129 "Enter Classroom",
12511 Exit, 12164 User Manager.
- List contents: first entry STR 41316 `<Create New User>`, then all valid users' full names sorted
  case-insensitively.
- Enter Classroom is disabled until an entry is selected; double-click on an entry = Enter.
- Enter with `<Create New User>`: if a user is logged in, log them out (save); reset to the new-user
  defaults of §3.2 (age group 2, state 2; course initialisation sets placementPending = 1); run the
  Registration wizard (§5.3); on Finish (wizard OK; USE DEFAULTS ends the same way): save the new record
  (state 2 on disk), select the new name in the list, **log out** (which saves the record once more —
  still state 2 — and clears the in-memory user), then sign in exactly like "Enter with a name" below:
  load the just-saved file, which marks state 3 **[confirmed in code; confirmed at runtime]**; proceed to
  the classroom (script `mvToCls.fsc`, STR 7449). (Wizard cancelled: nothing is saved, no one is signed in.)
- Enter with a name: if that user is already loaded, continue; otherwise save/log out current, load the
  selected file, mark state 3, apply its music file, proceed to `mvToCls.fsc`.
- Exit: Quit dialog DLG 208. Yes = save the logged-in user, go to credits `mvCredit.fsc`; "Start As a
  Different User" (2070) = save the logged-in user and stay on the login screen; No = cancel. (The same
  dialog opened from inside the program — `03 §7.1` — additionally empties `custom\ToDelete` (§6.5) on
  Yes / Start As a Different User and, for the latter, navigates to `mvLogin.fsc`.) **[confirmed]**
- Hover help text (shown in text 1007): Enter STR 63660, list 63663, User Manager 63661, Exit 63662,
  default 63659. STRINGTABLE 63659 does not exist, so the default is an **empty** strip **[confirmed]**. The
  default applies whenever the pointer is not over an enabled control's visible part — in particular
  over the **disabled** Enter Classroom button (disabled controls report no hover), which clears the
  strip instead of keeping the previous text **[confirmed at runtime]**. Login voice-over on entry (`07`, `08 §1`).
- **There are no passwords.** DLG 204/205/206 (password-style edit fields) are never used — drop.

### 5.2 User Manager (script USRMAN) **[confirmed]**
List 1293 (same as login, without `<Create New User>`), buttons 12165 Import, 12166 Export, 12162 Remove
Student, 2202 Close (→ `mvLogin.fsc`). Export/Remove enabled only with a selection.
- Remove Student: Yes/No (DLG 209) with STR 7405; if confirmed: log out/save the current user if any,
  delete the user's `.rec` (failure → STR 7408), refresh list.
- Export: Save-As dialog, filter `Mavis User Record (*.rec)|*.rec||`, default name = existing file name;
  byte copy of the user's file.
- Import: Open dialog with the same filter; the chosen file must pass the validity test (else message
  "The selected file is not a user file…"); if a user with the same full name exists, Yes/No overwrite
  confirmation; copy the file into `U` keeping its file title, `.rec` extension.
- Hover help: Import 63665, Export 63666, Remove 87, list 63664, Close 63667.

### 5.3 Registration wizard (new user) **[confirmed]**
Runs after the new-user reset of §5.1 (so placementPending is already 1, §3.2; the wizard never changes it).
Seven pages. Page templates: DLG 124 (welcome), 109 (text entry), 114 (choice with 2-3 radio options),
130 (number entry), 12509 (finish).

**Wizard window (common to all graphic wizards of §5.3, §5.4, §6.6, §7, §8)** **[confirmed]**: a borderless
window whose size equals the current board bitmap, painted with that board; each page carries its own
board id and the window re-paints (and re-sizes to) the active page's board when the page changes. The
**page origin** (top-left of the page inside the window), per wizard **[confirmed in code; confirmed at
runtime where noted]**:
| Wizard | Page origin (window coords) | Page background |
|---|---|---|
| Registration (§5.3) | **(10,35)** | wizard board cropped from (10,35) **[runtime round 3: name edit border x 289, radios x 354, side pictures at client (117,87)]** |
| Settings (§5.4) | **(10,35)** | wizard board cropped from (10,35) |
| Progress (§7.2a) | **(10,35)** | wizard board cropped from (10,35) **[runtime: Key Proficiency markers]** |
| Custom-lesson wizard (§6.6) | **(10,29)** — the page is explicitly moved there (465×358) | wizard board cropped from (10,29) **[runtime: title edit / radios]** |
| Ergonomics (§8) | **(322,35)** — the page is explicitly moved there (368×357, clipped by the 640-px window) | **not** a crop: the page board `mavis.res` 12587 drawn at page (0,0) = window (322,35) |
A "page-relative" coordinate p is window coordinate p + origin; coordinates are window coordinates unless
"page-relative" is stated. (For the first three the original positions the page from the system dialog
metrics — default page position + (0,6), or + (−2,+2) when the system font is taller than 16 px — and paints
its background as the wizard board cropped at the origin, so on the target system the page sits exactly at
(10,35); earlier "(8,35)" measurements were 2 px off.)
Bitmap controls size themselves: every push button, picture button and radio loads the `ctrl.res` bitmap
whose id = its control id and, after any layout move, is resized to one frame of it (`03 §8.1`, `03 §8.5`);
so for these controls only the **top-left** given in this spec matters. Frame counts: push/picture buttons
4 frames; radios 5 frames of 15×10. **Tab buttons are radio buttons too** (settings 12580–12582, progress
1320–1322, ergonomics 12530/12531: `ctrl.res` strips 155 px high = 5 frames of 31 px), so radios and tabs
share one frame rule **[confirmed in code]**: disabled → 3; else checked (selected) and focused → **4**;
checked, not focused → **2**; focused, not checked → 1; otherwise 0. (Tab art: 0 grey "normal", 1 darker
grey-green, 2 light green, 3 brown, 4 white.) So the selected tab is frame 2, or frame 4 while it holds the
keyboard focus (e.g. right after it was clicked). Radios/tabs do not take focus on hover (only push buttons
do, `03 §8.5`). Child controls use the palette of
the board (`07`). The registration window is centred on the main window.

Boards: welcome `mavis.res` 124, name page 109, choice pages 114, goal page 130, finish 12509 (all
527×456). Side pictures (`mavis.res`, 140×188, transparent index 0) are drawn into the page at (50,40):
name page 63652, age page 63654, keyboard page 63655, mode page 63656, goal page 63653; welcome and finish
pages have none (their art is in the board). 63651 is unused.

Frame buttons (y = 410): USE DEFAULTS 1316 at x=53, PREVIOUS 1029 at x=241, NEXT 1317 at x=374, FINISH
9302 at x=374 (shown instead of NEXT on the last page). PREVIOUS disabled on page 0; USE DEFAULTS enabled
only on pages 2–5 (and on page 1 once a valid name is typed).

Page layout (page-relative; for radios and buttons only x,y are used, see above):
| Page type | Control | Rect x,y,w,h |
|---|---|---|
| all | text panel 1027: hint/help on pages 1–5, the **whole page text** on welcome (124) and finish (12509) | 31,278,430,43 |
| text (109) | prompt 1025 | 222,47,192,128 |
| text (109) | edit 1026 (read-only when the user already has a name) | 222,187,192,29 |
| number (130) | prompt 1025 | 219,47,207,114 |
| number (130) | edit 1026 | 294,176,65,28 |
| choice (114) | prompt 1025 | 216,46,216,109 |
| choice (114) | radios 1326/1327/1328 | 287,166 / 287,187 / 287,206, each 24×26 |
| choice (114) | option labels 1026/1028/1029 | 317,166 / 317,187 / 317,206, each 141×21 |
Only as many radio/label pairs as the page has options are shown. Text alignment **[confirmed in code
(template styles); confirmed at runtime]**: prompt 1025 is **top-aligned and horizontally centred** in its
rectangle (word-wrapped; first line top ≈ rect top + 4 with slot 3, line pitch 20; a prompt taller than the
rectangle clips at the bottom only); option labels are left- and top-aligned (ink starts ≈ 3 px below the
label rect top). Fonts **[confirmed at runtime]**: prompt
1025 and the text/number edit 1026 use `07` font slot 3 (large serif; edit text centred); the choice-page
option labels 1026/1028/1029 keep the dialog-template font **MS Sans Serif 8 pt**; the text panel 1027
uses `07` font slot 2 (Times New Roman, 12-px character height) — see "Text panel 1027" below
**[confirmed in code and at runtime: serif text in the panel]**.

**Text panel 1027 (all seven pages)** **[confirmed in code; DIALOG templates 124/12509/109/114/130]**:
- Every page template contains exactly one static 1027 (welcome and finish pages contain *only* that
  control — no prompt 1025, no picture). Whatever its template rectangle, each page moves it on
  initialisation to page-relative **(31,278), 430×43** = window (41,313)–(471,356) with the (10,35)
  origin. This is the rounded panel under the "Help Description" caption that is part of the board art.
  So STR 41327 (page 0) and STR 41328 (page 6) are shown **in this panel**, not in a larger area; the
  welcome/finish boards carry their large title artwork above it.
- Page 0 text = STR 41327, page 6 text = STR 41328, set once when the wizard is built; on pages 1–5 the
  same panel holds the page's hint/help string (table below).
- Font: `07` slot 2 (the standard dialog text font, applied to every custom text control of a Mavis
  page). Colour: **black** (0x00000000), background **transparent**: the panel first repaints the board
  pixels under its own rectangle, then draws the text on top.
- Layout rule (template style = centred text + vertically centred): word-wrap the text to the panel
  width (430 px), centre **each line** horizontally, then centre the **block** vertically in the 43-px
  height. If the wrapped block is taller than 43 px it is placed at the top and the overflow is
  **clipped** at the bottom edge (no scrolling, no ellipsis). With slot 2 (line height ≈ 14 px) three
  lines fit. STR 41327 wraps to 2 lines **[confirmed at runtime]**; STR 41328 is about 1.5× as long
  (2–3 lines) **[inferred]**.
- Engine note: the original measures the wrapped block, narrows the draw rectangle to the measured width
  and draws again into it; when measurement and drawing disagree (substitute fonts under Wine) the
  widest line loses its last glyphs — the clipping seen at runtime. Drawing the wrapped,
  centred lines into the full 430-px width gives the same result as the original on Windows without
  that artefact **[inferred]**.

Name edit: on entering the page (via NEXT, without clicking) the edit gets the focus with its whole initial
text (placeholder or existing name) **selected**, so the first typed character **replaces** the placeholder
(the edit then holds just that letter) **[confirmed at runtime, round 3; selection highlight itself not
visible under Wine]**. (Clicking into the edit first places the caret at the click and removes the selection
— the earlier "inserts into the placeholder" note came from such a test.) NEXT (and USE DEFAULTS) enable
once the text is non-empty and differs from the placeholder; clearing it disables NEXT again while **USE
DEFAULTS stays enabled** **[confirmed at runtime]**. While the edit (or the goal edit) has the focus, all
three frame buttons are drawn in frame 0 (`03 §8.5`).
Wine artefact: the panel's widest wrapped line was clipped a few pixels short of its end (cause and
remedy: "Text panel 1027" above).

| Page | Type | Prompt / options | Writes |
|---|---|---|---|
| 0 | welcome | STR 41327 (in text panel 1027) | — |
| 1 | name | STR 41317, hint 41320, initial text STR 41319 `<Enter Your Name>` (or existing name) | full/first/last name |
| 2 | choice | STR 63512; options 63513 / 63514 / 63515; help 41326 | age group 0/1/2 |
| 3 | choice | STR 63521; options 63522 / 63523; help 41325 | keyboard style 0/1 |
| 4 | choice | STR 63525; options 63526 Standard / 63527 10-key; help 41323 | typing mode 0/1 |
| 5 | number | STR 63528 (WPM) or 63529 (KPM) by mode; help 41329-41331 (WPM by age) / 41332-41334 (KPM) | speed goal for chosen mode |
| 6 | finish | STR 41328 (in text panel 1027) | save |

- NEXT is enabled only when the page is complete: name non-empty and not the placeholder; a radio chosen;
  goal > 0. Leaving page 1 validates the name (§2 rules).
- Goal page: initial value and minimum by age group: WPM 25 / 35 / 40; KPM 100 / 135 / 140; maximum
  120 WPM / 400 KPM. NEXT on the goal page with a value below the minimum → plain system message box
  (OK button only) with the goal-minimum message (§7.9; argument = the minimum for the current age
  group and mode) and the wizard stays on the page. On
  leaving, the goal is stored for the chosen mode and the other mode's goal is set to its age default.
- USE DEFAULTS: shows a Mavis-says box (`08 §5.8` style 8) with STR 84 and buttons "Continue" (back to
  the wizard) and "Enter Classroom" (accept): voice 3738 or 3739 (random) when voice is on. Accept fills
  unanswered pages with age 2, keyboard 0, mode 0 and the default goal, then finishes.
  While this box is open the wizard's USE DEFAULTS button is drawn in **frame 0**, even with the pointer
  resting on the spot where it was clicked: the modal box takes the keyboard focus, and USE DEFAULTS has no
  other reason to show frame 1 (frame 1 = focus, `03 §8.5`; the wizard is disabled while the modal box is
  open, so its buttons receive no hover).
  After "Continue" the focus does not come back to it (`03 §9.4`) **[confirmed at runtime; mechanism inferred]**.
- Voice-over on entering each page (voice on; one of the listed `Sound.res` ids at random, every time the
  page is entered): page 0 → 3723/3724; 1 → 3725/3726; 2 → 3727/3728; 3 → 3729/3730; 4 → 3731/3732;
  5 → typing mode 3733/3734, 10-key mode 3735/3734 (sic); 6 → 3736/3737/3744. **[confirmed]**

### 5.4 Settings sheet (three tabs) **[confirmed]**
Opened by the features TypingPrefs / AudioPrefs / UserPrefs (`03 §7.1`), which choose the first page. Wizard window of §5.3, placed at main-window
client (57,22) **[confirmed at runtime]** (the code adds (59,24) to the main window's outer rectangle). Pages and boards (523×431): Typing (DLG 112, board `mavis.res` 11501), Audio (DLG 210, board
11500), User (DLG 211, board 11503). Board 11502 ("System" tab art) is unused.

Frame controls: tab buttons at y=5 — Audio 12581 at x=217, User 12582 at x=315, Typing 12580 at x=418
(this left-to-right order Audio, User, Typing is what the code does **[confirmed]**; the active tab shows
its selected frame).
**Tab look [confirmed in code and data unless tagged]:** the three tabs are one radio group (`03 §8.5`
radio rules, 5-frame strips in `ctrl.res`, frame height 155 / 5 = 31 px, magenta = transparent). Sizes:
Typing 12580 103×31 → sheet-client (418,5)–(520,35); Audio 12581 100×31 → (217,5)–(316,35); User 12582
105×31 → (315,5)–(419,35). Neighbouring tabs therefore overlap by 2 px (x 315–316 Audio/User, x 418–419
User/Typing); the tabs sit on the board's dark "SETTINGS" title strip (they are drawn over the board, which
is the sheet background). Frames: 0 light parchment = unselected; 1 grey-green = unselected + keyboard
focus; 2 teal (the page body colour, so the tab looks joined to the page) = selected; 3 brown = disabled
(never used); 4 white = selected + focus. Exactly one tab is selected: the one of the page shown (set when
the sheet opens with the requested page, and on every page switch). The tabs carry no tab stop; when the
sheet opens the keyboard focus is on a page control, so the expected picture is: active tab frame 2, the
other two frame 0 — never two coloured tabs **[focus part inferred]**. A tab only shows frame 1/4 while it
holds the focus (e.g. right after being clicked, standard button behaviour **[inferred]**). In the overlap
strips the later-created tab wins (creation order Typing, Audio, User) **[inferred]**; the overlapping
columns are mostly transparent corner pixels, so this is hardly visible. bottom row y 395..417 — CANCEL 1265 at x=28, USE DEFAULTS
12584 at x=200, OK 12585 at x=421. Settings voice-over 3374 plays the first time per session (voice on).
- OK applies every page that was visited, saves the user record, closes. CANCEL discards.
- USE DEFAULTS resets only the current page's controls (not saved until OK): Typing → every radio to its
  first choice (Backspace On, EOL On, Spacing One, Small Font, Standard, Timer On, Hands On, Standard
  Keyboard); Audio → Voice On, Music On, Sound On, music = INI default; User → Standard mode, games
  Sometimes (age, full screen and goal unchanged).
Each page shows context help in its help static (page-relative 40,305,450,30) while the mouse is over a
control; the page's default text (STR 7427 / 7428 / 7438) is shown only when the page opens — moving onto
an empty page area **empties** the help static **[confirmed at runtime]**.
**The sheet's frame buttons have help too [confirmed in code; USE DEFAULTS confirmed at runtime]:** hovering
(or clicking) CANCEL 1265 → STR 63687, USE DEFAULTS 12584 → STR 63691, OK 12585 → STR 63689, shown in the
help static of the page currently displayed (same static, same layout as the page's own help texts). With the
`03 §8.5` "hover after a window opens" rule this means: when the sheet opens with the pointer resting where
USE DEFAULTS appears, USE DEFAULTS is in frame 1 **and** the help static shows STR 63691 (replacing the page
default text) from the first frame **[confirmed at runtime: Settings → User]**.
**Initial focus of the User page [confirmed in code]:** the User page layout gives the keyboard focus to the
**age-group radio of the user's current age group** (2639 / 2640 / 2641; drawn checked + focused, frame 4),
never to the goal edit 1344 — so no caret is shown in the goal edit when the sheet opens (the edit gets the
caret only when clicked or tabbed into) **[confirmed at runtime: no caret at open]**. A push button under the
resting pointer then takes the focus by the hover rule (age radio → frame 2).

Page-relative top-left positions (x,y) of the radios, each drawn as a 15×10 radio image **[confirmed]**.
Hit/hover area: the layout code passes window rectangles in the order (x, y, width, height) **[confirmed]** — e.g. Small Font 145,73,17,71, but radios are re-sized to their 15×10 image afterwards;
runtime hover tests suggested hot areas of about 71×17 covering radio + label art (e.g. Small Font)
**[unresolved: possibly a Wine artefact]**. Recommended: hot area = radio image plus its label art to the
right (about 70×17).
| Typing radio | x,y |  | User control | x,y |
|---|---|---|---|---|
| 1246 Small Font | 145,73 | | 101 Standard | 23,59 |
| 1247 Large Font | 145,95 | | 102 10 Key | 152,60 |
| 2102 Timer On | 118,136 | | 103 Never | 27,185 |
| 2103 Timer Off | 163,136 | | 1341 Sometimes | 27,210 |
| 2096 Hands On | 118,174 | | 1342 Often | 27,235 |
| 2095 Hands Off | 163,173 | | 2639 Up to 11 | 256,94 |
| 1239 Backspace On | 118,229 | | 2640 12 to 15 | 257,118 |
| 1245 Backspace Off | 164,229 | | 2641 16 and over | 256,143 |
| 1241 EOL On | 401,76 | | 1339 Full On | 396,233 |
| 1242 EOL Off | 449,75 | | 1340 Full Off | 447,233 |
| 1243 Spacing One | 402,104 | | goal edit 1344 (x,y,w,h) | 417,165,33,25 |
| 1244 Spacing Two | 450,103 | | goal spin 8001 (x,y,w,h) | 454,165,29,25 |
| 1253 Standard | 403,141 | | | |
| 1254 Overstrike | 402,164 | | | |
| 1366 Standard Keyboard | 330,196 | | | |
| 1367 Natural Keyboard | 329,216 | | | |
Audio page: `07 §2.3`.

Typing tab (radio pairs; first listed = index 0):
| Controls | Setting | Help STR |
|---|---|---|
| 1239 Backspace On / 1245 Off | S9 = (Off chosen) | 7409 / 7410 |
| 1241 EOL On (auto wrap) / 1242 Off | S10 = (On chosen) | 7411 / 7412 |
| 1243 Spacing One / 1244 Two | S7 = (One chosen) | 7413 / 7414 |
| 1246 Small Font / 1247 Large | font 0/1 | 7415 / 7416 |
| 1253 Standard / 1254 Overstrike | display 0/1 | 7422 / 7423 |
| 2102 Timer On / 2103 Off | S4 | 7441 / 7442 |
| 2096 Hands On / 2095 Off | S8 | 63675 / 63677 |
| 1366 Standard Keyboard / 1367 Natural | user keyboard style | 63700 / 63701 |

Audio tab:
| Controls | Setting | Help STR |
|---|---|---|
| 2089 Voice On / 2090 Off | S13 | 7430 / 7431 |
| 2091 Music On / 2092 Off | S12 (list disabled when off) | 7432 / 7433 |
| 2017 Sound On / 2016 Off | sound-effects 0 / (2 if digital else 1) | 7436 / 7437 |
| list 2051 | music file; entries = titles from `MusicBkg.vcf` lines `"Title" file.wav` | 7429 |
Selecting a title previews the music (`07 §2.3`).

User tab:
| Controls | Setting | Help STR |
|---|---|---|
| 101 Standard / 102 10 Key | typing mode (switching resumes the stored course position of the other mode, saves the record) | 7420 / 7421 |
| 103 Never / 1341 Sometimes / 1342 Often | game frequency 0/1/2 | 7417 / 7418 / 7419 |
| 2639 Up to 11 / 2640 12 to 15 / 2641 16 and over | age group 0/1/2 | 63681 / 63683 / 63685 |
| 1339 Full On / 1340 Full Off | desired screen mode (§2 SwitchMode); if different from the current mode show STR 7554 | 63679 |
| edit 1344 + spin 8001 | **user goal** for the current mode, range min 25 WPM / 100 KPM .. 32767 (below min → message, value raised) | 7261 |

Age-group labels differ by screen but denote the same values: 0 = "Up to 11" (User tab) = "ages 8-11"
(registration, STR 63513) = practice folder `5-8`; 1 = "12 to 15" = "ages 12-15" = `9-13`; 2 = "16 and
over" = "ages 16+" = `14-Adult` (`04 §4.1`, `04 §13`).

---------------------------------------------------------------------------------------------------

## 6. Custom lessons

### 6.1 Files and naming **[confirmed]**
- Folder: `U\custom` (name matched case-insensitively — the disc spells it `Custom`, §2; created as
  `custom` on first use if absent; failure message STR 41226 + path).
- Extension by current typing mode: `mcq` = Standard/QWERTY, `mct` = 10-key ("ten-key").
- A file contains exactly one archived object: the `CLesson` (§1.2 header `FF FF 32 00 07 00 "CLesson"`
  then the fields of §6.2). Nothing follows.
- New file name: local time formatted as `MMDDmmss` (month, day, minute, second; e.g. `03302343`) + `.` +
  ext. If it exists, replace the 8th character by `A`, then `B`, … until free; give up at `ZZZZZZZZ`.
  (Original quirk: the first collision with a digit as 8th char jumps straight to `A`.)

### 6.2 Lesson record (`CLesson`) — stored field order **[confirmed]**
| # | Type | Meaning |
|---|---|---|
| 1 | 8 raw bytes | version tag: `Mavis900` (all disc samples) or `Mavis100` (files written by v10: first 8 chars of "Mavis1000") |
| 2 | u16 | time limit in seconds, 0 = unlimited |
| 3 | u16 | maximum errors allowed |
| 4 | u16 | target speed (WPM or KPM per mode) |
| 5 | u16 | accuracy goal % |
| 6 | u16 | lesson type / environment (table below) |
| 7 | u16 | mode: 0 QWERTY, 1 10-key |
| 8 | u16 | content source id (below) |
| 9 | 32 bytes | option flags L0..L15 (16 × u16 at byte offset 2·i; meanings `04 §16.3`, §6.3) |
| 10 | 48 bytes | lesson definition flags F0..F23 (24 × u16 at byte offset 2·i; meanings `04 §16.2`) |
| 11 | str | title |
| 12 | str | description |
| 13 | str | lesson text (CR line breaks) |
| 14 | str | dictation cue map (dictation lessons only; **empty** otherwise **[confirmed at runtime]**): same length as the text; at character positions where a dictation clip starts it contains `d` followed by the 2-digit clip number, spaces elsewhere |
| 15 | str | unknown (empty in samples) |
| 16 | str | text shown in the lesson-screen Mavis panel when a transcription lesson starts (`08 §5.4`); empty in samples |
| 17 | string array | dictation clip names (e.g. `DICT1.WA1` … `DICT1.WA8`); empty otherwise |
| 18 | u16 | ONLY present when field 1 is `Mavis100`: a character code supplied by whichever builder created the item (never read). The value varies: files saved by the custom wizard on the original contained **32** once and **24** twice **[confirmed at runtime]**; speed-test items carry 46; object default 46 **[confirmed in code]**. **Recent-list entries in the user record always store 46** (the entry is a fresh object; #1 and #18 are not copied from the played item) **[confirmed in code; confirmed in data]** — exact per-field values of recent-list entries: `04 §16.1` "Recent-list entries". Since it is never read, any value loads; write 32 for custom files, 46 for recent-list entries |

Reader rule: after reading field 1, the trailing u16 (#18) is read only if the tag is `Mavis100`;
`Mavis900` files end after field 17. Writers should emit `Mavis100` + field 18 for new files to match
v10 (custom files: 32; user-record recent-list entries: 46), or `Mavis900` without it — both load
(byte-identical records need `Mavis100` + 46 in the recent list). **[confirmed]**

Lesson type values (field 6): 3 Classroom (lesson area), 4 Chameleon Picnic, 5 Flying Machine, 6 Road Race,
7 Shark Attack, 8 Check-Out Time (grocery; 10-key only), 11 Speed Test, 12 Penguin game, 13 DNA/creature
lab. Values 0-2 are used by the regular course (`04 §2`). **[confirmed values / names from
help strings STR 7466-7471]**

Content source id (field 8): `0x8000` = user text (text is in field 13). Curriculum items (and
therefore every user-record recent-list entry) store 0x1026, 0x1027 or 0x1028 — values outside the table
below that do not name a generator (`04 §16.1` "Recent-list entries") **[confirmed in code; confirmed in
data]**. Otherwise `0x1000 | code`:
| code | Source (STR) |
|---|---|
| 0x00 | 500 Most Used Words (7142) |
| 0x01 | Classic Literature (7149) |
| 0x02 | Famous Quotes (7141) |
| 0x03 | Hurdle Words (7144) |
| 0x04 | Number Practice (7145) |
| 0x05 | Symbol Practice (7146) |
| 0x06 | Business Quizzes (7147) |
| 0x07 | Fun Facts (7148) |
| 0x1F | Common Words (7140) |
| 0x20 | 500 Most Mistyped Words (7143) |
| 0x09 + k | Transcription exercise k = 0..11 (list STR 7200 + k; text Lesson.res 9050 + k, `04 §5.1`) **[inferred by analogy with dictation]** |
| 0x15 + k | Dictation exercise k = 0..9 (list STR 7220 + k; text Lesson.res 9064 + k) |
(The disc's dictation sample "Ex. #1: Dress Order" stores 0x1015 = exercise 0.) Built-in-source lessons
still store the generated text in field 13, so playback never needs the code. **[confirmed]**

Disc samples (`Run\MavUser\Custom`, 13 files): all parse exactly to end of file with this layout; they use
types 3,4,6,7,11, accuracy 90 (50 for speed tests), and F19 = 1. **[confirmed]**

F19 is the **"custom item" flag**; all its effects (course position kept, recording, timer, mouse-cursor
placement, …) are listed in `04 §16.2`. Every custom lesson file has F19 = 1.

### 6.3 Option flags L0..L15 inside a lesson **[confirmed]**
Computed when an item is built, from the user's S flags (§3.3) and the item definition; the combining rule
(OR/AND/copy) and the meaning of each flag are in `04 §16.3`. For a stored custom lesson the L block is the
snapshot taken when it was last saved; it is recomputed when the lesson is started. L15 = 1 excludes the
lesson from the recent-lesson list (§3.1).
**L15 in custom-lesson files is always 1 [confirmed in code; confirmed in data]:** the common item builder
(`04 §16.4`, used by the wizard's FINISH and by every non-course builder) sets L15 = 1 on every item it
builds that has text, and the designer's save path sets it to 1 again before writing. So every file
written by the original has L15 = 1 (u16 at file offset 0x41 for both `Mavis900` and `Mavis100` files:
all 13 disc samples and the 3 wizard files saved at runtime). Consequence: a custom lesson played from
the designer is never added to the recent-lesson list / History dialog. Writers must store L15 = 1.
The recompute at start must **not** clear L15: a custom lesson loaded from a file and played (designer
BEGIN, Custom Lesson dialog, History replay of it) keeps L15 = 1 in memory, and any copy of it (e.g. in
the recent list of a user record) also has L15 = 1 **[inferred from the builder rule above]**.

### 6.4 Designer screen (script LESSONDESIGNER) **[confirmed]**
List 1175 (sorted; entries show lesson titles of all files with the current-mode extension in the custom
folder), text 1174 (list label), text 1176 (description of selected lesson). On every selection change
**[confirmed in code; confirmed at runtime]**:
- 1174 = the selected list entry's text, i.e. the lesson's **title**;
- 1176 = the lesson's stored description (§6.2 field 12) + two line feeds (LF LF, i.e. one blank
  line) + the **whole** lesson text (field 13); the static simply shows as much as fits, so the
  beginning of the text appears under the description (same 3-part content as the Custom Lesson
  dialog, `08 §5.7`);
- when the list is empty both statics are cleared.
Buttons:
12000 Create, 12001 Start (bitmap reads BEGIN; also list double-click), 12002 Edit (bitmap reads MODIFY)
**[confirmed at runtime]**, 12003 Import, 12004 Export, 12005 Delete,
12006 Undelete. Start/Edit/Export/Delete are enabled only when the list is non-empty; Undelete only when
`custom\ToDelete` contains files of the current extension.
- Create / Edit open the Custom Lesson wizard (§6.6); Finish saves (new name for Create, same file for
  Edit) and reselects the lesson.
- Start runs the selected lesson in its environment (`04`, `06`) in app mode *designer* (`03 §7.5`).
  Custom lessons (F19) add no history record and do not touch course progress (§7.1) **[confirmed]**.

**End of a lesson tested from the designer (lesson screen, app mode designer) [confirmed]:**
```
on lesson end:
    quit (Esc / pause-menu exit)            -> go to mvDesign.fsc (STR 7540)
    completed (normally or by game end)     -> Mavis OK box with the usual result text (04 §9.3), then ASK
    time expired / too many errors          -> ASK
on pause-menu "End Lesson" in designer mode -> record as usual (04 §9.2), then ASK
ASK = Yes/No dialog (DLG 209 style, 03 §9.4) with STR 63693 ("return to the Custom Lesson Designer?"):
    Yes -> go to mvDesign.fsc (stay in designer mode)
    No  -> app mode := course; if placementPending: run the TryLesson action (placement prompt, 04 §7)
           else: continue the course with its next lesson on the lesson screen
```
**Behind the ASK box [confirmed in code; confirmed at runtime]:** nothing is hidden or redrawn before
it opens (`03 §9.4` "behind the box"). After pause-menu "End Lesson" the pause box closes and the Yes/No
box opens directly over the lesson screen as it was: the typing window stays visible **with its text**
(original: text visible above the box, y 22..105), guide hands as they were. The typing window is not
blanked. Initial focus of this box and of the DELETE confirmation: `03 §9.4`.
While the designer screen is shown (and while the wizard is open over it) the menu-bar **Progress** item
is disabled (`03 §7.2`) **[confirmed in code; confirmed at runtime]**.
Games tested from the designer end through the game's own end screen (`06 part 1 §1.5`, leave →
`mvDesign.fsc`). The "Back to Lesson Designer" dialog DLG 111 (board `mavis.res` 11505 or 13100, buttons
2083 "Continue Lessons" at (20,155), 2084 "Return to Designer" at (210,155) or (80,199), message 1273 at
50,56,310,64) exists in the program but is **never opened** — do not implement it. **[confirmed]**

### 6.5 Delete / Undelete / Import / Export **[confirmed]**
- Delete: confirm (STR 7513). Re-save the lesson into `custom\ToDelete\<same filename>` (create folder;
  failure STR 41249), then delete the original (failure STR 41250 with name).
- Undelete: graphic dialog DLG 110 (`03 §9.1`), board `mavis.res` 11504 (415×265, title text in the art).
  Controls (dialog coordinates): list 2080 at 125,130,189,100 (multi-select; titles of all lessons with
  the current extension in `custom\ToDelete`; the **first entry is preselected**), UNDELETE 2081 at
  (205,225), CLOSE 2082 at (330,225). UNDELETE removes the selected entries from the list and remembers
  them; the dialog **stays open** **[confirmed at runtime and in code]**. CLOSE ends the dialog; then each
  remembered lesson is loaded from ToDelete, saved into `custom` under the same file name and deleted
  from ToDelete, and the designer list is refreshed (Undelete button disabled when ToDelete is empty).
- When the user quits (Quit dialog "Yes" or "Start As a Different User") the ToDelete folder is emptied
  and removed, so undelete only works within one session. **[confirmed]**
- Import: Open dialog, title STR 40, filter = STR 42 (QWERTY) or 43 (10-key) + ext + `)|*.<ext>||`.
  The chosen file's last 3 characters must equal the mode extension (case-insensitive), else STR 39
  (formatted with the ext). If a lesson with the same file name is already listed, just select it;
  otherwise save a copy into `custom` under a new generated name and select it.
- Export: Save-As dialog, title STR 41, same filter; default name = first 8 alphanumeric characters of
  the title + `.` + ext; extension check as above; write the lesson there.

### 6.6 Custom Lesson wizard (4 pages) **[confirmed]**
Wizard window of §5.3, centred on the main window, page origin **(10,29)** **[confirmed in code and at runtime]**. Boards (`mavis.res`, 517×422; the
"CREATE NEW CUSTOM LESSON" caption is in the art): Text Source 3014, Lesson Area 3015, Limits 3016 (typing)
/ 3020 (10-key), Goals 3017 (typing) / 3019 (10-key). In Edit mode the strip `mavis.res` 3021
("EDIT CUSTOM LESSON", 440×32) is drawn over the board at (0,0). Voice 3375 the first time per session
(voice on).
Frame buttons (window coordinates, y=384): BACK 1259 at x=194 (disabled on page 1), NEXT 1260 at x=290,
FINISH 1215 at x=290 (replaces NEXT on page 4), CANCEL 1265 at x=420. Pages are DLG 107, 120, 123, 125.
Each page has a help static that shows context help on hover (page default STR 7506 / 7503 / 7505 / 7504).
Positions below are page-relative; for radios/buttons only the top-left counts (§5.3 rules).

Edit mode quirks **[confirmed at runtime]**: page 1 does not restore the lesson's source selection (it
shows the default, Standard / Common Words) and the title text is not preselected; field values of pages
2–4 are taken from the lesson.

Page 1 — Text Source (DLG 107): title edit 1319 at 15,40,132,15; radios 1179 Standard (25,60), 1180
Dictation (25,74), 1198 Speed Test (100,60), 1181 Transcription (100,74) — the board prints the labels
"Standard / Dictation" and "Speed Test / Transcription" beside them; list label 1109 at 21,93,177,16 (left-aligned, list-row font, transparent; this rectangle is set by the page code, the template value is a placeholder) **[confirmed in code; confirmed at runtime: ink at page (21,93)]**; list
1192 at 14,115,204,83; "Other Text..." button 1184 at (14,202); description 1185 at 256,58,172,164; help
1105 at 32,277,428,55. Source categories: 1179 Standard (0), 1180 Dictation (1), 1181 Transcription (2),
1198 Speed Test (3): the list then holds the single entry "Standard Mavis Content" (selected) and "Other
Text..." stays enabled; the lesson becomes a speed test (type 11) usable from the Speed Test area's
"Custom" choice (`04 §13.3`). **[confirmed]**
- Title (default STR 7507 "Untitled"; help 7497 exists but is never displayed, see the help bullet).
- Source category radios: 1179 Standard (help 7498), 1180 Dictation (7499), 1181 Transcription (7500);
  "Other Text..." (7502) = user text file.
- List label 1109 shows the **name of the selected text source**: on every list selection it is set to the
  selected entry's text (e.g. "Common Words" on entry, since that entry is preselected); after a file is
  picked with "Other Text..." it shows STR 7155 ("User Text") and the list selection is removed
  **[confirmed in code; confirmed at runtime]**. (The designer screen's 1174, §6.4, is the analogous label
  there.)
- Help static 1105 **[confirmed in code; confirmed at runtime]**: when the page is first initialised it
  shows **STR 41225**. (STR 7506 is the page's stored default, but it is overwritten by 41225 before the page
  is shown, so 7506 never appears.) Afterwards the text follows the **mouse pointer, not the keyboard
  focus**: when the pointer moves onto one of these controls the help text becomes —
  radio 1179 → 7498; 1180 → 7499; 1181 → 7500; 1198 (Speed Test) → 7555;
  list 1192 → 7501; "Other Text..." 1184 → 7502; any other control that reports hover → empty text.
  **The title edit 1319 does not report hover [confirmed in code; confirmed at runtime]:** it is a
  plain system edit control (not one of the program's custom controls, which notify their parent on
  pointer movement), and the page has no focus handler for it either. So STR 7497 is **never shown**
  (the page has a 1319 → 7497 entry, but nothing ever triggers it), and moving the pointer onto the
  edit changes nothing: the panel keeps whatever it showed (41225 at entry, or blank). Pointer
  movement over the edit also does not reach the page, so it does not blank the panel either.
  When the pointer leaves the control the text was shown for, the panel is blanked (background repainted,
  no text) until the next hovered control. Hovering a push button also gives it keyboard focus
  (`03 §8.5`). Focus changes by keyboard (Tab, typing in the title) never change the help text.
  **Exception to the `03 §8.5` "hover after a window opens" rule:** when the wizard opens with the
  pointer already resting on page-1 controls, help 1105 still shows **STR 41225** and keeps it until the
  pointer actually **moves**; the resting position is not evaluated for this panel. Runtime: pointer
  resting on the description panel 1185 (where the designer's CREATE button was clicked) → 41225 stays
  **[confirmed at runtime; mechanism unknown — the page sets 41225 during its initialisation, which may
  simply come after the opening's synthetic pointer move]**. A reimplementation: show 41225 at open and
  start following the pointer on the first real movement.
- List content by category: Standard → STR 7140-7149 (10-key mode: only STR 7160 "Standard 10-Key");
  Dictation → STR 7220-7229; Transcription → STR 7200-7211.
- Description static shows the description string for the selected content (STR 7485-7496 per code;
  10-key 7482; dictation 7484; transcription 7483).
- "Other Text...": Open dialog (title STR 7463, filter STR 7459 `Text Files (*.txt)|*.txt||`, so the
  filter list shows "Text Files (*.txt)"). **Initial folder [confirmed in code; confirmed at runtime]:**
  the dialog is given no initial folder, so it opens in the process's current directory, which on the
  designer screen is the user's custom-lessons folder (`Custom`, §6.1) — not the program folder; the
  current directory is saved before the dialog and restored after the file was read. Reads at
  most 4995 bytes (larger → STR 7404 and truncate). If the decoded text is shorter than half the bytes
  read (binary file) → STR 7481 and reject; an empty result → STR 7260 and reject. Text is normalised for
  the mode (`04 §5.6`); a final CR LF of the file survives as **one trailing CR** in the lesson text
  (runtime: a 125-byte file ending CR LF gave a text ending in 0x0D).
  **After a successful pick [confirmed in code; confirmed at runtime]:** content = user text (content id
  0x8000); label 1109 := STR 7155 "User Text"; the list selection is removed; description 1185 := STR
  41224; help 1105 keeps 7502 (pointer on the button); the mouse pointer is put back on the
  "Other Text..." button and the wizard is redrawn. **Pointer position [confirmed in code; confirmed at
  runtime]:** the centre of the Other Text... button's screen rectangle, x = (left + right) div 2,
  y = (top + bottom) div 2 — for the 119×22 button at page (14,202) that is page (73,213) (runtime:
  pointer read back at main-window client (145,271)). This warp is done **every time the Open dialog
  closes** — after a successful pick, after Cancel and after a rejected file alike; only the steps
  before it (content, labels, help) depend on success. Page-3 limits are then derived from the **user text**:
  length = its character count and max errors = length / (100 − accuracy goal) (integer, cap 255), e.g.
  123 characters at 90 % → **12** (not the Common-Words default 15); the generated description uses the
  same value **[confirmed at runtime]**.
- Dictation sets definition flag F6 = 1; transcription sets F5 = 1 **[confirmed]**.

Page 2 — Lesson Area (DLG 120). Selection is by radio only; the pictures are decorative bitmap buttons
(68×50 frames) without a click action **[confirmed: no command handler]**.
Each picture is enabled/disabled together with its radio (column "Enabled when"); a disabled picture is
drawn with **frame 3** (the 4th 68×50 band) of its own `Ctrl.res` bitmap (bitmap id = picture id, 68×200,
4 frames as for push buttons, `03 §8.5`). The grey look is **pre-drawn in that art** — there is no
separate bitmap and no code-side greying/dithering. Example: in typing (QWERTY) mode the Check-Out Time
picture 1196 is shown disabled → frame 3 of `Ctrl.res` 1196, the greyed picture **[confirmed in code; art
checked; confirmed at runtime]**. Pictures are shown even when disabled (never hidden).
| Choice | Radio (x,y) | Type | Help STR | Picture id (x,y) | Enabled when |
|---|---|---|---|---|---|
| Classroom | 1261 (36,109) | 3 | 7466 | 7517 (58,91) | always |
| Road Race | 1191 (142,109) | 6 | 7467 | 1190 (166,91) | source category Standard |
| Chameleon Picnic | 1187 (252,109) | 4 | 7468 | 1193 (272,91) | source category Standard |
| Flying Machine | 1189 (358,109) | 5 | 7469 | 1194 (379,91) | source category Standard |
| Penguin Crossing | 1199 (36,184) | 12 | 1518 | 1200 (58,166) | text source = Common Words |
| Shark Attack | 1197 (142,184) | 7 | 7471 | 1195 (166,166) | source category Standard |
| Creature Lab (DNA) | 7515 (252,184) | 13 | 1519 | 7516 (272,166) | text source = Common Words |
| Check-Out Time | 1266 (358,184) | 8 | 7470 | 1196 (379,166) | 10-key mode |
Default choice Classroom. For any source category other than Standard (dictation, transcription, speed
test) only Classroom is allowed and all choices are disabled (help STR 7511). Penguin and Creature Lab also
require category Standard. Help static at 32,273,428,39. (The original also keeps page hover rectangles for the picture
areas; the Penguin one is stored as (58,166)-(231,215), overlapping Shark's (166,166)-(231,215) — an
original data slip; they are only consulted when a picture is hidden, which never happens.)

Page 3 — Limits (DLG 123). Edit + spin pairs: 1202 at 260,94,27,20 + 8001 at 287,94,30,20; 1203 at
260,131,27,20 + 8000 at 287,131,30,20; 1003 at 260,167,27,20 + 8002 at 287,167,30,20; help 1176 at
32,277,428,55.
- 1202 time limit seconds, range 0..900, 0 = untimed (help 7476 / 7505; games with no limit: 7475,
  field disabled and shows 0).
- 1203 maximum errors, range 0..255 (help 7477).
- 1003 length, range 0..999: number of words in QWERTY mode, approximate characters in 10-key
  (help 7480 / 7479; not editable for fixed-length sources, 7478).
- Defaults (computed when the page is first filled; max errors is **not** recomputed when the user later
  edits the length **[confirmed at runtime]**): length = (skill level + 1) × 150 characters, divided by 5
  in QWERTY mode, capped at 999;
  max errors = (length in characters) / (100 − accuracy goal), capped at 255 (e.g. 30 words, 90 % → 15).

Page 4 — Goals (DLG 125). 1212 at 273,135,27,20 + spin 2078 at 300,135,39,20 = speed goal (help 7473
WPM / 7472 KPM); 1216 at 273,170,27,20 + spin 8003 at 300,170,39,20 = accuracy goal 0..100 (help 7474);
help 1176 at 32,280,428,52. Speed range nominally 0..150 WPM / 0..750 KPM (the original then widened
it to 0..999 — keep 0..999). Defaults: user's accuracy goal; speed by skill level: QWERTY 35/45/65,
10-key 120/180/220.

On Finish the lesson record is assembled (fields 2–8 from the pages, title, text, flags) and saved (§6.1).
**Text for built-in sources** is generated at Finish by the normal generators of `04 §5` for the chosen
source, using an item that has **F19 = 1 and F23 = 0** (plus F0 = 1 for Chameleon Picnic and F5/F6 for
transcription/dictation; the wizard never sets F18) **[confirmed in code]**. Because of F19 the
Common Words generator ignores the user's known/unknown keys and the focus letters altogether (`04 §5.3`,
score rule): words come from the whole age/chapter dictionary, filtered only by maximum length, no
immediate repeat and the chapter-11 rule; F23 = 0 means no age scaling of the length
**[confirmed at runtime: a Beginner knowing only the home row got text using 22 different letters]**. In
10-key mode the numeric generator likewise uses the whole 10-key set (`04 §5.2`).
The description (field 12) is generated as follows **[confirmed]**:
```
typeName = STR (7237 + type)   for type 3..10  (7240 Classroom, 7241 Chameleon Picnic game,
                                7242 Flying Machine game, 7243 Road Race game, 7244 Shark Attack game,
                                7245 Check-Out Time game, 7246 Space Junk game, 7247 Creature Lab game)
           type 13 → STR 7247,  type 12 → STR 63751 (Penguin game),  type 11 → STR 63753 (Speed test)
kindName = F5 (transcription) → STR 7112, else F3 → STR 7113, else F6 (dictation) → STR 7114,
           else STR 7110
header   = format(STR 7251 if 10-key else STR 7250,  (F5 or F6) ? kindName : typeName)
timeText = timeLimit == 0 ? STR 41247 : decimal(timeLimit) + STR 41248
body     = typing:  format(STR 7252, sourceName, len(text) / 5, timeText, targetSpeed, maxErrors)
           10-key:  format(STR 7254, sourceName, len(text),     timeText, targetSpeed, maxErrors)
description = header + body
```
`sourceName` = the display name of the chosen text source (the list entry of page 1, e.g. STR 7143, or
STR 7155 "User Text" for "Other Text..."). `%s`/`%d` are C-printf conversions; `len(text)` is the length
of the stored text (field 13) and `/` is integer division. The header string ends with two spaces.

---------------------------------------------------------------------------------------------------

## 7. Progress tracking

### 7.1 What is recorded after an activity **[confirmed]**
At the end of an item (lesson, quiz, game, speed test) the engine supplies: keystrokes, errors, elapsed
ms, the current course lesson's title and keys, the user goal for the mode, the item's window type
(`04 §2`), its F19/F20 flags, and how it ended (`04 §9.2`): completed normally, completed by a game
(game end), time expired, too many errors, quit. Nothing is recorded for quit, time-expired or too-many-errors
endings, for INTRO and DRILL items (types 0 and 1 — not even typing time), for Practice-area sessions, or for the **placement test** (not even its
typing time; its text is cut at the last checkpoint and no result is recorded) **[confirmed]**. Otherwise:
```
q = (current course lesson's quizNumber > 0) and not F19 and not F20
if type <= 1 (INTRO/DRILL):                     nothing (no record, no time — 04 §9.2) [confirmed in code; confirmed at runtime]
elif completed normally and not placementTest:  # types >= 2, incl. custom lessons and speed tests
    kind = 0
    if q: kind = 3; if detourActive: kind = 1; if proficiencyPending: kind = 4; if level == 2: kind = 5
    if type == 11: kind = 2
    record(kind)
elif game end:                                  # games launched from the course or the Game Hall
    if q: record(3) else: totalTypingMs += ms   # Game Hall items (F19) only add time
record(kind):
    totalTypingMs += ms
    if kind != 2: last = (errors, ms, keys); append to recent (keep 5, drop oldest); recentSum = sum(recent)
    if kind > 0:  append HistoryRecord (keep 75, drop oldest; time_t = now; goalAtTime = user goal)
```
The adaptive lesson goal (`04 §9.4`) and course progression (`04 §8.2`) run only for items without F19
and F20 (so never for custom lessons, speed tests or Game Hall games). The record is saved afterwards.
Recent-lesson list (§3.1): rule in `04 §9.2` — at every lesson end a copy of the item just played (which is
always the course's current item) is inserted at the front, at most 10 kept, except replays (F20), speed
tests (type 11) and items with L15; inserted twice for time-expired / too-many-errors endings (original
quirk). **[confirmed]**

### 7.2 Formulas **[confirmed]**
```
speed(mode, keys, ms)   = floor(keys * 60000 / (ms * (mode==1 ? 1 : 5)))     ; 0 if ms==0
fraction(keys, errors)  = keys==0 ? 0 : (keys - min(keys, errors)) / keys
accuracyPct             = round(fraction*100); if ==100 and errors>0 -> 99; if ==0 and errors<keys -> 1
adjustedSpeed           = round(speed * fraction)        ; AWPM / AKPM
```
"WPM" counts 5 keystrokes as a word in QWERTY mode; 10-key uses keys per minute (KPM).

### 7.2a Progress window frame **[confirmed]**
Opened by the features Progress / Summary / KeyProf / OverTime (`03 §7.1`), which choose the first tab; wizard window of §5.3 placed at main-window client (57,22) **[confirmed at runtime]**;
Pages and boards (`mavis.res`, 523×431): Summary — 3172 typing /
3173 10-key; Key Proficiency — 3174; Progress Over Time — 3170 typing / 3171 10-key. (Board 3180 is an
unused sign-in board.) Voice 3721/3722 (random) the first time per session (voice on).
Frame controls (window coordinates): tabs at y 4..36 — Summary 1321 at x=33, Key Proficiency 1320 at
x=195, Over Time 1322 at x=357. Bottom row on the Summary tab: PRINT 2201 at (20,383), certificate button
at (187,383) — 2203 "Print Certificate" (Accomplishment) normally, 7514 (Completion) when the goal is
achieved (§7.7) —, CLOSE 2202 at (422,383) (the bitmap reads "CLOSE" **[confirmed at runtime]**). On the
other two tabs the certificate button is hidden, PRINT moves to (72,396) and CLOSE to (358,396). "Goal achieved" here = level 2 (Advanced) and adjusted
speed from `recentSum` ≥ user goal.

### 7.3 Summary tab (DLG 113) **[confirmed]**
Values from `recentSum` (the last ≤5 recorded non-speed-test results of any kind, §7.1): speed,
accuracy %, adjusted speed; goal = user goal for the mode; time from `totalTypingMs`. Status text
(static 1017, page-relative 252,58,228,132), chosen in this order (argument lists: §7.9):
1. if goal ≤ adjusted and level = 2: STR 41279 (typing) / 41280 (10-key) with (first name, goal) — the
   name is inside this string, nothing is prefixed;
2. else if no recent data: first name + STR 74 + (STR 73 typing / STR 72 10-key, with the goal);
3. else first name + STR 68 (typing) / 69 (10-key) + STR 70 / 71, one argument list of seven values
   (speed, accuracy, adjusted, hours, minutes, percent, goal) where
  ```
  t = totalTypingMs < 30000 ? 1 : totalTypingMs / 30000     (integer)
  hours = t / 60 ; minutes = t % 60                       (so shown time is twice the real time — original quirk)
  percent = trunc(adjusted / goal × 100)                  (computed in floating point, truncated toward 0)
  ```
Help static 1016 (page-relative 40,275,450,30), default STR 7549.
Chart (control 1012, page-relative rect (40,84)-(140,200)): bar chart with three single-value bars:
| Series | Value | Colour |
|---|---|---|
| "AWPM" / "AKPM" | adjusted speed | 0x00A07700 = RGB(0,119,160) |
| "WPM" / "KPM" | raw speed | 0x00B0C8A0 = RGB(160,200,176) |
| "Goal Speed" | goal | 0x00CFC790 = RGB(144,199,207) |
Hover tooltip "Your %s is currently %v." **[confirmed in code; no tooltip appeared under Wine]**.

**Chart look (both progress charts) [confirmed at runtime]:** vertical bar chart on a **white** plot area,
no border box, no grid lines, no legend, no chart title, no axis titles (the "GOAL / WPM / AWPM" words
beside the chart are board art, not a key). Y axis: 1-px grey RGB(166,166,166) line at the left with short
grey ticks; labels small black sans-serif digits (~8 px, MS Sans Serif-like), right-aligned left of the
ticks; minimum 0; automatic "nice" step: observed max/step 80/20 (data 87), 150/30 (data 150), 180/30
(data 191) — the top labelled value may be **below** the data maximum and the bar then rises above the top
tick **[step rule inferred: largest of 20/30/… giving ≤ ~5 labels]**. All observed original pairs
(data max → top/step) **[confirmed at runtime]**: Summary 31 → **30/5** (7 labels, tick rows 155..247);
Over Time 31 → 36/6, 30 → 36/6, 40 → 36/6, 60 → 60/10, 87 → 80/20, 150 → 150/30, 191 → 180/30. Steps
seen are all of the form {1, 2, 3, 5, 6} × 10ⁿ; the two charts can pick different steps for the same
maximum (Summary 5, Over Time 6 for 31), so the step depends on the chart's plot height as well
**[unknown: exact chart-control auto-scale rule; reproduce at least the listed pairs]**. X axis: grey baseline. The **three
series of one position are drawn overlapped at the same x** (not side by side, not stacked), front→back:
AWPM/AKPM (front), WPM/KPM, Goal (back); so a longer back bar shows above a shorter front bar. Summary:
one position, bar ≈ 40–45 px wide, base at window y ≈ 246, no X labels.

### 7.4 Progress Over Time tab (DLG 116) **[confirmed]**
Layout (page-relative): chart 1015 at 90,60,357,136; Zoom 2206 at (359,214); help 1017 at 40,285,450,46.
One X position per history record (up to 75, oldest left); at least 4 positions are drawn even with fewer
records. Nine series; each record fills exactly one group of three (others 0):
| Group (record kinds) | AWPM/AKPM | WPM/KPM | Goal |
|---|---|---|---|
| Speed Test (2) | 0x003173CE RGB(206,115,49) | 0x004494EF RGB(239,148,68) | 0x008CC6EF RGB(239,198,140) |
| Quiz (3,4,5,0) | 0x00A07700 RGB(0,119,160) | 0x00B0C8A0 RGB(160,200,176) | 0x00CFC790 RGB(144,199,207) |
| Remedial (1) | 0x00424ADE RGB(222,74,66) | 0x00636BFF RGB(255,107,99) | 0x00C6C6FF RGB(255,198,198) |
Series names: "Speed Test AWPM", "Speed Test WPM", "Speed Test Goal", "Quiz …", "Remedial …" (K variants
in 10-key). Y title "Lesson Words Per Minute" / "Lesson Keys Per Minute". Per-point tooltip:
`<label>\n` + date `%b %d, %Y` + `\nGoal :<g>\nWPM:<speed>\nAWPM:<adjusted>` (KPM/AKPM in 10-key) where
label = kind 1 "Repeat: <title>\n<keys>", kind 2 "Speed Test:", kind 3 "<title>\n<keys>" (if `keys`
contains `MPIOKNHUJLY` it is shown as `\nMPIOKNHUJLY`), kind 4 "<title>\n", kind 5 "Advanced Quiz:",
other "Other:".
Look as §7.3; slot pitch ≈ 62 px with 52-px bars, base at window y = 223; X labels "1", "2", … under
slots that hold records (with 0 records only a "1" in the middle is shown and the ≥4-slot rule is not
visible) **[confirmed at runtime]**.
Axis details seen on the original with one history record **[confirmed at runtime]**: Y axis line at
x 192 (y 126..223), Y ticks x 188..191 at the labelled values except 0 — **no tick at 0** (no tick
pixels left of the axis on the baseline row y 224; the baseline starts at x 192 and runs to x 504), but
the **"0" label is drawn**: the Y labels run from 0 to the top value, so a 0..36 step-6 scale has **7
labels** 0, 6, …, 36 (ink rows 133–140 for 36 … 220–227 for 0, i.e. 14.5 px apart, right-aligned with
the ink ending at x 185 — two-digit labels span x 175..185) **[confirmed at runtime, round 8]**. Only the
tick at 0 is missing, not the label (same on the Summary tab, §7.3, whose 0..30 step-5 scale also shows
7 labels). X ticks below
the baseline at **every slot centre including the last drawn slot**: x 224, 286, 348, 410, 472 (5 ticks);
label "1" solid black (not anti-aliased) ink x 223..227, y 232..239, centred under its tick.
Zoom button 2206 toggles between all records and a zoomed window (zoom is meaningful when > 10 records)
**[inferred]**. Help static 1017 default STR 7551; Zoom has its own hover text.

### 7.5 Key Proficiency tab (DLG 115) **[confirmed]**
Each known key (`04 §4.3`) gets the accuracy % from the merged block (below; layout §3.9: letters at 84+/
110+ by case, digits 162+, punctuation 172+): < 70 → "should practice" (**including 0 = no data**, which
gets the red marker and the tooltip "Insufficient Data", STR 63545/63560), 70–84 → "adequate", ≥ 85 →
"know well". Keys outside the known set get no marker **[confirmed at runtime]**. Problem labels in the hover tooltip: `04 §10.3` (STR 63531–63564).
Help static 1018 (page-relative 40,285,450,40), default STR 7550 (10-key: 7560).

Drawing (page-relative pixels; screen scale 1):
- Keyboard picture `mavis.res` 3179 (typing) or 3178 (10-key) copied into the page at (1,44); legend
  `ctrl.res` 1323 (columns from x = 15 to width − 16) copied at (25,195).
- Marker per key (transparent index 0): `ctrl.res` 400 red (practice), 401 blue (adequate), 402 green
  (well), 31×25; the 10-key "0" key uses the wide variants 403/404/405 (64×25).
- Typing key rows (row string by case: lower = STR 41237/41239/41241/41243, upper = STR 41236/41238/
  41240/41242; index i = position in the row string): marker top-left (page-relative, origin (10,35)) =
  (33·i + 11, 54), (33·i + 59, 82), (33·i + 71, 110), (33·i + 82, 138) for rows 0..3 — i.e. in window
  coordinates (33·i + 21, 89), (33·i + 69, 117), (33·i + 81, 145), (33·i + 92, 173) **[confirmed at runtime]**
  (= 33·i + 13 etc. if measured against a (8,35) origin).
- 10-key rows `789`, `456`, `123`: marker top-left = (33·i + 200, 83 / 111 / 140); row `0.`: (66·i + 200,
  167).
- Keycap text: each key's character (`%c`) drawn centred (single line) in a 31×25 rectangle (`0` key 64
  wide) whose top-left equals the marker position (= row origin + (1,44)); font: bold (weight 700),
  height = 0.75 × 25 = 18 px, face "Arial" (the original asks for the misspelt "Ariel", which falls back
  to the system's substitute). Letters are drawn in the current case; of the punctuation only the keys
  in the row strings are labelled.
- Tooltip hot rectangle: 33×33 from the marker position.
- Shift L 1324 at (10,139) and Shift R 1325 at (425,139), 71×22, shown in typing mode only; either toggles
  upper/lower case: re-draws keyboard, markers and labels for the other case.
Key array maintenance: per mode, the persistent array is a running weighted average of per-session
analyses:
```
merge(a, na, b, nb)[i] = a[i]==0 ? b[i] : b[i]==0 ? a[i] : (a[i]*na + b[i]*nb) / (na+nb)   (integer)
after each analysis X:  session = merge(session, nSession, X, 1); nSession += 1
                        persistent = (nSession == keyAnalysisCount+1) ? session
                                     : merge(persistent, keyAnalysisCount, session, nSession)
                        keyAnalysisCount += 1
display uses merge(persistent, keyAnalysisCount, session, nSession)
```
(nSession is not stored; it restarts at 0 each run.) Index layout: §3.9. **[confirmed]**

### 7.6 Printing **[confirmed]**
Each tab can be printed (document titles "Progress Summary Graph", "Progress Over Time Graph",
"Key Proficiency Graph"). A modern engine may print/export an image of the tab instead.

### 7.7 Certificates **[confirmed]**
Two printable certificates, background = full-page stretch of a DIB from `mavis.res` (ordinal id):
- **Accomplishment** — id 502 (2400×3150, portrait). Printed from the Progress screen when the goal is
  not yet achieved. Fields (rectangles in bitmap pixels, origin top-left):
  name (998,1015)-(1718,1073); accuracy "`<n>%`" at (704,1945)-(913,2002); adjusted speed at
  (704,2148)-(913,2206); date `%B %#d, %Y` (e.g. "June 7, 1999") at (1362,1945).
- **Completion** — id 506 (2400×3150). Printed when the goal is achieved (Progress screen, or the
  goal-achieved dialog DLG 132 button 7514 "Print Certificate"). Fields: name (425,1593)-(1473,1651);
  goal speed at (1367,1758); hours of training at (1103,1899); day `%#d` at (790,2051), month `%B,` at
  (1178,2051), year `%Y` at (1426,2051). Hours text **[confirmed]**, with T = `totalTypingMs` of the mode:
  T = 0 → "0"; T ≤ 16 200 000 → `%3.2f` of T / 1 800 000.0; else `%d` of T / 1 800 000 (integer). (The
  divisor is 30 minutes, so the printed "hours" are twice the real hours — same quirk as §7.3.)
- Landscape variants ids 501/505 exist but are never selected. Text: 16-pt font, transparent background,
  name centred in its rectangle **[inferred]**, other fields drawn at the rectangle's top-left. Print job
  name "MAVIS CERTIFICATE".

### 7.8 Goal achieved event **[confirmed]**
Only on the lesson (Laptop) screen, at the normal completion of an item whose definition has
normalFlag = 1 and quizNumber ≥ 1 — in practice only the Goal Assessment lessons (Lesson.res 8600–8602,
8700–8702, `04 §2.1`, `04 §9.5`) — when that lesson's adjusted speed ≥ the user goal: Mavis shows
Lesson.res 9271/9272 with `<name>`, `<awpm>`, `<goal>`, `<wpm>`, `<acc>` replaced, one of Sound.res
3710–3712 plays, then DLG 132 (message + Ok + 7514 "Print Certificate"); Print Certificate prints the
Completion certificate (§7.7). No level condition here (unlike the Progress window, §7.2a).

### 7.9 Format strings (printf-style texts used by this spec) **[confirmed in code]**
The original fills these with C `printf` semantics (`%d` = signed decimal integer, `%s` = string, `%%` =
a literal percent sign). Arguments are listed in the order they are consumed. "Name" = the user's first
name (the same value the Progress window greets with). Texts are referenced by id/prefix only.

| Source | Placeholders (in order) | Arguments, in order | Where shown |
|---|---|---|---|
| STR 68 (typing) | `%d` `%d` `%%` `%d` | raw speed WPM; accuracy % (the `%%` prints the sign after it); adjusted speed AWPM | Summary status 1017, case 3 of §7.3 |
| STR 69 (10-key) | `%d` `%d` `%%` `%d` | raw speed KPM; accuracy %; adjusted speed AKPM | same |
| STR 70 (typing) | `%d` `%d` `%d` `%%` `%d` | hours; minutes; percent of goal (`%%` follows it); goal WPM | same, appended to STR 68 |
| STR 71 (10-key) | `%d` `%d` `%d` `%%` `%d` | hours; minutes; percent of goal; goal KPM | same, appended to STR 69 |
| STR 72 (10-key) | `%d` | goal KPM | Summary status, case 2 (after STR 74) |
| STR 73 (typing) | `%d` | goal WPM | same |
| STR 41279 (typing) | `%s` `%d` | name; goal WPM | Summary status, case 1 (whole text) |
| STR 41280 (10-key) | `%s` `%d` | name; goal KPM | same |
| STR 41216 | none | — | lesson pause box (`08 §5.8` style 2, Resume / Start Over / End Lesson), shown verbatim when a lesson on the Laptop screen is paused |
| exe data string beginning `Please enter a goal speed of at least` (not in the STRINGTABLE) | `%d` | minimum goal for the user's age group in the chosen mode (WPM 25/35/40 or KPM 100/135/140, §5.3) | plain system message box with an OK button, registration goal page (§5.3) |

Composition details:
- Case 3 of §7.3 is a **single** format operation: the format string is name + STR 68 + STR 70 (or
  name + STR 69 + STR 71) and the seven arguments are (speed, accuracy, adjusted, hours, minutes,
  percent, goal). STR 68/69 (and STR 74) begin with ": " so they read naturally after the name; STR 70–73
  begin with a blank line (two newlines), so the static shows two paragraphs.
- Case 2 likewise formats name + STR 74 + STR 73/72 with the single argument goal (STR 74 has no
  placeholders).
- Quirk: in cases 2 and 3 the name becomes part of the format string, so a `%` in a user's name would be
  interpreted as a placeholder by the original. A reimplementation should substitute the arguments into
  the STR texts first and then prepend the name literally **[inferred: intended behaviour]**.
- The goal-minimum message lives in the exe's data section: locate it as "the NUL-terminated ASCII string
  in `Mavis10.exe` beginning with `Please enter a goal speed of at least`" (`02 §6`); if it is not found,
  fall back to equivalent neutral text with the minimum filled in. Only the minimum is checked there; the
  message box title is the application's default caption **[inferred]**.
- 10-key vs typing is the user's current typing mode (§3.3); it selects every pair above.

---------------------------------------------------------------------------------------------------

## 8. Ergonomics feature **[confirmed]**
Opened by the feature `Ergonomics` (`03 §7.1`; Media Center button). While open, the menu items Go To, Progress, Settings, Help, Pause,
Exit and Shut Down are disabled.

**Window.** Wizard window of §5.3 with board `mavis.res` 11506 (640×440; Bob, the "Ergo Human", on the
left), placed at main-window client (0,20) **[inferred: the code adds (2,22) to the main window's outer rectangle, which is (−2,−2) from the client origin, cf. §5.4]**. Two pages share item index `i` (0..13: 0 intro, 1..12 questions,
13 end): Checklist (DLG 11518) and Evaluation (DLG 134), both with page board `mavis.res` 12587 (318×404)
on the right-hand part of the window: page origin **(322,35)**, the page board drawn at page (0,0), clipped to the page
(368×357) and the window, so window (322,35)–(639,391) shows its top 357 rows **[confirmed in code]**.
Frame controls (window coordinates): tabs Checklist 12530 at (427,5), Evaluation 12531 at (533,5);
bottom row y=403: BACK 12554 at x=342 (disabled at start), NEXT 12555 at x=438, CLOSE 2202 at x=547.
Opens on the Checklist at i = 0.

**Stored answers at open [confirmed in code; confirmed at runtime].** When the window opens it copies
the user record's whole ergonomics block (§3.6: rating, extra and slot ratings of all 14 items) into its
working copy and immediately redraws Bob from it — so answers stored by an earlier session are shown
on Bob (green/red parts) from the first frame (e.g. a stored "bad" answer to question 1 shows
`mavis.res` 11521 at (44,308)). All later answers edit the working copy; CLOSE writes it back. The
Checklist question layout also pre-selects the slot whose slotRating equals the stored rating and draws
the 12588 frame there **[confirmed in code]**; at runtime under Wine no such frame was visible on
question 1 before a click **[W? — unresolved; the code path draws it]**.

**Navigation.** NEXT: i += 1; on the Checklist past 13 → switch to Evaluation at i = 0; on the Evaluation
i stops at 13 and NEXT is disabled. BACK: i −= 1; on the Evaluation below 1 → switch to the Checklist at
i = 13; on the Checklist BACK is disabled at i = 0. Clicking a tab switches pages keeping i (Checklist
tab: if i ≥ 1 BACK enabled). CLOSE copies the answers into the user record (§3.6), saves it and re-enables
the menu.

**Keyboard focus in the frame [confirmed in code; NEXT part confirmed at runtime].** When the window opens
the Checklist tab holds the focus (selected + focused → frame 4, `§5.3` tab frames). A click on a frame push
button (BACK, NEXT, the Video button on the page) gives that button the keyboard focus (standard push-button
behaviour) and the navigation code never moves it, so the clicked button **stays in frame 1 on every
following page**, also when the pointer is elsewhere afterwards (`03 §8.5`). Clicking a picture slot does
not take the focus (the slots are hit rectangles of the page, not controls). Exceptions:
- every **view switch** — NEXT past Checklist i = 13, BACK below Evaluation i = 1, or a tab click — moves
  the focus to the tab of the view now shown (that tab frame 4, the other tab frame 0); the button that was
  clicked drops to frame 0;
- a focused button that becomes disabled (NEXT at Evaluation i = 13, BACK at Checklist i = 0) shows frame 3;
  no code moves the focus away from it **[inferred: system keeps the focus on the disabled button]**.

**Partial repaint on a page change [confirmed in code; matches runtime pixel measurements].** A page
layout (every NEXT/BACK/tab action) redraws the page picture completely into the page's off-screen copy
(board 12587, then title strip, panel or pictures, …) but asks the window to refresh **only** these
page-relative rectangles (right/bottom exclusive):
| When | Refreshed rectangle(s) |
|---|---|
| every layout | title strip (28,26)–(159,44) |
| every layout, Checklist view | (20,140)–(300,225) |
| every layout, Evaluation view | (20,205)–(300,225) |
| additionally on a view switch | (30,80)–(290,205) |
plus the child controls, which repaint only their own rectangles when their text changes or when they are
shown/hidden (question static (30,85) 260×55, feedback static (30,85) 260×120, instruction static,
Video button). The text statics paint the **page-board pixels** under their own rectangle as background
(the board's pale panel colour (247,239,239)), then the text — they never paint white. Everything else on the
page keeps the pixels that were on screen before. The panels `ctrl.res` 12534–12537 are **270×140**, white
with transparent (index 0) rounded corners, drawn at (25,82), i.e. over (25,82)–(295,222). Consequence: after a
panel page (Welcome i = 0, Review i = 0, Finished i = 13) the following question page still shows the old
panel's **white** in the strips that nobody refreshes — rows 82..84 across x 25..294 (except right after a
view switch, which refreshes x 30..289 of those rows) and the columns x 25..29 and 290..294 down to y 139 on
the Checklist view / y 204 on the Evaluation view (column 25 is mostly transparent corner/edge of the
panel, so the visible white starts at x 26). In main-window client coordinates (page + (322,55)) that is the
white frame seen at runtime: x 348..351 and 612..616, rows 137..139, down to y 194 (Checklist) / 259
(Evaluation), with the pale panel colour inside. It is **not** a white static background. The strips persist
until the page is fully repainted (e.g. window first shown, or uncovered by another window) **[inferred]**. A
reimplementation that wants pixel identity refreshes only the rectangles above; one that redraws the whole page
differs from the original only in these strips.
**Checklist page** (page-relative): title strip at (28,26) = `ctrl.res` 12539 + i (12539 "Welcome",
12540..12551 "Example 1/12".."Example 12/12", 12552 "Finished"). For i = 0 / 13 a panel `ctrl.res` 12534
("Welcome") / 12535 ("Finished") at (25,82). For questions: question text (STR 63599 + i; i = 1 uses
63600) in a static at 30,85,260,55; three pictures `mavis.res` P[i][k] (85×74) at slot positions
(30,140), (120,140), (205,140) with
`P = 1:11544,11543,11545  2:11546,11547,11548  3:11550,11549,11551  4:11552,11553,11554
5:11556,11557,11555  6:11559,11558,11560  7:11562,11563,11561  8:11564,11565,11566  9:11568,11569,11567
10:11571,11570,11572  11:11573,11574,11575  12:11577,11578,11576`.
The slot of the current answer is framed with `mavis.res` 12588 (85×74, transparent centre). Hit
rectangles: (30,140)-(115,215), (120,140)-(200,215), (205,140)-(290,215); the cursor becomes the hand
cursor over them. Clicking slot k: rating[i] = slotRating[i][k] (§3.6), frame moves, Bob is redrawn.
Instruction static (32,285,255,45): STR 63612. The instruction text (63612 here, 63613 on the Evaluation
view) is set on **every page layout**, including the very first one when the window opens and the one
done when the Evaluation view is entered — it is visible from the start, not only after the first NEXT
**[confirmed in code; confirmed at runtime]**. It depends only on the view, never on i: the Checklist's
"Welcome" (i = 0) and **"Finished" (i = 13) pages also show STR 63612**, and the Evaluation's i = 0 and
i = 13 pages show 63613 — the instruction panel is never blank on any page **[confirmed in code;
confirmed at runtime: Checklist "Finished" after question 12 kept 63612]**.

**Evaluation page**: title strip 12538 "Findings" for questions, 12539/12552 for i = 0/13; panel
`ctrl.res` 12536 ("Review") / 12537 ("Congratulations") at (25,82) for i = 0 / 13. For questions a feedback
static (30,85,260,120): rating 0 → first feedback string of the question; rating 1/2 → second or third
string (per question, chosen by a coin flip made when the wizard opens); unanswered → STR 85. Feedback
STR 63614 + 3·(i−1) + {0,1,2}. Instruction static: STR 63613. Video button 12553 (page-relative (210,224))
shown on the Evaluation page only, enabled when question i has a video: plays `BODYnn.AVI` (`07 §3`) with
nn = 05 for i = 3; 04 for i = 5, 6, 8; 07 for i = 9, 10; 08 for i = 11, 12.

**Bob (window coordinates, both pages).** Redraw = board 11506, then for each question q = 1..12 with
part bitmaps B[q] = (current, good, bad) and position (x, y):
```
if q == i:            draw B[q].current at (x, y − 20)     # yellow highlight of the current question's part
if rating[q] == 0:    draw B[q].good at (x, y − 20)        # green
elif rating[q] in 1,2: draw B[q].bad at (x, y − 20)        # red
(unanswered: nothing more)
```
| q | current, good, bad (`mavis.res`) | x,y |  | q | current, good, bad | x,y |
|---|---|---|---|---|---|---|
| 1 feet | 11520, 11519, 11521 | 44,328 | | 7 back/body | 11532, 11531, 11533 | 206,45 |
| 2 legs | 11526, 11525, 11527 | 85,209 | | 8 seat height | 11511, 11510, 11512 | 226,267 |
| 3 wrist | 11541, 11540, 11542 | 114,165 | | 9 head/text | 11517, 11516, 11518 | 26,67 |
| 4 mouse | 11529, 11528, 11530 | 97,146 | | 10 screen | 11535, 11534, 11536 | 42,47 |
| 5 chair | 11514, 11513, 11515 | 182,121 | | 11 table | 11538, 11537, 11539 | 0,156 |
| 6 chair legs | 11508, 11507, 11509 | 158,289 | | 12 keyboard | 11523, 11522, 11524 | 55,167 |
All parts are drawn with palette index 0 transparent; then the area (0,0)–(320,390) is repainted.

**Narration** (voice on; each item at most once per wizard opening per page; voice names in `Sound.res`,
`07 §1.3`): Checklist: i = 0 `ergobob`, 1 `ergfoot`, 2 `ergleg`, 3 `ergwrist`, 4 `ergmouse`, 5 `ergchair`,
6 `ergnlegs`, 7 `ergbody`, 8 `ergheight`, 9 `ergtext`, 10 `ergscreen`, 11 `ergtable`, 12 `ergkeybrd`,
13 `ergocong`. Evaluation: i = 0 `ergoeval`, 13 `ergoend`, nothing for questions.

There is **no break-reminder** feature in this version.

---------------------------------------------------------------------------------------------------

## 9. Other dialogs used by these features (exe RT_DIALOG) **[confirmed]**
Dialog templates mostly hold placeholder positions; pages reposition controls at activation and the
screens are skinned (`03`). Mapping:
| DLG | Feature | Key controls |
|---|---|---|
| 107 | Custom wizard: Text Source | 1319 edit, 1179/1180/1181/1198 radios, 1192 list, 1184 button, 1105/1185/1109 statics |
| 109 | Wizard text page (registration name) | 1026 edit, 1025 prompt, 1027 hint, 1365 picture |
| 110 | Undelete custom lessons | 2080 list (multi-select), 2081 Undelete, 2082 Close |
| 111 | "Back to Lesson Designer" prompt | 2083 Continue Lessons, 2084 Return to Lesson Designer, 1265 Cancel, 1273 message |
| 112 | Settings: Typing | see §5.4, help 2088 |
| 113 | Progress: Summary | 1012 chart area, 1016 help, 1017 status |
| 114 | Wizard choice page (§5.3) | 1326-1328 radios, 1026/1028/1029 option labels, 1025 prompt, 1027 hint; 1318 list (list-mode variant, unused) ; 1365 picture placeholder (picture is drawn into the page instead) |
| 115 | Progress: Key Proficiency | 1018 help, 1324 Shift L, 1325 Shift R |
| 116 | Progress: Over Time | 1015 chart area, 1017 help, 2206 Zoom |
| 117 | unused template (the wizard frames create their buttons themselves, §5.3/§5.4/§7.2a/§8) | — |
| 119 | Custom lesson / speed-test file chooser | 1175 list, 1139 Start Lesson, 1169 Open Other..., 1/2 OK/Cancel, 1176 description, 1174 label |
| 120 | Custom wizard: Lesson Area | §6.6 |
| 123 | Custom wizard: Limits | §6.6 |
| 124 | Wizard welcome page | 1027 text |
| 125 | Custom wizard: Goals | §6.6 |
| 129 | Placement prompt (lesson engine) | 1224 Test Typing Level, 1226 Go to First Lesson, 2 Cancel |
| 130 | Wizard number page (goal) | 1026 number edit, 1025 prompt, 1027 hint, 1365 picture |
| 131 | Previous (recent) lessons | 2217 list, 1139 Start Lesson, 2 Cancel, 1176 description, 1105 help |
| 132 | Goal achieved | 1 Ok, 1273 message, 7514 Print Certificate |
| 134 | Ergonomics Evaluation (§8) | 1328 instruction, 12553 Video, 1327 / 63650 text statics |
| 11518 | Ergonomics Checklist (§8) | as 134; 1374-1376 picture-slot placeholders (hidden; slots are hit-tested directly) |
| 12509 | Wizard finish page | 1027 text |
| 204, 205, 206 | Password dialogs — UNUSED, drop | — |
| 208 | Quit | 6 Yes, 7 No, 2070 Start As a Different User |
| 209 | Yes/No message | 6, 7, 2074 message |
| 210 | Settings: Audio | §5.4 (help 2097, label 2096) |
| 211 | Settings: User | §5.4 (help 2106) |

---------------------------------------------------------------------------------------------------

## 10. Web / registration leftovers **[confirmed]**
- Script action `LaunchBrowser` (Media Center globe): opens `<exe dir>\mavis.htm` in the default browser;
  if missing it is created with a one-link page pointing to `http://www.mavisbeacon.com/`. Errors: STR 10
  (no default browser), STR 11 (launch failed). Optional for the reimplementation (open the URL or no-op).
- An online "LaunchRegistration" helper (spawning an external program found via a registry value) has no
  caller — drop. `Setbrows.exe` / AOL are not referenced — drop.
- `mavisweb.txt` (STR 8) is referenced as a web-content name **[unknown use]**.

---------------------------------------------------------------------------------------------------

## 11. Open questions **[unknown]**
- CLesson string #15 (never seen non-empty).
- Exact Y-axis step rule of the progress charts (§7.3); chart hover tooltips (not seen under Wine).
- The settings radio hot areas (§5.4) are unresolved. (Page origins of all wizards: now confirmed, §5.3.)
