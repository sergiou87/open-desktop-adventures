# Controls, Console UI & Game Manuals

## Keyboard support in dialogs and menus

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

## Console UI (`--ui console`)

`--ui desktop` (default on desktop PCs) is the original 525x314 window with a menu bar.
`--ui console` (default on consoles and detected handheld PCs such as Steam Deck, ROG Ally,
Legion Go, MSI Claw, and Steam Big Picture / Gamescope sessions, along with borderless
fullscreen by default) selects a mouseless 16:9 layout for game controllers or keyboard, in
the same executable. On desktop and handheld PCs, you can also switch live between `Desktop`
and `Console` from **Options → Display options → Layout** (saved in `display.cfg`; an explicit
`--ui` flag overrides the saved choice for that run):

- A 640x360 client without a menu bar. The 288x288 playfield sits at (36, 36);
  a 224x224 inventory at (357, 35) and the scrollbar at (588, 35) form the
  right-hand HUD, with each game's own locator/weapon/health controls centered
  below it. Positions come from the `ODA_UI_CONSOLE_*` definitions and
  `oda::layout::console_layout` in [`src/common/game_layout.h`](../src/common/game_layout.h).
- The mouse cursor is always hidden in console mode on every platform.
- The window uses the largest whole-pixel scale that fits the display
  (1280x720 at 2x, 1920x1080 at 3x); `YODA_SCALE` still overrides it.
- Original keyboard controls and accelerators keep working.
- Original whole-window coordinates (speech/wait boxes, overview sector clicks,
  drag-icon bounds) are translated to the active layout; desktop values are
  unchanged.

| Indiana Jones (Console UI) | Yoda Stories (Console UI) |
| :---: | :---: |
| ![Indiana Jones in console UI](images/console/indy.png) | ![Yoda Stories in console UI](images/console/yoda.png) |

### Game controllers & console keyboard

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
| Right stick | Attack in pressed cardinal direction (N/S/W/E) | — | — | — |
| RT, LT | Left click, right click | ← | ← | ← |

Speech bubbles also use dialog bindings: Up/Down scroll when scroll buttons are
present, A confirms, and B or Start closes. Yoda's custom speech loop uses these
bindings in both UI modes, without changing its original mouse behavior.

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

### Console UI dialogs, menus, and fullscreen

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
  and Start/Escape open its pause menu (Game ▸ Exit). A console-only hint strip
  shows selection, play and menu bindings with glyphs for the last-used input device.

<p align="center">
  <img src="images/console/dual-launcher.png" alt="Dual game picker in console UI" width="640">
</p>

Console mode opens windowed at the largest whole-pixel scale that fits the
display. `--fullscreen` (either UI) starts fullscreen and F11 toggles it: the
frame stays whole-pixel scaled and centered, with black borders, and mouse
input maps through the same transform. The console pause menu leaves out
"Hide Me!" (minimize), which has no meaning without a desktop.

Message boxes use the edition's language for their buttons (Spanish:
Aceptar/Cancelar/Sí/No, with S/N shortcuts), as a Spanish Windows would.

## Game manuals and Controls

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
