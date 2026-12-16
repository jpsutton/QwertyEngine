# 00 — Overview

## Purpose of this spec set

These documents describe, in implementation-neutral terms, how *Mavis Beacon Teaches Typing 10*
(Windows 95/98/NT, 1999) behaves and how its data files are laid out, so that a new engine can load the
user's **original game files** and recreate the experience on modern platforms. The specs contain no
original code and no bulk copyrighted content; content (text, images, sounds, movies) is always
referenced by its location in the original files, which the engine reads at runtime.

Confidence tags used throughout: **[confirmed]**, **[inferred]**, **[unknown]** (some files abbreviate
them [C]/[I]/[U]); **[confirmed at runtime]** = also observed in the running original. Cross-references use `NN §x` (file number + section); `06p1` = `06-games-part1.md`,
`06p2` = `06-games-part2.md`. "STR n" / "STRINGTABLE n" = string n of the exe's string table (`02 §6`).

## Document map

| File | Contents |
|---|---|
| `00-overview.md` | this file: architecture, feature map, conventions |
| `01-containers-and-formats.md` | `.res` container format, compression, bitmap/sound/animation/text formats, INI |
| `02-resource-catalog.md` (+ `.tsv`) | what lives in each container, id ranges, naming conventions, exe resources; machine-readable object list |
| `03-ui-framework-and-scripts.md` | application shell, startup, screen-script language, widgets, menus, navigation |
| `04-lessons-and-typing-engine.md` | curriculum, lesson data, typing windows, scoring (WPM/accuracy), practice & speed test |
| `05-users-settings-progress.md` | users/login, saved-data formats, settings, progress reports, custom lesson designer, ergonomics |
| `06-games-part1.md` | Game Hall + Chameleon Picnic, Check-out Time, Road Race, Space Junk, Shark Attack |
| `06-games-part2.md` | Penguin Crossing, Far Off Adventures (flying machine), Creature Lab, FLC sprite usage, anim.res map |
| `07-audio-video-rendering.md` | sound/music/voice, movies (Smacker, FLC, AVI), palette & rendering, fonts, credits |
| `08-hub-screens.md` | classroom, media center, keys & fingers, lesson-screen chrome, login visuals |
| `99-open-questions.md` | unresolved items |

## Original architecture (behavioural summary)

- **Single-window application, 640x480, 8-bit palettized graphics** **[confirmed]** (all full-screen art
  and Smacker movies are 640x480 pal8). A modern engine should render to a 640x480 logical canvas
  (32-bit internally is fine) and scale to the window/display.
- **Data-driven screens.** Every navigable screen is described by a small text "screen script" stored in
  `Scripts.res` (e.g. `mvClsRm.fsc` → object `MVCLSRM`). A script places a background bitmap, hotspot
  buttons with rollover labels and voice tips, a menu bar, and names a built-in *feature module*
  (`EXTENSION` / `FEATURE`) that supplies the screen's interactive logic (lesson engine, a game, the
  login dialog, …). Buttons either navigate to another script or invoke a named built-in action.
  Full details: `03-ui-framework-and-scripts.md`.
- **Assets in TRC containers** (`*.res`): bitmaps (DIB), data (text or embedded FLC animations), sounds
  (WAV). Looked up by (type, numeric id) or (type, name). Loose files: Smacker movies and FLC
  animations in `Content/`, MP3-in-WAV music in `Content/Music/`, AVI ergonomics videos on disc.
- **Text from the executable.** Most UI and help text lives in the STRINGTABLE of `Mavis10.exe`; several
  settings/wizard dialogs are standard Windows DIALOG resources in the exe. The engine should read
  these from the user's copy of the exe (PE resource parsing) — see `02-resource-catalog.md`.
- **Per-user persistent data** in `MavUser/` (MFC-archive-style binary files). See `05-…`.

## Top-level flow (from the screen scripts) **[confirmed]**

```
logo.smk ──► entry.smk (title) ──► Login ──(enter classroom)──► toclass.smk ──► Classroom (hub)
                                    │                                            │
                                    ├─ User Manager                              ├─ Lesson Area (laptop) ── lessons, custom lessons, history
                                    └─ Exit → Credits                            ├─ Game Hall ── 8 games
                                                                                 ├─ Media Center ── Practice Area, Video Viewer (VCR),
                                                                                 │                  Custom Lesson Designer, Ergonomics checklist, web site
                                                                                 ├─ Mavis (click: speaks), Whiteboard (progress)
                                                                                 └─ menu bar: Go To / Progress / Settings / Help / Pause / Exit
```

Games in the Game Hall (on-screen popup labels): Creature Lab, Far Off Adventures (internally "Flying Machine"),
Check-out Time (grocery, 10-key), Road Race, Chameleon Picnic, Space Junk, Shark Attack (submarine), Penguin Crossing.

## Conventions for the clean implementation

- Treat all asset file names case-insensitively (the disc mixes case: `Grocery.res`, `GRTHEME.WAV`, `logo.smk`).
- Colour key for sprites/buttons and palette rules: see `07-…`.
- Coordinates in scripts and specs are in the 640x480 logical space, origin top-left.
- Where the original relied on Windows facilities (MCI, DirectDraw, Miles Sound System, Smacker SDK,
  Indeo codec, printing, registry), the specs describe the observable behaviour; any modern library
  achieving it is acceptable.
