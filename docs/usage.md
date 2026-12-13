# Original Files, Startup & Verification

## Supplying original games

Supply your own original games. They are never downloaded, copied into the
repository, embedded in binaries, or executed. Launch without arguments to choose
your original game folders, or supply them directly:

```sh
./build/open-desktop-adventures
./build/open-desktop-adventures --indydesk "/games/Indiana Jones"
./build/open-desktop-adventures --yodesk "/games/Yoda Stories"
./build/open-desktop-adventures --indydesk "/games/Indiana Jones" --yodesk "/games/Yoda Stories"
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
selection. Both engines run directly in `open-desktop-adventures`; no sibling
game executable is needed. Only the selected application's instance is constructed,
using the already verified EXE resource snapshot.
`ODA_BUILD_YODA=OFF` or `ODA_BUILD_INDY=OFF` disables that engine and its checks;
attempting to launch a disabled engine reports an error.

## English and Spanish editions

The same executable accepts either catalogued language for each game, detected
from the original EXE/data fingerprints rather than the folder name or OS locale.
No language flag or language-specific engine build is needed:

```sh
./build/open-desktop-adventures --indydesk "/games/original-game-spa"
./build/open-desktop-adventures --yodesk "/games/Yoda Spanish"
./build/open-desktop-adventures --indydesk "/games/Indy English" --yodesk "/games/Yoda Spanish"
```

Resources, speech and item names come from that edition's EXE and data. Spanish
gender tables drive the original article/adjective substitutions. Shared gameplay
uses the English implementation; only genuinely different edition behavior is
conditional. The launcher accepts mixed languages; each hero uses its own
edition's labels, while shared picker text is Spanish when both games are Spanish
and English otherwise. Full original-game replay parity remains a separate goal.

## Game picker

The picker is a small microfx application dressed as the games' own window:
menu bar, play area, inventory, locator, weapon slot and health meter on the
shared frame geometry. Its play area joins two real zones from your data files at a
shimmering rift: Indy by Jock's hut and the biplane, Luke in a Dagobah clearing
by Yoda's hut. Every tile, cursor, icon and sound comes from your originals; both
games' tiles share one 8-bit screen through a merged palette that keeps the
Windows static colors.

<p align="center">
  <img src="images/desktop/dual-launcher.png" alt="Dual game picker in desktop UI" width="640">
</p>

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
[`src/common/game_layout.h`](../src/common/game_layout.h) declares the shared `ODA_UI_*` positioning, margin,
bevel, row and lower-panel constants; both engines and the picker derive their
rectangles and drawing from those definitions.
Each `CWinThread::Run` ends by resetting window, menu, pump and CRT-seed state,
so the engine starts exactly as on a direct launch. If the picker cannot use the
data, the launcher falls back to the native selection dialog, as do builds
without both engines. Escape or Game ▸ Exit quits. `game_picker_core` (data
reader, palette merge, resource overlay) and `microfx_window_handoff` (two
applications sharing one SDL window) run without original files.

## Settings, saves, and file dialogs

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

## Headless verification & manifests

To verify originals without opening a window:

```sh
./build/open-desktop-adventures --verify --indydesk "/games/Indiana Jones" --yodesk "/games/Yoda Stories"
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

SHA-256 and byte sizes are recorded in [`assets/known-files.tsv`](../assets/known-files.tsv).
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
