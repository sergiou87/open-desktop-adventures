# Open Desktop Adventures

A highly accurate portable version of **Indiana Jones and his Desktop
Adventures** and **Star Wars: Yoda Stories**, based on the byte-matching
decompilations in [indydesk-decomp](https://github.com/sergiou87/indydesk-decomp)
and [yodesk-decomp](https://github.com/sergiou87/yodesk-decomp).

**Current milestone: foundation only, not playable.** The native launcher
verifies original installations, reads their EXE resources into memory, and
offers game selection. Neither game engine is compiled or executed yet.
Game sources and their `_SPANISH` branches remain unchanged. The asset-free
microfx core now builds independently, with Windows scalar/DIB layout assertions
and raw binary I/O, MSVC RNG, and millisecond clock contract checks. Its MFC
resource consumers now use runtime EXE archives instead of embedded game assets.
GDI text/image rendering, built-in bitmap fonts, and the window/control/pump libraries also build,
with explicit null video/audio backends for headless compatibility checks.

## Build

Requires CMake 3.20+, a C++17 compiler, SDL3 3.2+, OpenSSL's Crypto library,
and FreeType for the build-time font compiler. FreeType is not a game runtime dependency.
Dependencies must be installed locally; configuration never downloads games or
libraries. The first graphics build fetches pinned font inputs and compiles
embedded bitmaps; subsequent builds reuse verified cached inputs. On macOS with Homebrew:

```sh
brew install cmake ninja sdl3 openssl freetype
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

If dependency discovery needs help, pass `-DCMAKE_PREFIX_PATH=<dependency-prefix>`
and/or `-DOPENSSL_ROOT_DIR=<openssl-prefix>`. With multi-configuration generators
such as Visual Studio, add `--config Debug` to the build and `-C Debug` to CTest;
the executable is then under `build/Debug/`.

The resource reader and core microfx tests also build without SDL3, OpenSSL, or FreeType:

```sh
cmake -S . -B build-resources -DODA_BUILD_LAUNCHER=OFF -DODA_BUILD_MICROFX_UI=OFF
cmake --build build-resources
ctest --test-dir build-resources --output-on-failure
```

## Original files and startup

Supply your own original games. They are never downloaded, copied into the
repository, embedded in binaries, or executed. At least one folder is required:

```sh
./build/desktop-adventures --indydesk "/games/Indiana Jones"
./build/desktop-adventures --yodesk "/games/Yoda Stories"
./build/desktop-adventures --indydesk "/games/Indiana Jones" --yodesk "/games/Yoda Stories"
```

Two English installations show a native selection dialog. A single installation
skips selection. Selecting either game currently shows an explicit
**engine integration pending** message, not gameplay.

To verify originals without opening a window:

```sh
./build/desktop-adventures --verify --indydesk "/games/Indiana Jones" --yodesk "/games/Yoda Stories"
```

Verification also exercises microfx's `CString::LoadString`, `LoadIconA`,
`LoadCursorA`, and `LoadBitmapA` consumers for each edition's effective resources,
reporting decoded string/icon/cursor/bitmap counts. Indexed 1/4/8-bit DIBs,
OS/2 core bitmaps, and the RLE4 bitmap found in Indy are handled in memory.
This checks resource consumption, not original UI rendering or gameplay.

Verification recognizes the catalogued English and Spanish editions. Spanish
is fingerprinted for later work, not enabled in the graphical preview. Unknown
EXEs, mixed-language data, modified files, missing audio, ambiguous filename
casing, and symlinks escaping the game folder are rejected with an error.
Filename matching is case-insensitive on all hosts; original files remain
read-only, and the launcher does not change the working directory.

Exit codes: `0` for successful verification/help or selection cancellation,
`1` for invalid input, verification, resource, or display errors, and `3` for
the selected game's unimplemented engine.

| Game | Files checked per edition |
| --- | --- |
| Indy | 23: `DESKADV.EXE`, `DESKTOP.DAW`, 15 WAV files, 6 MIDI files |
| Yoda | 62: `YODESK.EXE`, `YODESK.DTA`, 60 distinct referenced WAV files in `SFX/` |

SHA-256 and byte sizes are recorded in [`assets/known-files.tsv`](assets/known-files.tsv).
Only runtime dependencies are checked, not installers, Windows DLLs, help files,
wallpaper, saves, or unused audio. The inventory follows data-file `SNDS`
references plus Indy's explicit audio filenames, including its legacy
`THEMW3.MID` fallback. Audio is required for verification even though this
foundation does not play it.

To reproduce an edition's manifest rows locally:

```sh
python3 tools/catalog_game.py --game indydesk --language en "/games/Indiana Jones"
python3 tools/catalog_game.py --game yodesk --language es "/games/Yoda Stories Spanish"
```

The tool prints metadata/hashes only. `*` rows describe audio shared by the
catalogued English/Spanish editions; retain each shared row once when updating
the manifest. Fingerprints identify supported revisions; they are not proof of
ownership or a substitute for checking an asset's licensing.

## Built-in fonts

The selected font source is
[MS W98 UI](https://github.com/MARTYR-X-LTD/ms-w98-ui), Regular and Bold.
The normal CMake build downloads and fingerprints its TTF inputs from revision
`1333c17aa54f547025679ea05a37eee5a2a26429`.
SHA-256 and sizes are pinned in [`assets/known-fonts.tsv`](assets/known-fonts.tsv).
FreeType runs only in the build tool, generating four packed, monochrome bitmap
strikes: Regular/Bold for 13/16-pixel cells. All 1024 Windows-1252 glyph slots,
advances, and bearings are compiled into the binary.

**No font parameters, font installation, TTF files, or FreeType are needed at
runtime.** Source fonts and generated tables stay in ignored build directories;
only generated bitmap data is embedded in the resulting program. Offline
rebuilds work with the verified build cache.

No shaping, kerning, or antialiasing is introduced. The chosen conversions'
actual advances and baselines still need comparison against the original
Windows UI; built-in fonts are not proof of pixel parity. See
[`plan/fonts.md`](plan/fonts.md) for conversion/provenance and cross-build notes.

## Architecture and next work

`src/common/resources` is independent of MFC, SDL, and Windows. It reads Indy NE
and Yoda PE containers, preserves numeric/named resources and language IDs, and
normalizes NE strings, menus, dialogs, and accelerators to Win32 forms. Image
payloads are retained for future decoding by microfx. No extracted resources
are written to disk. EXE fingerprinting and parsing share the same bounded
in-memory snapshot, so resource consumers cannot accidentally reopen different
bytes after verification.

`src/common/microfx` was borrowed from
[shinyquagsire23/Yodecomp](https://github.com/shinyquagsire23/Yodecomp), whose
top-level license is CC0. Its embedded
resource-blob dependency has been removed. `MfxResourceScope` owns the selected
EXE archive and decoded shared handles for one runtime; ending its lifetime
clears the game resource cache. The extracted Microsoft font byte arrays have
been removed; text uses build-generated MS W98 UI bitmap strikes instead. Core, GDI,
and portable window/control/pump libraries build separately. Real display/audio
backend integration and both game-engine bootstraps remain pending.

See [`plan/`](plan/README.md) for native engine integration, unchanged-mechanics
constraints, fidelity verification, resource/font integration, packaging, and
later Spanish support. A compiling port is not yet a behaviorally verified port.