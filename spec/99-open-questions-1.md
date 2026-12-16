# 99 — Open Questions and Implementation Decisions

Collected from all specs. Section A lists behaviours of the original that look like bugs or dead
features; the clean team (with the project owner) should decide per item whether to **replicate**
or **fix**. Section B lists facts that are still unknown. Section C lists external dependencies.

## A. Decisions: replicate original quirks or fix?

| # | Original behaviour | Where | Suggested default |
|---|---|---|---|
| A1 | Screen-script `VOICEOVER` lines never play: the original only accepts a voice-over whose name exists as a loose file, and none exist. Two of the four named clips exist in `Sound.res` (`Ingaw01`, `Inprw01`); `Inldw01`, `Invcrw01` exist nowhere. | `03 §5.3`, `07 §2.7` | replicate (silent); optional setting to play the two that exist |
| A2 | `TrySpeedTest` in the game menu does nothing (the main menu uses `mvSpeedTst.fsc` instead). | `03 §7.1` | fix (navigate to `mvSpeedTst.fsc`) — low risk |
| A3 | `SystemPrefs` action defined with no handler. | `03 §7.1` | ignore |
| A4 | Speed-test text length overflows a 16-bit value, so the built-in speed test is always a single paragraph (one length-weighted random pick from the age group's collection). | `04 §13.3` | replicate (this is what users experienced) |
| A5 | Lesson rating "strictness" is never changed from 0, so ratings are effectively 2 or 0 only. | `04 §9.3` | replicate |
| A6 | `MUSICBKG.vcf` parser keeps a trailing CR in file names; unclear whether the original then failed to open the music file. | `07 §1.8` | trim (fix) |
| A7 | Penguin Crossing: running out of time plays the *win* movie. | `06p2 §3.9` | replicate |
| A8 | Check-Out Time's end sequence references an object the game never creates (possible crash path in the original). | `06p1 §4.3` | fix (skip the missing object) |
| A9 | Key-analysis quirks: "doubled" mistakes are added to the "dropped" counter; Doubled/Overlap/Recovery counters never increment; row-accuracy threshold uses the finger accuracy. | `04 §10.3` | replicate (affects reports only) |
| A10 | Original game loops ran unthrottled (machine-dependent speed for per-update steppers). | `06p1 §1.1` | fixed 60 Hz update |
| A11 | `pgFail.flc` vs lighter `Pgfailnw.FLC` chosen by CPU type. | `06p2` | always `pgFail.flc` |
| A12 | Full-screen mode switched the display to 640×480×16 bpp. | `03 §4`, `07 §4.1` | modern borderless/fullscreen scaling instead |
| A13 | Password dialogs exist in the exe but are unused; users have no passwords. | `05 §9` | replicate (no passwords) |
| A14 | Online registration / AOL / browser helper leftovers. | `05 §10` | drop; `LaunchBrowser` may open the vendor URL or do nothing |
| A15 | Debug auto-typer (`[Undocumented] ForceEndEnable`). | `06p1 §1.5` | omit or keep as dev option |
| A16 | Summary/certificate "hours trained" shows twice the real time. | `05 §7.3`, `05 §7.7` | decide: replicate or show true time |
| A17 | Recent-lesson list gets a duplicate entry after "time expired" / "too many errors". | `04 §9.2` | fix (drop duplicate) |
| A18 | A 10-key Road Race started from the Game Hall gets word text instead of numbers. | `06p1 §2.3`, `04 §16.4` | decide |
| A19 | Practice "Your Own" category never appears (the on-disk `main.lst` that lists it is never read); imported files are copied to `Practice/<group>/Custom/`. | `04 §13`, `01 §1` | decide: replicate, or list imported files under "Your Own" |
| A20 | `VCRAVI.vcf` parser drops a line if `//` appears anywhere later in the file. | `07 §3.4` | fix (only treat lines starting with `//` as comments) |
| A21 | The custom-lesson wizard requests voice id 3375, which does not exist (silent). | `07 §1.3` | replicate (silent) |
| A22 | Lesson rating strictness / per-user full-screen field are stored but never used from the UI. | `04 §9.3`, `05 §5.4` | replicate |
| A24 | Ergonomics page change repaints only some areas, leaving a white strip from the previous page's panel around the question statics. | `05 §8` ("Partial repaint") | optional: full repaint is acceptable (cosmetic artefact) |

## B. Unknown facts (not resolved from code/data)

- **Users/records**: meanings of a few remaining settings fields/flags and CLesson string #15 (`05 §11`, `04 §16`).
- **Lessons**: see `04 §15` for remaining minor items (e.g. typed-row position in the single-line window is inferred).
- **Audio**: present but never played: `Sound.res` 3329, 3572–3576, 3603, 3773, 3774 (`07 §1.3`);
  MUSICBKG trailing-CR behaviour (A6).
- **Fonts**: which face real Windows 95/98/NT chose for font slots 0/1/6 (requested face name "Courier New Bold",
  which is not a family name, with a variable-pitch request) — specs assume a bold fixed-pitch face
  (`03 §1`, `07 §4.5`, `04 §6.2`); verify on a real Windows 9x install.
- **Games**: pace-car frame semantics and its two sounds (inferred from art) (`06p1 §8`).
- **Assets never referenced**: `mavis.res` 3110, 3115, 3120, 3180, 11003, 11502, 11579; `fly.res` 3262
  (probably a misplaced game-intro voice), `fly.res` 2753 (duplicate of 2752); Lesson.res 9009–9016,
  9012, 9042, 9180–9216 builders have no callers (`04 §1`).

A runtime verification pass of the original (under Wine) has confirmed many layout/timing facts and
settled list colours, Mavis-panel text colour and chart look; facts verified this way are tagged
**[confirmed at runtime]**. Two passes covered start-up, registration, login, classroom, lessons, placement,
practice, speed test, progress tabs, settings, Lesson Designer, Keys & Fingers, the VCR screen, all eight
games (fail/abort paths), 10-key mode and credits. Not yet observed at runtime: printing/certificates,
import/export file dialogs, dictation/transcription lessons, game win endings, full Penguin/Creature Lab
rounds, AVI playback and all audio (no audio device / codec under the test setup). Possible Wine artefacts are flagged where
they occur (text clipping a few pixels early, font substitution).

## C. External technology the engine needs

| Need | Original | Notes |
|---|---|---|
| Smacker v2 video + audio | Smacker SDK | open decoders exist (e.g. libavcodec) |
| Autodesk FLC | custom | simple; see `01` §5, `06p2` §1 |
| AVI Indeo 3 video + IMA ADPCM audio | Video for Windows / MCI | Indeo 3 decoder required (libavcodec has one); otherwise the video viewer is unavailable |
| MP3 inside RIFF WAVE | Miles Sound System + MP3 ASI | any MP3 decoder after skipping the RIFF header |
| IMA ADPCM, PCM WAV | Miles | standard |
| Fonts: Courier New, Times New Roman, Arial | Windows | metric-compatible substitutes (e.g. Liberation fonts) are acceptable; text layout widths matter in the typing window |
| Printing (certificates, reports) | Windows GDI printing | may be replaced by PDF/image export |
| PE resource parsing of `Mavis10.exe` | — | STRINGTABLE, DIALOG templates, cursor (`02` §6) |
