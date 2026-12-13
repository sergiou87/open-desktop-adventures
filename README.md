# Open Desktop Adventures

A highly accurate portable version of **Indiana Jones and his Desktop
Adventures** and **Star Wars: Yoda Stories**, based on the byte-matching
decompilations in [indydesk-decomp](https://github.com/sergiou87/indydesk-decomp)
and [yodesk-decomp](https://github.com/sergiou87/yodesk-decomp).

Both engines (English and Spanish editions) ship in **one executable**. Game
mechanics are unchanged; only platform/ABI adaptations are made. Original game
assets are **not** included and are never downloaded or embedded — supply your
own verified original game folders.

| Indiana Jones and his Desktop Adventures | Star Wars: Yoda Stories |
| :---: | :---: |
| ![Indiana Jones in desktop UI](docs/images/desktop/indy.png) | ![Yoda Stories in desktop UI](docs/images/desktop/yoda.png) |

## Quick start

### Build (desktop)

Requires CMake 3.20+, a C++17 compiler, a C compiler (for native MIDI), and
SDL3 3.2+ by default (or SDL2 2.0.18+ with `-DODA_SDL_VERSION=2`). All bitmap
fonts are checked in, so normal builds need no FreeType or downloads.

```sh
# macOS (Homebrew)
brew install cmake ninja sdl3
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

### Build (consoles via Docker)

Console builds select SDL2, default to `--ui console`, and read original data
from fixed console folders (`sdmc:/indydesk` & `sdmc:/yodesk` on Switch,
`ux0:/data/...` on PS Vita, `ms0:/...` on PSP):

```sh
make build-switch   # out/switch/open-desktop-adventures.nro
make build-vita     # out/vita/open-desktop-adventures.vpk
make build-psp      # out/psp/EBOOT.PBP
```

### Run

Launch without arguments to pick your original game folders on first run, or
pass them directly:

```sh
./build/open-desktop-adventures
./build/open-desktop-adventures --indydesk "/games/Indiana Jones"
./build/open-desktop-adventures --yodesk "/games/Yoda Stories"
./build/open-desktop-adventures --indydesk "/games/Indiana Jones" --yodesk "/games/Yoda Stories"
```

Useful flags:

- `--ui desktop` (default) / `--ui console` — original 525x314 windowed UI vs.
  mouseless 16:9 640x360 console UI for controllers or keyboard
- `--fullscreen` — start fullscreen (toggle anytime with `F11`)
- `--verify` — verify original installations and EXE resources headlessly

Supplying both games opens the dual game picker; supplying one launches it
directly. English and Spanish editions are auto-detected from original file
fingerprints.

## Documentation

- **[Building & Formatting](docs/building.md)** — desktop builds (SDL3, SDL2,
  vcpkg, native MIDI), console builds & deploy targets (Switch, PS Vita, PSP),
  built-in fonts, and `clang-format` setup.
- **[Original Files, Startup & Verification](docs/usage.md)** — folder setup,
  English & Spanish editions, dual game picker, save/settings paths, headless
  `--verify`, and asset manifest tooling.
- **[Controls, Console UI & Game Manuals](docs/controls-and-ui.md)** — desktop
  keyboard navigation, `--ui console` layout & menus, gamepad/keyboard bindings,
  and the built-in WinHelp manual & Controls viewer.
- **[Architecture](docs/architecture.md)** — fidelity rules, NE/PE resource
  reader, `microfx`, software cursors, and single-executable design.
- **[Testing, Oracles & Diagnostics](docs/testing.md)** — opt-in original-data
  tests, replay determinism, Unicorn x86/Win16 oracles, and manual diagnostics.
- **[Plans](plan/README.md)** — design and fidelity milestone notes.
