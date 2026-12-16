# 04 — Lessons, Curriculum and Typing Engine

Scope: the lesson data in `Lesson.res`, the curriculum (syllabus) and how the next lesson is chosen,
placement test, lesson text generation, the typing window, keystroke judging, scoring formulas,
end-of-lesson evaluation and Mavis' feedback, goal tracking, Practice area and Speed Test area.

Cross-references (covered by other specs): screen scripts / buttons / transitions (03),
user records & stats persistence (05), games (06 part 1/2), audio/video formats and playback (07),
report printing (05 §7.6–7.7), screen scripts (03), hub screens and the Mavis panel (08).

Notation: **[confirmed]** seen in code/data; **[inferred]** strong deduction; **[unknown]** not determined.
"Mode" = Typing (0) or 10-Key (1). "Level" = Beginner (0) / Intermediate (1) / Advanced (2).
Random(a,b) means the original's integer random in the inclusive range [a,b] (see §12).

---------------------------------------------------------------------------------------------------

## 1. `Lesson.res` object map

All objects are type 1 (data). Text uses Windows-1252. Two encodings occur:

* **Binary lesson records** (§2): ids 6000–6224, 8000–8067, 8500–8501, 8600–8602, 8700–8702.
* **0x07-separated lists**: entries separated by byte 0x07; a trailing 0x07 (and sometimes a trailing
  NUL) may be present. Entry *i* is addressed by index (0-based). **[confirmed]**
* **Plain templates** (no 0x07): report/graph paragraphs with `<tag>` placeholders.

Id-range map **[confirmed]** (purpose of a few marked inferred):

| Ids | Kind | Purpose |
|---|---|---|
| 6000 | record | Typing placement ("diagnostic") lesson |
| 6001–6224 | records | Typing curriculum, chapters 1–25 (see §3) |
| 8000 | record | 10-Key placement lesson |
| 8001–8067 | records | 10-Key curriculum, chapters 1–6 (8023 does not exist) |
| 8500–8501 | records | Speed-test lesson definitions (chapter 200) |
| 8600–8602 | records | Typing "Goal Assessment" lessons (chapter 210) |
| 8700–8702 | records | 10-Key "Goal Assessment" lessons (chapter 220) |
| 9000 | list | Error messages |
| 9001 | list | "Warning!" caption |
| 9002 | list | Misc UI strings (legacy titles, "Scores", …) |
| 9003 | list | Key / hand / finger names; finger codes THMB LPNK LRIN LMID LIDX RIDX RMID RRIN RPNK; "Row 1".."Row 5" |
| 9004 | list | Lesson status messages (index 5 too many errors, 6 time expired) |
| 9005 | list | Key-guide sentence fragments (§6.4) |
| 9006 | list | Key-learning ORDER strings: [0] typing, [1] 10-key (§4.3) |
| 9007 | list | Activity names (legacy) |
| 9008 | list | Score report fragments and rating phrases (§9.3) |
| 9009, 9010, 9011, 9013, 9014, 9015, 9016, 9042 | lists | Legacy commentary phrases (locations, weaknesses, encouragement, content-source names, meter/guide-hand toggles). Builders exist in code but have no callers in v10 **[inferred: unused]** |
| 9012 | list | Problem-category names (index 1..20 = categories of §10.3, 0 = "certain keys") |
| 9019 | list | 500 most-used words |
| 9020 | list | Business text paragraphs (source code 6) |
| 9021 | list | Fun facts |
| 9022 | list | Hurdle words |
| 9023 | list | Jokes **[inferred unused by lessons]** |
| 9024 | list | Number-practice sentences |
| 9025 | list | Commonly misspelled words (source code 0x20) |
| 9026 | list | Famous quotes |
| 9027 | list | Riddles **[inferred unused by lessons]** |
| 9028 | list | Symbol-text sentences |
| 9030–9041 | list | Classic-literature passages (entry 0 title, rest text) |
| 9050–9061 | text | Transcription exercises 1–12 |
| 9063 | list | Word fragments (PATTERN_WORDS) |
| 9064–9073 | text | Dictation letters 1–10 with audio cues (§5.5) |
| 9074/9075 | list | Youth dictionary, lower-case / Capitalised (18 269 words each) |
| 9076/9077 | list | Teen dictionary lower / Capitalised (31 099 words) |
| 9078/9079 | list | Adult dictionary lower / Capitalised (36 391 words) |
| 9080/9081/9082 | list | Paragraph collections: adult / teen / youth |
| 9101–9124 | list | Per-chapter drill word lists (id = 9100 + chapter) |
| 9126–9133 | list | Proficiency-evaluation texts (id = 9125 + chapter/3) |
| (9125) | — | does not exist; it would only be requested by BASIC at chapter 25 or PROFICIENCY_EVAL at chapters 0–2, which no record uses **[confirmed]**. If requested anyway, treat as an empty list. |
| 9135–9148 | list | Adult sentences for chapters 11–24 (id = 9124 + chapter) |
| 9151–9164 | list | Teen sentences (id = 9140 + chapter) |
| 9166–9179 | list | Youth sentences (id = 9155 + chapter) |
| 9180–9216 | template | Progress-report paragraphs (unused by v10, §10.3) |
| 9220–9270 | template | Ergonomics report paragraphs (05 §8) |
| 9271 / 9272 | template | "Goal reached" text, typing / 10-key (§9.5) |
| 9300 / 9301 | list | Placement result messages, typing (9 entries) / 10-key (5 entries) (§7) |

### 1.1 Escape sequences inside lesson texts **[confirmed]**

Byte 0x1F introduces a two-byte (or longer) code:

| Sequence | Meaning |
|---|---|
| 0x1F `@` | Hard line break. Becomes a required **Enter** (CR) in the final lesson text. |
| 0x1F `A` | Sentence break: becomes 2 spaces (Spacing=Two) or 1 space (Spacing=One). If it is immediately followed by 0x1F `@`, the `0x1F A` is simply deleted. |
| 0x1F `~` | Placement-test checkpoint (only in 6000/8000); removed, position remembered (§7). |
| 0x1F `{NAME}` | Dictation audio cue (9064–9073); removed, position remembered (§5.5). |
| 0x1F NUL | End marker; trailing spaces before it are removed. |

Other text rules applied to every generated lesson text **[confirmed]**:
* If Spacing = Two, every ". " (period followed by one space) gets an extra space inserted.
* 10-key items with F18 "numbers in a column" (§16.2): every space becomes CR (one number per line); a run of spaces yields a single CR **[confirmed]**.

## 2. Lesson record format (ids 6000–8702) **[confirmed]**

Little-endian, no padding. `u32` = 4 bytes; `str` = u32 length followed by that many bytes (no NUL);
a length ≥ 0xFFFF is treated as an empty string.

