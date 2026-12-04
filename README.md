# Open Desktop Adventures

A highly accurate portable version of **Indiana Jones and his Desktop
Adventures** and **Star Wars: Yoda Stories**, based on the byte-matching
decompilations in [indydesk-decomp](https://github.com/sergiou87/indydesk-decomp)
and [yodesk-decomp](https://github.com/sergiou87/yodesk-decomp).

Portable sources omit decompilation-only symbol-phase reservations and volume
fillers; the linked repositories remain the byte-matching references.

**Current milestone: both engines, English and Spanish, in one executable.** The launcher verifies
original installations, offers an in-window game picker, and runs the selected original
engine in-process. Original application startup, title rendering, data loading,
world generation, SDL display/input, WAV support, and normal exit are wired.
Indy's typed speech/dialog controls and bitmap buttons now use native C++
ownership and window-client drawing coordinates. This is native bring-up, not
proof of full gameplay/UI equivalence. SDL2 and SDL3 builds support native MIDI
without a bundled SoundFont, verified on macOS.

Game mechanics are unchanged; game source edits are platform/ABI adaptations
(Win16/Win32 field widths, native object lifetimes, legacy C++ scope, raw sentinels, and equivalent grid
addressing). Edition-specific language/data handling is selected at runtime from
the verified originals; equivalent English/Spanish source uses the English baseline. The
microfx core now builds independently, with Windows scalar/DIB layout assertions
and raw binary I/O, MSVC RNG, and millisecond clock contract checks. Its MFC
resource consumers now use runtime EXE archives instead of embedded game assets.
GDI text/image rendering, built-in bitmap fonts, and the window/control/pump libraries also build,
with explicit null video/audio backends for headless compatibility checks.

## Build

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
plus SDL2 console builds for Nintendo Switch (`desktop-adventures.nro`),
PlayStation Vita (`desktop-adventures.vpk`), and PlayStation Portable (`EBOOT.PBP`).
It builds both engines, runs only asset-free contracts on desktop hosts, and smoke-tests the
installed launcher. Linux's manifest enables X11 and ALSA; Wayland conformance
remains separate. Windows uses MSVC with `x64-windows-static` and
`-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` for the Release build.
These gates do not download games or prove original-game/device fidelity.
Linux vcpkg builds also need Autotools (including `autoconf-archive`), the X11
development headers, and standard compiler/build tools; CI lists its packages
explicitly in `.github/workflows/build.yml`.

### Console builds (Nintendo Switch, PS Vita, PSP)

Console builds automatically select SDL2 (`pkg-config` `sdl2` + `SDL2_mixer`),
default to `--ui console`, and auto-discover `indydesk/` and `yodesk/` game data
folders inside their platform data directory:

- **Nintendo Switch** (`devkitpro/devkita64`): `sdmc:/switch/open-desktop-adventures/`
- **PlayStation Vita** (`vitasdk/vitasdk`): `ux0:/data/open-desktop-adventures/`
- **PlayStation Portable** (`pspdev/pspdev`): `ms0:/PSP/GAME/open-desktop-adventures/`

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

### SDL2 and native MIDI

Select one SDL API per build; the default remains SDL3:

```sh
cmake -S . -B build-sdl2 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DODA_SDL_VERSION=2
cmake --build build-sdl2
ctest --test-dir build-sdl2 --output-on-failure
./build-sdl2/desktop-adventures --indydesk "/games/Indiana Jones"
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

### SDL3 native MIDI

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

The resource reader and core microfx tests also build without SDL3, OpenSSL, or FreeType:

```sh
cmake -S . -B build-resources -DODA_BUILD_LAUNCHER=OFF -DODA_BUILD_MICROFX_UI=OFF
cmake --build build-resources
ctest --test-dir build-resources --output-on-failure
```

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

## Original files and startup

Supply your own original games. They are never downloaded, copied into the
repository, embedded in binaries, or executed. Launch without arguments to choose
your original game folders, or supply them directly:

```sh
./build/desktop-adventures
./build/desktop-adventures --indydesk "/games/Indiana Jones"
./build/desktop-adventures --yodesk "/games/Yoda Stories"
./build/desktop-adventures --indydesk "/games/Indiana Jones" --yodesk "/games/Yoda Stories"
```

The first-run screen needs no original assets and uses the same desktop/console
window size as the games. Each game has a card with a status icon, its edition
and the selected folder (home directories shown as `~`, long paths shortened in
the middle). Choose either game's folder or both; each selection is immediately
fingerprinted and checked. Ready games turn green with their edition; invalid
data turns the card red and shows an error dialog. **Play** enables as soon as
one game is ready. **Remove** clears a selection, so one ready game can be
played even if the other folder needs repair. Keyboard Tab/Enter/Escape and
controller D-pad/LB/RB, confirm/cancel navigate the setup controls.

Open **Options > Game folders...** in the dual launcher or either game (the same
entries appear in the console pause menu) to edit these paths later.
It is the first Options entry, followed by a separator in the games only.
**Save** applies the changes; **Cancel** leaves both the configuration and the
running application unchanged. In a game, its own folder is labeled **Currently
playing - folder locked** and cannot be changed or removed; the other game's
folder remains editable. From the launcher, both folders are editable and saving
refreshes game selection immediately.

SDL3 desktop builds use a native folder dialog on Windows, Linux and macOS.
On SDL2, Android and browser builds, folder selection is unavailable: supply
paths with `--indydesk` / `--yodesk` instead. The screen explains this limitation.

Verified paths are saved in `OpenDesktopAdventures/launcher/games.cfg` under
SDL's per-user preference directory (for example
`~/Library/Application Support/OpenDesktopAdventures/launcher/games.cfg` on
macOS). Only paths are stored, not original assets. Each command-line game path
overrides that game's saved path; each omitted path independently uses its saved
value, even when the other game was passed explicitly. Successful command-line
launches remember verified paths too. `--help` does not read settings;
`--verify` uses the same fallback without opening a GUI or saving configuration.

Missing, moved, mismatched or corrupt game data opens the setup/repair screen
instead of launching that installation. A malformed configuration also opens
setup with an explanation; it is replaced only after Play succeeds. Cancelling
setup never changes saved paths. Configuration write failures stay visible and
do not report a successful Play.

Two installations open the game picker. A single installation skips
selection. Both engines run directly in `desktop-adventures`; no sibling
game executable is needed. Only the selected application's instance is constructed,
using the already verified EXE resource snapshot.
`ODA_BUILD_YODA=OFF` or `ODA_BUILD_INDY=OFF` disables that engine and its checks;
attempting to launch a disabled engine reports an error.

### English and Spanish editions

The same executable accepts either catalogued language for each game, detected
from the original EXE/data fingerprints rather than the folder name or OS locale.
No language flag or language-specific engine build is needed:

```sh
./build/desktop-adventures --indydesk "/games/original-game-spa"
./build/desktop-adventures --yodesk "/games/Yoda Spanish"
./build/desktop-adventures --indydesk "/games/Indy English" --yodesk "/games/Yoda Spanish"
```

Resources, speech and item names come from that edition's EXE and data. Spanish
gender tables drive the original article/adjective substitutions. Shared gameplay
uses the English implementation; only genuinely different edition behavior is
conditional. The launcher accepts mixed languages; each hero uses its own
edition's labels, while shared picker text is Spanish when both games are Spanish
and English otherwise. Full original-game replay parity remains a separate goal.

### Game picker

The picker is a small microfx application dressed as the games' own window:
menu bar, play area, inventory, locator, weapon slot and health meter on the
shared frame geometry. Its play area joins two real zones from your data files at a
shimmering rift: Indy by Jock's hut and the biplane, Luke in a Dagobah clearing
by Yoda's hut. Every tile, cursor, icon and sound comes from your originals; both
games' tiles share one 8-bit screen through a merged palette that keeps the
Windows static colors.

- Hover a hero or his inventory item to lean the rift his way
  and see the game's title in a speech bubble. Resting there briefly plays his
  game's flourish: Indy's MIDI fanfare or Yoda Stories' WAV. Switching games
  replaces the music after the same brief delay in either direction, without a
  per-game cooldown. Briefly crossing the other hero and returning does not
  interrupt or restart the current fanfare.
- Both worlds stay alive: the rift opens with Yoda Stories' Force sound, R2-D2
  swivels and beeps beside Luke, and a roaring jaguar peeks in at Indy's side
  just as often. These ambient sounds pause while a flourish plays.
- Click the hero (or the item, or the arrow), press Left/Right and Enter, or use
  the Game menu. Dragging the whip onto Indy or the lightsaber onto Luke works
  too; the other hero politely refuses the wrong weapon. Locator arrows are
  click-only: moving over them does not select a hero or trigger music.
- The chosen hero strikes with his own weapon frames and sound, the rift sweeps
  over the other world, and the window fades to black. The selected engine then
  takes over the same window without resizing and fades in
  on its original title screen.

Startup presents the complete splash before the first game tick. After a handoff,
the splash finishes fading in before its iris animation starts. Loading runs
unchanged; application timers begin their original intervals once presentation
is ready, rather than consuming splash frames while the window opens or fades.

`MfxHandOffWindow` keeps the SDL window across the two microfx applications;
native focus is carried to the new frame/view so game cursors work without
requiring the user to refocus the window.
Both engines and the picker use a 525x314 client: the same three-pixel raised
outer bevel, 288x288 playfield at (12, 12), 182x224 inventory at (307, 11),
and 16x224 scrollbar at (496, 11). The playfield-to-inventory gap is 7 pixels.
With the 19-pixel menu bar this is 525x333, or 1050x666 at the default 2x scale.
Locator, weapon/charge and health controls below the inventory remain game-specific;
game pixels, world coordinates, inventory capacity and mechanics are unchanged.
`src/common/game_layout.h` declares the shared `ODA_UI_*` positioning, margin,
bevel, row and lower-panel constants; both engines and the picker derive their
rectangles and drawing from those definitions.
Each `CWinThread::Run` ends by resetting window, menu, pump and CRT-seed state,
so the engine starts exactly as on a direct launch. If the picker cannot use the
data, the launcher falls back to the native selection dialog, as do builds
without both engines. Escape or Game ▸ Exit quits. `game_picker_core` (data
reader, palette merge, resource overlay) and `microfx_window_handoff` (two
applications sharing one SDL window) run without original files.

### Keyboard support in dialogs and menus

Original game controls are unchanged. The microfx UI also supports:

- Tab / Shift+Tab between visible, enabled dialog controls; arrow keys between
  buttons in the same control group. Focused text buttons show a dashed outline
  around their caption, rather than around the whole button.
- Space presses the focused button and activates it on release. Enter activates
  the focused push button or dialog default; Escape invokes Cancel where allowed.
  Disabled buttons cannot be activated with these shortcuts.
- Focused scrollbars/sliders use direction keys, Page Up/Down, and Home/End.
  Original speech controls keep their own arrow-key handlers.
- Alt plus an underlined letter activates a dialog or menu mnemonic from the
  supplied edition's resource text. Alt or F10 focuses the menu bar; arrows
  navigate, Enter selects, and Escape backs out. Duplicate menu mnemonics cycle
  between matches instead of executing an ambiguous command.
- The in-window fallback file picker supports Tab, arrows, Enter, and Space.
  Native OS file pickers retain their own keyboard controls.

Closing a modal restores the previous control's focus. Inventory drag/drop and
other original mouse-only gameplay actions still require a mouse with the
desktop keyboard bindings. Console-mode inventory/target controls are described
below. Original manuals use the portable help reader described below, not Windows Help.

### Console UI (`--ui console`) — in progress

`--ui desktop` (default) is the original window described above. `--ui console`
selects a mouseless 16:9 layout for game controllers or keyboard, in the same
executable:

- A 640x360 client without a menu bar. The 288x288 playfield sits at (36, 36);
  a 224x224 inventory at (357, 35) and the scrollbar at (588, 35) form the
  right-hand HUD, with each game's own locator/weapon/health controls centered
  below it. Positions come from the `ODA_UI_CONSOLE_*` definitions and
  `oda::layout::console_layout` in `src/common/game_layout.h`.
- The window uses the largest whole-pixel scale that fits the display
  (1280x720 at 2x, 1920x1080 at 3x); `YODA_SCALE` still overrides it.
- Original keyboard controls and accelerators keep working.
- Original whole-window coordinates (speech/wait boxes, overview sector clicks,
  drag-icon bounds) are translated to the active layout; desktop values are
  unchanged.

Game controllers work in both UI modes (SDL2 and SDL3). Controller input becomes
the same key presses, mouse input and menu commands a desktop player produces;
no game logic changes.

Hints automatically follow the last physical keyboard press or controller input,
including inside dialogs. Keyboard actions use keycaps; SDL-recognized Switch
Pro/Joy-Con controllers use Nintendo labels, and PlayStation controllers use
cross/circle/square/triangle plus L1/R1 and Options. Unknown controllers use Xbox
glyphs. Controller-generated keyboard events and button releases do not switch
the hints back. The choice carries across the picker-to-game handoff.

Controls stay positional: south/east/west/north are Xbox A/B/X/Y, Nintendo
B/A/Y/X, and PlayStation cross/circle/square/triangle. This does not swap the
confirm/cancel actions to match Nintendo's menu convention.

Console keyboard players retain the original movement/attack/push/map bindings
and can also use `Q` / `E` to select the previous/next inventory item and `I`
to use one. These keys need no modifiers on Spanish keyboards.
While targeting an item or choosing a map sector, arrows move the target,
Enter selects/drops, and Escape cancels/closes. Dialogs use arrows, Tab /
Shift+Tab, Enter and Escape (N for the middle No in Yes/No/Cancel prompts).
These extra gameplay keys are console-only.

The table below uses Xbox names; the on-screen glyphs use the active device.

| Button | Playing | Dragging an item | World overview | Dialogs and menus |
|---|---|---|---|---|
| D-pad / left stick | Move (8 directions) | Move target cursor | Move sector cursor | Arrow keys |
| A | Attack (Space) | Drop on target | Select sector | Enter |
| B | Hold push/pull (Shift) | Cancel drag | Close overview | Escape |
| X | Use selected item | Drop on target | Select sector | — |
| LB / RB | Select inventory row | — | — | Shift+Tab / Tab |
| Y / Back | Indy's map / Yoda's locator | — | — | — |
| Start | Pause menu (console UI) / original Pause command (desktop UI) | — | — | Escape |
| Right stick, RT, LT | Mouse pointer, left click, right click | ← | ← | ← |

Speech bubbles also use dialog bindings: Up/Down scroll when scroll buttons are
present, A confirms, and B or
Start closes. Yoda's custom speech loop uses these bindings in both UI modes,
without changing its original mouse behavior.

- "Use" is the original inventory click: most items start a drag, Indy's map
  and Yoda's locator open the overview. While dragging, the target cursor
  covers the playfield's tiles; moving right past its edge reaches the weapon
  slot, then the health slot. B releases the drag with the original rule that
  cancels a drag when the pointer reaches the inventory's right edge.
- Mouse-picked items can also be targeted, dropped or cancelled with controller
  or console keyboard controls. B/Escape cancels the item before walking again.
  Clicking the gameplay scrollbar keeps keyboard/controller focus on the game;
  option-dialog sliders still receive normal keyboard focus.
- Highlights (yellow frames) are drawn over each presented frame only; the
  game's own screen is unchanged.
- On the console UI a hint strip under the playfield shows what the controller
  does right now (playing, dragging an item, or the overview), in the
  edition's language. It is part of the same overlay.
- On the desktop UI, Start is ignored whenever the game disables Pause (for
  example during scripts).
- The right-stick pointer reaches every original mouse action, such as Indy's
  click-tile scripts.

Console UI dialogs and menus:

- **Pause menu** (Start, or Escape/F10 on a keyboard): the game's own menu
  commands laid out as columns without category headings, with the
  edition's original captions and the original enabled/checked states. The
  D-pad moves within and across columns; A runs the command exactly like a
  menu click, B/Start closes. The game is frozen while it is open, as it is
  behind every dialog, so the redundant Pause command is omitted.
- **Dialogs and message boxes** have no buttons. A (Enter) confirms and B
  (Escape) cancels, through the dialog's own OK/Cancel handlers; the footer
  names each action with the dialog's own captions (e.g. "A Aceptar
  B Cancelar"). Message boxes answer OK/Yes with A, Cancel/No with B, and the
  middle No of Yes/No/Cancel with X (or N). Remaining controls such as sliders
  keep their original values, start focused, and show a yellow focus frame; the
  panel is a HUD-style bevel with a centered title. Pause-menu and save-slot
  entries are flat list rows.
- **Save/Load World** use ten slots (`slot01.wld` … `slot10.wld`) in the same
  per-game state folder, written and read by the original save code. Load
  starts on the newest save and disables empty slots; saving over a slot asks
  first (as the original's overwrite prompt does).

- **Game picker**: with both games supplied, the picker uses the same 640x360
  layout (so the window keeps its size when a game starts). D-pad or arrows
  pick a game (Up/Left for Indy, Down/Right for Yoda), A/Space/Enter choose,
  and Start/Escape open its pause menu
  (Game ▸ Exit). A console-only hint strip shows selection,
  play and menu bindings with glyphs for the last-used input device.

Console mode opens windowed at the largest whole-pixel scale that fits the
display. `--fullscreen` (either UI) starts fullscreen and F11 toggles it: the
frame stays whole-pixel scaled and centered, with black borders, and mouse
input maps through the same transform. The console pause menu leaves out
"Hide Me!" (minimize), which has no meaning without a desktop.

Message boxes use the edition's language for their buttons (Spanish:
Aceptar/Cancelar/Sí/No, with S/N shortcuts), as a Spanish Windows would.

### Game manuals and Controls

**How to Play** / F1 opens an in-app reader for the original manual in either
UI mode. Supply `DESKADV.HLP` or `Yodesk.hlp` beside that game's EXE/data files;
filename casing is resolved like the other original assets. Manuals are not
bundled and are not required to start a game. A missing or unreadable manual
shows an error instead of silently doing nothing. No Windows Help installation
or external converter is needed.

The reader displays the original English or Spanish topics, font emphasis,
pictures and internal hyperlinks. The sidebar lists every indexed topic,
including Yoda's topics that otherwise used the Windows Help contents pane.
Original mouse-based instructions are left unchanged.
Reader chrome and reflowed topic text use the same native bitmap GUI size as
dialogs, retaining bold emphasis without enlarged font strikes.

- Left/Right selects the topic list or page; Up/Down browses topics or scrolls.
- The focus frame follows the active pane; the current topic remains selected
  when the page has focus.
- Tab / Shift+Tab (controller RB/LB) selects links; Enter/confirm opens one.
- Home opens contents; Backspace or Escape/cancel goes back, then closes.
- Page Up/Down and the mouse wheel scroll; topics and links can be clicked.
- Overflowing pages show a proportional vertical scrollbar. Drag its thumb or
  click its track to scroll; it disappears when the topic fits the viewport.
- Desktop mode also has Back, Home and Close icons. Console mode has no buttons
  and uses a device-aware footer.

**Controls** / Ctrl+U replaces the Windows-specific **Using Help** entry.
It explains this port's movement, inventory, targeting and menu controls
separately from the original manual, in the edition's language. All key/button
references use inline glyphs, including shortcuts, triggers, mouse buttons and
the footer. The Keyboard topic always shows keycaps. Game controller uses the
connected controller's Xbox/Nintendo/PlayStation glyphs, defaulting to Xbox/XInput
when none is connected; keyboard input does not turn that page into keycaps.
Other device-aware references follow the active input. Help and Controls show
navigation hints only in console mode, using keycaps for keyboard input and
controller glyphs for gamepad input.

Gameplay is paused while either reference is open, and previous focus is
restored when it closes. Game logic is unchanged.

This is a bounded reader for the supplied games' WinHelp 3.1/4.0 manuals, not a
general WinHelp emulator. Phrase-compressed text, table records, metafiles and
embedded Windows objects are unsupported. Windows macros are never executed;
macro/external-file links show an unsupported-link message. Container, picture
compression and malformed-input tests use synthetic data; optional original
manual and real-SDL viewer tests cover both games and editions.

Settings and saves use the per-game directory returned by `SDL_GetPrefPath`
(`OpenDesktopAdventures/indydesk` or `OpenDesktopAdventures/yodesk`), not the original installation.
Spanish editions use `indydesk-es` and `yodesk-es` instead, isolating their saves,
profiles and generation history from English data. The picker uses `picker`.
File dialogs start there. Asset filenames are resolved case-insensitively without changing
the process working directory; writes to original files are refused.

Native file-picker completion is synchronized even when SDL calls back on another
thread. Cancellation remains distinct from failure; failures show an error instead
of silently opening the fallback picker. Initial locations are not truncated.
Selected UTF-8 paths currently must fit the 1024-byte output buffer, including
their terminator; longer paths are rejected rather than saved under a shortened
name. `native_file_dialog_completion` checks these boundaries without opening OS
panels or requiring original assets.

To verify originals without opening a window:

```sh
./build/desktop-adventures --verify --indydesk "/games/Indiana Jones" --yodesk "/games/Yoda Stories"
```

Verification also exercises microfx's `CString::LoadString`, `LoadIconA`,
`LoadCursorA`, and `LoadBitmapA` consumers for each edition's effective resources,
reporting decoded string/icon/cursor/bitmap counts. Indexed 1/4/8-bit DIBs,
OS/2 core bitmaps, and the RLE4 bitmap found in Indy are handled in memory.
This checks resource consumption, not original UI rendering or gameplay.

Verification recognizes and gameplay accepts the catalogued English and Spanish editions. Unknown
EXEs, mixed-language data, modified files, missing audio, ambiguous filename
casing, and symlinks escaping the game folder are rejected with an error.
Filename matching is case-insensitive on all hosts; original files remain
read-only, and the launcher does not change the working directory.

Exit codes: `0` for normal game exit, successful verification/help, or selection cancellation,
`1` for invalid input, verification, resource, display, or disabled-engine errors.
Both in-process runtimes return their exit status directly.

| Game | Files checked per edition |
| --- | --- |
| Indy | 23: `DESKADV.EXE`, `DESKTOP.DAW`, 15 WAV files, 6 MIDI files |
| Yoda | 62: `YODESK.EXE`, `YODESK.DTA`, 60 distinct referenced WAV files in `SFX/` |

SHA-256 and byte sizes are recorded in [`assets/known-files.tsv`](assets/known-files.tsv).
Only runtime dependencies are checked, not installers, Windows DLLs, help files,
wallpaper, saves, or unused audio. The inventory follows data-file `SNDS`
references plus Indy's explicit audio filenames, including its legacy
`THEMW3.MID` fallback. Audio is required for verification even though this
headless verification does not play it. SDL3 builds use core WAV streams plus
SDL_native_midi; SDL2 builds use SDL2_mixer. No original WaveMix DLL or application
SoundFont is required. Native MIDI availability and instrument sound depend on
the OS/device; unavailable native MIDI is reported explicitly.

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
Its TTF inputs are pinned to revision `1333c17aa54f547025679ea05a37eee5a2a26429`.
SHA-256 and sizes are pinned in [`assets/known-fonts.tsv`](assets/known-fonts.tsv).
The generated [`mfxfont_bitmap.h`](src/common/microfx/src/gdi/mfxfont_bitmap.h)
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
clears the game resource cache. Most text uses build-generated MS W98 UI bitmap
strikes; both inventories use the original bitmap dataset restored from initial
microfx. Core, GDI,
and portable window/control/pump libraries build separately. Both engines
link the selected SDL display/input/WAV backend and their original MFC lifecycles.

SDL3 software cursors apply the original AND/XOR mask against the converted RGB
frame before scaling, including inversion and colored XOR. Game pixels and
palettes remain unchanged. `YODA_HWCURSOR=1` permits hardware cursors only when
their pixels are background-independent; other cursors retain exact software
composition. Backend shutdown restores the host cursor and its visibility.

The shipping target is **one executable containing both engines**. Both are now
linked into the launcher, without worker executables or process handoffs.
Help and verification do not activate a game application. Yoda-owned classes, functions,
and globals now live in `oda::yoda`, keeping them separate from Indy's original
names. Shared MFC/SDK APIs remain outside that namespace; game headers stay
private to engine translation units. See the
[single-executable migration plan](plan/native-engines.md#single-executable-target).
Yoda's tile-copy routines are portable C++; assembly and CPU/MMX probes are removed.

## Local engine checks

Synthetic tests need no original games. To opt into real-data startup checks:

```sh
cmake -S . -B build -DODA_TEST_YODESK_DIR="/games/Yoda Stories"
cmake --build build
ctest --test-dir build --output-on-failure
```

For bilingual integration, additionally set `ODA_TEST_INDY_DIR`,
`ODA_TEST_INDY_SPANISH_DIR`, and `ODA_TEST_YODA_SPANISH_DIR` alongside
`ODA_TEST_YODESK_DIR`. Then run
`ctest --test-dir build -R 'runtime_languages|game_picker_(spanish|mixed_)' --output-on-failure`.
The language tests switch English → Spanish → English in one process, generate
fixed-seed worlds, exercise original input and inventory handlers, and save/load
within each edition. Captures and saves remain in the build's `test-state` directory.

With Indy's originals and manual available, profile the Controls panel and full
redraw separately with
`ODA_TEST_HELP_BENCHMARK=1 ctest --test-dir build -R '^indy_keyboard_sdl_console$' -V`.
This reports mean milliseconds over ten redraws in the configured build type;
it is an opt-in benchmark, not a timing-sensitive pass/fail test.

For focused, asset-free cursor checks, use
`ctest --test-dir build -R '^sdl3_cursor_' --output-on-failure`. These read back
exact synthetic pixels through surface and renderer paths, including hardware
fallback, hotspots, clipping, pitch, and scaling. They do not prove original-game
cursor/frame parity.

The opt-in check verifies originals, invokes the actual Yoda application/data
loaders, generates a world, and records a startup framebuffer under
`build/test-state/yoda/`. It uses explicit null display/audio backends and isolated
test settings. It also checks that no application starts before selection and
that application/window/path state is released after shutdown. The
`oda-yodesk-check` binary is test-only and is not installed. Never commit those
generated captures, saves, or original files.

The same check follows a seeded opening through the original timer and keyboard
handlers, then exercises Save/Load with and without an equipped blaster. It uses
the original X-Wing exit to cover both city/backup and adventure-world storage.
A shared test-only picker checks selection, cancellation, and failure without OS
panels. Independent byte checks cover the mixed Win32/short format, inventory IDs,
weapon charges, and quest fields; visited-zone state and tiles survive reload.
Re-saves match except for the original elapsed-time sign reversal, and history
retains the original averaging. Generated `checked-*.wld` files stay in test-state
storage. These are port round-trip checks, not original-executable compatibility
or recorded original-game replay proof.

Indy's core and application-lifecycle checks are also opt-in:

```sh
cmake -S . -B build -DODA_TEST_INDY_DIR="/games/Indiana Jones"
cmake --build build
ctest --test-dir build -R '^indy_' --output-on-failure
```

It verifies original files and exercises the real animation/puzzle readers on
`DESKTOP.DAW`, preserving two-byte Win16 words, four-byte flags, and record/chunk
boundaries. It loads 1,144 tiles, 27 animations, and 157 puzzles in the supported
English edition. Synthetic checks additionally exercise the original bitmap
copy/clip/transparency behavior, surfaces larger than 64 KiB, and the original
signed 16-bit `biSizeImage` overflow.

The separate `indy_original_startup` check invokes the real Indy app, SDI
document/frame/view factories, original startup-bitmap deserialization and first
paint. It renders the title in the shared 525x314 client, loads 366 zones and the other original
collections, and exercises original world generation/reset. Captures/settings go
under `build/test-state/indy-startup/`; originals stay read-only. Its
`oda-indydesk-check` executable is test-only and is not installed.

That check also creates the original speech dialog, exercises typed edits and
bitmap-button subclassing, scrolls and accepts text, and checks client-relative
pixels and resource teardown.

It now drives the complete original world-entry sequence, selects the first
idle player frame, and moves one tile through the original keyboard/timer handlers.
A test-only headless file picker then drives the real Save/Load commands for
unarmed and equipped-weapon fixtures, including cancellation, changed live state,
inventory reconstruction, and restored-world entry. Generated `checked-*.WLD`
files stay in the isolated test-state directory. Independent byte checks cover
the Win16 header, map, inventory, and actor fields; re-saves match except for the
original elapsed-time sign reversal. Difficulty history retains the original
averaging on load. These are port round-trip checks, not proof that the original
Windows executable accepts the files or that the native OS picker is equivalent.

Both application checks also write `replay.txt` containing original-file
fingerprints, initial profile identity, settings, logical input messages, full
RNG state, and SHA-256 checkpoints for indexed client pixels, RGB palette colors,
and normalized saves. The opt-in determinism gates run each check in two separate
processes with fresh state folders and require identical traces:

```sh
ctest --test-dir build -R '_original_replay_determinism$' --output-on-failure
```

Configure the original-folder options above first. Reports remain under
`build/test-state/replay-indy/` and `replay-yoda/`; they contain hashes, not
extracted pixels or game data. These are scripted fixture checkpoints, including
controlled save-state mutations, not a general input-file replayer or an
original-game oracle. See [`plan/fidelity.md`](plan/fidelity.md) for boundaries.

### Optional original-code oracles

The local Yoda oracle executes the verified English EXE's actual x86 bitmap-copy
routines in Unicorn, not a second C++ model. It compares 168 synthetic cases with
240 original scalar/MMX executions, including bottom clipping, nonzero offsets,
unaligned strides, ignored opaque widths, transparency, and destination guards.
No Windows installation or original DLL is needed; no original bytes are bundled,
written out, or uploaded. This is scoped blitter evidence, not a game replay.

Indy's companion oracle runs the original Win16 NE routines with protected
16-bit descriptors, loader fixups, and huge-pointer selector arithmetic. Its
285 cases cover variable widths, right/bottom clipping, signed transparency
keys, 128 KiB surfaces, and carries between 64 KiB windows. Both probes share the
same synthetic-buffer protocol; game code is untouched.

Python 3.9+ and the pinned optional `tests/requirements-original.txt` are needed
only for these opt-in checks. Enable either oracle independently; this example
enables both using a separate Python environment:

```sh
python3 -m venv build-oracle-python
./build-oracle-python/bin/python -m pip install -r tests/requirements-original.txt
cmake -S . -B build -DODA_TEST_YODESK_DIR="/games/Yoda Stories" \
  -DODA_TEST_INDY_DIR="/games/Indiana Jones" \
  -DODA_TEST_YODA_X86_ORACLE=ON -DODA_TEST_INDY_X86_ORACLE=ON \
  -DPython3_EXECUTABLE="$PWD/build-oracle-python/bin/python"
cmake --build build --target yoda_bitmap_probe indy_bitmap_probe
ctest --test-dir build -R '^(indy|yoda)_original_bitmap_oracle$' --output-on-failure
```

Use the environment's `Scripts/python.exe` on Windows. Oracles are off by
default; native-build CI remains asset-free and runs only synthetic probe
protocol checks. The installed launcher has no Python/Unicorn dependency.

The same options also enable `indy_original_random_oracle` and
`yoda_original_random_oracle`. They compare original CRT RNG code and each game's
actual generation seed prefix against native methods: 20 boundary seeds, 256 CRT
draws per seed, and the first five generation draws, including the discarded one.
They also execute each complete original `randomPackedValue` method with 38
controlled time/clock/cursor inputs, comparing packed return bits and RNG state
through all three packing branches. The unmasked first draw and Win16 versus
Win32 seed widths remain unchanged.
The native probes use synthetic document/view graphs; no game data is needed for
their default CI checks.

```sh
cmake --build build --target indy_random_probe yoda_random_probe
ctest --test-dir build -R '^(indy|yoda)_original_random_oracle$' --output-on-failure
```

Indy retains Win16 seed truncation; Yoda retains full 32-bit magnitude, including
the original wrap at `INT32_MIN`. These are scoped RNG/seed checks, not complete world-generation comparisons or
proof that host clocks reproduce the original OS's time conversion and cadence.

For manual bring-up, run either game, observe its title/intro and File/Options
menus, then exit through the original confirmation. To exercise the same native
runtimes with isolated diagnostic settings instead of your normal preferences:

```sh
./build/native_engine_tests indydesk "/games/Indiana Jones" "/tmp/oda-indy-check"
./build/native_engine_tests yodesk "/games/Yoda Stories" "/tmp/oda-yoda-check"
```

For Indy pointer controls, open an Options submenu, select a setting, and close
its dialog with the mouse. In a long speech bubble, use Down to reach the final
line before clicking OK; the original game intentionally disables OK until then.
Releasing a dragged button outside it cancels the click. Menus cannot take
capture while a modal speech/settings dialog is open. Modal entry releases any
capture left by mouse navigation, so approaching a conversation by mouse does
not make its buttons unclickable.
After closing speech, the exposed view receives fresh pointer state before
another overdue game tick. Approaching an NPC by mouse, then closing speech
without moving the pointer, must not restart the conversation.

Speech bubbles retain the original bitmap button sizes and layout. Stock system
font metrics are separate from the dialog text font, keeping scroll/OK buttons
from overlapping. Indy's NE dialogs use the embedded 13-pixel Bold face identified
in the Windows 3.1 reference and derive layout units from it, rather than forcing
a fixed grid. Speech width, right padding and wrapping match that reference.
Controls appear only after layout completes, text is clipped to its edit window,
and hidden children do not leave stray labels/buttons.
Initial button focus supports arrow-key scrolling; focused, pressed and disabled
bitmap faces are rendered separately.

This diagnostic requires `BUILD_TESTING=ON`, is not installed, and opens a real
SDL window, using the SDL version selected for that build. The SDL2-only
`./build-sdl2/sdl2_audio_tests --play` diagnostic additionally plays a synthetic half-second
MIDI, verifies stop/restart and single playback, and checks backend ownership.
Passing a MIDI path after `--play` auditions that file briefly; do not commit
captures or original assets. Normal CTest checks load MIDI without audible playback.
Hosts without an available native MIDI device skip that device-dependent check;
explicit `--play` requests fail clearly rather than pretending to play.
Synthetic control checks require no original assets. Full adventure
replays, original-executable save compatibility, dialog fidelity, cursor
comparisons, and original timing/audio comparisons remain gates before declaring
the port accurate.

See [`plan/`](plan/README.md) for native engine integration, unchanged-mechanics
constraints, fidelity verification, resource/font integration, packaging, and
later Spanish support. A compiling port is not yet a behaviorally verified port.