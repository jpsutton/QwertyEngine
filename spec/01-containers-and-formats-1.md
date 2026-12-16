# 01 — Containers and File Formats

This document describes the on-disk formats the engine must read. All multi-byte integers are
**little-endian** unless stated otherwise. Confidence tags: **[confirmed]** = verified against every
file on the disc with a working reader; **[inferred]** = deduced, not exhaustively verified;
**[unknown]** = open.

---

## 1. Installed/disc layout (what the engine needs)

Relative to the game's `Run/` directory **[confirmed]**:

| Path | Kind | Notes |
|---|---|---|
| `*.res` (15 files) | TRC resource containers | see §2. `anim.res, Chaml.res, CreatLab.res, Ctrl.res, fly.res, Grocery.res, Lesson.res, mavis.res, penguin.res, Practice.res, race.res, Scripts.res, Sound.res, Space.res, sub.res` (exact case as shown) |
| `mavis10.ini` | INI text | see §7 |
| `MUSICBKG.vcf` | text list | background-music menu, §6.2 |
| `VCRAVI.vcf` | text list | Media Center video list, §6.3 |
| `Practice/<group>/main.lst` | text list | on-disk variants of the `*-MAIN` objects in `Practice.res` (with an extra `"Your Own"`/`custom` line). **Never read by the original**; the practice area uses `Practice.res` (`04 §13.1`). Imported practice files are copied to `Practice/<group>/Custom/`. Format §6.1 |
| `MavUser/` | user data dir | user records, custom lessons (`Custom/*.mcq`, `*.mct`). Formats in `05-users-settings-progress.md` |
| `Content/*.flc` | Autodesk FLC animations | standard FLC (see §5); sizes vary (320x221 up to 640x480) — see `02-resource-catalog.md` §5 |
| `Content/*.smk` | Smacker v2 (`SMK2`) movies | standard Smacker, pal8 with audio; 640x480 except `subrward.smk`/`subfail.smk` (552x240) |
| `Content/Music/*.wav` | RIFF WAVE, format tag 0x0055 (MPEG Layer 3), 22050 Hz stereo 128 kbps | must decode MP3 inside RIFF |
| `Content/credname.BMP` | Windows BMP, 488x3000, 8-bit | credits scroller image |
| `Win32/Mavis10.exe` | PE executable | contains a STRINGTABLE (UI/help text), DIALOG templates, a cursor, icon. The engine may read these resources from the user's copy of the exe (see `02-resource-catalog.md`). |

Disc root also has `AVIs/BODY01.AVI … BODY24.AVI` **[confirmed]**: AVI, video Indeo 3 (`IV32`) 320x240 12 fps,
audio IMA ADPCM (format 0x0011) 11025 Hz mono. Used by the Media Center "VCR" (ergonomics videos).
The engine needs an Indeo 3 decoder (e.g. via FFmpeg/libavcodec) or must treat these videos as optional.

Everything else on the disc (DirectX 6 redistributable, MS registration tool, AOL installer, Acrobat
Reader, setup program, `Setup/Install.smk`) is installer/third-party material and not needed by the engine.

---

## 2. TRC resource container (`*.res`) **[confirmed]**

### 2.1 File header (0x50 bytes)

| Offset | Size | Field |
|---|---|---|
| 0x00 | 8 | ASCII signature `TRC0.0.1` |
| 0x08 | 0x30 | zero padding |
| 0x38 | u16 | `count` — number of objects |
| 0x3A | u32 | `nameTableOffset` (absolute file offset) |
| 0x3E | u16 | `nameTableSize` in bytes (0 if no named objects) |
| 0x40 | u32 | `idTableOffset` |
| 0x44 | u16 | `idTableSize` in bytes (0 if no numbered objects) |
| 0x46 | u32 | `offsetTableOffset` |
| 0x4A | u16 | `offsetTableSize` in bytes (= `count` × 8) |
| 0x4C | u32 | `dataStart` — base for object offsets (always 0x50 on this disc) |

