# 02 — Resource Catalog

Where the original content lives and what each container is for. Feature specs give exact ids per
use; this document is the map. A machine-readable list of every object (metadata only: container,
index, name, id, type, compression, size, image/sound/FLC dimensions) is in
`02-resource-catalog.tsv` (3061 rows). The engine can use it to validate the user's files.

Tags: **[confirmed]**, **[inferred]**, **[unknown]**.

---

## 1. Containers

Open order (matters for "any container" lookups): `mavis.res, ctrl.res, lesson.res, sound.res,
anim.res, practice.res, chaml.res, grocery.res, sub.res, fly.res, penguin.res, race.res, space.res,
scripts.res, creatLab.res` **[confirmed]** (see `03-…` §1).

| Container | Objects | Types | Addressing | Role |
|---|---|---|---|---|
| `mavis.res` | 435 | bitmaps | ids 109–63656 | screen backgrounds, dialog boards, game backgrounds, glyph fonts, digits, wizard/ergonomics/certificate art |
| `Ctrl.res` | 311 | bitmaps | ids 1–63755 (+3 names) | buttons and hotspots (4-frame strips), rollover popup labels, menu bar items, list-box/scrollbar parts, dialog buttons |
| `Lesson.res` | 528 | data | ids 6000–9301 | lesson records, word lists, dictionaries, texts, messages — `04-…` §1 |
| `Sound.res` | 408 | WAV | ids 3258–3774 and 66 names | Mavis voice (intros, feedback, tips, click-on-Mavis), shell sounds — `07-…` |
| `anim.res` | 124 | FLC | ids 2354–2508 | sprites for Chameleon, Check-Out Time, Road Race, Space Junk, Shark Attack; lesson-screen pie (2492/2493); guide hands (2504–2508) — `06-games-part1.md`, `04-…` |
| `Practice.res` | 438 | data | names `<group>-<NAME>` | Practice-area category lists and passages per age group — `04-…` §13 |
| `Chaml.res` | 2 | WAV | names `BUGZAP`, `BUGJMP` | Chameleon Picnic effects |
| `Grocery.res` | 3 | WAV | names `FOODSCAN`, `FOODSPLT`, `PAPERBAG` | Check-Out Time effects |
| `race.res` | 3 | WAV | ids 3368–3370 | Road Race effects |
| `Space.res` | 5 | WAV | ids 3284–3372 | Space Junk effects |
| `sub.res` | 5 | WAV | ids 3558–3562 | Shark Attack effects |
| `fly.res` | 248 | FLC + WAV | ids 2600–4411 | Far Off Adventures sprites and sounds — `06-games-part2.md` |
| `penguin.res` | 208 | FLC + WAV | ids 2032–2398, names `PGP*` | Penguin Crossing sprites and sounds — `06-games-part2.md` |
| `CreatLab.res` | 309 | FLC + WAV | ids 1050–4326 | Creature Lab sprites and sounds — `06-games-part2.md` |
| `Scripts.res` | 34 | data | names `MV…` | screen scripts — `03-…` §5 |

Ids are scoped **per container**: the same (type, id) can exist in two containers with different
content (e.g. sound ids 3300/3600 exist in both `Sound.res` and `CreatLab.res`). Every lookup in the
feature specs therefore names its container; "any container" lookups (open-order search) are only used
where the specs say so (`03-…` §3). Bitmap ids do not collide between `mavis.res` and `Ctrl.res`.

## 2. `mavis.res` id map (bitmaps) **[inferred from usage unless noted]**