| # | Type | Field | Notes |
|---|---|---|---|
| 1 | u32 | chapter | 0–25 typing; 100–106 10-key; 200 speed test; 210/220 goal tests |
| 2 | u32 | sub | index within chapter (lesson id = chapter base + sub) |
| 3 | str | title | shown as lesson title |
| 4 | str | mavisIntro | Mavis' written introduction for this lesson |
| 5 | str | text | literal lesson text, **or** a content-source keyword when field 6 = 1 |
| 6 | u32 | textIsSource | 1 → field 5 is a keyword of §5.1 |
| 7 | u32 | isQuiz | 1 → scored quiz / proficiency / test |
| 8 | u32 | quizNumber | 1–39 (0 for most non-quizzes; also used to decide whether results go in the history, §9.1) |
| 9 | u32 | reserved | always 0 |
| 10 | u32 | isIntro | 1 for "Introducing …" lessons |
| 11 | u32 | length | target text length in characters (75/150/200/250); for source-generated text it is scaled by age group: Youth ×0.6, Teen ×0.8, Adult ×1.0 (truncate) |
| 12 | str | lessonType | `LL_INTRO`, `LL_DRILL`, `LL_PROF`, `LL_LAPTOP`, `LL_CHAMELEON`, `LL_FLY`, `LL_RACE`, `LL_SUB`, `LL_GROC` (`LL_PENGUIN`, `LL_SPACE` also recognised) |
| 13 | str | keys | the chapter's new-key set (e.g. `asdf`), or `diagnostic`, or `advanced`. May contain CR LF repetitions; only the characters matter |
| 14 | u32 | normalFlag | 1 for regular lessons; 0 for quizzes, extra practice, placement |
| 15 | u32 | tier | 0 beginner, 1 intermediate, 2 advanced (the user's level is set to this when the lesson loads, except during a remedial detour, §8.4) |
| 16 | str | voiceCode | selects Mavis' spoken intro (§9.6) and some behaviours: `PRW KIW KDW KPW QUW REM REM2 GDW GDW2 COW PBW SPW NUW ERGW KPEW ADV ADW RGW DIW IDW SPDTST GOALTST` |

lessonType → window type (used throughout): INTRO 0, DRILL 1, PROF 2, LAPTOP 3, CHAMELEON 4,
FLY 5, RACE 6, SUB 7, GROC 8, SPACE 9, PENGUIN 12; speed test uses 11. Types ≥ 4 are games
(06 part 1/2). **[confirmed]**

Chapter base ids **[confirmed]**:
* Typing chapters 0–25: 6000, 6001, 6007, 6015, 6023, 6029, 6036, 6044, 6051, 6059, 6066, 6075, 6081,
  6090, 6099, 6105, 6114, 6120, 6128, 6135, 6143, 6149, 6159, 6166, 6172, 6183.
* 10-Key chapters 0–6: 8000, 8001, 8007, 8015, 8024, 8032, 8048.

### 2.1 Load-time adjustments **[confirmed]**
1. voiceCode `GDW2` is treated as `COW`, and `REM2` as `REM` (after step 2 below is evaluated on the raw value).
2. "Games frequency" user setting (Never / Sometimes / Often, §11):
   * Never: a lesson with voiceCode `GDW` becomes type LAPTOP, code `COW`, with replacement intro text **E3** (Appendix C).
   * Often: `GDW2`→`GDW` (intro text **E4**) and `REM2`→`REM` (intro text **E5**) lessons become games. Game choice: 10-key → RACE if tier 0 else GROC; typing → if code was REM: chapter < 13 → FLY else SUB; otherwise random SUB/RACE (50/50).
3. If `keys` = `diagnostic`, the placement checkpoints are extracted (§7).
4. Unless the lesson is diagnostic/advanced/INTRO/DRILL, starting it marks every key up to and including the last character of `keys` as known (§4.3). A PROF lesson also does so at its end.
5. During a remedial detour (§8.4) the intro of chapter 10 sub 5 is replaced by **E1** and of chapter 10 sub 6 by **E2**
   (Appendix C) **[confirmed]**.
6. If the user's level is Advanced and the 5-lesson counter rolls over (counter starts at 4, decremented per lesson load, when it would go below 0 it resets to 4 and a goal test is used), a Goal Assessment is loaded instead: Random(8600,8602) typing, Random(8700,8702) 10-key.

## 3. Curriculum (syllabus)

### 3.1 Structure **[confirmed]**
Typing: chapter 0 = placement; chapters 1–10 beginner (home row … `.,`), 11–24 intermediate
(shift keys, punctuation, number row, symbols), chapter 25 advanced (42 lessons, sub 0 = Advanced
Diagnostic, 1–28 exercises, 29–41 game lessons). 10-Key: chapter 0 placement, 1–4 beginner
(456, 789, 123, 0.), 5 intermediate (columns/diagonals), 6 advanced (20 lessons; 0 diagnostic,
1–10 exercises, 11–19 games).

Inside each regular chapter the pattern is: Intro (KIW) → Drill (KDW) → Practice (KPW) → optional
extra lessons/games → Quiz (QUW, isQuiz=1) → Extra Practice 1 → Extra Practice 2
(REM/REM2, isQuiz=0, normalFlag=0) → in chapters 3, 6, 9, 12, 15, 18, 21, 24 a Proficiency lesson
(PBW, isQuiz=1) located exactly 3 subs after the quiz. Full per-lesson table: generate from the
records (title, type, source, length, tier, voiceCode).

### 3.2 Key-introduction chapter table **[confirmed]**
Used for remedial detours (§8.4):
`asdf`→1, `jkl;`→2, `ei`→3, `gh'`→4, `ur`→5, `ty`→6, `qwop`→7, `vbnm`→8, `zxc`→9, `,.`→10,
`HIJKLMNOPUY`→11, `ABCDEFGORSTVWXZ`→12, `?:"!`→13, `123`→14, `456`→15, `78`→16, `90`→17,
`@#$`→18, `%^`→19, `&*`→20, `()_-`→21, `+=`→22, `[]{}`→23, `<>/`→24.

## 4. User-dependent parameters

### 4.1 Age groups and requirements **[confirmed]**
Age group: 0 Youth, 1 Teen, 2 Adult (default). The same three groups carry different labels in
different places — settings page "Up to 11" / "12 to 15" / "16 and over", registration wizard
"ages 8-11" / "ages 12-15" / "ages 16+" (05 §5.3), practice folders `5-8` / `9-13` / `14-Adult` (§13.1)
**[confirmed: one stored value, three label sets]**.
`mavis10.ini` section `[Mavis Beacon 10]`, keys `LessonReq<Youth|Teens|Adult>:<TYPE|10KEY>`,
value `"a b c d e f"` (six decimal numbers, each a run of digits separated by one non-digit):

| Pair | Meaning |
|---|---|
| a, b | Beginner: required speed (WPM, or KPM for 10KEY), required accuracy % (this is the 50/60/70 default table of 05 §3.2) |
| c, d | Intermediate: speed, accuracy % |
| e, f | Advanced: speed, accuracy % |

The key read depends on the current age group and mode; it is re-read whenever age or mode changes.
If the key is missing: speeds 10/20/25 (typing) or 90/95/100 (10-key), accuracies 50/60/70.
If a speed value is < 1, fallback speeds are 20/30/45 (typing) and 100/150/225 (10-key).
The required speed is also the **minimum lesson goal speed** for the level (§4.2).

### 4.2 Speed goals **[confirmed]**
Two different goals exist per mode:
* **Lesson goal speed** G (internal, adaptive): initialised by placement (§7); never below the
  level's required speed. Used for time limits (§6.6) and feedback (§9.3). Adjusted after each
  scored lesson (§9.4).
* **User goal** (set by the user on the settings page, also by the registration wizard): when an
  adjusted speed in a quiz reaches it, the "Goal Achieved" sequence runs (§9.5).
* **Accuracy goal**: default 90 % per mode **[confirmed default; no UI found to change it — unknown]**.

### 4.3 Known keys **[confirmed]**
Order strings: typing ``asdfjkl;eigh'urtyqwopvbnmzxc.,YA?":!1234567890@#$%^&*()-_+={}[]<>/``,
10-key `4567891230.` (Lesson.res 9006). The user stores a count N per mode; known = first N
characters, unknown = the rest. `Y` stands for "left-shift capitals", `A` for "right-shift
capitals". Marking a key known sets N = position+1 (never decreases). On level changes the count
is reset to: typing 0 / 30 / 59 (beg/int/adv), 10-key 0 / 11 / 11. Note the typing order has 66
characters; the Advanced reset value 59 leaves `{}[]<>/` unknown until a later "mark known" raises
the count (placement index 7 marks through `/`, i.e. all 66). This is the original table; reproduce
it as is **[confirmed]**.

## 5. Lesson text generation

### 5.1 Content-source keywords **[confirmed]**

| Keyword | Generator |
|---|---|
| (literal) | text field used as-is |
| `500_WORDS` | random words from 9019 |
| `CLASSIC_LIT` | random passage from 9030–9041 (never the same as the previous pick), passages joined by hard breaks, until ≥ length; then cut right after the first `.` at/after the target length |
| `FAMOUS_QUOTES` | "entries" generator on 9026 |
| `HURDLE_WORDS` | random words from 9022 |
| `NUMBER_PRACTICE` | entries generator on 9024 |
| `SYMBOL_TEXT` | entries generator on 9028 |
| `FUN_FACTS` | entries generator on 9021 |
| `COMMON_WORDS` | dictionary generator (§5.3); in 10-key mode the numeric generator |
| `PATTERN_WORDS` | random words from 9063 |
| `SENTENCES` | sentence generator (§5.4); 10-key: numeric generator |
| `PARAGRAPHS` | entries generator on 9080 (adult) / 9081 (teen) / 9082 (youth) restricted to known keys (see below); 10-key: numeric |
| `BASIC` | random words from 9100+chapter; 10-key: numeric |
| `PROFICIENCY_EVAL` | picks 2 (youth, teen) or 3 (adult) distinct random entries of 9125+chapter/3, joined with sentence spacing; 10-key: numeric |
| `TRANSCRIPTION` | Random(9,20) → text 9041+n (9050–9061), **source text hidden** (§6.5); exe string 41255 ("Exercise %d" in User's Guide) is formatted with the exercise number |
| `DICTATION` | Random(21,30) → text 9043+n (9064–9073), **source text hidden**, audio cues (§5.5) |
| (content codes) | In stored items (05 §6.2 field #8, `0x1000 | code`) transcription exercises are codes 9–20 (exercise code − 8 = 1–12, text 9041 + code) and dictation letters codes 21–30 (letter code − 20 = DICT1–DICT10, text 9043 + code) **[confirmed dispatch]**; the custom wizard's lists (STR 7200–7211 transcription, 7220–7229 dictation) map in list order to codes 9+i and 21+i **[inferred from order; matches the disc sample with 0x15 = DICT1]**. Other codes: 0–7, 0x1F, 0x20, 0x25 as above; curriculum-only keywords use 0x29–0x2F (generator-internal only: curriculum items store 0x1026–0x1028 in field #8, §16.1). |
| `SPEEDTEST` | speed-test text (§13) |

Random words generator **[confirmed in code; confirmed at runtime]** (`500_WORDS`, `HURDLE_WORDS`,
`PATTERN_WORDS`, `BASIC`; also the Game Hall texts of Far Off Adventures and Penguin Crossing,
`06p2 §6.2`): the word list is held as separate entries. Repeat: pick a random byte offset
`Random(1, listLength − 2)` in the list, back up to the start of the entry containing it (if the
offset falls exactly on an entry separator, the entry **after** it is taken; if backing up reaches
the start of the list, the first entry is taken), append that **whole** entry and one space; stop as
soon as the text length is ≥ the target. Then remove only the **final trailing space**. The text is
**not** cut to the target length: it always ends with a complete word, and its length is between
target − 1 and target + (longest entry) − 1. Example at runtime: a Far Off Adventures item with
target 150 was 154 characters (24 whole words); Penguin texts ended on whole words.

Entries generator **[confirmed; confirmed at runtime]**: per step pick ONE random byte
offset in the list and back up to the start of the entry containing it (so an entry's chance is
proportional to its length). The original then runs a 200-iteration "keep the shortest" loop, but
every iteration re-uses the same offset, so it always returns that one entry — reproduce simply as
"one length-weighted random entry per step". Append it
followed by a hard break. Stop when length ≥ target. (PARAGRAPHS variant: the scan only accepts text
up to the first character that is not yet known.) **[inferred detail for PARAGRAPHS]**

### 5.2 Numeric generator (10-key) **[confirmed]**
* Alphabet = the known 10-key keys; the whole 10-key order string instead if no key is known yet or
  if the item has F19 (custom, §16.2) — F23 plays no role here. If `.` is in the alphabet, two extra
  `.` are appended (weighting).
* If the item does **not** have F19, the level is Beginner and the requested length exceeds 1000,
  the length becomes 60.
* Groups are generated until the text length >= target. Group size = Random(L/2+1, L) with
  L = 4 + 2*level (Beg 3-4, Int 4-6, Adv 5-8), capped to the remaining length. Each group ends
  with one space.
* Within a group, characters are drawn at random from the alphabet:
  * a character equal to the previous one is rejected with probability 1/4 (Random(0,3)==0);
  * `.` is used only when not at the group start, no `.` yet in this group and >= 3 characters
    remain; it is then followed by exactly 2 more characters;
  * `0` is used only at a group start (and only if no `.` yet): it produces `0.` followed by 2 more
    characters; a `0` drawn elsewhere consumes one character of the group without output
    (quirk of the original);
  * any other digit is appended.

### 5.3 Dictionary generator (COMMON_WORDS, typing) **[confirmed]**
* Dictionary by age and chapter: Youth: chapter < 11 → 9074 (max word length 8), else 9075 (max 12);
  Teen: 9076 (10) / 9077 (12); Adult: 9078 (12) / 9079 (15).
* Focus set, required-count and forbidden set — apply these rules **in order** **[confirmed]**:
  1. forbidden := the user's unknown keys (§4.3).
  2. focus := the lesson's `keys` if the record has normalFlag = 0 (quizzes, extra practice) and the
     chapter is not 11 or 12; otherwise the user's **7 weakest letters** (§10.3).
  3. If chapter < 6: focus := all known keys (overrides rule 2).
  4. If the item has F19 and F23 (Game Hall items, §16): if focus is empty it becomes the whole
     order string; forbidden := empty; the target length is scaled by age (×0.6 youth, ×0.8 teen).
  5. requiredCount := 1, or 0 if the item has F19.
* A word is accepted when `score(word) ≥ requiredCount`, its length ≤ max, and it differs from the
  previous accepted word. The score is computed exactly like this **[confirmed in code]**:
  ```
  score(word):
      n := number of characters of word whose lower-case form is in focus
      if n > 0 and some character of word (lower-cased) is in forbidden: return 0
      return n
  ```
  Consequences: with requiredCount = 1 (normal course items) a word needs at least one focus character
  and no forbidden character. With requiredCount = 0 (**every F19 item** — custom lessons from the
  Custom Lesson wizard (`05 §6.6`), Game Hall items, practice, speed tests) every word scores ≥ 0 and
  passes, so **focus and forbidden (known/unknown keys) are ignored entirely**: only the length limit,
  the no-repeat rule and the chapter-11 rule below filter words. Example: a Beginner who knows only the
  home row still gets Common Words text using the whole alphabet in a wizard-made custom lesson
  **[confirmed at runtime]**. F23 is not needed for this; rule 4 only changes the target length (and the
  sets, which then make no difference).
* Chapter 11 only: words starting with one of `ABCDEFGQRSTVWXZ` are rejected and scanning starts at the
  first entry beginning with `H`.
* Picks: start at a random offset, back up to the start of the entry. Words joined by one space.
  Stops when length ≥ target; a trailing space is removed.

### 5.4 Sentence generator **[confirmed]**
Pool = per-age sentence list for the chapter (§1). Shuffle, take up to 10. For chapters < 14 rank
them by the percentage of their characters that belong to the user's 7 weakest letters (if that
string is empty: `hijklmnopuy` in chapter 11, `abcdefgrstvwxz` otherwise) and use the best first.
Join with two spaces (Spacing=Two) or one. Stop when the target length is reached; Teen/Adult may
stop early if adding the next sentence would exceed 1.3 × target.

### 5.5 Dictation cues **[confirmed]**
`0x1F{DICTn.WAm}` markers are removed; their positions are recorded. When the lesson starts, cue 0
plays; when the typist's position reaches a cue position, cue k plays. Ctrl+R (0x12) replays the
current cue (and, if pressed before any other key, also starts the lesson clock — §6.6 "first
keystroke"). Sound.res base id per letter: DICT1 3402, DICT2 3538, DICT3 3419, DICT4 3430,
DICT5 3443, DICT6 3455, DICT7 3467, DICT8 3488, DICT9 3501, DICT10 3520; cue k plays base+k.
k is the marker's order of appearance in the text (0, 1, 2, …); only the **first** marker's name
selects the base (its `n`); the `m` in `WAm` is not used **[confirmed]**. When a dictation lesson
starts, Mavis shows exe string 53 and (voice on) plays Random(3350,3352); the guide hands are already
shown at rest at this first Start (§6.5).

### 5.6 Imported practice text **[confirmed]**
Files up to 36 000 bytes (longer: warning exe string 7404 and truncation). Typing mode keeps only
printable characters and CR; 10-key mode keeps digits, space, `.` and CR. Leading/trailing
whitespace trimmed. A trailing `@` becomes CR.

## 6. The typing window (Laptop screen)

### 6.1 Window selection **[confirmed]**
* INTRO lessons (type 0): single-key "key guide" window (§6.4).
* Placement test: same multi-line window as below but in diagnostic mode.
* All other non-game types: multi-line typing window.
* Games use their own windows (06 part 1/2; single-line model §6.7).

### 6.2 Multi-line window layout **[confirmed]**
* Child window rectangle: x 112..524, y 22..300 (640×480 screen coordinates).
* Font slots (shared with all typing windows, 03 §1.5): slot 0 "small" = Courier New Bold, cell
  height 16 px, average char width **8 px** (requested explicitly); slot 1 "large" = Courier New Bold,
  cell height 18 px, width chosen by the system. For substitute fonts use a fixed-pitch bold font and
  these metrics: small 8×16, large **10×18** **[large width inferred from the font's 0.6 em advance]**.
  Positive heights are cell heights (line height = cell height).
* Font creation detail **[confirmed in code; confirmed at runtime]**: slots 0, 1 and 6 are requested by
  the face name `Courier New Bold` (weight 0 = default for slots 0/1, 700 for slot 6) with
  pitch-and-family 0, i.e. no fixed-pitch hint. That face name does not exist on standard systems
  (Wine falls back to a proportional sans). The engine must map these slots explicitly to a **bold
  fixed-pitch** font (e.g. Courier New Bold / Liberation Mono Bold) with the metrics above; layout
  (characters per line, caret steps) assumes fixed pitch.
* Resulting geometry (rectangle 412×278): small font 49 characters per line, large 39; visible lines:
  Standard small 5, Standard large 5, Overstrike small 8, Overstrike large 7.
* Colour slots (§6.7): lesson text = slot 0 on background slot 4; typed characters slot 2 when correct,
  slot 3 when wrong.
* Layout depends on the **Standard / Overstrike** setting **[confirmed]**:
  * Standard: each lesson line uses 3 text rows — the lesson text, the typed text directly under
    it, and a blank row. At most 6 lines (small font) / 5 lines (large font) are visible.
  * Overstrike: each lesson line uses 2 rows and the typed characters are drawn **over** the lesson
    text on the same row (blue/red over black). At most 10 (small) / 8 (large) lines visible.
  * Hidden-text modes (transcription, dictation): the lesson text is not drawn and one row fewer is
    used per line — the row dropped is the **blank** row, not the lesson row: the (empty) lesson row is
    kept above each typed row. Standard: line n uses rows 2n (empty lesson row) and 2n+1 (typed text),
    line pitch 2 rows (32 px small font); the first typed row is window row 1 (window y 16, client y
    38..53 small font) and the caret sits at client y 53..56 **[confirmed at runtime: dictation, typed
    ink y 41..51, 72..84, 104..113; caret 53..56]**. Overstrike: one row per line (lesson row = typed
    row) **[inferred]**.
* Line width in characters = floor(width / average char width) − 2. Visible lines = min(the maximum
  above, floor(height / (line height × rows per line))).
* Word wrap: wrap at the last space before the limit; CR (hard break) also ends a line and is shown
  as a pilcrow `¶` (byte 0xB6). Form-feed ends a line without symbol.
* **EOL setting** (05 §3.3 S10): *EOL On* (stored 1, default) = automatic word wrap: the space at
  which a line wraps is typed as a normal space. *EOL Off* (stored 0) = the wrapping space is shown as
  `¶` and must be typed as Enter **[confirmed: dialog radio order and playback code agree]**.
* Caret: a 4-pixel-high underline caret, one character wide, at the next character position in
  the typed row; hidden when option L6 is set (§16.3; INTRO lessons) **[confirmed]**.
* **Geometry inside the window [confirmed in code; confirmed at runtime]:**
  * Left margin = **one character cell** (the font's average char width, 8 px small): column *c* of a
    row starts at window x = (c + 1) × charWidth, i.e. client x 120 for column 0 with the small font.
    (The usable width rule above, floor(width/charWidth) − 2 characters, leaves the matching cell on
    the right.) Row 0 starts at the window top (no top margin); rows are one cell height apart
    (Standard mode: lesson row, typed row, blank row → one lesson line every 48 px with the small font).
  * Caret: width = charWidth, height 4, top = typed-row top + cellHeight − floor(cellHeight / 10)
    (small font: row top + 15, so it covers the last pixel row of the cell and 3 rows below; e.g. client
    y 53…56 under the first lesson line); x = the column of the next character to type.
  * The caret is the system text caret: it **blinks** at the system caret blink rate (Windows default
    530 ms on / 530 ms off; any ≈0.5 s blink is fine) and is shown only while the typing window has the
    keyboard focus: the typing window shows its caret when it gains the focus and hides it when it loses
    the focus **[confirmed in code]**. So whenever a modal box opens (lesson pause box, game pause/end
    boxes) the caret disappears for as long as the box is open, and it reappears when the focus returns
    to the typing window. This applies to every typing window — lesson, practice, speed test and the
    game windows of 06p1 §1.8 — and to every modal box that takes the focus **[confirmed at runtime: lesson, practice and
    speed-test pause boxes, 0 caret pixels over 2 s each; Space Junk / Shark Attack likewise]**.
* Scrolling: when the cursor line reaches the last visible line (and enough lines remain),
  the window scrolls up by one line pair.

### 6.3 Meters and guide hands (Laptop screen) **[confirmed]**
**Which lessons get what [confirmed in code; confirmed at runtime]:**
| Item | INTRO (0) / DRILL (1) | types ≥ 2 | Placement test |
|---|---|---|---|
| Countdown, progress pie, adjusted-speed counter | not created | created | **not created** (no pie, no speed digits for the whole test) |
| Guide hands (Hands setting on) | **shown** | shown | shown |
The guide hands exist for every Laptop-screen lesson (including INTRO lessons, where they show the pose
for the key being introduced, e.g. `a` → left frame 3, `j` → right frame 9, the pose art containing the
highlighted key cap) whenever the Hands setting is on.

Meters (types ≥ 2, not placement):
* Countdown timer, base (x,y) = (561,167); it only runs when the lesson is timed (§6.6). It ticks
  once per second; each tick also refreshes the adjusted-speed counter. Display `MM:SS` from four
  digit sprites mavis.res 2494 + d (the same digits as the speed counter) at x+0, x+11, x+27, x+38 and a
  colon sprite mavis.res 2642 at x+22, all at y. The tens-of-minutes digit is omitted when it is 0.
  If minutes or seconds would exceed 60 the display is hidden **[confirmed]**. Digit visuals: 08 §5.1a.
* Progress pie: anim.res **2492** only (2493 is not used by v10) at (574,79). With F = the pie's frame
  count and N = text length, after each keystroke the target frame = F × position / N (integer); while
  the text is not finished the last frame is never reached (target capped at F−2 when it would be F−1);
  the pie steps one frame towards the target per update; at lesson end the **full pie** (last frame) is shown **[confirmed; confirmed at runtime]**.
* Adjusted-speed counter: three digit sprites (mavis.res 2494 + digit) each 11 px wide, at
  (25,346) for typing, (494,345) for 10-key; leading zeros hidden. **When it shows what
  [confirmed in code; confirmed at runtime]:**
  * blanked (no digits) when a lesson is loaded or typing starts;
  * during typing it is refreshed with the live adjusted speed **only on the countdown's once-per-second
    tick**, and only when the "speed gauge" user option is on (a stored on/off option, default on, with
    no control in the v10 settings dialogs). The tick exists only for **timed** lessons (§6.6), so in an
    untimed lesson (e.g. every Beginner curriculum lesson) the counter stays **blank while typing**;
  * at lesson end (results case of §9.2, not INTRO/DRILL) it is set once to the lesson's final adjusted
    speed and keeps showing it until the next lesson load / start.
  (The meter updates "after every keystroke" of §10.2 concern the internal values and the pie, not
  this display.)
* Error sound: when Sound effects are on, every wrong keystroke plays Sound.res 3577 in lessons,
  practice and speed tests **[confirmed]**.
* Level indicator buttons 12172/12173/12174 ("BegLevelDisp" etc.) at (557,234): the one matching
  the current level is shown (normal frame 0), the others hidden (08 §5.1a).
* Guide hands (Hands setting on): typing standard keyboard: left anim.res 2504 at (109,310), right
  2505 at (230,310); natural keyboard: 2507 at (40,310), 2508 at (213,310); 10-key: 2506 at (286,329).
  Frame per character from exe tables (§14.2, Appendix B). Behaviour **[confirmed in code; frame
  contents checked by decoding the FLCs]**:
  * **Frame numbering:** the table value is a **0-based** frame index into the hand FLC (0 = the first
    frame stored in the file; valid 0 … header frame count − 1; the FLC's ring/loop frame is not
    counted). Frame counts: 2504 = 45, 2505 = 59, 2506 = 27, 2507 = 47, 2508 = 59; the largest table
    value of each hand is count − 2. An index ≥ the frame count is treated as 0.
  * **Frame layout of each hand FLC:** frame 0 = resting pose. In the four typing-hand FLCs frame 1 =
    the pinky holding that hand's **Shift** key (used when the *other* hand types a shifted
    character, e.g. a capital letter); in the 10-key FLC frames 0–2 all show the resting pose.
    Every key pose is a single odd frame *v* (3, 5, 7, …); frame *v* + 1 is a resting frame again.
    A table value of 0 (character not handled by that hand) therefore shows the resting pose.
  * **What is shown:** a **static single frame** per character — the pose for the **next character
    to type** (the character at the cursor), not for the key just pressed. The FLC never plays as an
    animation (its automatic frame advance is switched off); there is no key-up handling and no
    timing: the pose stays until the cursor character changes. Both hands are updated together: each
    shows table[character] of its own table (so a capital typed by the right hand shows the right hand
    on the letter and the left hand on Shift).
  * **When it changes:** after every judged keystroke (correct, wrong or Backspace) the hands are
    set to the character now at the cursor; when the lesson starts (Start pressed / typing window
    shown) to the first character; on creation and at lesson end to frame 0 (rest). The hands stay
    **visible** (at rest) after the lesson or placement test ends and while the Mavis panel shows the
    result/description; ending the lesson from the pause box (End Lesson) does not reset them — they keep
    the last pose until the next lesson start **[confirmed at runtime; End Lesson path not separately
    traced in code]**. Wrong keys have
    no special pose: if the cursor did not move (stop-on-error items) the pose is unchanged; if it
    moved (normal items), or moved back (Backspace, back-to-word-start), the pose follows the cursor.
    No update is made once the cursor is at the end of the text.
  * The new frame becomes visible at the next stage redraw (the original updates on its idle loop,
    i.e. effectively immediately). Internally, when switching from pose *p* to a new pose, the original
    first steps the delta-coded FLC to frame *p* + 1 (the rest frame after *p*) and then to the new
    frame in the same update; only the final frame is ever drawn, so an engine that can show any
    frame directly simply shows the new frame.
  * Same pose behaviour **during typing** in the Practice and Speed Test areas. **At the end differs per
    area [confirmed in code; confirmed at runtime]:**
    - *Laptop screen:* hands set to rest (frame 0) and kept visible; speed counter shows the final AWPM.
    - *Speed Test end:* the hands are **hidden** (removed, not reset to rest), the speed counter is
      **cleared and hidden** (blank) and the invisible timer object is hidden; then the end panel
      (`08 §5.9`, a non-modal child panel) is shown, so the hands are gone on screen at once.
    - *Practice end:* the same hide/clear calls are made, but the end box (`08 §5.8` style 5) is a
      **modal** Mavis box opened in the same step, and the stage is not redrawn while a modal box is open
      (as in 06p1 §1.5): the counter area is erased at once (blank), while the hands stay **as last
      drawn** — the pose for the text's last character (the cursor no longer moves at the end) — behind
      the box. After the box closes (START OVER / END PRACTICE) the hands are gone until the next
      session creates them **[inferred for the after-close state]**.
    (In the Keys & Fingers screen the hands instead show the key just typed: 08.)

### 6.4 Key-guide window (INTRO lessons, Keys & Fingers) **[confirmed]**
White window; no large key glyph. **Window rectangle (Laptop screen): x 114..524, y 22..304**
(client 410×282 — 2 px narrower on the left and 4 px taller than the multi-line window of §6.2)
**[confirmed in code; confirmed at runtime: white area x 114..523, y 22..303]**. Starting an INTRO lesson
moves the pointer to 5 px inside this window's bottom-right corner, i.e. (519,299).
Font: **slot 0** (the fixed-pitch "Courier New Bold" slot, §6.2)
**[confirmed at runtime, pass 2]**; text black (colour slot 0), the key label in **blue (0,0,255)** (slot 2)
at the same size. After a wrong key, Lesson.res 9005[0] ("Try again.") is shown in **red (255,0,0)**
(slot 3) and cleared after the next correct key **[confirmed at runtime]**.

**Layout algorithm [confirmed in code; positions confirmed at runtime].** Let W, H = client width/height
(410, 282), L = the font's line height (cell height, 16 small), A = average char width + 1 (9 small),
m = 8 (small font) or 4 (large-font setting), x0 = 12 (small) or 6 (large):
* "Try again.": drawn word-wrapped and horizontally centred in the rectangle from y = floor(H/5)
  (= 56) to the bottom, top-aligned (window y 56 → client y 78; ink ≈ 80..92).
* The whole sentence (part 1 followed by part 2, see below) is one string, laid out in lines whose
  tops are y(n) = trunc(H/2 − 1.5·L + n·L) for line n = 0, 1, … (small font: 117, 133 → client 139,
  155; line pitch = L, the block is centred for three lines). Text is top-aligned at y(n).
* The string is cut into tokens, repeatedly, from the remaining text R:
  * if R **starts with** the key label string (below): the token is the label string itself (no
    space appended), drawn in the label colour (slot 2); afterwards **exactly 5 characters** are
    removed from R (a fixed count, not the label length);
  * otherwise, drawn in black (slot 0): if R contains a space at position p, the token is R[0..p)
    followed by one space and R loses p + 1 characters (so a space at the start of R gives a token
    consisting of a single space); if R has no space, the token is all of R **plus one appended
    space**, and R becomes empty.
* **Line 0** is drawn token by token, left-aligned (text alignment left/top): x starts at x0; before
  drawing a token, if `x + A × (token length) ≥ W − m`, line 0 ends and this token becomes the
  start of line 1; otherwise the token is drawn at (x, y(0)) with one text call and
  `x += A × (token length)`. Glyphs inside a token use the font's own advance (8 px for the small
  slot-0 font, where A = 9), while every token start advances by A per character, so words drift
  apart by 1 px per character, and single-space tokens leave a full A-wide gap.
* **Lines ≥ 1** accumulate tokens into a pending string (the first one being the token that
  ended the previous line). After each token is appended, if `m + A × (pending length) ≥ W − m`,
  the pending string — **including the token just appended** — is drawn centred on
  x = W/2 + 1 + m (integer division; text alignment centre/top) at the current line's top, the
  pending string is cleared and the next line begins. When R becomes empty, the pending string is
  drawn the same way. Because every token carries its trailing space (the last one gets an appended
  space), the centred extent includes one trailing space, so the visible ink sits half a cell
  (4 px with the small font) **left** of the visually centred position **[confirmed in code; matches
  the original at runtime]**.
* Colour of lines ≥ 1: the colour last set, i.e. black (slot 0) **[confirmed in code]**.
* Worked example (Keys & Fingers, W = 427, small font: L = 16, A = 9, a = 8 px advance, m = 8,
  x0 = 12, H = 58 → line tops y = 5, 21, 37), key `P` on the standard keyboard. String = 9005[2]
  (3 words) + label (5 chars) + exe 41258 + ", " + exe 16 (4 words) + " " + part 2. Line-0 tokens
  (length → client x): 3 → 12, 6 → 39, 4 → 93, label 5 → 129 (the letter itself at 129 + 2·8 = 145),
  single space 1 → 174, 5 → 183, 4 → 228, 7 → 264, 4 → 327, 4 → 363, single space 1 → 399 (the double
  space before part 2 yields a blank token); the next token (7 chars) would end at 408 + 63 ≥ 419 → it
  starts line 1. Line 1 = the first 47 characters of part 2 (the limit is crossed by its 9th token),
  drawn centred on x 222; line 2 = the remaining last word + appended space (7 characters), centred on
  x 222. Observed on the original (window at x 108): line 0 ink starts at 120, `P` ink 254..259, the
  word after it from 293, line 0 ends at 493; line 1 ink starts at 144, line 2 at 303
  **[confirmed at runtime]**.
* Observed with the small font in the Laptop window (window coordinates): line 0 spans ≈ x 13..367
  (client 127..481), line 1 centred (client 198..448).

Key label string **[confirmed]**: for a printable character c it is **two spaces + c + two spaces**
(5 characters); for CR `Enter` (9005[17]) and for space `Space` (9005[16]) (5 characters each). Tab and
Backspace use exe string 59 resp. 61 as the label (" Tab " — 5 characters — and " Backspace " —
11 characters) and exe 60 resp. 62 as part 2. Because the tokeniser always skips exactly 5 characters
after the label, the Backspace sentence shows the tail "space" of the label again as a black word right
after the blue label (original quirk; reproduce as is) **[confirmed in code]**. 10-key: space is treated
as Enter.

The sentence has two parts (Lesson.res 9005 entry indices; exe STRINGTABLE ids):
* Part 1 depends on the window's wording mode **[confirmed]**:
  * Lesson wording (Laptop INTRO lessons): 9005[1] + label + exe 41258 + ".  " (full stop and **two**
    spaces) + exe 15.
  * Keys & Fingers wording: 9005[2] + label + exe 41258 + ", " + exe 16.
  **[confirmed in code]**. Then one more space " " is appended before part 2 (exe 15/16 already end
  with a space, so there are two spaces between them and part 2).
* Part 2 (both modes): finger name 9005[9 + f] (f = keymap finger; fingers 5–8 use 9 − f) + 9005[4] +
  hand 9005[14] (left) / 9005[15] (right) (keymap hand bit; on the natural keyboard `6` counts as left)
  + 9005[5]; if the key needs Shift and is not `` ` ``: + 9005[6] + the opposite hand's name
  (9005[15 − handBit]) + 9005[7]; then + 9005[8].
Line breaks come from the layout algorithm above, not from the part boundary: with the shipped texts
part 1 fills line 0 and part 2 lands on line 1 **[confirmed at runtime]**. (Entries 9005[3] and 9005[18]
are not used by this window.) For a character the window classes as having no standard key location **[trigger inferred: not in the
keyboard map]** it shows the two exe strings 41253/41254 instead, each drawn centred on x = W/2 on lines
0 and 1 **[confirmed in code]**.

### 6.5 Hidden-text lessons **[confirmed]**
Transcription and dictation do not draw the source text; only typed text appears. The guide hands do not
reveal it either: they stay at rest (no key highlighted) from Start until the first keystroke, and only
then follow the next expected character (`08 §5.2` "Waiting for the second Start") **[confirmed in
code; confirmed at runtime]**. **The hands are drawn (at rest) already by the first Start press** — the
one that only shows the Mavis message (exe string 53 / the #16 text) — not just after the second: every
Start press, before the hidden-text check, shows the guide hands (if the user's Hands option is on) in the
rest pose; the second press leaves them at rest; normal lessons then pose them for the first character
**[confirmed in code; confirmed at runtime: hands at rest after the first Start of a dictation lesson]**.
**Exception — Start Over [confirmed in code; confirmed at runtime]:** Start Over (button 1164 or START
OVER in the pause box) resets the attempt and then poses the hands for the character at the cursor
(position 0, i.e. the text's first character) **without** the hidden-text check, so on a dictation or
transcription lesson the hands show that key at once (runtime, designer dictation sample: right hand on
Enter right after START OVER). From the first keystroke on they follow the cursor as usual.

### 6.6 Time limit **[confirmed]**
* Curriculum lessons: limit (seconds) = trunc( (textLength / (5 typing | 1 10-key)) / G × 1.7 × 60 ),
  G = lesson goal speed.
* Custom lessons (F19 set, §16): their configured limit; if 0 and the Timer setting is on (and window
  type > 1) the limit is 3599 s. Practice and speed tests are untimed (no countdown is created).
* Game Hall items: see §16.4. Game Hall items, practice texts and speed tests are all built by the same
  "custom item" builder and carry F19 (custom): they record elapsed typing time only (no history
  record except speed tests, no progression, no adaptive goal) (§9.2).
* A curriculum lesson is timed only when **all** hold **[confirmed]**: the Timer setting is On,
  window type ≥ 2 (not intro/drill), and NOT (level = Beginner and the lesson is a curriculum
  lesson). Beginners therefore never have a time limit; custom lessons may.
* The countdown is (re)loaded with remaining = limit − (last keystroke time − first keystroke
  time)/1000 when typing starts/resumes; before the first keystroke nothing counts down.
* **What counts as the "first keystroke" [confirmed in code; confirmed at runtime for Ctrl+R]:** every
  character message that reaches an armed typing screen (lessons, practice, speed test, games), checked
  **before** any filtering of non-printable characters. Only NUL and Esc (pause) are excluded. So
  Backspace, Tab and control characters such as **Ctrl+R (0x12)** pressed before any real key set the
  first-keystroke time and start the clock/countdown, although they are then dropped without being
  typed or judged (no position change, no error). Runtime: on a dictation lesson, Ctrl+R as the very
  first key showed 59:59 at once, and four correct characters typed 18 s later gave 2 WPM
  (4 · 12000 / 18 000 ms).
* The countdown decrements once per second; when it reaches 0 the lesson ends with
  "time expired" (§9.2) **[confirmed]**.
* **Tick phase [confirmed in code; confirmed at runtime]:** every (re)load (the first keystroke, and
  each resume after a pause) sets remaining and restarts the 1-s clock at that instant: anchor := now.
  A tick happens on the first update where now > anchor + 1000 (strictly); it does anchor += 1000 (no
  re-basing on the update time, so no drift) and remaining −= 1. The value shown from the reload until the
  first tick is the loaded value. Example (limit 3599): first key at t = 0 → 59:59 shown; 59:58 from
  t ≈ 1.0 s; at t = 23.15 s the display shows 59:36 (= 3599 − 23). The first decrement therefore comes
  **one second** after the first keystroke, not two.

### 6.7 Colour slots and the single-line (game) typing window **[confirmed unless marked]**
Every typing window owns a table of 5 colour slots (palette-nearest colours):

| Slot | Laptop default | Role |
|---|---|---|
| 0 | black | expected (lesson) text |
| 1 | green | expected text in the single-line window when the item has F3 (restart word on error); unused by the multi-line window |
| 2 | blue | typed character, correct |
| 3 | red | typed character, wrong; also the erased word (single-line window, F3) |
| 4 | white | background |

Games supply their own 5-slot table (06 part 1/2 per game) with the same roles **[inferred same roles]**.

Single-line window (created by Chameleon Picnic (zero-size, i.e. invisible), Creature Lab, Penguin,
Road Race, Space Junk, Shark Attack and Far Off Adventures; Check-Out Time uses a one-word window — also font slot 0, left-aligned multi-line geometry of §6.2 with one
visible line, look in 06 part 1 §1.8 — and
Keys & Fingers the key-guide window — 06 part 1/2): always font slot 0 (small) regardless of the font setting; a single text line; CR, LF and TAB
of the lesson text are shown as spaces. The window itself draws the expected text (slot 0, or slot 1
when the item has F3) and the typed characters (caret one or two line heights below the text
top depending on the Overstrike setting, i.e. typed text under the expected text **[row placement inferred]**). Per keystroke:
* Backspace: remove the last typed character (if any) and move the caret back.
* Enter typed: shown as `¶` unless the item has restart-word-on-error (F3).
* Ctrl+R (0x12): ignored.
* Wrong key with F3 set and the expected character not a space: the current word is erased — the
  typed text is truncated back to just after the last space before the current word (to the start
  of the line if none) and that span is redrawn in slot 3.
* Wrong key with must-correct (F0): the character is not appended; the caret is redrawn.
* Otherwise the character is appended and echoed in slot 2; on repaint the typed text is drawn in
  runs, comparing each typed character with the expected one: matching runs in slot 2, mismatching
  runs in slot 3 **[confirmed]**.
* Horizontal scrolling: the caret x is fixed at half the window width; the text is drawn shifted
  left by offset = caretX − (typed characters + 2) × charWidth (+ one char width while nothing is
  typed), never below 0 **[confirmed]**. 06 part 1 §1.8 is authoritative for the full scroll model
  (first-visible index, rectangles, fonts per game).

## 7. Placement ("diagnostic") test

Entry **[confirmed]**: when the user clicks the Lesson Area hotspot in the classroom (`TryLesson`) while
"placement pending" is set (new user), a dialog (layout: `08-hub-screens.md` §2.4) offers *Test Typing Level* (run chapter 0 lesson), *Go to First Lesson* (pending cleared; chapter 0
is auto-advanced to chapter 1) or *Cancel*. Sound.res 3281 plays if voice is on.

Procedure **[confirmed]**:
* Text = 6000 (typing) / 8000 (10-key) with up to 10 checkpoints (§1.1).
* Thresholds start at accuracy 0.80 and adjusted speed 20 WPM (150 KPM).
* Per-section stats (keystrokes, errors, correct, timer start) are reset after each checkpoint;
  speed in diagnostic mode is computed from characters typed in the current section.
* **Section timing [confirmed in code]:** every section is timed from **its own first keystroke**. The
  section start is the ordinary first-keystroke stamp of §6.6/§9.1: it is taken whenever a keystroke
  arrives while the keystroke counter is 0. For section 1 that is the test's very first keystroke (the
  clock is **not** running before it — the stamp is empty until then); a checkpoint reset sets the
  keystroke counter back to 0, so the keystroke that triggered the checkpoint becomes the first
  keystroke (and time origin) of the next section. At a checkpoint the section values are computed
  with elapsed = now − section start (paused time excluded as in §9.1) and chars = characters advanced
  in the section. Never evaluate a section with an unset (zero) start time: a reimplementation that runs
  the checkpoint hook before its clock has started ends every test at checkpoint 1 with result 0
  (seen in a clean build).
* **When a checkpoint fires [confirmed in code; confirmed at runtime]:** a checkpoint's position is the
  index (in the final text) of the character that followed its marker, i.e. the first character of the
  next section. It is tested when a key arrives, **before** that key is judged: if the cursor is exactly
  at a checkpoint position, the checkpoint is evaluated first. So typing the last character of a section
  does nothing special (the typing window stays); the **next** keystroke (normally the character at the
  checkpoint, e.g. the space) triggers the evaluation. If the test continues, that keystroke is then
  judged normally as the first keystroke of the new section (section stats were just reset); if the test
  ends, the keystroke is **still judged** (typed, position advanced, error counted) and the test ends
  right after it, in the same key event **[confirmed in code]**.
* At each checkpoint: update the internal values; if section accuracy ≥ threshold → sectionsPassed += 1.
  Then if accuracy ≥ threshold **and** adjusted speed ≥ speed threshold → thresholds rise
  (typing +0.02 and +5 WPM; 10-key +0.03 and +20 KPM) and the test continues; otherwise the test ends.
* Backspace is disabled during the placement test.
* Result index from sectionsPassed: 2→1, 3→2, 4→3, 5→4, 6→5, 7→6, 8 or 9→7, otherwise 0.
* Mavis message = Lesson.res 9300[index] (typing) or 9301[index] (10-key).

Placement table (sets chapter, known keys "through" char, lesson goal G, level) **[confirmed]**:

| Index | Typing | 10-Key |
|---|---|---|
| 0 | ch 1, through `f`, G 20, Beg | ch 1, `6`, G 100, Beg |
| 1 | ch 3, `i`, 20, Beg | ch 2, `9`, 100, Beg |
| 2 | ch 7, `p`, 20, Beg | ch 3, `3`, 20 (sic), Beg |
| 3 | ch 10, `,`, 20, Beg | ch 5, `.`, 150, Int |
| 4 | ch 11, `Y`, 30, Int | ch 6, `.`, 200, Adv |
| 5 | ch 13, `!`, 30, Int | same as 4 |
| 6 | ch 14, `3`, 30, Int | same as 4 |
| 7 | ch 25, `/`, 40, Adv | same as 4 |

(G is then raised to the level's required speed if lower.)

### 7.1 Placement-pending flag lifecycle **[confirmed]**
* Course initialisation (new user, loading a user, switching Typing/10-key mode) sets
  placement-pending := 1 if the course chapter **and** the level of the current mode are both 0,
  else 0 (08 §2.4).
* New-user course defaults: both modes chapter 0, sub 0, all counters and flags 0, level Beginner,
  known keys 0 → placement pending = 1.
* The placement prompt (08 §2.4): *Test Typing Level* keeps it 1 (the placement lesson, chapter 0, is
  played); *Go to First Lesson* sets it 0 (and whenever the course chapter is read as 0 while the flag is 0,
  the course chapter is changed to 1); Cancel leaves it.
* Entering the Laptop screen with level ≠ Beginner clears it.
* Any lesson end on the Laptop screen in course mode (app mode 0) clears it — in particular the end of
  the placement test, after the placement result (§7) has set chapter and level.
  **Order at the end of the placement test [confirmed in code; confirmed in data]:** (1) placement
  result → chapter, known keys, G, level; (2) base end-of-lesson step: key analysis, recent-list check
  (item has L15 → no entry), course-advance call (does nothing while pending) and the **user-record
  save** — the flag is still 1 at this moment, so the record written at the end of the test holds
  placementPending = **1** (05 §3.2 CUser field #7 = 01 00; file offset 30 for a one-letter name); (3) the flag is cleared in memory. The next save
  (next lesson end, Settings OK or logout) writes 0. Runtime: `A.rec` / `C.rec` right after the test:
  1; after START AS A DIFFERENT USER: 0.
* Re-Evaluate (§8.2 table) sets it to 1 again.

## 8. Progression (choosing the next lesson)

### 8.1 Per-mode progress state **[confirmed]**
chapter, sub, failCount, remedialStage (0..3), inExtraPractice, proficiencyPending,
detourActive, returnChapter, savedQuizSub, plus flags "promoted to intermediate" and
"promoted to advanced" for the current session. (Persistence: 05 §3.2/§3.4.)

### 8.2 After a lesson is completed (or skipped) **[confirmed]**
Inputs: accuracy% (truncated, not rounded: trunc(fraction×100)) and **gross** speed.
```
if placementPending: nothing        # see §7.1 for the flag's lifecycle
elif not lesson.isQuiz:
    if not inExtraPractice: sub += 1
    else: sub = (savedQuizSub < 3 ? 1 : 3); inExtraPractice = false   # absolute subs 1/3, verified;
          # every shipped quiz is at sub ≥ 3, so in practice this always returns to sub 3
else:
    pass = level == Advanced or proficiencyPending
           or (accuracy >= reqAccuracy[level] and speed >= reqSpeed[level])
    (when the requirement check runs with remedialStage == 0, savedQuizSub = sub)
    if pass:
        if mode == 10-key or chapter % 3 != 0 or detourActive or proficiencyPending:
            if mode == 10-key:
                if chapter == 4: promotedIntermediate = true
                if chapter == 5: promotedAdvanced = true
                chapter += 1
            elif proficiencyPending:
                proficiencyPending = false
                target = remedialChapter(chapter)          # §8.4
                if target < 1:
                    if chapter == 24: promotedAdvanced = true
                    chapter += 1
                else: start detour to target
            elif detourActive:
                chapter = returnChapter + 1; detourActive = false
            else:
                if chapter == 10: promotedIntermediate = true
                chapter += 1
            sub = 0; failCount = 0; remedialStage = 0
        else:                       # typing, chapter multiple of 3
            proficiencyPending = true; sub += 3   # go to the proficiency lesson
    else:  # failed
        failCount += 1
        if remedialStage == 3: remedialStage = 0
        if failCount < 6:
            if remedialStage < 2:
                inExtraPractice = true; remedialStage += 1
                sub += (remedialStage == 1 ? 1 : 2)   # Extra Practice 1, then 2
            else:
                sub = 0; remedialStage = 3            # restart chapter from its intro
        else:
            sub = 0; remedialStage = 0; failCount = 0; tooManyFailures = true
```
The `sub += 1` above happens in memory after every completed non-quiz lesson (so lessons 2, 3, … follow
within the session), **but on logout the position falls back to the chapter start** **[confirmed in
code; confirmed at runtime]**: whenever the user record is saved at logout (switching user from the quit
box or login screen, User Manager actions, program exit through the credits — every 05 §3.8 "on logout"
save), immediately before writing, if the window type (§2) of the course's **current item** is < 3
(INTRO 0, DRILL 1, PROF 2), `sub[currentMode] := 0` (the other mode is untouched; chapter and all other
fields are kept). "Current item" is the item the course would play next / last installed (`§9.2`), so
after finishing Beginner lesson 1 (INTRO; current item = lesson 2, a DRILL) or lessons 1–3 (current item
= the next lesson, type < 3) the saved sub is 0 and the next login starts again at the chapter's INTRO
lesson (runtime: user W, chapter 1, saved sub 0 both times). When the current item is a LAPTOP/quiz or a
game (type ≥ 3) the advanced sub is saved unchanged. The saves made after each lesson (not at logout) do
not apply this reset.
When `tooManyFailures` is set, Mavis asks in the Mavis message box (08 §5.8): chapter < 4 →
exe strings 41261 + 41263, style 7 (buttons Cancel, Pass Me); chapter ≥ 4 → 41261 + 41262, style 6
(Cancel, Re-Evaluate, Pass Me). Outcomes **[confirmed]**:

| Button | Outcome |
|---|---|
| Re-Evaluate (chapter ≥ 4 only) | chapter := 0, failCount := 3, placement pending := 1, app mode 0; the placement prompt (08 §2.4) is shown (retake placement, §7) |
| Pass Me | chapter += 1 (sub is already 0) |
| Cancel | failCount := 3 (continue in the same chapter; three more failures re-trigger the question) |
Promotion messages: exe strings 6270 (intermediate) / 6271 (advanced) are loaded into the
end-of-lesson message slot when a promotion happens, but the feedback text of §9.3 is written into
the same slot immediately afterwards, so **they are never shown** in v10 **[confirmed]**. A promotion
is only marked by the spoken reaction (§9.6). A faithful engine does not display them (see §9.7).

### 8.3 Advanced level **[confirmed]**
At Advanced level, whenever sub ≠ 0 the next lesson is random: if the game roll succeeds
(games frequency Never → never; Sometimes → Random(1,4)==1; Often → Random(1,2)==1):
typing sub = Random(29,41), 10-key Random(11,19); otherwise typing Random(1,28), 10-key Random(1,10).

### 8.4 Remedial detour after a proficiency lesson **[confirmed]**
Typing only. For every known key take its accuracy % from the **last analysis** (i.e. the
proficiency lesson just typed, §10.3; lower-case letters, capitals, digits, punctuation by class).
Find the key with the lowest non-zero accuracy below 35 whose introduction chapter (§3.2) is lower
than the current chapter (first such key in known-key order wins ties).
If found, detour: returnChapter = chapter, chapter = that key's chapter, detourActive = true.
Completing that chapter's quiz returns to returnChapter + 1. During a detour the chapter intro uses
voice code `REV`.

### 8.5 Lesson navigation buttons (Laptop screen) **[confirmed]**
* **Start Lesson** (12031): begins typing — except right after a lesson ended with a result text
  (results / placement result / failure texts): then the first press does exactly what Skip does
  (load the next lesson — the course position advances on this press — and show its description)
  and only the next press begins typing (08 §5.4) **[confirmed in code; confirmed at runtime]**. INTRO and
  DRILL lessons that complete normally show no result: the next lesson is loaded and described at once.
* **Start Over** (1164): reset the current attempt (position, counters, typed text, timers); intro
  and drill texts are regenerated.
* **Skip / Next** (1165; enabled while idle only when the current lesson's normalFlag = 1, or right
  after a result — 08 §5.2): if the current lesson has not been completed, run §8.2 with accuracy 0 and
  speed 0 (so skipping a quiz counts as a failure), load the next lesson; while the new lesson is
  of type < 3 and normalFlag = 1, advance again (skips remaining intro/drill/practice lessons).
* **Previous** (1019): if proficiencyPending: sub −= 2 and clear it; sub −= 1 (not below 0); while the
  loaded lesson is DRILL or PROF, sub −= 1 (stops at an INTRO).
* Repeat Audio (1161), Custom Lesson (1020), History (1178): other specs.

## 9. Scoring and evaluation

### 9.1 Formulas **[confirmed]**
```
accuracyFraction(total, errors) = total == 0 ? 0.0 : (total - min(errors, total)) / total
accuracyPercent(total, errors)  = p = trunc(accuracyFraction*100 + 0.5)
                                  if p == 100 and errors > 0: p = 99
                                  if p == 0 and errors < total: p = 1
speed(mode, chars, ms)          = ms == 0 ? 0 : floor(chars * 60000 / (ms * (mode==10-key ? 1 : 5)))   (unsigned 32-bit)
adjustedSpeed                   = trunc(speed * accuracyFraction + 0.5)
```
Typing speed is words per minute with 5 characters per word; 10-key is keys per minute.
Inputs at the end of a lesson:
* chars = position reached in the lesson text (characters advanced),
* ms = time from the first keystroke to the last keystroke, minus paused time,
  * implementation (all typing screens and games) **[confirmed in code]**: the core keeps two stamps,
    firstKeyTime (set by the first keystroke) and lastKeyTime (set by every keystroke); ms = lastKeyTime −
    firstKeyTime. Excluded intervals are removed by adding their duration to **both** stamps (only once
    at least one character has been advanced); the next keystroke then sets lastKeyTime again, so the
    interval drops out of ms. This is done for: the pause box (time from opening to Resume), and in two
    games for the phases in which typing is disabled:
    * **Penguin Crossing** (06p2 §3.7): from the keystroke that completes a word to the moment the
      penguin has landed on the next iceberg (jump end, when it becomes attached/riding). Not for the
      first boarding from the shore (nothing typed yet). Characters counted = letters only (the Penguin
      text has its spaces removed, 06p2 §3.2). Runtime: a win with 136 letters, first→last key 40.4 s,
      21 jumps, showed **55 WPM** (= 136·12000 / ≈29.7 s), i.e. ≈0.5 s excluded per jump.
    * **Check-Out Time** (06p1 §4): from the keystroke that finishes a price (the price box is hidden) to
      the moment the next item reaches the scanner and the price box is shown again. Exact stamps
      **[confirmed in code; confirmed at runtime]**: while handling the keystroke that finishes a price
      the game records W = the current tick. That keystroke is the **separator keystroke** — the key
      typed at the separator position that follows the last digit (the one that completes the price and
      hides the box; also the auto-typed separator of a timed-out price) — **not** the keystroke of the
      last digit. So the interval between the last digit and the separator key stays **counted** for
      every price (it lies between lastKeyTime of the digit and W) **[confirmed in code]**. When the scanner flash of the next item ends and the price box is shown, it adds
      D = now − W to both firstKeyTime and lastKeyTime (only if at least one character has been advanced).
      Nothing else is excluded: the time from the box appearing to the first key of the next price
      (reading/reaction time) **is counted**, because the next keystroke sets lastKeyTime to its real time.
      So ms = (last key − first key) − Σ D, i.e. the first price counts from its first key, and every
      later price counts from the moment its box was shown to its separator key.
      Worked example (runtime, 10-key, 21 prices = 91 keystrokes incl. separators, typist: first key
      0.35 s after the box appears, then 0.1 s per key, ≈4.33 keys per price): price 1 contributes its
      key-to-key span ≈ 0.33 s; each of the other 20 prices ≈ 0.35 + 0.33 = 0.68 s → ms ≈ 0.33 + 20 × 0.68
      ≈ 14.0 s → speed = floor(91 · 60000 / 14 100) ≈ **386 KPM** (the original's result). Excluding the
      reaction gap as well (counting only key-to-key time, ≈ 8.2 s) would give ≈ 669 KPM — wrong.
    The clock starts at the first keystroke, never at game start.
* total for accuracy = keystrokes counted (every non-Backspace keystroke increments, a Backspace
  decrements, not below 0), errors = wrong keystrokes.
* Live meters during typing use the same speed formula but accuracy is computed from (position, errors).
  Exact live computation **[confirmed in code and disassembly]**, done on every key event the typing screen
  accepts for processing (including Backspace; not on timer ticks), **before** that keystroke is judged:
  ```
  elapsed = now - timeOfFirstKeystroke          (ms; the first keystroke's own time is the start)
  liveAcc = accuracyFraction(total = position, errors = errors)   # position = characters advanced
  liveGross = speed(mode, position, elapsed)
  liveAdjusted = trunc(liveGross * liveAcc + 0.5)
  ```
  where position and errors are the values **before** the current keystroke (so the meters lag one
  keystroke), and the keystroke counter (not used here) is already incremented. Nothing recomputes
  these values between keystrokes: the counters shown by the Laptop/Practice/Speed Test screens
  display the value from the most recent keystroke at their next 1-s refresh tick, so the shown speed
  does not decay while the user is idle. Counted characters = **position** (characters advanced in
  the text), never keystrokes. Example: every keystroke wrong (cursor advancing) → position = errors
  → liveAcc = 0 → 0. One matching key among 19 (position 18, errors 17 at the 19th keystroke, 18
  characters in 5.4 s → gross 40) → trunc(40 × 1/18 + 0.5) = 2.
* Pass/fail and progression use trunc(fraction × 100) without the 99/1 clamps, and gross speed.

### 9.2 End states **[confirmed]**
* Completed: position reaches end of text.
* Too many errors: errors > lesson error limit (curriculum default 231; games: half the text length;
  speed test 255) → Mavis exe string 7303.
* Time expired → exe string 7300; additionally lesson goal G = max(trunc(G × 0.9), requirement).
* Quit (Esc/pause menu) → not scored.
**Outcome codes** (canonical; 06 part 1 §1.5 and 05 §7.1 refer here) **[confirmed]**:

| Code | Meaning |
|---|---|
| 2 | quit (Exit / end from the pause box) — not scored |
| 3 | time expired |
| 4 | too many errors (errors > error limit) |
| 5 | text finished in a game window (type ≥ 4, except 11), or any finish while the app is not in course mode (Practice area, Game Hall, designer test) |
| 6 | text finished on the Laptop screen in course mode (window type 0–3), or a speed test (type 11) |

(Codes 0 and 1 are not used as outcomes.) "App mode": 0 course (Lesson Area), 1 Practice area,
2 Game Hall, 3 Lesson Designer test (03/08).

Recording rules **[confirmed]** (storage: 05 §3.5; same rules as 05 §7.1). In short: every normally
completed item of type ≥ 2 played on the Laptop screen (curriculum lessons incl. non-quizzes, custom
lessons, replays) gives a record that becomes "last" and enters the rolling last-5; speed tests are
recorded in the history only; INTRO/DRILL lessons add nothing (not even time); the placement test records nothing at all (not even time); game endings record only
course quizzes; the history keeps only kinds > 0. In detail: let "classroom completion" = outcome 6, i.e. the
text was finished in a window of type 2–3 on the Laptop screen or in a speed test (type 11):
* Classroom completion (not placement): one record is written. Its kind: 2 for a speed test;
  otherwise 3 if the **current course lesson** has quizNumber > 0 and the item is neither custom (F19)
  nor a replay (F20) — with kind 1 instead during a detour, 4 for a proficiency lesson, 5 at Advanced
  level; else kind 0. Every record except kind 2 also becomes the "last" result and enters the
  rolling last-5 list (so the last-5 list covers **all** recorded non-speed-test results — curriculum
  lessons, custom lessons and replays — not only quizzes). Kinds ≠ 0 also enter the 75-entry history.
* Games and other outcome-5 completions (and Practice, which never records): a kind-3 record only if
  the current course lesson has quizNumber > 0 and the item is not F19/F20 (no shipped course game
  lesson has a quiz number); otherwise only the typing time is added.
* INTRO (type 0) and DRILL (type 1): **nothing** is recorded and **no typing time is added**. A normally
  completed INTRO/DRILL lesson never reaches the base end-of-lesson step (the lesson screen auto-advances,
  see below); an INTRO/DRILL ended by too many errors reaches it with outcome 4, which adds no time either.
  The original contains a "drill: add typing time" branch, but it needs outcome 6 for a type-1 item in the
  base step, which no path produces — do not implement it **[confirmed in code; confirmed at runtime:
  user B after INTRO + DRILL (16.45 s) + PROF (30.853 s) saved totalTypingMs = 30 853; after chapter 2
  totalTypingMs = exactly the sum of the recorded results]**.
* Placement test: nothing is recorded (no record, no time) **[confirmed]**; the key analysis (§10.3) does
  run and the user record is saved (save order: §7.1).
* Time expired / too many errors: nothing recorded and no typing time added (the goal reduction above
  still applies) **[confirmed in code; confirmed at runtime: Chameleon course game ended by too many
  errors added no time]**.
* **Course advance after a course game ended by too many errors / time expired [confirmed in code;
  confirmed at runtime]:** the base end-of-lesson step advances the course position (§8.2 with that run's
  accuracy and gross speed — a non-quiz lesson simply moves on, sub += 1) when the app mode is 0 *course*
  and **either** the outcome is 5 or 6, **or** the item's window type is 4 (Chameleon Picnic — any outcome
  that reaches the step), **or** the window type is 5 (Flying Machine) with outcome 3 or 4 and neither F19
  nor F20 set. For outcomes other than 6 it is skipped when the course was already advanced for this item
  (the "lesson completed" flag of §8.5, which this advance sets for every outcome except 5); §8.2 is never
  run for F19/F20 items. Other course games (window types 6–9, 12, 13) ended by outcome 3/4 do **not**
  advance: the same lesson is described again on return. Runtime: Chameleon course lesson 6010, too many
  errors → box 7303 → OK → the lesson screen showed the **next** lesson (6011, its description); the
  recent list held two copies of the Chameleon item (outcome-4 double insert, below). Returning to the
  lesson screen and ► never insert recent-list entries — only this step does.
* Recent-lessons list (for the Previous Lessons dialog, 05/08): at every run of the base end-of-lesson
  step (any outcome that reaches it, see below) a
  copy of the course's **current item** (including its generated text) is inserted at the front,
  keeping at most 10 (the oldest is dropped), unless that item is a replay (F20), a speed test
  (type 11) or has L15 set. Every builder (curriculum, custom, practice, speed test, Game Hall,
  replay) installs the item it builds as the course's current item before play, so "current item" and
  "item just played" are the same object; practice, speed-test and Game Hall items are excluded by
  L15. For outcomes 3 and 4 the original inserts the copy twice (quirk) **[confirmed]**.
  INTRO (type 0) and DRILL (type 1) lessons that end normally (not by too many errors, not aborted)
  never reach this end-of-lesson step: the lesson screen advances the course immediately (`08 §5.4`),
  so they are **not** added to the recent list (nor recorded). Runtime: after new user Pat played course
  lessons 1–4, the record's recent list held only lessons 4 and 3 (types 3 and 2); lessons 1 and 2 (types 0 and 1) were absent
  **[confirmed in code; confirmed in data]**.
* **Lesson screen, END LESSON from the pause box [confirmed in code; confirmed at runtime]:** this does
  **not** run the base end-of-lesson step at all. In app mode *course* the lesson is simply reset/reloaded
  on the lesson screen (Start focused) — nothing is recorded, no typing time is added, no key analysis,
  no adaptive goal, and nothing is pushed to the recent list (runtime: an aborted INTRO lesson and two
  aborted designer lessons left `Zed.rec`'s recent list at 1 entry). In app mode *designer* the ASK box
  of 05 §6.4 follows: YES → back to the designer (again no end-of-lesson step); NO → if the placement
  flag is pending the base end-of-lesson runs with outcome 2 and `TryLesson` follows, else the lesson is
  reloaded. Custom lessons loaded from a file keep their stored L15 = 1 (05 §6.3), so even when the step
  does run they are not pushed. (Games ended from their pause box: 06p1 §1.5; Game Hall items carry L15
  and are never pushed.)

### 9.3 Feedback text **[confirmed]**
Rating 0..3 computed from accuracy (levels 0–1) or a blend (advanced):
```
g = accuracyGoal (90);  v = accuracyPercent
if level == Advanced: g = (accGoal*80)/100 + (G*20)/100 ; v = (acc*80)/100 + (gross*20)/100
if v >= g + (g-100)/2:           rating = (strictness==0 ? 2 : 3)
elif v >= g - (g-100)/15:        rating = 2
elif v >= g - (g-100)/4:         rating = (strictness==2 ? 2 : 1)
else:                            rating = (strictness==2 ? 2 : 0)
```
(integer division truncating toward zero; with g < 100 only the first and last branches are reachable).
"strictness" is a per-user stored value (saved in the user settings record) that defaults to 0 and
that **no code ever changes** in v10 **[confirmed]**. A faithful engine therefore uses 0: rating is
2 when v ≥ g + (g−100)/2, otherwise 0 (for g < 100). With the fixed accuracy goal of 90 and
levels 0–1 this means: accuracy ≥ 85 % → rating 2, else rating 0.
The accuracy goal itself (90) has no UI for curriculum lessons; custom lessons carry their own
accuracy goal (05 §6.2) **[confirmed]**.
Text = opener + score sentences from Lesson.res 9008 (exact assembly, argument order and the unit
labels: §9.7):
* opener: rating 0 → random entry 14–19, 1 → 20–25, 2 → 26–27, 3 → 28–31. If the mode's
  `proficiencyPending` flag (§8.2) is set when the text is built (progression has already been
  applied at that point, so in practice this is the quiz that has just sent the user to the
  proficiency lesson; the proficiency lesson itself always passes and clears the flag), a fixed
  opener is used instead: E6 if rating = 2, else E7 (Appendix C) **[confirmed]**.
* **Failed-quiz override [confirmed]:** the course keeps a flag "last progression step was not a
  failed quiz": set at the start of every application of §8.2 (also when placement is pending),
  cleared by the quiz-fail branch; initially set. While it is clear, the *text* is built with
  rating 0 (opener 14–19, and E7 instead of E6); the rating used for the spoken reaction (§9.6) is
  the real one.
* then the score sentences 9008[1], [2], [3] or [4], [5] (§9.7).
The text is shown in the lesson-screen Mavis panel (08 §5.4). The rating selects
Mavis' spoken reaction (§9.6). If a remedial detour is active, the text is prefixed with E8 (Appendix C).

### 9.4 Adaptive lesson goal **[confirmed]**
After each completed scored lesson (not intro/drill/custom/speed test):
```
R = adjusted speed computed from the rolling sums of the last 5 results
F = 20/30/40 (typing) or 100/150/200 (10-key) for Beg/Int/Adv
if R > G*1.1 and R > F: G = max(trunc(G*1.1), F)
if R < G*0.9 (original G): G = max(trunc(G*0.9), trunc(F*0.9))
G = max(G, requiredSpeed[level])
```

### 9.5 Goal achieved **[confirmed]**
Only after a **Goal Assessment** lesson (records 8600–8602 / 8700–8702: the only reachable records
with normalFlag = 1 and quizNumber ≥ 1), on the Laptop screen only (no level condition is checked;
the live adjusted speed at the last keystroke is used), completed (not time-expired / too many
errors), if the live adjusted speed at the last keystroke ≥ the user goal: Lesson.res 9271 (typing) or 9272
(10-key) with `<name>`, `<awpm>`, `<goal>`, `<wpm>`, `<acc>` substituted is shown by Mavis; one of
Sound.res 3710/3711/3712 (random) plays; the Goal Achieved dialog offers a certificate (05 §7.7, §7.8).

### 9.6 Mavis' spoken lesson intros (Sound.res ids) **[confirmed]**
voiceCode → id = base + Random(0, n−1): PRW random of {3282, 3746}; KIW 3296 (n 3); REV 3569 (3);
KDW one of {3299,3300,3301,3763,3764,3765}; KPW 3302 (3); GDW 3305 (3); COW 3308 (3);
ERGW 3311 (11); QUW 3322 (4); KPEW 3326 (3); IDW 3578 (2); SPW 3331 (3); NUW 3334 (3); ADV 3337 (2);
RGW 3389 (12); EW 3340 (10; code recognised but used by no record — dead); DIW 3350 (3); ADW 3353 (4); REM 3563 (2); PBW 3565 (4);
SPDTST 3594 (2); GOALTST 3322 (4); anything else 3311 (11).

End-of-lesson spoken reaction (voice on, not the placement test) **[confirmed]**, id = base + Random(0,n−1):

| Condition (first match) | base | n |
|---|---|---|
| promoted to Intermediate this lesson | 3578 | 3 |
| promoted to Advanced this lesson | 3581 | 2 |
| detour chapter just started (detour active, sub 0), rating 2 or 3 | 3587 | 6 (i.e. 3587–3592) |
| detour chapter just started, rating 0 or 1 | 3583 | 4 |
| rating 2 | 3357 | 11 |
| rating 3 | 3389 | 12 |
| rating 0 or 1 | 3340 | 10 |

(The promotion flags are cleared after this.) Placement-test result voice by result index (§7):
0 → 3287; 1, 2 → 3288; 3 → typing 3289 / 10-key 3290; 4 → 3292 / 3291; 5 → 3294 / 3291;
6 → 3290 / 3291; 7 → 3295 **[confirmed]**. No Mavis animation is selected by the lesson
engine; the Mavis panel visuals are in 08 §5.4. (The original's "lesson ender"
sprite object is only used by the Creature Lab game: 06.)

### 9.7 Format strings **[confirmed]**
The original formats with C `printf` rules: `%d` = signed decimal integer, `%s` = string,
`%%` = a literal `%`; no widths or precisions occur. Every string below was located at its load
site; the argument order given is the order of the placeholders in the string.

**Lesson.res 9008 — lesson-end feedback (§9.3).** The parts are formatted one at a time and
appended in the order below with **nothing inserted between them**; the leading space(s) of entries
1–5 are the separators and must be kept. "Unit label" = 9008[34] in Typing mode, 9008[35] in 10-Key
mode (both 4 characters, beginning with `A`); "mode label" = 9008[33] in Typing mode, 9008[32] in
10-Key mode. Mode = the user's current mode.

| Order | Entry | Placeholders | Arguments, in order |
|---|---|---|---|
| 1 | opener (one of 14–31, or E6/E7; §9.3) | none | used verbatim |
| 2 | [1] | `%d %%` | accuracy percent (§9.1 `accuracyPercent`, keystroke-based, with the 99/1 clamps) |
| 3 | [2] | `%s %d %s` | mode label (verbatim); gross speed (§9.1 `speed`); unit label **with its first character removed** (so the 3-character gross unit, WPM or KPM) |
| 4 | [3] if errors = 1, otherwise [4] (also for 0 errors) | `%d` | number of wrong keystrokes |
| 5 | [5] | `%d %s` | adjusted speed (§9.1 `adjustedSpeed`); unit label **in full** (all 4 characters: the adjusted-speed unit) |

The first-letter drop happens only in part 3; part 5 is the only place where the full 4-character
label is used. Entry [5] ends with CR LF, so the text ends with a line break. If a detour is active
the whole text is then prefixed with E8 (§9.3). Entries 0, 6–13 and 36 are not used by v10.

**Exe STRINGTABLE strings with numbers.** All are formatted as a whole string.

| Id | Placeholders | Arguments, in order | Shown |
|---|---|---|---|
| 24 | `%d %d %d %%` | gross speed, adjusted speed, accuracy % | Practice end, Typing mode (choice box style 5, 08 §5.8) |
| 33 | `%d %d %d %%` | gross speed, adjusted speed, accuracy % | Practice end, 10-Key mode (style 5) |
| 23 | `%d %d %d %%` | gross speed, adjusted speed, accuracy % | Practice pause, Typing mode (style 4) |
| 32 | `%d %d %d %%` | gross speed, adjusted speed, accuracy % | Practice pause, 10-Key mode (style 4) |
| 17 | `%d %d %d %d` | gross speed, adjusted speed, minutes, seconds | Speed-test end panel (08 §5.9); always this string, whatever the mode |

Argument values:
* **24 / 33 (end):** gross and adjusted speed are the end-of-lesson values of §9.1; accuracy =
  trunc(accuracyFraction(counted keystrokes, errors) × 100), i.e. keystroke-based, truncated, without
  the 99/1 clamps.
* **23 / 32 (pause):** gross and adjusted speed are the live meter values from the last keystroke
  (§9.1 "live meters"), each clamped to ≥ 0; accuracy = trunc(correct ÷ counted × 100) clamped to
  0–100, where *correct* = number of keystrokes whose character equalled the expected character at the
  cursor when typed and *counted* = the §9.1 keystroke total; 0 when there is no correct keystroke yet.
* **17:** gross and adjusted speed as at the end of a lesson (§9.1); minutes = floor(ms / 60000),
  seconds = floor((ms mod 60000) / 1000), with ms = the §9.1 typing time.

**Exe STRINGTABLE strings without placeholders.** Each is shown verbatim; none of them is ever
combined with numbers (no formatting, no number concatenation):

| Id | Shown |
|---|---|
| 20 | Speed-test pause box (style 3) |
| 53 | Lesson-screen Mavis panel when Start is pressed on a dictation lesson (§5.5, 08 §5.4) |
| 6270, 6271 | never shown (overwritten, §8.2) |
| 6272 / 6273 | Lesson-screen Mavis panel on entering the screen: detour just started / "repeat this lesson" (08 §5.4) |
| 41261 + 41262 or 41263 | Too-many-failures box (§8.2, 08 §5.8): 41261 directly followed by 41262 (style 6) or 41263 (style 7); plain concatenation of the two strings, nothing inserted |
| 7300 | Lesson-screen Mavis panel at lesson end, time expired (outcome 3) |
| 7303 | Lesson-screen Mavis panel at lesson end, too many errors (outcome 4) |

6272 and 6273 contain a bare percent sign; they are never passed through a formatter, so an engine
must not run them through printf-style formatting either.

## 10. Keystroke handling

### 10.1 Accepting keys **[confirmed]**
Only while the lesson is running. Ignored: keys in the screen's ignore list (always empty in v10, §16.3), Alt-combinations,
non-printable characters other than CR, Backspace and DEL. Esc is consumed (pause handled by UI).
10-key mode: Enter and space are interchangeable (if the expected char is space and Enter was
typed it counts as space, and vice-versa).

### 10.2 Judging **[confirmed]**
```
on key k (timestamp t):
  if keystrokes == 0: startTime = t
  if k != Backspace: keystrokes += 1
  if k == expected: correct += 1
  if k != expected and k != Backspace:
      errors += 1; play error sound if enabled
      if F3 "restart word on error" (§16.2): move position back to the space before the current word
  if k == Backspace:
      keystrokes -= 1 (not below 0)
      if backspaceAllowed: position -= 1
  elif (not F0) or k == expected:          # F0 = "stop on error" / must correct (§16.2)
      position += 1
  append k to typed text; store interval (t - previous keystroke time)
  lastTime = t
  if position == len(text): lesson complete
  if errors > errorLimit: lesson ends (too many errors)
```
* backspaceAllowed = position > 0 and Backspace setting On and not placement test and not an INTRO lesson.
* F0 "stop on error" (cursor does not advance on a wrong key; user must type the right key) is on for
  INTRO lessons, the Chameleon game, and whenever the accuracy goal is 100 % **[confirmed]**.
* Paused time is excluded by shifting both start and last-keystroke times by the pause duration.
* The internal live values (speed, accuracy) and the progress pie update after every keystroke; the
  on-screen speed counter is only redrawn on the countdown tick and at lesson end (§6.3) **[confirmed]**.

### 10.3 Mistake analysis and per-key statistics **[confirmed]**

Runs **only for outcome 6** of §9.2 **[confirmed in code; confirmed at runtime]**: the text was finished
on the Laptop screen in app mode *course* (window type 2–3; this includes custom lessons and History
replays started from the Lesson Area, which run in course mode) or a speed test (type 11). It does
**not** run for games (outcome 5, also course games), Game Hall games, Lesson Designer tests (app mode 3
→ outcome 5 even on the Laptop screen), Practice-area sessions (outcome 5), INTRO/DRILL lessons, time
expired, too many errors, or any abort (END LESSON / END GAME — the lesson-screen END LESSON does not
even run the end-of-lesson step, §9.2). Runtime: a session with a Penguin win, FOA crash/error ends,
aborted lessons and aborted games left keyAnalysisCount unchanged. (Earlier versions said "every
completed lesson incl. games" — wrong.) The placement test also ends with outcome 6 and reaches the
analysis (its typed string is first cut back to its leading part; it writes no record, §9.2)
**[confirmed in code]**. Inputs:
the expected text, the typed character sequence, the per-keystroke intervals (ms since the
previous keystroke; the first keystroke counts as 300 ms) and the stop-on-error flag.

**Classes.** Typing mode: letters (index a..z = 0..25, separately for lower case "case 0" and
upper case "case 1"), digits (0..9), punctuation (keymap class index 0..21). Punctuation characters
in ``!"#$%&'()*+:<>^?@`` count as "shifted" (case 1), other punctuation and space as case 0.
10-key mode: the 11 keypad keys `0`–`9` and `.`.

**Step 1 — occurrences** (over the expected text): per key and case; per finger (9), hand (2) and
row (5) for each case; digits and punctuation per key.

**Step 2 — alignment** (walk typed characters with an expected pointer):
* For every typed key except Backspace, add its interval to the latency sum of the *expected*
  key (by class index).
* typed == expected → expected pointer +1.
* typed is Backspace → expected pointer −1.
* otherwise a **mistake** is recorded: (expected e, typed t, next expected, previous expected,
  interval, "previous typed key was correct" flag); expected pointer +1 unless stop-on-error.

**Step 3 — classify each mistake** (keymap fields of §14.1; counters are per expected key and case):

| Counter | Rule |
|---|---|
| key correct count | starts at occurrences; −1 per mistake on e |
| hand correct | −1 if e and t are on different hands (neither is space) |
| finger correct | −1 if fingers differ |
| row correct | −1 if rows differ |
| Wrong Row | rows differ and columns equal |
| Wrong Column | columns differ and rows equal |
| Mirror Image | t equals e's mirror key |
| Shift Key | t and e differ only by letter case (codes differ by exactly 32) |
| Dropped Key | previous key correct and t equals the next expected key |
| (same counter) | previous key correct, t equals the previous expected key and the next typed key equals e ("doubled") — the original adds this to the **Dropped** counter |
| Transposition | t equals the next expected key and the next typed key equals e (counted for both e and t) |
| mistake latency | interval added (per key) |

Digits and punctuation use the same rules where applicable (no hand/finger/row "correct" counters
for them). 10-key mode records finger, mistake latency and transposition only.
The "Doubled Key", "Overlap" and "Recovery" counters exist but are never incremented **[confirmed quirk]**.

**Step 4 — per-key scores:**
* key accuracy % = correct × 100 / occurrences (integer), minimum 1 when the key occurred
  (0 = key never occurred = "no data").
* key speed = occurrences × 60000 / (latencySum × 5) (10-key: without the /5), capped at 255;
  a zero latency sum counts as 1.
* letter score = key speed × lower-case accuracy / 100.
* finger / hand / row accuracy % = correct × 100 / occurrences (minimum 1, except hands).
* mistake-latency and transposition counters are then converted to percentages of their own
  totals (each value × 100 / sum over the 26 keys).

**Step 5 — merging.** The result block (the scores above, as 16-bit values) is kept as
"last analysis". It is merged element-wise into a **session** block and a **persistent** block
(saved with the user, 05 §3.5) with weighted averaging:
```
merge(A, nA, B, nB)[i] = A[i]==0 ? B[i] : B[i]==0 ? A[i] : (A[i]*nA + B[i]*nB) / (nA + nB)
session    = merge(session, sessionCount, last, 1);   sessionCount += 1
persistent = (sessionCount == persistentCount + 1) ? session
             : merge(persistent, persistentCount, session, sessionCount)
persistentCount += 1
```
(sessionCount is not saved; it restarts at 0 each run; persistentCount is saved per mode.)

**Uses of the scores:**
* *Key Proficiency report* (05 §7.5): shows merge(persistent, persistentCount,
  session, sessionCount); a key's value is its **accuracy %**: 0 → "Insufficient Data",
  < 70 → "should practice", 70–84 → "adequate", ≥ 85 → "know well" ("Good Job!").
  For keys < 85 the problem label (exe strings 63531–63564, title/description pairs) is the largest
  of the counters Mirror, Transposition, Shift, Dropped, Doubled, Wrong Row, Wrong Column (ties: first
  in this order wins, later ones only if strictly greater). If all are 0: start threshold 50; hand
  accuracy below it → "Hand Weakness" (threshold := hand accuracy); finger accuracy below → "Finger
  Weakness" (threshold := finger accuracy); row accuracy below → "Row Accuracy" (threshold := finger
  accuracy, an original quirk); then the key's own accuracy below the threshold → "Substitution"
  (letters) / "Number Key" / "Symbol Key". If nothing matched → "Substitution". (Zero values never match.)
* *Remedial detour* (§8.4): uses the **last analysis** (the proficiency lesson just typed): per-key
  accuracy %, lowest non-zero value below 35.
* *Weak letters* (§5.3/§5.4): for each of the 26 letters take its lower-case accuracy from the last
  analysis and from the persistent block (each source counts as 100 when the letter has no speed data
  there); score = average of the two; product = weight × (100 − score) (0 if neither source has
  data) with weights (English letter frequency × 100)
  a..z: 781, 128, 293, 411, 1305, 288, 139, 585, 677, 23, 42, 360, 262, 728, 821, 215, 14, 664, 646,
  902, 277, 100, 149, 30, 151, 9. Repeatedly take the largest product (first index on ties), stop at
  7 letters or when the largest is 0.
* The 20 problem categories named in Lesson.res 9012 and the report templates 9180–9216 are not
  used by any reachable v10 code **[confirmed: no callers]**; a reimplementation may ignore them.

## 11. Relevant settings **[confirmed]**

| Setting (dialog label) | Effect |
|---|---|
| Small Font / Large Font | §6.2 |
| Timer On/Off | countdown timer & time limit (never for beginner curriculum lessons) |
| Hands On/Off | guide hands |
| Backspace On/Off | §10.2 |
| EOL On/Off | §6.2 |
| Spacing One / Two | spaces after sentences, §1.1/§5 |
| Standard / Overstrike | typed-text placement, §6.2 |
| Standard / Natural keyboard | keymap & guide-hand animation choice |
| Games: Never / Sometimes / Often | §2.1, §8.3 |
| Age: Up to 11 / 12 to 15 / 16 and over | §4.1, §5 |
| Goal (spin box) | user goal (§9.5) |
| Mode: Standard / 10 Key | Typing or 10-key curriculum |
| Sound On/Off | error sound 3577 (§6.3) |
| (no UI) speed-gauge option, default on | per-second refresh of the adjusted-speed counter (S5, §16.3) |
| (no UI) strictness, default 0 (05 §3.3 field 7) | §9.3 |

## 12. Random numbers **[confirmed]**
```
Random(a, b):
    lo = min(a, b); hi = max(a, b)                     # integers
    r  = rand15()                                      # integer, uniform 0..32767
    q  = r / (32767.0 / (hi - lo))                     # IEEE double arithmetic throughout
    return lo + trunc(floor(q + 0.5))                  # result in [lo, hi]
```
When a == b the divisor is +infinity, q = 0, and the result is lo (= a) **[confirmed: double
division, no special case]**. Endpoints are half as likely as interior values. Exact reproduction of
the C runtime generator is optional.

## 13. Practice area and Speed Test

### 13.1 Practice.res and list files **[confirmed]**
Entry names `<P><NAME>`: P = `A-` (adult, folder `14-Adult`), `13-` (teen, `9-13`), `8-` (youth, `5-8`),
chosen by the user's age group; NAME = upper-cased file base name without extension (`MAIN`,
`TENKEY`, category files like `ASTRO`, text files like `ASTEROID`).
* **Which copy is read:** the practice area reads its lists only from `Practice.res`
  (`<P>MAIN`, `<P>TENKEY`, category entries) **[confirmed]**. The on-disk
  `Run/Practice/<age>/main.lst` files are never opened by v10; they differ from the `.res` copies by
  an extra line 2 `"Your Own"<TAB>custom<TAB>11020<TAB>-1`, so "Your Own" never appears in the list.
* `MAIN`: one category per CRLF line: `"Display Name"`, then tokens separated by spaces/tabs:
  `basename`, `boardId`, a 4th number (`-1`; stored, never used). `boardId` (11011–11021) is a
  mavis.res bitmap: the category's board picture (§13.2). `basename` names the category entry
  (`ASTRO` …); `TenKey` = number practice, `tests` = the three speed-test passages.
* Category entries: `"Display Name"` + whitespace + `file.txt` per line (no board id).
* Text entries: plain CRLF text whose first line is a title. The **whole** entry is the practice
  text — the title line is typed like any other line, followed by Enter **[confirmed in code;
  confirmed at runtime]**. Processing (the §5.6 filter, in this order) **[confirmed]**:
  1. The text ends at the first NUL byte (a few number-practice entries carry NUL/0x1F bytes near
     the end).
  2. Typing mode: every byte that is not printable ASCII (0x20–0x7E) and not CR is removed. So
     each CRLF becomes a single CR (= one Enter keystroke, shown as `¶`), a blank line (CRLF CRLF)
     becomes two consecutive CRs (the second one is a line holding only `¶`), and LF, TAB and 0x1F
     bytes simply vanish (no space is substituted). 10-key mode keeps only digits, space, `.` and
     CR.
  3. Leading and trailing whitespace (space, CR, LF, TAB) is trimmed — the final CRLF is not typed.
  4. A trailing `@` becomes CR.

### 13.2 Practice area flow **[confirmed unless marked]**
Screen PRACTICEAREA (scripts: 03): list 12143 at (176,107) size 307×200 (sorted), caption text
12144 at (176,90), buttons Open 12140, Import 12142, All Categories 12141; a keyboard picture
(mavis.res 2489 standard / 2490 natural / 2491 10-key) at (0,310)–(640,463).
1. Entering / *All Categories*: typing mode loads `<P>MAIN` into the list; the caption 12144 is
   **empty** on entry **[confirmed at runtime]** (exe string 22 is kept internally as the current
   category title, which suppresses the board);
   10-key mode loads `<P>TENKEY` directly, caption "Numbers".
2. Single click: caption shows the selected item's name **[confirmed at runtime]**.
3. *Open* or double-click on a category: load `<P><BASENAME>` into the list (the category name becomes the
   internal current title) and draw the category board (mavis.res `boardId`) with its top-left at (116,20) behind
   the list. No board while the current title is "All Practice Categories" (exe 22).
   **Board look [confirmed in code and data; confirmed at runtime]:** the screen background is mavis.res 11004
   (640×480); its practice panel art (dark "PRACTICE AREA" title strip, a grey-blue **tab** reading "All
   Categories", the beige/grey-blue list frame and the light-orange button band) is part of that bitmap — no text
   is drawn for it. A category board 11011–11021 is a complete 418×285 opaque replacement panel drawn as an
   overlay at (116,20), i.e. covering (116,20)–(533,304) entirely (blue border with star/moon art, its own
   "PRACTICE AREA" strip and its own tab with the **category name as bitmap art**, list frame, button band). So
   after *Open* the whole panel area shows the category board and its tab reads only the category name; nothing
   of the 11004 panel (and no "All Categories" tab) shows through, and no tab text is rendered by the program.
   The board sits above the background and below the list, caption and buttons; it is removed again (the 11004
   panel reappears) by *All Categories*, during Import, and replaced when another category is opened.
   **Caption and selection [confirmed in code; confirmed at runtime]:** every list load (entry, *Open* on a
   category, *All Categories*) clears the caption 12144 to empty and then selects the **first row** (the
   selection bar is shown without the user clicking); selecting a row by the user (click / keyboard) sets the
   caption to that row's text. The caption is therefore empty right after *Open* — it does not show the category
   name. (The code would start the import flow for
   an entry named "Your Own", but no `.res` list contains one — dead path.)
4. *Open* on a text item: strip any path and `.txt`, upper-case, load `<P><NAME>` and start practice.
5. *Import*: list and board hidden; file dialog (`*.txt`, title exe string 28). The chosen file is
   read, then written as a copy to `<[Paths] exe>\Practice\<age folder>\Custom\<file name>`
   (age folder `5-8` / `9-13` / `14-Adult`; failure: exe string 27 with the folder) and practice
   starts with its text (§5.6) **[folder composition confirmed; file-name part inferred; the copies are never listed again]**.
6. Practice session: when it starts, **every** control of the screen — list 12143, caption 12144,
   Open/Import/All Categories buttons — is hidden (their previous visibility is remembered and
   restored when the session ends); the caption is therefore not visible while typing
   **[confirmed in code; confirmed at runtime]**. The **category board stays drawn**: it is not a control
   and is not hidden, so its edges remain visible around the typing window (e.g. the 4-px strip y 20..23
   and the column at x 533) during the session and behind the end box **[confirmed in code; confirmed at
   runtime: board 11012 visible during and after an A-ENGLISH session]**.
   Text ≤ 36 000 bytes (§5.6); in 10-key mode the text must contain a digit
   (else exe string 25). Typing window at (115,24)–(532,304); guide hands and the adjusted-speed
   counter as on the Laptop screen (the counter refreshes once per second only when the speed-gauge
   option is on; the original drives this with an internal count-up timer that has no visible
   display **[inferred]** — show no stopwatch). No time limit, error limit 255, Backspace always
   allowed, caret shown, cursor always advances.
7. Practice is **not recorded**: no history, no key analysis, no progression, no goal adjustment.
8. End of text: Mavis-says panel with exe string 24 (typing: gross WPM, adjusted WPM, accuracy %) or
   33 (10-key KPM/AKPM); accuracy here is keystroke-based and truncated (exact arguments: §9.7). Buttons:
   *End Practice* → back to the list (board and buttons restored); *Start Over* → same text again.
   **End Practice reloads the list [confirmed in code; confirmed at runtime]:** it runs the normal list
   load of step 3 for the current list (same file), so the list is scrolled to the top, the **first row
   is selected** and the caption 12144 is **empty** — the previous scroll position and selection are not
   kept. (Hands/counter at the end: §6.3.)
   Pause (Esc): exe string 23 / 32 with resume, start over, end (arguments: §9.7).

### 13.3 Speed Test area **[confirmed unless marked]**
Panel button positions and the Mavis panel look: 08 §5.4 / §5.8.
Screen composition (script `mvSpeedTst.fsc` has no BACKGROUND line; the feature supplies it):
* **Background** (the stage backdrop) = `mavis.res : 11026`, 640×316, drawn with its top-left at
  (0,0); its rows 0–19 lie under the title bar. It shows the blurred classroom walls left/right and
  a framed whiteboard (frame ≈ x 96–540, y 20–310). It is **not** 11001 (that is the Laptop lesson
  background, 08 §5.1) **[confirmed in code; confirmed at runtime]**.
* **Panel**: the Mavis panel (08 §5.4: bitmap 3154 at (112,27)–(523,295)) is placed on that
  whiteboard for the entry and end messages; during the test the typing window (115,24)–(532,304)
  takes its place.
* **Keyboard picture strip**: yes — shown on entry and during the test at (0,310)–(640,463)
  (overlapping the background's last 6 rows), same bitmaps as the Laptop screen: standard
  keyboard → 2489 (typing) / 2491 (10-key); natural keyboard → 2490 (typing) / 2491 (10-key).
  The mode used is the test lesson's mode once a test has been built (the built-in test is always
  typing mode, so a 10-key user sees 2489/2490 during it), otherwise the user's mode. It is
  rebuilt when a test starts.
* **Leaving**: *Cancel* (entry panel), *End Speed Test* (end panel) and the pause box's *End Test*
  all navigate to the **screen that was loaded before the Speed Test**: the original keeps an
  unbounded list of every screen script it has loaded (separate from the 7-entry click history of
  03 §6.2) and goes to its second-to-last entry (the last one is the Speed Test itself). This
  does not alter the 03 §6.2 click history. Example: entered from the Classroom → back to the
  Classroom **[confirmed at runtime]**. The original has no fallback (with fewer than two entries
  it would read invalid data); that case cannot occur because the Speed Test is never the first
  screen — use the Classroom (`mvClsRm.fsc`) as a defensive fallback **[recommendation]**.
  Leaving through the menu bar uses normal script navigation.
1. Entry: Mavis-says panel with exe string 63706 and buttons *Speed Test* (12176), *Custom* (12179),
   *Cancel* (12178 → leave the area). Voice (if on): named Sound.res clips `STIntro01` on the first
   visit of a run, `STIntro03` on later visits (`STIntro02` / `STIntro03` when a custom test is set up).
2. *Speed Test*: builds the test text in Typing mode (even if the user is in 10-key mode) from the
   age group's paragraph collection (9080 adult / 9081 teen / 9082 youth). Because of a 16-bit
   overflow in the original the requested length is negative, so the entries generator (§5.1) stops
   after its first step: the test is **one length-weighted random paragraph** of that collection
   (any length; long paragraphs are more likely) **[confirmed; confirmed at runtime:
   two runs gave different paragraphs of 677 and 725 characters]**. The text keeps its hard breaks, so
   the attribution line after `¶` must be typed too. Title
   "Speed Test", window type 11, no time limit (untimed), error limit 255.
3. *Custom*: the custom-lesson chooser (dialog 119; 05 §6; layout and contents `08 §5.7`) in
   speed-test mode lists the user's custom lessons **of window type 11 only** (in normal mode every
   readable custom lesson is listed; no mode filter in either case) **[confirmed in code; confirmed at
   runtime: only the five type-11 disc samples are listed]**; only OK/Cancel are shown; a random voice
   `spcust01`–`spcust03` plays once per run. OK → that custom lesson (with its own limits) is the test.
4. During the test: typing window (115,24)–(532,304), keyboard picture, guide hands (if on),
   adjusted-speed counter (refresh as in §13.2 step 6; no visible stopwatch), error sound.
   The counter shows the live adjusted speed of §9.1 (position-based accuracy, computed before each
   keystroke is judged, refreshed on the 1-s tick of a count-up timer started at the first keystroke)
   **[confirmed in code]**. Digits: 3-digit counter (sprites 2494+d, leading zeros suppressed) at
   (26,346) typing / (494,345) 10-key.
5. Pause (Esc): exe string 20 with Resume / Start Over / Exit.
6. End of text: evaluated like a lesson (§9.1) and **recorded** in the history as kind 2 ("Speed
   Test"), including the key analysis (§10.3); no progression and no adaptive-goal change. The end
   panel shows exe string 17 (WPM, AWPM, minutes, seconds; §9.7) with buttons *Print Certificate*
   (control 7514; prints name, accuracy and adjusted speed — 05 §7.7) and *End Speed Test*
   (leaves the area, see "Leaving" above); a random voice `STCong01`–`STCong03` plays.
   Before the end panel appears the guide hands are **hidden** (not reset to rest) and the speed counter
   is cleared and hidden, so the end screen shows **no hands** and a **blank** counter **[confirmed in
   code; confirmed at runtime]** (§6.3).
The Practice "Tests" category (`testbeg.txt`, `testint.txt`, `testadv.txt`) is ordinary practice
text; exe string 7464 (`testbeg.txt`) is not used by v10 code.

### 13.4 Glyph font note
mavis.res 12032–12126 (11×19 glyphs, id = 12000 + ASCII) are used by the video player's title
display, not by the typing windows (07) **[confirmed]**.

## 14. Exe-embedded tables (engine must reproduce or read from the original exe)

### 14.1 Keyboard maps **[confirmed]**
Three tables (standard, natural, keypad); per character code 0–127 the engine needs: row
(1 number row, 2 top, 3 home, 4 bottom, 5 space bar), column, hand, finger (0 thumb, 1 L-pinky …
4 L-index, 5 R-index … 8 R-pinky), needs-Shift, mirror key (same position on the other hand) and the
index of the key within its class (letters 0–25, digits 0–9, punctuation 0–21). Rows and fingers
are 1-based / 0-based as written here; arrays indexed by row use row − 1 (05 §3.9). The complete tables are
reproduced as data in Appendix A (they are layout facts, safe to embed in the engine).

### 14.2 Guide-hand frame tables **[confirmed]**
Five 256-entry u32 tables (left/right × standard/natural, keypad) mapping a character code to a
**0-based** frame index of the hand FLC (0 = resting pose / character not handled by that hand;
1 = that hand's Shift pose in the typing-hand FLCs; odd values ≥ 3 = key poses). Values in
Appendix B; display rules in §6.3.

## 15. Unknowns / not covered
* Practice import: the file-name part of the copy destination (§13.2).
* Large-font average character width under the original fonts (10 px assumed, §6.2).
* Mavis panel visuals: 08 §5.4; named Sound.res clips: 07.


## 16. Runtime lesson items and their flags **[confirmed unless marked]**

### 16.1 The runtime item
Everything that is typed (curriculum lesson, custom lesson, replay, Game Hall item, practice text,
speed test) is played from one **runtime item**, whose stored form is the custom-lesson record of
05 §6.2 (field numbers below refer to that table). A builder fills a **lesson definition** first and
then derives the item:

| Definition field | Curriculum lesson (from the Lesson.res record, §2) | Item field (05 §6.2) |
|---|---|---|
| mode | user's mode | #7 |
| title / description | record title / mavisIntro | #11 / #12 |
| window type | from lessonType (§2) | #6 |
| time limit (s) | stored value 2048 for window types ≥ 3, 0 for types 0–2; never used for timing (the course limit is computed at run time, §6.6, for every item without F19) **[confirmed in code; confirmed in data]** | #2 |
| max errors | 231 | #3 |
| speed goal / accuracy goal | lesson goal G (§4.2) / accuracy goal 90 | #4 / #5 |
| content source | stored value 0x1026, or 0x1027 / 0x1028 (see "Recent-list entries" below); **not** the keyword code of §5.1 — the keyword only drives the text generator and is never stored **[confirmed in code; confirmed in data]** | #8 |
| target length | record length, age-scaled when generated | — (text is generated, #13) |
| option defaults T0–T15 | see §16.3 | merged into L0–L15 (#9) |
| F0–F23 | see §16.2 | #10 |
| weak letters | the user's 7 weakest letters (§10.3) | — |
| "goal-check" flag | 1 only if normalFlag = 1 and quizNumber ≥ 1 (§9.5) | — (not stored) |

Two stages **[confirmed]**:
1. *Definition* — built from the record whenever the course position is shown or changes (entering the
   Laptop screen, Skip, Previous, after each evaluation). Title and Mavis intro come from here.
2. *Text* — generated when **Start Lesson** is pressed (and again by Start Over for INTRO/DRILL items):
   text generated (§5), post-processed (§1.1), dictation cues parsed (§5.5), L flags merged from the
   user's S flags and T defaults (05 §6.3), the item's #16 text set for transcription (exe string
   41255 with the exercise number). For dictation/transcription the first press only shows the
   Mavis message (§5.5 / field #16); the second press starts typing.
The course keeps this item as its "current item"; the typing screen plays it (§9.2 recent list).
Each text generation (stage 2, except in Lesson Designer test mode) moves the course "difficulty
drift" counter (05 §3.4): −1 when the item's window type < 4, +1 otherwise. Its only reader is
unreachable code; store and round-trip it, no behaviour depends on it **[confirmed]**.

**Recent-list entries — exact stored values [confirmed in code; confirmed in data: `B.rec`, `Pat.rec`,
`V.rec`, `W.rec`, `Test User.rec` written by the original]** (record layout 05 §6.2; list rules §9.2).
Only curriculum items can enter the recent list: custom-wizard, practice, speed-test and Game Hall
items carry L15 = 1 (or type 11), custom files loaded from disk keep their stored L15 = 1, the
placement-test item gets L15 = 1 (§7), and replays carry F20. The inserted entry is a **new** lesson
object that copies fields #2–#17 from the current item; fields #1 and #18 are **not** copied but take
the new object's defaults. Byte values per entry:
* #1 tag: the 8 bytes `Mavis100` (4D 61 76 69 73 31 30 30), always.
* #18: u16 **46** (2E 00), always (the object default; the item's own #18 is not copied).
* #2 time limit: **2048** (00 08) for window types 3 and 4–13 (LAPTOP lessons, quizzes, course games),
  **0** for types 0–2 (INTRO, DRILL, PROF). Rule: the curriculum definition starts with 2048; a window
  type < 3 forces 0 (and any value < 2 becomes 0).
* #3 max errors 231 (E7 00); #4 = lesson goal G at build time; #5 = 90; #6 = window type; #7 = mode.
* #8 content source: **0x1026** (26 10) by default. Exception: when the course reaches a lesson through
  the INTRO/DRILL **auto-advance** (`08 §5.4`: a normally completed INTRO/DRILL lesson loads the next one
  at once), the new definition gets **0x1027** if its window type is 1 (DRILL) and **0x1028** if it is
  2 (PROF). Every other way of building the definition (screen entry, ►, Start after a result, ◄,
  Start Over of INTRO/DRILL, course advance after a game) leaves 0x1026. Data: the PROF entries
  ("'asdf' Practice", "'asdfjkl;' Combinations", 10-key "Home Row Numbers") all store 0x1028 — they
  followed a DRILL — while LAPTOP lessons, quizzes and the Chameleon item store 0x1026. A PROF lesson
  reached by ► or on screen entry stores 0x1026 **[confirmed in code]**.
* #9 L0–L15: L0 = S0, L1 = S1, L2 = 0, L3 = 0, L4 = S4 AND (level ≠ Beginner), L5 = S5,
  L6 = S6 OR T6 (T6 = 1 for INTRO and for window types ≥ 4, 0 for types 1–3) — **then reset to 0** for
  the game items whose game creates the single-line typing window (Chameleon Picnic, Creature Lab,
  Penguin Crossing, Road Race, Space Junk, Shark Attack, Flying Machine: the window clears L6 on the
  item when it is set up; Check-Out Time's one-word window does not), L7 = S7, L8 = S8, L9 = S9 OR
  (INTRO) — plus the games that force L9 = 1 at start (06), L10 = S10, L11 = 0, L12 = S12, L13 = S13,
  L14 = 0, L15 = 0. Example (B.rec, default settings): every entry incl. the Chameleon item has L =
  0,0,0,0,0,1,0,1,1,0,1,0,1,1,0,0; an Advanced user's LAPTOP entry has L4 = 1.
* #10 F0–F23: F14 = 1; F0 = 1 for INTRO items and for games that set it at start (Chameleon, Creature
  Lab, Penguin — §16.2); F18 per §16.2; all others 0 (F19 = F20 = 0).
* #11–#13 title, description, generated text; #14 dictation map (dictation only), #15/#16 empty unless
  set (§5.5 / transcription), #17 clip names (dictation only).
So a curriculum LAPTOP/quiz entry is `Mavis100`, 2048, 231, G, 90, 3, mode, 0x1026, L…, F…, strings,
46; a PROF entry reached by auto-advance is `Mavis100`, 0, 231, G, 90, 2, mode, 0x1028, …, 46.

**Launching a curriculum game lesson** (window type ≥ 4): when the user presses Start Lesson on the
Laptop screen and the current item's window type is ≥ 4, the Laptop screen navigates to the game's
screen script instead of starting the typing window: 4 `mvCham.fsc`, 5 `mvFly.fsc`, 6 `mvRace.fsc`,
7 `mvSub.fsc`, 8 `mvGroc.fsc`, 9 `mvSpace.fsc`, 11 `mvSpeedTst.fsc`, 12 `mvPeng.fsc`, 13
`mvCreLab.fsc` (types 0–3: `mvLesson.fsc`). The game plays the course's current item; its end runs the
common end-of-lesson evaluation (§9, outcome 5) and then returns as described in 06 part 1 §1.5.
For types 0–3: transcription items first show their #16 text in the Mavis panel; dictation items show
exe string 53 (§5.5); other items start the typing window directly.

### 16.2 Lesson-definition flags F0–F23 (item field #10, 24 × u16)
| Flag | Meaning | Set by |
|---|---|---|
| F0 | **stop on error** (must correct errors): the cursor does not advance on a wrong key (§10.2) | INTRO lessons; course Chameleon lessons; forced to 0 for other types 1–3; forced 1 whenever the accuracy goal is 100; games set it at start (Chameleon, Creature Lab, Penguin = 1; Road Race, Space Junk, Shark Attack, Flying Machine = 0); practice/speed test 0 |
| F1 | no effect (only toggles unused T defaults) | — |
| F2 | no effect | — |
| F3 | **restart word on error**: a wrong key (expected ≠ space) moves the position back to just after the previous space | Game Hall Space Junk items |
| F4 | unused | — |
| F5 | **transcription**: source text hidden (§6.5); Mavis shows item text #16 at start | TRANSCRIPTION source; custom wizard |
| F6 | **dictation**: source hidden, audio cues (§5.5) | DICTATION source; custom wizard |
| F7–F10 | unused | — |
| F11 | read only by an unreachable 10-key generator variant — treat as unused | — |
| F12–F13 | unused | — |
| F14 | set to 1 for course lessons; never read | course builder |
| F15 | read only by unused legacy code | — |
| F16–F17 | unused | — |
| F18 | **numbers in a column** (10-key): every space of the generated text becomes Enter (§1.1) | course 10-key LAPTOP lessons when level > 0 (not custom) |
| F19 | **custom** (not a course lesson). All effects **[confirmed]**: (a) keep course position — no §8.2 advance; (b) no adaptive-goal change (§9.4); (c) no Goal Achieved check (§9.5); (d) recording: never a kind-3/1/4/5 quiz record — a Laptop/speed-test finish gives kind 0 (kind 2 for a speed test), a game finish adds time only (§9.2); (e) on Start Lesson the mouse pointer is **not** moved into the typing window (without F19 it is moved to 5 px inside the window's bottom-right corner; 08 §5.4); (f) word-focus requirement dropped (§5.3 rule 5) — and with it the known/unknown-key filter, so COMMON_WORDS text of any F19 item may use every key (§5.3 score rule); (g) 10-key generator uses the whole key set and never shortens to 60 (§5.2); (h) Game Hall "all keys" rule needs F19 together with F23 (§5.3 rule 4); (i) course defaults not applied while building: timer default stays allowed for Beginners, error limit 0 is not replaced by 255, 10-key column layout F18 not forced (§16.3) | all custom files (05 §6.2), Game Hall items, practice, speed tests |
| F20 | **replay** of a recent-list entry: keep course position (no §8.2 advance), no adaptive goal, never a quiz-kind record, not re-added to the recent list | Previous Lessons dialog |
| F21–F22 | unused | — |
| F23 | **all keys** (with F19): COMMON_WORDS scales length by age and empties the forbidden set (§5.3 rule 4); the known/unknown keys are already ignored by every F19 item (§5.3 score rule), so the age scaling is F23's only visible effect | Game Hall items |

### 16.3 Option defaults T0–T15 and the L / S flags
User option flags S0–S15 are stored in the settings record (05 §3.3); each built item gets L0–L15
(05 §6.3: L = S, S OR T, or S AND T). Meanings and the T defaults:

| i | S meaning (UI) | combine | T default | Playback effect of Li |
|---|---|---|---|---|
| 0 | unused (no UI) | OR | 0 | none |
| 1 | unused (no UI) | OR | 0 | none |
| 2 | unused | not copied | — | — |
| 3 | animations on (no UI; games read S3 directly) **[inferred]** | AND | 0 | none read in lessons |
| 4 | Timer On (Typing tab) | AND | 0 for Beginner course lessons, else 1 | Road Race and Shark Attack run their timer only when L4 is set (06 part 1); the Laptop uses S4 directly (§6.6) |
| 5 | speed-gauge option (no UI, default 1) | copy | — | §6.3 / §13 counter refresh (read from S5) |
| 6 | hide caret (no UI, default 0) | OR | 1 for INTRO lessons and Game Hall/course games, 0 for course types 1–3 | caret hidden (§6.2). The single-line game typing window (§6.7; all games except Check-Out Time) sets the item's L6 to 0 when it is set up, so stored game items show L6 = 0 **[confirmed in code; confirmed in data]** |
| 7 | one space after period (Spacing One) | copy | — | §1.1 |
| 8 | guide hands (Hands On) | copy | — | §6.3 |
| 9 | Backspace **disabled** (Backspace Off) | OR | 1 for INTRO lessons | §10.2 |
| 10 | automatic word wrap (EOL On) | copy | — | §6.2 |
| 11 | unused (no UI) | AND | 0 | none |
| 12 | background music | copy | — | media (07) |
| 13 | Mavis voice | copy | — | voice playback |
| 14 | unused | not copied | — | — |
| 15 | (no S meaning) | L15 := 0 by the curriculum builder; set 1 by the common builder (§16.4: custom-wizard, practice, speed-test and Game Hall items) for every item with non-empty text, by the designer save path, and on the placement-test item **[confirmed in code]** | — | excluded from the recent list |

Other per-screen state formerly called "template flags" in this spec: the **ignore list** (§10.1) is a
per-screen key list that no screen fills in v10 (treat as empty) **[inferred]**; "show speed" is S5.
**Keep course position**: after an item with F19 (custom) or F20 (replay) the course position is not
advanced (§8.2) — distinct from the mouse-pointer behaviour of F19 listed in §16.2.

### 16.4 Game Hall items **[confirmed]**
When a game starts in Game Hall mode (06 part 1 §2.3) an item is built with: F19 = 1, F23 = 1, L15 = 1,
accuracy goal 90, max errors 255, speed goal = max(G, 20) (G = lesson goal speed of the user's mode),
length = 30 words (+10 at Advanced; ×3 in 10-key mode; ×5 characters per word in typing mode), source
and flags by game id (the game's own id, not its window type):

| Game (id) | item window type (= id − 3) | source | builder flags | time-limit field | game sets at start: F0 / L9 |
|---|---|---|---|---|---|
| Chameleon Picnic (4) | 1 | COMMON_WORDS | F0 = 1 (cleared by the builder for type 1) | 0 | F0 = 1 / — |
| Far Off Adventures / Flying Machine (5) | 2 | 500_WORDS | — | set | F0 = 0 / L9 = 1 |
| Road Race (6) | 3 | 500_WORDS | — | set | F0 = 0 / — |
| Penguin (6 — shares Road Race's id) | 3 | 500_WORDS | — | set | F0 = 1 / L9 = 1 |
| Shark Attack (7) | 4 | COMMON_WORDS | — | set | F0 = 0 / — |
| Check-Out Time (8) | 5 | COMMON_WORDS | switches the user to 10-key mode first | 0 | — / L9 = 1 |
| Space Junk (9) | 6 | PATTERN_WORDS | F3 = 1 | 0 | F0 = 0 / — |
| Creature Lab (10) | 7 | COMMON_WORDS | — | 0 | F0 = 1 / L9 = 1 |

(L9 = 1 means Backspace disabled; "—" = left as built. Games built on the single-line window also clear L6, so the caret is shown.) "Set" = time limit (s) = trunc( (textLength / (5 typing | 1 10-key)) / speedGoal × 2 × 60 ). Whether a
game actually runs a countdown is the game's rule (06 part 1 §2.3: Road Race and Shark Attack, gated by
L4); Penguin and Far Off Adventures carry a set field but never time out in practice; Far Off
Adventures applies its own item rules (06 part 2 §6.2). A 0 field becomes 3599 s only where the
generic custom rule of §6.6 is applied. Penguin, Far Off Adventures and Creature Lab keep their
single-line window hidden (06 part 2 §6.3). All items get
error limit = textLength / 2 (integer) **[confirmed]**.

## Appendix A — Keyboard maps [confirmed]

Character codes 0–127; codes not listed have no entry (all fields 0). Columns: character (code), row, column, hand, finger, shift needed, mirror key, class index.

Standard layout:

| char | row | col | hand | finger | shift | mirror | idx |
|---|---|---|---|---|---|---|---|
| BS (8) | 1 | 14 | R | 8 | 0 | — | 0 |
| TAB (9) | 2 | 1 | L | 1 | 0 | — | 0 |
| CR (13) | 3 | 13 | R | 8 | 0 | — | 0 |
| SPACE (32) | 5 | 4 | R | 0 | 0 | — | 0 |
| `!` (33) | 1 | 2 | L | 1 | 1 | `_` | 0 |
| `"` (34) | 3 | 12 | R | 8 | 1 | `1` | 1 |
| `#` (35) | 1 | 4 | L | 3 | 1 | `*` | 2 |
| `$` (36) | 1 | 5 | L | 4 | 1 | `&` | 3 |
| `%` (37) | 1 | 6 | L | 4 | 1 | `^` | 4 |
| `&` (38) | 1 | 8 | R | 5 | 1 | `$` | 5 |
| `'` (39) | 3 | 12 | R | 8 | 0 | — | 6 |
| `(` (40) | 1 | 10 | R | 7 | 1 | `@` | 7 |
| `)` (41) | 1 | 11 | R | 8 | 1 | `!` | 8 |
| `*` (42) | 1 | 9 | R | 6 | 1 | — | 9 |
| `+` (43) | 1 | 13 | R | 8 | 1 | — | 10 |
| `,` (44) | 4 | 9 | R | 6 | 0 | `c` | 11 |
| `-` (45) | 1 | 12 | R | 8 | 0 | — | 12 |
| `.` (46) | 4 | 10 | R | 7 | 0 | `x` | 13 |
| `/` (47) | 4 | 11 | R | 8 | 0 | `z` | 14 |
| `0` (48) | 1 | 11 | R | 8 | 0 | `1` | 0 |
| `1` (49) | 1 | 2 | L | 1 | 0 | `0` | 1 |
| `2` (50) | 1 | 3 | L | 2 | 0 | `9` | 2 |
| `3` (51) | 1 | 4 | L | 3 | 0 | `8` | 3 |
| `4` (52) | 1 | 5 | L | 4 | 0 | `7` | 4 |
| `5` (53) | 1 | 6 | L | 4 | 0 | `6` | 5 |
| `6` (54) | 1 | 7 | R | 5 | 0 | `5` | 6 |
| `7` (55) | 1 | 8 | R | 5 | 0 | `4` | 7 |
| `8` (56) | 1 | 9 | R | 6 | 0 | `3` | 8 |
| `9` (57) | 1 | 10 | R | 7 | 0 | `2` | 9 |
| `:` (58) | 3 | 11 | R | 8 | 1 | `A` | 15 |
| `;` (59) | 3 | 11 | R | 8 | 0 | `a` | 16 |
| `<` (60) | 4 | 9 | R | 6 | 1 | `C` | 17 |
| `=` (61) | 1 | 13 | R | 8 | 0 | `1` | 18 |
| `>` (62) | 4 | 10 | R | 7 | 1 | `X` | 19 |
| `?` (63) | 4 | 11 | R | 8 | 1 | `Z` | 20 |
| `@` (64) | 1 | 3 | L | 2 | 1 | `)` | 21 |
| `A` (65) | 3 | 2 | L | 1 | 1 | `:` | 0 |
| `B` (66) | 4 | 6 | L | 4 | 1 | `N` | 1 |
| `C` (67) | 4 | 4 | L | 3 | 1 | `,` | 2 |
| `D` (68) | 3 | 4 | L | 3 | 1 | `K` | 3 |
| `E` (69) | 2 | 4 | L | 3 | 1 | `I` | 4 |
| `F` (70) | 3 | 5 | L | 4 | 1 | `J` | 5 |
| `G` (71) | 3 | 6 | L | 4 | 1 | `H` | 6 |
| `H` (72) | 3 | 7 | R | 5 | 1 | `G` | 7 |
| `I` (73) | 2 | 9 | R | 6 | 1 | `E` | 8 |
| `J` (74) | 3 | 8 | R | 5 | 1 | `F` | 9 |
| `K` (75) | 3 | 9 | R | 6 | 1 | `D` | 10 |
| `L` (76) | 3 | 10 | R | 7 | 1 | `S` | 11 |
| `M` (77) | 4 | 8 | R | 5 | 1 | `C` | 12 |
| `N` (78) | 4 | 7 | R | 5 | 1 | `V` | 13 |
| `O` (79) | 2 | 10 | R | 7 | 1 | `W` | 14 |
| `P` (80) | 2 | 11 | R | 8 | 1 | `Q` | 15 |
| `Q` (81) | 2 | 2 | L | 1 | 1 | `P` | 16 |
| `R` (82) | 2 | 5 | L | 4 | 1 | `U` | 17 |
| `S` (83) | 3 | 3 | L | 2 | 1 | `L` | 18 |
| `T` (84) | 2 | 6 | L | 4 | 1 | `Y` | 19 |
| `U` (85) | 2 | 8 | R | 5 | 1 | `R` | 20 |
| `V` (86) | 4 | 5 | L | 4 | 1 | `N` | 21 |
| `W` (87) | 2 | 3 | L | 2 | 1 | `o` | 22 |
| `X` (88) | 4 | 3 | L | 2 | 1 | `.` | 23 |
| `Y` (89) | 2 | 7 | R | 5 | 1 | `T` | 24 |
| `Z` (90) | 4 | 2 | L | 1 | 1 | `/` | 25 |
| `[` (91) | 2 | 12 | R | 8 | 0 | `q` | 0 |
| `\` (92) | 2 | 14 | R | 8 | 0 | — | 0 |
| `]` (93) | 2 | 13 | R | 8 | 0 | — | 0 |
| `^` (94) | 1 | 7 | R | 5 | 1 | `&` | 0 |
| `_` (95) | 1 | 12 | R | 8 | 1 | — | 0 |
| "`" (96) | 1 | 1 | L | 1 | 0 | — | 0 |
| `a` (97) | 3 | 2 | L | 1 | 0 | `;` | 0 |
| `b` (98) | 4 | 6 | L | 4 | 0 | `n` | 1 |
| `c` (99) | 4 | 4 | L | 3 | 0 | `,` | 2 |
| `d` (100) | 3 | 4 | L | 3 | 0 | `k` | 3 |
| `e` (101) | 2 | 4 | L | 3 | 0 | `i` | 4 |
| `f` (102) | 3 | 5 | L | 4 | 0 | `j` | 5 |
| `g` (103) | 3 | 6 | L | 4 | 0 | `h` | 6 |
| `h` (104) | 3 | 7 | R | 5 | 0 | `g` | 7 |
| `i` (105) | 2 | 9 | R | 6 | 0 | `e` | 8 |
| `j` (106) | 3 | 8 | R | 5 | 0 | `f` | 9 |
| `k` (107) | 3 | 9 | R | 6 | 0 | `d` | 10 |
| `l` (108) | 3 | 10 | R | 7 | 0 | `s` | 11 |
| `m` (109) | 4 | 8 | R | 5 | 0 | `c` | 12 |
| `n` (110) | 4 | 7 | R | 5 | 0 | `v` | 13 |
| `o` (111) | 2 | 10 | R | 7 | 0 | `w` | 14 |
| `p` (112) | 2 | 11 | R | 8 | 0 | `q` | 15 |
| `q` (113) | 2 | 2 | L | 1 | 0 | `p` | 16 |
| `r` (114) | 2 | 5 | L | 4 | 0 | `u` | 17 |
| `s` (115) | 3 | 3 | L | 2 | 0 | `l` | 18 |
| `t` (116) | 2 | 6 | L | 4 | 0 | `y` | 19 |
| `u` (117) | 2 | 8 | R | 5 | 0 | `r` | 20 |
| `v` (118) | 4 | 5 | L | 4 | 0 | `n` | 21 |
| `w` (119) | 2 | 3 | L | 2 | 0 | `o` | 22 |
| `x` (120) | 4 | 3 | L | 2 | 0 | `.` | 23 |
| `y` (121) | 2 | 7 | R | 5 | 0 | `t` | 24 |
| `z` (122) | 4 | 2 | L | 1 | 0 | `/` | 25 |
| `{` (123) | 2 | 12 | R | 8 | 1 | `Q` | 0 |
| `|` (124) | 2 | 14 | R | 8 | 1 | — | 0 |
| `}` (125) | 2 | 13 | R | 8 | 1 | — | 0 |
| `~` (126) | 1 | 1 | L | 1 | 1 | — | 0 |
| `` (127) | 3 | 13 | L | 0 | 0 | — | 0 |

Natural-keyboard layout: identical except these entries:

| char | row | col | hand | finger | shift | mirror | idx |
|---|---|---|---|---|---|---|---|
| `"` (34) | 3 | 12 | R | 8 | 1 | — | 1 |
| `$` (36) | 1 | 5 | L | 4 | 1 | — | 3 |
| `%` (37) | 1 | 6 | L | 4 | 1 | `&` | 4 |
| `&` (38) | 1 | 8 | R | 5 | 1 | `%` | 5 |
| `(` (40) | 1 | 10 | R | 7 | 1 | — | 7 |
| `)` (41) | 1 | 11 | R | 8 | 1 | `@` | 8 |
| `*` (42) | 1 | 9 | R | 6 | 1 | `$` | 9 |
| `+` (43) | 1 | 13 | R | 8 | 1 | `!` | 10 |
| `-` (45) | 1 | 12 | R | 8 | 0 | `1` | 12 |
| `0` (48) | 1 | 11 | R | 8 | 0 | — | 0 |
| `1` (49) | 1 | 2 | L | 1 | 0 | `-` | 1 |
| `4` (52) | 1 | 5 | L | 4 | 0 | `0` | 4 |
| `5` (53) | 1 | 6 | L | 4 | 0 | `7` | 5 |
| `6` (54) | 1 | 7 | L | 4 | 0 | — | 6 |
| `7` (55) | 1 | 8 | R | 5 | 0 | `5` | 7 |
| `^` (94) | 1 | 7 | L | 4 | 1 | — | 0 |
| `_` (95) | 1 | 12 | R | 8 | 1 | `!` | 0 |

10-key layout (all other codes have no entry):

| char | row | col | hand | finger | shift | idx |
|---|---|---|---|---|---|---|
| CR (13) | 3 | 4 | R | 8 | 0 | 0 |
| `.` (46) | 4 | 2 | R | 7 | 0 | 10 |
| `0` (48) | 4 | 1 | R | 0 | 0 | 0 |
| `1` (49) | 3 | 1 | R | 5 | 0 | 1 |
| `2` (50) | 3 | 2 | R | 6 | 0 | 2 |
| `3` (51) | 3 | 3 | R | 7 | 0 | 3 |
| `4` (52) | 2 | 1 | R | 5 | 0 | 4 |
| `5` (53) | 2 | 2 | R | 6 | 0 | 5 |
| `6` (54) | 2 | 3 | R | 7 | 0 | 6 |
| `7` (55) | 1 | 1 | R | 5 | 0 | 7 |
| `8` (56) | 1 | 2 | R | 6 | 0 | 8 |
| `9` (57) | 1 | 3 | R | 7 | 0 | 9 |
| `` (127) | 3 | 4 | R | 8 | 0 | 0 |

## Appendix B — Guide-hand frame per character [confirmed]

Values are 0-based FLC frame indices (§6.3, §14.2). Characters not listed have value 0 (resting
pose). Value 1 = the hand's Shift pose (the other hand types a shifted character).

* Left hand, standard: TAB=43, !=33, "=1, #=37, $=39, %=41, &=1, (=1, )=1, *=1, +=1, 1=33, 2=35, 3=37, 4=39, 5=41, :=1, <=1, >=1, ?=1, @=35, A=3, B=5, C=7, D=9, E=11, F=13, G=15, H=1, I=1, J=1, K=1, L=1, M=1, N=1, O=1, P=1, Q=17, R=19, S=21, T=23, U=1, V=25, W=27, X=29, Y=1, Z=31, ^=1, _=1, a=3, b=5, c=7, d=9, e=11, f=13, g=15, q=17, r=19, s=21, t=23, v=25, w=27, x=29, z=31, {=1, }=1

* Right hand, standard: BS=39, CR=43, SPACE=3, !=1, "=37, #=1, $=1, %=1, &=29, '=37, (=33, )=35, *=31, +=45, ,=41, -=51, .=53, /=47, 0=35, 6=27, 7=29, 8=31, 9=33, :=57, ;=57, <=41, ==45, >=53, ?=47, @=1, A=1, B=1, C=1, D=1, E=1, F=1, G=1, H=5, I=7, J=9, K=11, L=13, M=15, N=17, O=19, P=21, Q=1, R=1, S=1, T=1, U=23, V=1, W=1, X=1, Y=25, Z=1, [=49, ]=55, ^=27, _=51, h=5, i=7, j=9, k=11, l=13, m=15, n=17, o=19, p=21, u=23, y=25, {=49, }=55

* Left hand, natural: TAB=45, !=33, "=1, #=37, $=39, %=41, &=1, (=1, )=1, *=1, +=1, 1=33, 2=35, 3=37, 4=39, 5=41, 6=43, :=1, <=1, >=1, ?=1, @=35, A=3, B=5, C=7, D=9, E=11, F=13, G=15, H=1, I=1, J=1, K=1, L=1, M=1, N=1, O=1, P=1, Q=17, R=19, S=21, T=23, U=1, V=25, W=27, X=29, Y=1, Z=31, ^=43, _=1, a=3, b=5, c=7, d=9, e=11, f=13, g=15, q=17, r=19, s=21, t=23, v=25, w=27, x=29, z=31, {=1, }=1

* Right hand, natural: BS=39, CR=43, SPACE=3, !=1, "=37, #=1, $=1, %=1, &=29, '=37, (=33, )=35, *=31, +=45, ,=41, -=51, .=53, /=47, 0=35, 7=29, 8=31, 9=33, :=57, ;=57, <=41, ==45, >=53, ?=47, @=1, A=1, B=1, C=1, D=1, E=1, F=1, G=1, H=5, I=7, J=9, K=11, L=13, M=15, N=17, O=19, P=21, Q=1, R=1, S=1, T=1, U=23, V=1, W=1, X=1, Y=25, Z=1, [=49, ]=55, ^=1, _=51, h=5, i=7, j=9, k=11, l=13, m=15, n=17, o=19, p=21, u=23, y=25, {=49, }=55

* 10-key hand: CR=25, SPACE=25, .=23, 0=3, 1=5, 2=7, 3=9, 4=11, 5=13, 6=15, 7=17, 8=19, 9=21

## Appendix C — Exe-embedded texts (not in the STRINGTABLE) **[confirmed]**
Applies to the build `Run\Win32\Mavis10.exe`, 1 441 792 bytes, SHA-256
`b7052c1e4cc469e116ab225f983b575265b2ff273d9ffebbb167977dfcb58f83`. Each text is a NUL-terminated
single-byte (Windows-1252) string; locate it by searching the exe file for the given **beginning**
(each beginning occurs exactly once in this build) and read up to the NUL. Lengths (bytes, without
NUL) allow verification. An engine may instead ship neutral replacement text.

| Id | Begins with | Length | Used in |
|---|---|---|---|
| E1 | `More practice using the keys` | 133 | §2.1 step 5 |
| E2 | `It's time for another quiz!` | 68 | §2.1 step 5 |
| E3 | `You're doing very well so far!` | 70 | §2.1 (games Never) |
| E4 | `You're doing great so far!` | 67 | §2.1 (games Often, GDW2) |
| E5 | `How about a game while` | 66 | §2.1 (games Often, REM2) |
| E6 | `Good job.` | 9 | §9.3 proficiency opener, rating 2 |
| E7 | `Don't get discouraged.` | 22 | §9.3 proficiency opener, other ratings |
| E8 | `Results indicate that you have` | 52 (ends with a line feed) | §9.3 detour prefix |