Tables are stored at the end of the file, after all object data. Layout order on disc: name table, then id
table, then offset table (each may be empty).

### 2.2 Name table — 24-byte entries

| Offset | Size | Field |
|---|---|---|
| 0 | 20 | object name, NUL-terminated ASCII, NUL padded (so max 19 characters) |
| 20 | u16 | object index (into offset table) |
| 22 | u16 | object type (see §2.6) |

Entries are sorted by name using a case-insensitive byte comparison in which ASCII letters are folded
to **lower case** before comparing (relevant for `_`, which then sorts before lower-case letters).
Name lookup is **case-insensitive**.
Requested names longer than 19 characters never match. A linear scan with case-insensitive equality is an
acceptable implementation (tables are small).

Quirk: two entries in `Ctrl.res` (`IDC_AUDIO_GAMESM_OF…`, `IDC_AUDIO_GAMESM_ON…`) fill all 20 bytes with no
NUL (byte 19 is 0xFF). In the original these can never be matched by name (the comparison runs past the
field). They are reported as unreachable **[inferred]**; a reader should still parse them without crashing. A lookup
key is the pair (type, name): find the name, then among entries with that name pick the one whose type matches.

### 2.3 Id table — 6-byte entries

| Offset | Size | Field |
|---|---|---|
| 0 | u16 | numeric resource id |
| 2 | u16 | object index |
| 4 | u16 | object type |

Sorted by id. Lookup key is (type, id). The same numeric id may appear with different types.

On this disc every object has exactly one name **or** exactly one id (never both, never neither), and no
(type, name) or (type, id) pair is duplicated within a container. The type stored in the lookup tables
always equals the type in the object record.

### 2.4 Offset table — 8-byte entries, one per object index

| Offset | Size | Field |
|---|---|---|
| 0 | u32 | offset of the object's record, relative to `dataStart` |
| 4 | u32 | uncompressed payload size |

### 2.5 Object record

At `dataStart + offset`:

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | ASCII `TZ` |
| 2 | u16 | object type (same as in the lookup tables) |
| 4 | u16 | compression method: 0 = stored, 3 = Greenleaf LZH (§3). Method 2 is recognized by the original but treated as "cannot load"; it never occurs. Any other value never occurs. |
| 6 | u32 | uncompressed size |
| 10 | u32 | total record size **including** this 18-byte header |
| 14 | u32 | Unix timestamp (build time; ignore) |
| 18 | … | payload, `total − 18` bytes |

If method 0, the payload is the object. If method 3, decompress per §3.

Size fields: the offset table's uncompressed size, the record's uncompressed size, and both sizes in the
`GL` header (§3) are always equal on this disc. If they ever disagree, trust the record header and
treat the object as corrupt if decompression does not produce exactly that many bytes.

### 2.6 Object types **[confirmed by content]**

| Type | Meaning | Format |
|---|---|---|
| 0 | Bitmap | Windows DIB without file header (§4) |
| 1 | Data | depends on container: text (scripts, lesson text, practice passages) or an embedded FLC animation (§5) or other binary. See per-feature specs. |
| 6 | Sound | complete RIFF WAVE file (§6.4) |

### 2.7 Multi-container lookup **[confirmed]**

The original opens all containers into a single resource manager (max 32 open files). A request names
(type, id) or (type, name) and optionally a specific container; when no container is specified the
containers are searched **in the order they were opened** and the first hit wins. Opening order is
described in `03-ui-framework-and-scripts.md` (startup). Ids are **not** globally unique (e.g. some
sound ids exist in both `Sound.res` and `CreatLab.res` with different content), so the engine must
support per-container lookup; the feature specs name the container for each use, and the open-order
"any container" search is used only where a spec says so.

---

## 3. Greenleaf LZH compression (method 3) **[confirmed]**

