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
- `src/app`: the Qt Widgets window (`StageView`) and `main.cpp`.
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
- Open items from the dirty-side reports: transparency classes of shell sprites (G2), scroll
  bar position and focus look, rollover details (see `docs/round3-report.md`).
