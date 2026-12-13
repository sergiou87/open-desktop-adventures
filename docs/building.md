# Building & Formatting

## Desktop builds

Requires CMake 3.20+, a C++17 compiler, and SDL3 3.2+ by default (or SDL2 2.0.18+ with `-DODA_SDL_VERSION=2`).
All font bitmaps are checked in: normal builds need neither FreeType, OpenSSL, nor font downloads.
SDL comes from local packages or the optional vcpkg manifest;
games are never downloaded.
SDL audio builds also need a C compiler. Configuration fetches pinned
SDL_native_midi source for SDL3 on enabled hosts, or minimal SDL2_mixer source for SDL2.

On macOS with Homebrew:

```sh
brew install cmake ninja sdl3
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

This builds `build/Open Desktop Adventures.app` (with icon generated from
`assets/icon.png`). To make the `.app` self-contained for distribution, bundle
its non-system dylibs and ad-hoc sign it:

```sh
python3 scripts/bundle_macos_dylibs.py "build/Open Desktop Adventures.app"
```

If dependency discovery needs help, pass `-DCMAKE_PREFIX_PATH=<dependency-prefix>`.
With multi-configuration generators
such as Visual Studio, add `--config Debug` to the build and `-C Debug` to CTest;
the executable is then under `build/Debug/`.

An optional pinned `vcpkg.json` provides the same dependencies, with `sdl2` and
`sdl3` manifest features. Pass its toolchain file and select the matching feature:

```sh
cmake -S . -B build-vcpkg -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake \
  -DVCPKG_MANIFEST_FEATURES=sdl3 -DODA_SDL_VERSION=3
cmake --build build-vcpkg --config Release
ctest --test-dir build-vcpkg -C Release --output-on-failure
```

The native-build CI matrix covers both SDL APIs on macOS, Linux, and Windows,
plus SDL2 console builds for Nintendo Switch (`open-desktop-adventures.nro`),
PlayStation Vita (`open-desktop-adventures.vpk`), and PlayStation Portable (`EBOOT.PBP`).
It builds both engines, runs only asset-free contracts on desktop hosts, and smoke-tests the
installed launcher. Linux's manifest enables X11 and ALSA; Wayland conformance
remains separate. Windows uses MSVC with `x64-windows-static` and
`-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` for the Release build.
These gates do not download games or prove original-game/device fidelity.
Linux vcpkg builds also need Autotools (including `autoconf-archive`), the X11
development headers, and standard compiler/build tools; CI lists its packages
explicitly in [`.github/workflows/build.yml`](../.github/workflows/build.yml).

The resource reader and core microfx tests also build without SDL3, OpenSSL, or FreeType:

```sh
cmake -S . -B build-resources -DODA_BUILD_LAUNCHER=OFF -DODA_BUILD_MICROFX_UI=OFF
cmake --build build-resources
ctest --test-dir build-resources --output-on-failure
```

## Console builds (Nintendo Switch, PS Vita, PSP)

Console builds automatically select SDL2 (`pkg-config` `sdl2` + `SDL2_mixer`),
default to `--ui console`, and read original game data from fixed console
directories:

- **Nintendo Switch** (`devkitpro/devkita64`): `sdmc:/indydesk` and `sdmc:/yodesk`
- **PlayStation Vita** (`vitasdk/vitasdk`): `ux0:/data/indydesk` and `ux0:/data/yodesk`
- **PlayStation Portable** (`pspdev/pspdev`): `ms0:/indydesk` and `ms0:/yodesk`

With Docker installed, build and deploy targets are available via `make`:

```sh
make build-switch
make run-switch SWITCH_IP=<switch-ip>

make build-vita
make vpksend-vita VITA_IP=<vita-ip>   # first install via VitaShell
make run-vita VITA_IP=<vita-ip>       # upload eboot.bin + launch via vitacompanion
make send-vita VITA_IP=<vita-ip>      # upload eboot.bin only