The payload of a method-3 object is:

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | ASCII `GL` |
| 2 | u32 LE | uncompressed size |
| 6 | u32 LE | payload length after this 10-byte prefix (= 12 + compressed bitstream size) |
| 10 | u32 **BE** | uncompressed size (again) |
| 14 | u32 **BE** | compressed bitstream size in bytes |
| 18 | u32 **BE** | CRC-32 of the uncompressed data (standard CRC-32: reflected poly 0xEDB88320, init 0xFFFFFFFF, final XOR 0xFFFFFFFF — i.e. same value zlib's `crc32()` returns) |
| 22 | … | compressed bitstream |

All 2093 compressed objects on the disc decompress to the declared size with matching CRC using the
algorithm below.

### 3.1 Algorithm overview

The bitstream is a static-Huffman LZ77 scheme in the LHA/LZH family ("-lh5-"-like) with these
parameters:

| Parameter | Value |
|---|---|
| Sliding window | 4096 bytes (12 bits). Window starts zero-filled. |
| Literal/length alphabet size (NC) | 511 symbols: 0–255 literal bytes; 256–509 match lengths; **510 = end of stream** |
| Match length | `symbol − 253` (so symbol 256 → length 3, minimum match 3) |
| Distance-code alphabet size (NP) | 15 symbols, code-length count stored in 5 bits |
| Pre-tree alphabet (NT) | 19 symbols, code-length count stored in 5 bits |
| Lookup table widths | literal/length: 12-bit direct table; pre-tree and distance: 8-bit direct table; longer codes resolved through a binary tree |

Bits are consumed **MSB-first** from successive bytes. When input runs out, zero bytes are fed; the
decoder stops after the end-of-stream symbol, or (defensively) once it has had to feed 5 or more
zero bytes beyond the end of input. On the disc every stream ends with its end symbol and at most 2
unused trailing bytes.

Robustness notes (none occur on the disc; treat as corrupt data): unary length extension longer than
the peek register can hold (code lengths > 16); match distance ≥ 4096; a block whose symbol count is 0.

### 3.2 Bit reader

Maintain a 16-bit "peek" register holding the next 16 unread bits of the stream. `peek(n)` = top n bits;
`skip(n)` shifts n new bits in; `read(n)` = peek then skip. Initialize by skipping 16 bits (loading the
first two bytes).

### 3.3 Block structure

The stream is a sequence of blocks. Each block begins with:

1. `blockSymbols = read(16)` — number of literal/length symbols coded in this block (the final
   end-of-stream symbol counts as one of them).
2. **Pre-tree code lengths** (NT=19 entries, count field width 5, special index 3) — "read-lengths" procedure below.
3. **Literal/length code lengths** (NC=511 entries) — coded with the pre-tree, procedure below.
4. **Distance code lengths** (NP=15 entries, count field width 5, no special index).

Then `blockSymbols` literal/length symbols follow (each match symbol immediately followed by its distance code).
When the block's symbol count reaches zero and another symbol is needed, a new block header is read.

**Read-lengths procedure (pre-tree and distance tree)** given (entries N, width W, specialIndex S):
- `n = read(W)`. If `n == 0`: `v = read(W)`; all N lengths are 0, and every lookup of this tree returns
  symbol `v` consuming 0 bits.
- Otherwise for i from 0 while i < n:
  - `len = peek(3)`. If `len == 7`, then count additional consecutive 1-bits starting at the 4th bit
    of the peek register, adding 1 to `len` per 1-bit (unary extension).
  - Consume `3` bits if `len < 7`, else `len − 3` bits (i.e. the 3 bits + the ones + the terminating zero).
  - Store length[i] = len, i++.
  - If i == S (only for the pre-tree, S=3): `z = read(2)`; set the next z lengths to 0 and advance i by z.
- Remaining entries up to N are zero. Build the decoding table (canonical Huffman, §3.4).

**Literal/length lengths** (N = 511):
- `n = read(9)`. If `n == 0`: `v = read(9)`; all lengths 0 and every decode yields `v` consuming 0 bits.
- Otherwise for i < n: decode one pre-tree symbol `c`:
  - `c == 0` → one zero length.
  - `c == 1` → `read(4) + 3` zero lengths.
  - `c == 2` → `read(9) + 20` zero lengths.
  - `c ≥ 3` → length[i] = `c − 2`.
- Remaining entries zero. Build table.

### 3.4 Canonical Huffman codes

Codes are assigned canonically: shorter codes first; within a length, symbols in increasing order;
codes are at most 16 bits. The original builds a direct-lookup table for the first k bits (k = 12 for the
literal/length tree, 8 for the others) and a binary tree for the remaining bits; any equivalent canonical
decoder is acceptable. A set of non-zero lengths whose Kraft sum is not exactly 1 (incomplete or
over-subscribed) is a corrupt stream. (A tree with only one used symbol is never sent with explicit
lengths; the encoder uses the "count = 0, constant symbol" form instead.)

### 3.5 Decoding loop

```
out = []
window[4096] = zeros, pos = 0
loop:
  c = decodeLiteralLength()
  if c < 256: emit byte c
  else:
    length = c - 253
    if length == 257: stop                 # symbol 510 = end of stream
    d = decodeDistanceCode()               # 0..14
    dist = (d == 0) ? 0 : (1 << (d-1)) + read(d-1)
    src = (pos - dist - 1) mod 4096
    repeat length times: emit window[src]; src = (src+1) mod 4096
emit(b): window[pos] = b; pos = (pos+1) mod 4096; out.append(b)
```

Verify the output length and CRC-32 against the header; the original reports a CRC error otherwise.

---

## 4. Bitmaps (type 0) **[confirmed]**

Payload = `BITMAPINFOHEADER` (40 bytes) + palette (RGBQUAD ×N) + pixel rows. No `BITMAPFILEHEADER`.

- All are uncompressed (`biCompression = 0`), bottom-up (positive height).
- 742 are 8 bits/pixel; 4 are 1 bit/pixel.
- Palette entry count N = `biClrUsed` if non-zero, else 2^bitCount. Observed `biClrUsed`: 0, 256, 255, 246.
- Rows are padded to a multiple of 4 bytes.
- There are ~89 distinct palettes. Which palette is active on screen and how sprite palettes interact is
  described in `07-audio-video-rendering.md`.
- Transparency is by palette **index**, never by RGB value: index 0 for buttons, hotspots and FLC
  sprites (by art convention index 0 is magenta 255,0,255 in most images); bitmaps sliced into cells for
  sprites key on their first stored pixel; some callers draw opaque. Exact rules: `07 §4.2`.
- **Multi-frame strips**: many UI bitmaps (buttons, hotspots, rollovers) store several equally sized
  frames stacked vertically (e.g. a 58x120 image = four 58x30 frames). Frame semantics are specified in
  `03-ui-framework-and-scripts.md`.

---

## 5. Embedded FLC animations (type 1 in anim/fly/penguin/CreatLab containers) **[confirmed]**

848 type-1 objects (every **type-1** object in `anim.res` (124), `CreatLab.res` (286), `fly.res` (235),
`penguin.res` (203); those containers also hold type-6 sounds) are complete Autodesk FLC files: u32 file size, u16 magic `0xAF12`, u16 frame count, u16 width, u16 height, u16 depth (8), …
The standard FLC chunk set applies (frame chunk 0xF1FA containing COLOR_256 (4), DELTA_FLC (7),
BYTE_RUN (15), FLI_COPY (16) — the only sub-chunk types present). Header reserved fields are zero; the
creator/updater fields contain an ASCII tag (`BABL`) that is ignored. Sprite positioning, transparency
and colour handling are in `06p2 §1` and `07 §4.2`.

**Encoder quirks the decoder must tolerate [confirmed on every embedded FLC]:**
- **FLI_COPY (16) chunks under-state their size by 2.** In all 210 FLI_COPY chunks the chunk-size field
  equals `width × height + 4` instead of `+ 6`; the full `width × height` bytes of raw pixels nonetheless
  follow the 6-byte chunk header, and the frame's own size field (which is 2 bytes larger than the sum of
  its chunk sizes) covers them. FLI_COPY is always the last chunk of its frame. Decode it as: copy
  `width × height` bytes starting right after the chunk header (bounded by the end of the frame), and
  locate the next frame via the frame size, never via the chunk size. This includes a 1×1 animation whose
  FLI_COPY chunk-size field is 5 (smaller than the 6-byte header itself).