| Ids | Content |
|---|---|
| 109, 114, 124, 130, 12509 | registration wizard page boards (`05 §5.3`) **[confirmed]** |
| 500–508 | report / certificate backgrounds (`05-…` §7.7) |
| 2489–2491 | lesson-screen / keys-and-fingers keyboard strip: standard / natural / 10-key **[confirmed]** |
| 2494–2503, 2642 | digit glyphs 0–9 and colon for timers/gauges **[confirmed]** |
| 2509–2532 | palette carriers for the video viewer: bitmap 2508+N supplies the screen palette while `BODYnn.AVI` N plays (`07-…` §3.4) **[confirmed]** |
| 2533–2627 | handwritten glyph font for the classroom whiteboard, id = 2533 + (ASCII − 32) **[confirmed]** (`08-…`) |
| 2628–2633 | whiteboard pieces: level words, "Keys"/"Words" labels, board **[confirmed]** |
| 2634–2638 | credits background, frame, logo, captions **[confirmed]** (`07-…` §5) |
| 3001–3024 | dialog boards (Mavis dialogs, quit 3010, history 3011, placement prompt 3012, custom-lesson dialogs 3013–3021, about 3023) |
| 3101–3104 | Road Race backgrounds (grass/desert/snow) + overlay **[confirmed]** |
| 3110, 3115, 3120 | 640x480 scenes (desk, space, undersea) not referenced by the program — unused **[inferred]** |
| 3130–3132 | Chameleon Picnic backgrounds **[confirmed]** |
| 3147–3153, 3155 | Check-Out Time 3148, Space Junk 3149, Shark Attack 3152 (+3147 overlay), Penguin 3153, Creature Lab 3155 backgrounds **[confirmed]** |
| 3160 | menu bar strip **[confirmed]** |
| 3161, 3250–3252, 11010 | Keys & Fingers backgrounds (3161 / 11010 by mode) and overlays **[confirmed]** |
| 3154 | lesson-screen Mavis panel **[confirmed]** |
| 3164 | Far Off Adventures background |
| 3170–3174 | progress window boards (`05 §7.2a`) **[confirmed]** |
| 3178, 3179 | Key Proficiency keyboard pictures (`05 §7.5`) **[confirmed]** |
| 3180 | unused **[inferred]** |
| 3200 | 21x23 glyph sheet, 16x6 cells, ASCII 32–127 (game placards) **[confirmed]** |
| 11000–11005 | screen backgrounds: lesson designer 11000, lesson screen 11001, VCR 11002, practice 11004, media center 11005; 11003 unused |
| 11011–11021 | Practice-area category boards (418x285), referenced by the id column of `main.lst` **[confirmed]** |
| 11022–11026 | classroom, game hall, login, user manager backgrounds; 11026 speed-test area panel **[confirmed]** |
| 11500, 11501, 11503 | settings sheet boards (`05 §5.4`); 11502 unused **[confirmed]** |
| 11504, 11505 | undelete dialog, back-to-designer prompt boards |
| 11506, 12587 | ergonomics boards (`05 §8`) |
| 11507–11542 | ergonomics body-part overlays (yellow/green/red variants, `05 §8`) |
| 11543–11578 | ergonomics answer pictures (`05 §8`); 11579 unreferenced **[inferred]** |
| 12032–12126 | 11x19 glyph font, id = 12000 + ASCII code, used for the video viewer's title display **[confirmed]** |
| 12159 | title bar **[confirmed]** |
| 12588–12604 | ergonomics / certificate art |
| 13100–13115 | help / "Mavis says" boards (411x266 etc.), referenced by `HELP`/`MAVSAYSBKG` script lines **[confirmed]** |
| 63651–63656 | registration wizard pictures |

## 3. `Ctrl.res` (bitmaps) **[confirmed format; roles per `03-…` §8]**

- Most images are **vertical strips of 4 equal frames** (normal, hover, pressed, disabled).
- Ids referenced by screen scripts: hotspots (e.g. 1151, 1152, 12015, 12016, 1218–1225, 12011),
  popup labels (1290–1301, 12153–12157, 12175), menu items (12017–12030, 12158, 12161, 1153, 1001,
  1277, 9, 1033, 1359–1362), control-panel buttons (12000–12014, 12031, 12140–12150, 12162–12174,
  1019, 1020, 1161–1165, 1178, 12129, 12511, 12164–12166, 2202).