make build-psp
```

Built artifacts are placed under `out/switch/`, `out/vita/`, and `out/psp/`.

## SDL2 and native MIDI

Select one SDL API per build; the default remains SDL3:

```sh
cmake -S . -B build-sdl2 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DODA_SDL_VERSION=2
cmake --build build-sdl2
ctest --test-dir build-sdl2 --output-on-failure
./build-sdl2/open-desktop-adventures --indydesk "/games/Indiana Jones"
```

This needs SDL2 2.0.18+ and a C compiler in addition to the common dependencies.
CMake fetches and fingerprints SDL2_mixer 2.8.2, building a minimal static mixer
with WAV and native MIDI support rather than trusting a system mixer's decoder
configuration. No SoundFont, TiMidity patches, or FluidSynth are bundled or
required by this build. Its license notice is installed with the launcher.

On macOS, MIDI uses the OS instrument synth; Windows uses its native MIDI device.
Other hosts currently retain WAV effects and explicitly report unavailable MIDI.
Instrument sound depends on the OS/device, not a standardized bank supplied by
this port. Windows/native SDL2 and other-host conformance still need verification;
local macOS checks used Homebrew's SDL2-compat implementation.

Both engines remain in one executable. Never directly combine SDL2 and SDL3 APIs
or their mixer libraries; SDL2-compat may itself use SDL3 internally. SDL1.x stays
exploratory, not an available build choice.

## SDL3 native MIDI

The default SDL3 build keeps SDL core WAV streams and uses the official
[SDL_native_midi](https://github.com/libsdl-org/SDL_native_midi) library for MIDI.
SDL3_mixer's migration guide identifies this as the separate replacement for its
removed native-MIDI backend; SDL3_mixer itself is not needed for this combination.
No SoundFont, patch set, or portable sample synth is bundled.

The source archive is pinned to commit
`64236646bc50ba7a196c2cc05dad86f0bde3f55f` and SHA-256 verified. It is compiled
statically; its license notice is installed with the launcher. Native MIDI is
initially enabled for macOS and Windows. Linux/ALSA, Haiku, and other-host native
MIDI integration remain deferred; WAV effects remain available with an explicit
MIDI-unavailable diagnostic. Upstream describes the library as lightly tested:
its platform list is not proof of this port's conformance.

`./build/sdl3_native_midi_tests --play` auditions a synthetic half-second MIDI and
checks stop/restart, single playback, and inactive-song ownership. An optional MIDI
path auditions that file briefly. Default CTest runs do not play audible music.
Local macOS testing includes Indy's original theme without an application bank;
Windows and original-device waveform equivalence remain unverified.

## Built-in fonts

The selected font source is
[MS W98 UI](https://github.com/MARTYR-X-LTD/ms-w98-ui), Regular and Bold.
Its TTF inputs are pinned to revision `1333c17aa54f547025679ea05a37eee5a2a26429`.
SHA-256 and sizes are pinned in [`assets/known-fonts.tsv`](../assets/known-fonts.tsv).
The generated [`mfxfont_bitmap.h`](../src/common/microfx/src/gdi/mfxfont_bitmap.h)
is checked in, with four packed monochrome strikes: Regular/Bold for 13/16-pixel
cells. All 1024 Windows-1252 glyph slots, advances, and bearings compile directly
into the binary.
Both inventories additionally use the original 16-pixel Regular bitmap strike
from the repository's initial microfx dataset; other text retains
the generated faces.

**No font parameters, font installation, TTF files, or FreeType are needed at
runtime or normal builds.** Source font inputs remain outside version control;
both generated tables and the original bitmap dataset are already in the checkout.

Regeneration is an explicit maintainer operation requiring FreeType:

```sh
cmake -S . -B build-font-tools -DODA_BUILD_FONT_TOOLS=ON \
  -DODA_BUILD_LAUNCHER=OFF -DODA_BUILD_INDY=OFF -DODA_BUILD_YODA=OFF
cmake --build build-font-tools --target regenerate-font-bitmaps
```

That target fetches/fingerprints the pinned TTFs and updates the checked-in header.
On vcpkg, enable the optional `font-tools` manifest feature for this operation.
The original arrays can be regenerated separately with
`python3 tools/fon2c.py /path/to/SSERIFE.FON src/common/microfx/src/gdi/mfxfont_data.c`.

No shaping, kerning, or antialiasing is introduced. The chosen conversions'
actual advances and baselines still need comparison against the original
Windows UI; built-in fonts are not proof of pixel parity. See
[`plan/fonts.md`](../plan/fonts.md) for conversion/provenance and cross-build notes.

## Formatting C++

Use **clang-format 18.1.8**, matching CI. Install the standalone formatter with
`python3 -m pip install --user clang-format==18.1.8` (or `py -m pip` on Windows),
and ensure its executable is on `PATH`.
If Python requires a virtual environment, install there without `--user`.
Python is only needed to install this formatter, not to build the game.

```sh
cmake -P tools/format.cmake
cmake -DFIX=ON -P tools/format.cmake
```

The first command checks; the second applies formatting. Pass
`-DCLANG_FORMAT=/absolute/path/to/clang-format` before `-P` to select an executable
outside `PATH`. Other versions are rejected.

All C/C++ headers, sources, and `.INL` fragments under `src/`, `tests/`, and
`tools/` are included, including new files. Generated build files and original
game assets are excluded. Style uses four spaces, a 100-column target, and
function braces on the next line. Include order is deliberately preserved:
legacy MFC headers and included implementation fragments depend on it.
Keep formatting-only commits separate from behavior changes.