- **DELTA_FLC (7) word packets may overrun odd-width rows by one byte.** With an odd image width, a
  packet of 2-byte pixel pairs can end one pixel past the right edge (seen 12 times, all in one 529-pixel-wide
  animation). Write only the pixels that fall inside the row and drop the excess byte; do not treat it as an
  error. No other chunk type overruns, and the loose `Content/*.flc` files have neither quirk.


---

## 6. Text formats

All text files are ANSI (Windows-1252), CRLF line endings.

### 6.1 `Practice/<group>/main.lst` **[confirmed]**
One category per line, tab-separated:
`"Display Name"<TAB>folderKey<TAB>resourceId<TAB>-1`
(one line on disc has two tabs between name and key — split on runs of tabs). Trailing whitespace-only lines
must be ignored. Meaning of the fields is in `04-lessons-and-typing-engine.md`.

### 6.2 `MUSICBKG.vcf` **[confirmed]**
One entry per line: `"Display Name" filename.wav` (quoted name, space, file name relative to the music
directory). File name case on disc may differ — resolve case-insensitively.

### 6.3 `VCRAVI.vcf` **[confirmed]**
- Lines beginning with `//` are comments; blank lines ignored.
- `CATEGORY "Title"` starts a category. It may be followed on the same line by a file name (on disc
  separated by a TAB), in which case the category itself is playable.
