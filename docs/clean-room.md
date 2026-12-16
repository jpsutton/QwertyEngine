# Clean-room process

QwertyEngine is built with a two-team clean-room process, so that it is an
independent implementation and not a copy of the original product.

## Roles

- **Dirty side.** Studies *Mavis Beacon Teaches Typing 10*: runs it, inspects
  its files and observes its behaviour. Writes specifications. Never writes
  code for this repository.
- **Clean side.** Implements QwertyEngine from the specifications only. Never
  sees the original product's binaries, data files, disassembly, decompiled
  code or leaked source, and does not research its internals.

## What a specification may contain

- Observable behaviour: what the user sees and hears, timing, scoring rules,
  menus, flow between screens.
- File formats: layout, field meanings, encodings and checksums, described in
  prose and tables written by the dirty side.
- Interfaces the engine must match to load the user's own copy of the content.

## What a specification must not contain

- Code, pseudo-code transcribed from disassembly, or decompiled output.
- Copied assets or copied data tables (art, audio, lesson text, word lists).
  Name them and say where they live in the original install; the engine reads
  them from the user's copy at run time.

The clean side stops and asks the dirty side when a specification is unclear,
and rejects a specification that contains forbidden material.

## Records

- Specifications arrive in [`spec/`](../spec/). They are never edited after
  they arrive; corrections come as new specifications.
- [`PROVENANCE.md`](../PROVENANCE.md) logs every specification received and
  every design decision that depends on one.
- The repository's history is public, so anyone can check that the code grew
  from the specifications.

## What the repository never holds

Original binaries, data files, installers, screenshots of the original or any
of its assets. `.gitignore` blocks the common file types; do not force-add them.
