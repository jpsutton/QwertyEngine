# Implementation status

Working notes for whoever continues the implementation. Everything is built from
the specifications in `spec/`; see `docs/clean-room.md` and `PROVENANCE.md`.

## Layout

- `src/core/res`: container layer (TRC reader, LZH, DIB, FLC, WAV header, PE
  resources, INI). Verified against the original data by the dirty side
  (`qe-verify`, rounds 1 and 2).
- `src/core/gfx`: palette rules, sprites, the 640x480 stage, `AnimSprite` (FLC sprite in
  remap mode).
- `src/core/audio`: miniaudio-based mixer (one voice, one music, ten effects) and
  WAV/ADPCM/MP3-in-WAV decoding.
- `src/core/shell`: the application shell (spec 03): script parser, screens,
  hotspots, menus, popups/tips, help, dialogs (`Dialog.*`), controls (`Controls.*`),
  `Feature` base class, `Features.h` registry.
- `src/core/users`: MFC archive format, user records, user store.
- `src/core/lessons`: curriculum records, text generators, scoring, key analysis,
  course progression, item builder, typing session, evaluation.
- `src/core/session`: the signed-in user and run state.
- `src/core/features`: hub features (login, user manager, classroom, media center,
  game hall, quit dialog), registration wizard, lesson screen (`LapTop`), lesson
  runner (typing window, hands, meters), typing window and key guide.
- `src/core/games`: game framework (`Game.*`: `GameObj`, `SingleLineWindow`,
  `GameBase`) and the games.
- `src/core/res/IsoImage.*`, `GameImport.*`: ISO 9660 reader (Joliet, Rock Ridge, raw 2352-byte sectors) and the
  import of the needed game files from a disc image. Tested on synthetic images only (`tests/tst_iso.cpp`); the
  dirty side has not run it on the real disc image yet.
- `src/app`: the Qt Widgets window (`StageView`), the first-run window (`FirstRunWindow`) and `main.cpp`.
- `src/tools/qe_verify.cpp`: checks an install against `spec/02-resource-catalog.tsv`.

## Tests

`ctest` runs unit tests on synthetic data only (no original assets exist in this
repository). The dirty side runs real-data checks and reports in words.

## Not implemented / simplified

Everything in the specification has an implementation. Known gaps and simplifications:

- AVI playback (video viewer, ergonomics videos) needs Qt Multimedia with an FFmpeg
  backend at build time; the CI packages do not bundle it yet, so those videos are
  unavailable there (`QWERTYENGINE_AVI`).
- Print Certificate / Print on the progress tabs write a PDF.
- Practice import does not write its copy into the install's `Practice\<age>\Custom` folder.
- The Penguin ambient water sound is re-triggered by a timer instead of looped.
- `LaunchBrowser` does nothing.
- The Undelete dialog selects one lesson at a time (the original's list is multi-select).
- Open items from the dirty-side reports: see the latest `docs/roundN-report.md` (rounds 3 to 9b are stored);
  what remains there are look differences that depend on the test environment (Wine, font substitutes) and pointer
  warps (`Other Text...` puts the pointer back on its button in the original).

## Outstanding items (paused after the round-12 spec batch)

The implementation follows every specification file stored in `spec/` up to the round-12 batch (`03-9`, `04-11`,
`05-10`, `06p1-7`, `08-6`, PROVENANCE rows 1 to 64). Test round 10 (against staging head `dc1b39d`) was started by the
dirty side and paused before its report was sent. Nothing below is a confirmed bug; these are the unverified or
known-imperfect areas to pick up when testing resumes:

- **Round 10 report not received.** It was to re-test all round-9b items, compare saved `.rec` bytes with the original
  after the same lesson sequence (recent-list fields, placement save order), the Repeat Audio / Start Over slot table,
  the speed-test chooser, transparent-pixel clicks, course advance after games, and run an end-to-end sweep.
- **Enter on a focused push button.** Space presses the focused button (spec 03 §8.5). Enter on a focused push button is
  not implemented (only Enter on Start of the lesson screen works); the original's behaviour was to be checked in round 10.
- **Dictation Start Over hands** (hands pose for the first character even in hidden-text lessons): implemented from the
  spec, not yet verified against the original.
- **1-2 px offsets** in a few places: login thumb, Practice and wizard list rows, Summary labels.
- **Check-Out Time** result speed (KPM) may still differ slightly; the separator-keystroke stamp should have fixed it.
- **Pointer and hover details** (cursor shapes, hover refresh after window changes).
- **Test coverage.** Round-12 behaviours (recent-list entry values, placement save order and section timing, the slot
  table, Space activation, chooser layout) have no automated regression tests; only manual testing against the original
  by the dirty side covers them.

## Test rounds

The dirty side tested every round against the original under Wine and reported in words; each round's findings were
fixed and the specification updates stored in `spec/` (see `PROVENANCE.md` for the list of files and hashes).
`docs/round3-report.md` to `docs/round9b-report.md` keep the reports of the later rounds.
