# QwertyEngine

A typing-tutor engine in Qt 6 and C++20. Its goal is to run the courseware of
*Mavis Beacon Teaches Typing 10* (lessons, drills, tests and games) from the
user's own installed copy, on current Windows, macOS and Linux.

QwertyEngine is an independent clean-room implementation. It contains no code,
art, audio or text from the original product and is not affiliated with or
endorsed by its publisher. You need your own legally obtained copy of the
original to use its content. "Mavis Beacon" is a trademark of its owner; the
name is used here only to describe compatibility.

## Usage

On the first run a window asks for the game files. Drop the game's disc image (`.iso`) or the
folder where the game is installed onto it, or use its buttons. A disc image is read directly: only the
files the engine needs are copied from it into the application data folder (the installer and other
programs on the disc are left out). The choice is remembered, so the window appears only once.

```bash
qwertyengine [--run-dir <Run folder, game folder or disc image>] [--user-dir <folder for user records>]
qwertyengine --setup    # show the first-run window again to choose other game files
```

The engine reads the courseware (containers, scripts, sounds, movies) from your
own copy at run time and ships none of it. User records are kept in a
folder of your choice (by default the platform's application data location).

Status: every feature in the specification has an implementation: login and
registration, the classroom, the lesson screen with placement test, key guide and
typing windows, practice, speed test, keys and fingers, the eight games, the
custom lesson designer, settings, progress reports and certificates (PDF),
ergonomics, credits, movies (Smacker and FLC) and the video viewer. It is
checked against the original installation by a separate review team; see
[docs/STATUS.md](docs/STATUS.md) for what is simplified.

## Building

Needs CMake 3.21+, a C++20 compiler and Qt 6.8 or newer (Core, Gui, Widgets, Test). Qt Multimedia with an FFmpeg backend is optional: it adds AVI playback for the video viewer and the ergonomics videos.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

## Downloads

Releases are on the [Releases page](https://github.com/jpsutton/QwertyEngine/releases):
AppImages (x86_64, arm64), a Flatpak bundle, an Arch package (also in
[jpsutton/arch-repo](https://github.com/jpsutton/arch-repo)), a `.deb` for
Ubuntu 26.04, a Windows installer and portable zip, and a macOS app for Apple
silicon. See [docs/verifying-downloads.md](docs/verifying-downloads.md) to check
them.

On Ubuntu 26.04, install the `.deb` with apt, which also pulls in the Qt 6
packages it needs:

```sh
sudo apt install ./qwertyengine_<version>_amd64.deb
```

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
