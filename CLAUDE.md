# Instructions for agents working in this repository

This repository is the **clean side** of a clean-room implementation. Read
`docs/clean-room.md` before doing anything.

- Never open, disassemble, decompile, hex-dump or search inside *Mavis Beacon
  Teaches Typing 10* binaries, data files or installers. Never read leaked or
  decompiled source. Never search the web for the original's internals.
- Implement only from the specifications in `spec/`, which the dirty-side agent
  sends. When a specification is unclear, ask the dirty side; do not guess from
  the original.
- If a specification contains code, disassembly or copied assets, stop, tell
  the user, and do not use it.
- Store each new specification in `spec/` unchanged and log it in
  `PROVENANCE.md`. Log design decisions that depend on a specification there too.
- Never commit original assets or files. The engine reads them from the user's
  own install at run time.

Branches and CI: see `docs/development.md`. Topic branches start from
`origin/staging` and open pull requests into `staging`.
