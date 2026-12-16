# QwertyEngine

A typing-tutor engine in Qt 6 and C++20. Its goal is to run the courseware of
*Mavis Beacon Teaches Typing 10* (lessons, drills, tests and games) from the
user's own installed copy, on current Windows, macOS and Linux.

QwertyEngine is an independent clean-room implementation. It contains no code,
art, audio or text from the original product and is not affiliated with or
endorsed by its publisher. You need your own legally obtained copy of the
original to use its content. "Mavis Beacon" is a trademark of its owner; the
name is used here only to describe compatibility.

Status: project skeleton. The engine does not load any courseware yet.

## Building

Needs CMake 3.21+, a C++20 compiler and Qt 6.8 or newer (Core, Gui, Widgets, Test).

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

## Downloads

Releases are on the [Releases page](https://github.com/jpsutton/QwertyEngine/releases):
AppImages (x86_64, arm64), a Flatpak bundle, an Arch package (also in
[jpsutton/arch-repo](https://github.com/jpsutton/arch-repo)), a Windows
installer and portable zip, and a macOS app for Apple silicon. See
[docs/verifying-downloads.md](docs/verifying-downloads.md) to check them.

## License

QwertyEngine is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version. See [LICENSE](LICENSE).

The license covers QwertyEngine's own code only. It grants nothing for the
original courseware, which stays under its owner's terms.

## Contributing

Read [docs/clean-room.md](docs/clean-room.md) first: it says what may and may
not go into this repository. Branches and releases are in
[docs/development.md](docs/development.md).
