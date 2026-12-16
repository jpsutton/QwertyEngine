# Provenance

Every specification received from the dirty side and every design decision
that depends on one. See [docs/clean-room.md](docs/clean-room.md).

## Specifications received

| # | File | Received | From | Notes |
| --- | --- | --- | --- | --- |
| 1 | `spec/00-overview.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `0c8ff66b1a852415…`, verified against the sender's hash |
| 2 | `spec/01-containers-and-formats.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `2cc9e9b2e7a8ac82…`, verified against the sender's hash |
| 3 | `spec/02-resource-catalog.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `0d8a5024424509a4…`, verified against the sender's hash |
| 4 | `spec/02-resource-catalog.tsv` | 2026-12-15 | dirty-side session 438b6248 | sha256 `6760c7eff3108e14…`, verified against the sender's hash |
| 5 | `spec/03-ui-framework-and-scripts.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `6d3757c956a9d501…`, verified against the sender's hash |
| 6 | `spec/04-lessons-and-typing-engine.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `534a007d1aaeb116…`, verified against the sender's hash |
| 7 | `spec/05-users-settings-progress.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `60bcd04138f17b8c…`, verified against the sender's hash |
| 8 | `spec/06-games-part1.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `0f176cc4bcf84d09…`, verified against the sender's hash |
| 9 | `spec/06-games-part2.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `c14bd10be4f61f35…`, verified against the sender's hash |
| 10 | `spec/07-audio-video-rendering.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `c674315ad7e7a2a9…`, verified against the sender's hash |
| 11 | `spec/08-hub-screens.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `0f4db7f03971a1f6…`, verified against the sender's hash |
| 12 | `spec/99-open-questions.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `ed12fef0d439f093…`, verified against the sender's hash |
| 13 | `spec/01-containers-and-formats-1.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `2edf2f61117c38f4…`; replaces spec 01: adds "Encoder quirks the decoder must tolerate" (raw-copy chunk size, odd-width delta overrun), found by test round 1 |
| 14 | `spec/03-ui-framework-and-scripts-1.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `dda35a978f1bbcfd…`; replaces spec 03: adds "Line structure" and "Positional arguments" to §5.3, answering my questions after test round 2 |
| 15 | `spec/05-users-settings-progress-1.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `3f855d517a7b952a…`; replaces spec 05: registration text panel 1027, format strings §7.9, summary composition; answers my questions |
| 16 | `spec/04-lessons-and-typing-engine-1.md` | 2026-12-15 | dirty-side session 438b6248 | sha256 `f45b52242a2d1e80…`; replaces spec 04: §9.7 format strings, guide-hand frame base corrected (0-based, use table value directly), §8.2/§9.3/§13.2 corrections, from test round 3 |
| 17 | `spec/06-games-part2-1.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `868f1162cab4c81d…`; replaces spec 06p2: Penguin glyph placement/readout/spawn timing, Far Off Adventures launch sequence, timers from the 8th keystroke, lower-row tiles, early-finish flow; answers my round-4 questions |
| 18 | `spec/04-lessons-and-typing-engine-2.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `1ec905ba88045600…`; replaces spec 04-1: §13 Practice / Speed Test answers (title typed, text filter, speed test background and keyboard, leaving) |
| 19 | `spec/08-hub-screens-1.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `de56f1c4efc316b5…`; replaces spec 08: §4 Keys & Fingers key-guide rect confirmed, 10-key Enter label |
| 20 | `spec/03-ui-framework-and-scripts-2.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `56ae55067f027dd3…`; replaces spec 03-1: round-3 corrections (transparency classes, focus, scroll bar, sub-menu closing, Mavis-says boxes, lesson menu states, tab frames) |
| 21 | `spec/04-lessons-and-typing-engine-3.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `234bc569622388ee…`; replaces spec 04-2: hands, meters, checkpoint timing, typing window margin and caret, key guide layout, ► rule, Start after a result |
| 22 | `spec/05-users-settings-progress-3.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `ed1580365f1b669f…`; replaces spec 05-1: registration page origin and selection, login help, page origins of settings/progress/wizard/ergonomics, tab frames |
| 23 | `spec/07-audio-video-rendering-1.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `ea5b87c422723cec…`; replaces spec 07: §4.2 transparency per sprite class, §4.5 slot-2 line pitch |
| 24 | `spec/08-hub-screens-2.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `7e00d8b3def53c5b…`; replaces spec 08-1: ► rule, long tour, Start after a result, box styles |
| 25 | `spec/03-ui-framework-and-scripts-3.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `32ccb5b416602982…`; replaces spec 03-2: game scripts inherit the Mavis-says board via the "layered" flag; boxes do not repaint beneath them |
| 26 | `spec/04-lessons-and-typing-engine-4.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `78dc91f5711cdacd…`; replaces spec 04-3: Practice board/tab/caption, Check-Out price box cross-reference |
| 27 | `spec/05-users-settings-progress-4.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `d99bb2dbd093f756…`; replaces spec 05-3: settings tab frames, positions and overlaps |
| 28 | `spec/06-games-part1-1.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `79b74b53f3f438a4…`; replaces spec 06p1: Chameleon end paths, speed gauge, game caret, Check-Out timer and price box, no-redraw rule, standard result text |
| 29 | `spec/06-games-part2-2.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `2bb185a9cc20e00a…`; replaces spec 06p2-1: Far Off Adventures text extension, arrival movie and strip hiding, penguin riding offsets |
| 30 | `spec/03-ui-framework-and-scripts-4.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `cf095accef4186be…`; replaces spec 03-3: list focus look (§8.6) |
| 31 | `spec/04-lessons-and-typing-engine-5.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `17d1ebe5eaa5c1b7…`; replaces spec 04-4: key guide tokenizer (§6.4), live speed (§9.1/§13.3) |
| 32 | `spec/06-games-part1-2.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `da464ad5fde82ab8…`; replaces spec 06p1-1: Chameleon win wait (§3.4) |
| 33 | `spec/06-games-part2-3.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `a03f59f5cb38ed3c…`; replaces spec 06p2-2: no-sync multiplier, immediate iceberg spawn, Creature Lab gauge and end sequence |
| 34 | `spec/07-audio-video-rendering-2.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `6a958ada6a07e16b…`; replaces spec 07-1: partial movie palettes (§3.2), dialog boards use their own colour table (§4.3) |
| 35 | `spec/04-lessons-and-typing-engine-6.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `1839979ff4ff929e…`; replaces spec 04-5: F19 word filter accepts all words (§5.3) |
| 36 | `spec/05-users-settings-progress-5.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `ae06c6e95033457c…`; replaces spec 05-4: custom folder case, designer labels 1174/1176, wizard text/LD5/LD6, ergonomics help text |
| 37 | `spec/06-games-part1-3.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `b89bec9fbaaf47d8…`; replaces spec 06p1-2: Road Race pause pace car |
| 38 | `spec/06-games-part2-4.md` | 2026-12-16 | dirty-side session 438b6248 | sha256 `42882b31fcd3f668…`; replaces spec 06p2-3: altitude and crash details, Creature Lab swirls hidden |
| 39 | `spec/03-ui-framework-and-scripts-5.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `89bf9b7e1d5a46b5…`; replaces spec 03-4: Progress disabled on designer/VCR/practice, hover refresh, Yes/No initial focus, disclaimer dialog units |
| 40 | `spec/04-lessons-and-typing-engine-7.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `7aed9e8aa807103e…`; replaces spec 04-6: text ends on a whole word, recent-list/History, L15 |
| 41 | `spec/05-users-settings-progress-6.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `f9ed26db1e2ff17f…`; replaces spec 05-5: savedQuizSub carry-over, ergonomics stored ratings, L15, designer ASK box, title edit hover |
| 42 | `spec/06-games-part2-5.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `bf70ba78f283d23f…`; replaces spec 06p2-4: Penguin end timing, FOA instruments/strip/descent clock |
| 43 | `spec/08-hub-screens-3.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `c88f0ffe680c8c95…`; replaces spec 08-2: History enable rule |
| 44 | `spec/03-ui-framework-and-scripts-6.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `04c3b6fbc3d3caaa…`; replaces spec 03-5: Yes/No layout, box focus rules, focus not returned after a modal box |
| 45 | `spec/04-lessons-and-typing-engine-8.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `2bd742c9a4425fac…`; replaces spec 04-7: course position at logout, key analysis only on outcome 6, game char count/time, END LESSON records nothing |
| 46 | `spec/05-users-settings-progress-7.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `74dde94f4cf4c296…`; replaces spec 05-6: gameDrift, logout save, L15 on load, Other Text, Over Time, ergonomics help |
| 47 | `spec/06-games-part1-4.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `52d042aeda149570…`; replaces spec 06p1-3: game result char/time rules, caret under boxes |
| 48 | `spec/06-games-part2-6.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `de84b307bb9c2a28…`; replaces spec 06p2-5: Penguin end box timing and dive, speed rule, FOA rhythm example |
| 49 | `spec/08-hub-screens-4.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `cfd435976e44fbd0…`; replaces spec 08-3: Start Lesson focus paths, pause box focus |
| 50 | `spec/03-ui-framework-and-scripts-7.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `298b7fa365c5b6d4…`; replaces spec 03-6: sub-menu over BACKGROUND/SMACKER hit-test |
| 51 | `spec/04-lessons-and-typing-engine-9.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `372518a1e0652d7a…`; replaces spec 04-8: Check-Out timestamps, caret on focus, dictation and hidden-text hands, clock start on any char |
| 52 | `spec/05-users-settings-progress-8.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `7cf84335309316e2…`; replaces spec 05-7: user state after registration, Check-Out course, Other Text pointer, Over Time 0 label |
| 53 | `spec/06-games-part1-5.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `a953b760a71863e0…`; replaces spec 06p1-4: forced 10-key switch keeps the course, next item spawns at once |
| 54 | `spec/08-hub-screens-5.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `f640c2a12274dac0…`; replaces spec 08-4: Start focus rule, tour rows take focus, user state |
| 55 | `spec/03-ui-framework-and-scripts-8.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `b291d7db4378a63f…`; replaces spec 03-7: sub-menu closing and hover hand-over rewritten |
| 56 | `spec/04-lessons-and-typing-engine-10.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `3a7a8eefee14e990…`; replaces spec 04-9: W at the separator keystroke, hands at rest on every Start |
| 57 | `spec/05-users-settings-progress-9.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `df1c4729517dbb23…`; replaces spec 05-8: ergonomics partial repaint and focus, settings help/focus at open, USE DEFAULTS frame |
| 58 | `spec/06-games-part1-6.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `16aa7aaa87b5d026…`; replaces spec 06p1-5: Check-Out step 5 W at the separator |
| 59 | `spec/99-open-questions-1.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `98b762ad1818417f…`; replaces spec 99: A24 ergonomics partial-repaint leftover listed as an optional quirk |
| 60 | `spec/03-ui-framework-and-scripts-9.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `fe31198e013e7c1f…`; replaces spec 03-8: Space on a focused button, hit test on frame 0 |
| 61 | `spec/04-lessons-and-typing-engine-11.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `5ff1508c58a44a86…`; replaces spec 04-10: recent-list item bytes, DRILL time, game course advance, placement sections, hidden text, end hands |
| 62 | `spec/05-users-settings-progress-10.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `8a536e78e9f1cc51…`; replaces spec 05-9: placementPending save order, recent-list fields |
| 63 | `spec/06-games-part1-7.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `d9bb855a23c1c04e…`; replaces spec 06p1-6: course advance per game type |
| 64 | `spec/08-hub-screens-6.md` | 2026-12-17 | dirty-side session 438b6248 | sha256 `7b20511b6b8c0f23…`; replaces spec 08-5: shared slot table, next-button rule, speed-test chooser, end panels |