- Scrollbar / list-box parts: 20–23, 400–405, 12145–12148, and list-box frame bitmaps named by list
  control id (1175, 1293, 2051, 2076, 2217, 12143, 12147, 63755, 1192, 1095).
- Dialog buttons: 1 (OK), 2 (Cancel), 6 (Yes), 7 (No), and others named by control id.
- 3 named entries (`IDC_ST_ENDTEST`, two truncated `IDC_AUDIO_GAMESM_…`) are not looked up by name
  in the original.

## 4. `Sound.res`

Named clips (66) are voice tips and greetings looked up by name (e.g. rollover tips such as
`Roghw01`, Game Hall greetings `GameHall01/02`, click-on-Mavis clips). Id-addressed clips
(3258–3774) are lesson intros, feedback, game intros, and dialog voices. Catalogue and naming rules:
`07-…`; per-feature ids: `03-…` §7.3/§11.2, `04-…` §9.6, `06-…`.

## 5. Loose files

| File(s) | Used by |
|---|---|
| `Content/logo.smk`, `entry.smk`, `toclass.smk` | start-up / classroom transitions (`03-…` §1.1) |
| `Content/grocrwrd.smk`, `grocfail.smk`, `subrward.smk`, `subfail.smk` | Check-Out Time / Shark Attack end movies |
| `Content/Elot.smk`, `Nshd.smk`, `Shgl.smk` | Far Off Adventures destination movies |
| `Content/REWARD.FLC` (640x144), `SPACRWRD.FLC` (382x355), `SPACFAIL.FLC` (360x356), `rfgrass/rfdesert/rfsnow.flc` (640x480) | part-1 game end animations |
| `Content/pgFail.flc`, `Pgfailnw.FLC`, `pgsucd.flc`, `pg_twmv.flc` | Penguin Crossing |
| `Content/DNAfail.flc`, `DNASUCD.FLC`, `*-all.flc` (10) | Creature Lab |
| `Content/Blnc.flc` | Far Off Adventures launch |
| `Content/credname.BMP` | credits scroller |
| `Content/Music/*.wav` | menu background music (list in `MUSICBKG.vcf`) and game themes/stingers |
| `AVIs/BODY01–24.AVI` (disc) | Media Center video viewer (`VCRAVI.vcf`) |

## 6. Resources inside `Mavis10.exe` (PE resources) **[confirmed]**

The engine may parse these from the user's exe (standard PE resource directory):

| PE type | Ids | Use |
|---|---|---|
| RT_STRING (6) | 735 strings (ids up to 63xxx) | UI labels, help texts, messages, file names. Referenced as "STRINGTABLE n" / "STR n" throughout the specs. |
| RT_DIALOG (5) | 35 templates (107–211, 11518, 12509, …) | settings sheet, wizards, progress tabs, misc dialogs — `05-…` §9 |
| 240 (RT_DLGINIT) | 113, 116 | initial combo/list data for dialogs 113/116 (progress tabs) |
| RT_MENU / RT_ACCELERATOR / RT_BITMAP | 36 | MFC frame leftovers; not used by the visible UI **[inferred]** |
| RT_GROUP_CURSOR / RT_CURSOR | 30883 / 5 | custom pointing-hand cursor, used by the ergonomics checklist (`07 §4.6`) **[confirmed]** |
| RT_GROUP_ICON / RT_ICON | 37 / 1–4 | application icon |
| RT_VERSION | 1 | version info |

STRINGTABLE decoding: block id B holds strings 16·(B−1) … 16·(B−1)+15, each as u16 length + UTF-16LE
characters (standard Windows format).

A few hard-coded English strings live in the exe's data section rather than the STRINGTABLE. The
feature specs identify each one as "the NUL-terminated ASCII string in `Mavis10.exe` beginning with …".
Build identity of the analysed exe: **`Mavis10.exe`, 1,441,792 bytes, SHA-256
`b7052c1e4cc469e116ab225f983b575265b2ff273d9ffebbb167977dfcb58f83`**. If the user's exe differs, the engine
should still search by prefix and fall back to neutral replacement text when not found.
