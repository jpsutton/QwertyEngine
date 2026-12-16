# Development and releases

Changes go through two branches:

1. Each fix or feature gets its own branch, cut from `staging`, and a pull
   request into `staging`. Only the quick static checks run on it
   (`scripts/ci/check.sh`: shellcheck, the desktop entry, the AppStream
   metadata, the version, and actionlint).
2. When `staging` holds what the next release should have, bump the version in
   `CMakeLists.txt` (`project(qwertyengine VERSION x.y.z ...)`, plus the
   matching `<release>` in the metainfo and `pkgver` in `packaging/arch/PKGBUILD`)
   and open one pull request from `staging` into `main`. It runs the static
   checks, a Linux build with the tests, and the `build` workflow: the
   AppImages, the Arch package, the Flatpak, and the Windows and macOS builds,
   each tested on its own OS. The Windows zip is then turned into the NSIS
   installer on Linux and installed, run and uninstalled on Windows. The x86_64
   AppImage and the Arch package must build; the rest are best effort.
3. Merge it with **Create a merge commit**. The `release` workflow then takes
   that pull request's build without rebuilding, signs it, makes the signed
   Windows installer, tags `v<version>`, publishes the GitHub Release and tells
   [jpsutton/arch-repo](https://github.com/jpsutton/arch-repo) to pick up the
   new package.

The release workflow uses these repository secrets:

| Secret | What it is |
| --- | --- |
| `QWERTYENGINE_GPG_KEY` | The armored GPG private key (no passphrase) that signs every file and `SHA256SUMS` |
| `QWERTYENGINE_CODESIGN_P12` | The code-signing certificate and its key, as a base64 PKCS#12 file. Signs the macOS app (`codesign`), `QwertyEngine.exe`, the installer and its uninstaller (Authenticode, with `osslsigncode`). |
| `QWERTYENGINE_CODESIGN_PASSWORD` | The PKCS#12 file's password |
| `ARCH_REPO_DISPATCH_TOKEN` | A fine-grained token with Actions: read and write on `jpsutton/arch-repo`, to start its publish workflow |

The public halves are in `packaging/`. Keep the code-signing key: a new
certificate changes the macOS app's identity and the Windows publisher.

A pull request that only changes docs (Markdown files and `docs/`) runs only a
few-second `changes` job; every check and build job is skipped, which still
satisfies the required checks. Merging such a pull request into `main` releases
nothing, and it needs no version bump.

## Windows installer

`packaging/windows/qwertyengine.nsi`, built by `scripts/ci/package-nsis.sh`
with NSIS 3.08 or newer (`makensis` from the distribution's `nsis` package).
It installs per machine into `Program Files\QwertyEngine`, adds a Start menu
shortcut and an Apps & features entry. The uninstaller removes exactly the
files the installer wrote. Silent install: `qwertyengine-<version>-windows-x64-setup.exe /S`.

## Icons

`resources/qwertyengine.svg` is the source. After editing it, run
`scripts/make-icons.py` and commit the regenerated `.ico` and `.icns`.