## Design decisions

| Date | Decision | Based on |
| --- | --- | --- |
| 2026-12-15 | Engine in Qt 6 and C++20; courseware is loaded at run time from the user's own install, never shipped | Project setup, no specification |
| 2026-12-15 | Spec set accepted. Behaviour-level pseudocode in `04` and `05` (written by the dirty side) is used as an algorithm description; no code, disassembly or asset data found by scan | Specs 04, 05 |
| 2026-12-15 | Test round 1 (`qe-verify` on the original install, run by the dirty side): the container layer matched the catalog everywhere. FLC decoding changed to ignore a raw-copy chunk's size field and to clip odd-width delta overruns | Spec 01-1 §5, test round 1 log |
| 2026-12-15 | Rendering: one 32-bit compositor; sprites keep the original's palette rules (nearest-colour conversion, key = first stored pixel) as precomputed ARGB | Spec 07 §4.2, §4.3 |
| 2026-12-15 | Test round 2 (`qe-verify`): all 34 scripts parse with nothing left over, all 467 sounds incl. MP3-in-WAVE decode, loose files decode. BUTTON arguments are taken by position as the original does | Spec 03-1 §5.3, test round 2 log |
| 2026-12-15 | Audio: miniaudio (public domain) for decoding and mixing; clips are decoded to PCM, music decoded whole; lengths come from the decoded data, never from WAVE headers | Spec 07 §1.1, test round 2 |
| 2026-12-16 | Smacker (SMK2/SMK4) decoding is written in this project from the publicly documented format (container header, Huffman trees with cache, block types, palette and audio coding); no other decoder's source was copied. The dirty side checks the output against an independent decoder on the real movies and reports in words | Spec 07 §3.2, 99 §C; public format description |
| 2026-12-16 | AVI (Indeo 3 + IMA ADPCM) playback is delegated to Qt Multimedia's FFmpeg backend when it is installed (optional build dependency); without it the video viewer and the ergonomics videos are unavailable, as spec 99 §C allows | Spec 99 §C |
| 2026-12-16 | Certificates and progress prints are exported as PDF instead of printed | Spec 05 §7.6, 99 §C |
| 2026-12-16 | Dialogs stack (a Mavis-says box over the registration wizard keeps the wizard visible); control-panel buttons keep their focus frame after the pointer leaves; bitmap sprites are converted again when the screen palette changes | Round 3 report (G4, G5, G6, W1) |
