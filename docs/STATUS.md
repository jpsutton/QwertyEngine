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

## Not implemented yet

Check `git log` and the feature registry (`src/core/features/Features.cpp`) for the
current state. At the time of writing these are missing: Smacker/AVI movies
(transitions and the game arrival movies are skipped), settings sheet, progress
window and certificates (the Print Certificate buttons only re-show the panel),
ergonomics, lesson designer and its dialogs, history and custom-lesson dialogs (the
Speed Test "Custom" button re-shows the entry panel), video viewer, credits.

Known simplifications: Practice import does not write its copy into the install's
`Practice\<age>\Custom` folder (the copies are never listed again); the Penguin
ambient water sound is re-triggered by a timer instead of looped; the Far Off
Adventures arrival movie is replaced by a short wait.