- `"Title"<TAB>file.avi` lines are items of the current category.
- The disc uses a single TAB before the file name; a reader should accept any run of spaces/tabs after
  the closing quote (see `07 §3.4` for the original parser's tolerance).
File names resolve case-insensitively in the AVI directory.

### 6.4 Sounds (type 6 objects) **[confirmed]**
Complete RIFF WAVE files. Format tags present: 0x0001 PCM (8- and 16-bit, 11025/22050 Hz, mono/stereo),
0x0011 IMA ADPCM (4-bit, 11025/22050 Hz mono), 0x0055 MPEG Layer-3 (22050 Hz mono). The engine must decode all three.

### 6.5 Screen scripts (type 1 objects in `Scripts.res`)
Plain text, named objects. Syntax and semantics in `03-ui-framework-and-scripts.md`.

---

## 7. `mavis10.ini` **[confirmed contents; semantics partially in other specs]**

Standard Windows INI. Sections present on disc:
- `[Paths]` — `exe`, `user`, `data`, `music`, `anim`, `avi`. Values on the disc are developer paths and are
  overwritten by the installer; a reimplementation should derive paths relative to the `Run/` folder and
  ignore these unless they exist.
- `[Mavis Beacon 10]` — `LessonReq<Group>:TYPE` and `LessonReq<Group>:10KEY` keys for groups `Adult`,
  `Teens`, `Youth`, each a quoted string of six 3-digit numbers. Meaning in `04-lessons-and-typing-engine.md`.
- `[Midi] status`, `[Digital] status` (1 = enabled), `[Demo] status` (0), `[BackgroundMusic] file=`,
  `[Undocumented] SwitchMode=`. Meaning in `07-audio-video-rendering.md` / `03-ui-framework-and-scripts.md`.
