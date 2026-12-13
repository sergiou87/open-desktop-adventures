# Native engine integration

## First audit

The current build links both engines into `open-desktop-adventures`, with runtime
English/Spanish edition selection, and
dispatches the selected engine directly using SDL3 display/input and core WAV streams.
Original application startup, data loading/title rendering, world generation,
and exit are wired. Yoda's first scene/briefing and WAV playback also work.
Headless checks use explicit null backends and separate state directories.
Full original-game equivalence remains pending. There are no installed
per-game worker executables; diagnostics remain separate test-only binaries.
Indy's complete engine now builds as `oda_indy_engine`, retaining its independently
testable `oda_indy_core`. Its real MFC lifecycle renders the title, loads original
data, and generates worlds in a headless check. Its scoped native runtime now
runs through the launcher as well. Both SDL2 and SDL3 have native MIDI paths without a bundled bank.

Before integration, inventory every platform dependency and distinguish it from
game logic. Relevant observations from the current sources:

| Area | Evidence | Required work |
| --- | --- | --- |
| Indy ABI | `GAME.H`, `PUZZLE.H`, `TILE.H`, `DESKDOC.H`, `ZENTITY.H`, `ZACTION.H`, `DOCDATA.INL`, `DOCSAVE.INL` | Record/document/map/entity/script words and transfers now use `SHORT`; long scalars use `LONG`/`ULONG`/`DWORD`. RNG seeds retain Win16 truncation, and native objects are not packed. Replay/save/arithmetic equivalence still needs proof; compilation is not that proof. |
| Yoda ABI | `TILE.H`, `ZENTITY.H`, `DESKDOC.CPP`, `ITEMS.INL` | `LONG`/`ULONG` retain original Win32 widths on LP64 hosts. Save/Load checks cover mixed short/Win32 records and both world-storage modes. Original-executable interoperability and replay/arithmetic equivalence remain unproven. |
| Indy MFC | `DESKDOC.CPP`, `DESKVIEW.CPP`, `SPEECH.CPP` | Real entries now use native maps/factories with original IDs/handlers; segmented metadata/packing is removed. SDI opening, loading dialogs, typed edits/scrollbars/buttons, bitmap-button subclassing, client DCs, and native lifetimes are wired. Full playthrough/UI parity remains unproven. |
| Yoda drawing | `BMPCOPY.CPP` | Portable C++ now replaces the original x86/MMX loops. CPU probing, assembly files, and MMX-only declarations are removed. Preserve original clipping and fixed-width row behavior; full pixel/replay comparison remains a fidelity gate. |
| WinG | `indydesk/WINGAPI.H`, `microfx/include/mfxwing.h` | The game's top-down 8-bit RGB calls now use portable GDI objects directly. No original DLL is needed. Broader format/query support and exact halftone palette parity remain open. |
| Host symbols | `microfx/include/windows.h`, `mmsystem.h` | Emulated Win32/WinMM functions use C++ linkage, separate from SDL's real C-linkage OS imports. Backend/extension and WaveMix C interfaces retain their existing linkage. Do not mask collisions with permissive linker flags or pass emulated handles to the OS. |
| Source composition | `yodesk/SPEECH.CPP`, `ZENTITY.CPP` | Some `.CPP`/`.INL` files are included by another translation unit. Use explicit source lists, not a glob that introduces duplicate definitions. |
| Paths | Both `DESKCPP.CPP` files, microfx `CFile`/profile code | Indy uses cwd; Yoda uses module filename. Supply validated asset roots through platform adapters rather than copying files next to binaries or globally changing cwd. |

## Integration order

Completed prerequisites: Windows scalar and DIB resource layout assertions,
raw 16-/32-bit binary I/O fixtures, a known MSVC RNG sequence plus wrapping/seed
checks, and wall-clock millisecond/present-hook checks. UI message-box
implementations live separately so core tests need no fake window implementation
or proprietary font bytes. These checks cover compatibility contracts, not game
object layouts or proof against an original game replay.

Optional local [original-code RNG checks](fidelity.md#original-code-rng-and-seed-oracles)
now compare both CRT streams, initial generation seed/draw prefixes, and complete
packed seed selection with controlled time inputs. Yoda's
minimum-signed seed magnitude uses defined unsigned arithmetic to retain the
original x86 wrap; Indy retains its Win16 narrowing and original seconds/clock
read order. Full generation, real OS clock conversion/cadence and adventure
replay equivalence remain separate gates.

The runtime resource bridge is also complete: `MfxResourceScope` owns one
`ExecutableResources` archive and its decoded handles, with explicit language
selection and lifetime cleanup. `CString::LoadString`, numeric/named
`LoadIconA`/`LoadCursorA`/`LoadBitmapA`, and raw `MfxFindResourceData` now use that
archive; no embedded `.res` array or fake string-table fallback remains.
The launcher exercises these consumers during verification, including both
catalogued Spanish editions. Both languages now use the same linked engines.

### Shared window layout

Both engines and the picker derive their client, playfield, inventory, scrollbar,
bevels, and lower-panel geometry from `ODA_UI_*` macros in
`src/common/game_layout.h`. The common client is 525x314, with a 288x288 view at
(12,12), seven 32-pixel inventory rows across a 182-pixel panel, and matching
7-pixel gaps and three-pixel outer bevels. Lower locator/weapon/charge/health
arrangements retain each game's own appearance. The menu adds 19 pixels above
the client, so an application handoff no longer changes native window dimensions.

Yoda's present/checkerboard destinations and speech child-control offsets follow
the new playfield origin. Inventory drag limits follow panel edges rather than
old absolute cutoffs. Bilingual layout checks cover actual client rectangles,
bevel pixels, redraw boundaries, speech alignment, real-SDL inventory/scrollbar
hit targets and weapon drops; gameplay and serialized world coordinates stay intact.

### Runtime language integration

`MfxRuntimeScope` owns the detected `oda::Language`; ending the scope restores
the default English state. Engine runtimes bind the corresponding EXE resource
language. English state paths remain unchanged; Spanish uses per-game `-es`
directories so saves and generation history cannot silently cross editions.

The `_SPANISH` audit retained English declarations, temporaries, statement order,
and translation-unit composition wherever the branches were equivalent. Runtime
differences are limited to `TGEN` grammatical gender data, article/adjective
agreement, Yoda's speech edit style, and Yoda's edition-specific floor-interaction
classification. Both editions share a command-text buffer large enough for 2048
bytes plus a terminator. Windows-1252 menu/dialog conversion preserves Spanish
accents; the already checked-in font bitmaps contain those glyphs.

`indy_runtime_languages` and `yoda_runtime_languages` load English, then Spanish,
then English again in one process. They cover original startup and gender tables,
fixed-seed world generation, keyboard movement, inventory, original save/load
handlers, and item-name agreement through the original script and speech handlers.
Picker tests cover both Spanish and both mixed-language combinations.
These are port conformance checks, not proof of complete original-game parity.

GDI now draws embedded, build-generated MS W98 UI glyph bitmaps and composes indexed
images using their AND/XOR planes, preserving palette indices for transparent
pixels. Synthetic checks cover exact glyph/background/clipping output and the
mask truth table. The window layer is exercised through frame/view wiring,
message-map argument decoding, command routing, posted input, dirty painting,
timers, and teardown. This is not a claim that every borrowed MFC stub is now
complete, nor a substitute for original-game comparisons.

See [fonts.md](fonts.md) for the selected font source, compile-time conversion
and embedding, and remaining metric/rasterization fidelity gates. Fonts are not
runtime parameters and require no runtime files or FreeType.

## English Yoda bring-up completed

- `LONG`/`ULONG` preserve original Win32 serialized fields and seed arithmetic on
  LP64 hosts. Decimal history formatting explicitly passes host `long` values.
- The portable tile blitter follows the original scalar x86 path: fixed
  32-byte rows even when width is 28, original bottom clipping, and transparent
  key handling. All original game transparency calls use key zero. The verified
  C++ implementation now lives directly in `BMPCOPY.CPP`; no assembly or MMX
  probing path remains. Architecture-specific optimization is left to the
  compiler without changing copy semantics.
- The optional local [original-code bitmap oracle](fidelity.md#yoda-win32)
  now compares the complete English scalar/MMX copy methods on synthetic buffers.
  This is scoped routine evidence, not full GDI/frame or gameplay equivalence.
- Legacy flat `worldCells[0][index]` accesses now use the same row/column cell;
  zone-array casts preserve opaque `-1` sentinel bits without invalid C++
  base-pointer adjustments. No extra bounds clamp, RNG draw, or game-rule fix
  was introduced.
- Temporary GDI wrappers are stable borrowed per-handle objects, not a recycled
  eight-object ring. DCs have a real non-owning stock font. This fixes a
  sanitizer-proven startup use-after-free while restoring selected objects.
- DIB logical width is separate from row pitch: the 525-pixel view has a
  528-byte stride, not a widened/stretched 528-pixel game view. GDI, menu/frame
  composition, BMP output, and SDL presentation honor pitch. Menu chrome keeps
  the same logical width so composition cannot silently omit the bar or leave
  mouse hit-testing shifted by its height.
- WaveMix uses pointer-sized opaque native handles and the packed native
  parameter layout, not hardcoded Win32 offsets. Its existing mixing policy
  is retained. Playback failures propagate error status.
- `MfxRuntimeScope` supplies the logical original module/data root and a
  separate writable profile/save root. Asset lookup normalizes Windows
  separators/casing without `chdir`; original writes and relative traversal
  are refused. Profile/file-picker paths use per-game user storage.
- Shutdown destroys view/control HWNDs and then releases document-owned data
  while path/resource scopes still exist.
- Captured mouse movement reaches its capture owner without `WM_SETCURSOR`,
  matching Windows. This keeps cursor-only animation updates out of the
  interval before the original walking heartbeat wraps its frame counter.
- Original `.HLP` manuals are read as bounded data by `resources/winhelp.cpp`;
  `mfxhelp.cpp` supplies a modal topic/link/image reader in both UI modes.
  Controls replaces Windows-specific Using Help, including the Win16 command-id
  alias. Original game sources and manual assets are not rewritten or bundled.
- Authored Controls text uses inline glyph runs, with fixed keyboard references
  and live device-aware bindings, mouse buttons and triggers. The controller
  reference follows connected hardware, not keyboard activity, with Xbox fallback.
  Glyph markup is
  never interpreted in original manual text. Cached glyphs share the hint renderer.
- Controller repeats run only after pending physical input is processed, so a
  button release queued during a slow redraw cannot become an extra menu step.
- Yoda's original speech loop is reported as a controller dialog context while
  its conversation is active. Directions scroll, confirm/cancel close, and
  Start cancels instead of opening the gameplay menu. This does not change
  modal depth, original speech filtering, timers or mouse-down dismissal.
  The game adapter consumes controller Up/Down when the corresponding speech
  scroll button is hidden, avoiding the original keyboard handler's unset
  short-speech scroll state without changing the engine or keyboard behavior.
  If a controller walk direction is released inside that loop, its release is
  also delivered after speech restores gameplay. This stops the restored
  walking mode before another heartbeat can bump the same NPC again, without
  changing the engine's conversation state or introducing a cooldown.
  Load World stays unavailable until the conversation closes, even if a focus
  change suspends the game. A queued load command cannot replace the world
  while the conversation and its caller still use it.
- Hint rendering retains a bounded set of palette/device-aware rows and copies
  clipped spans in bulk. GDI memoizes nearest-color indices per DC, checking the
  current logical/DIB palette including reserved flags before reuse. This avoids
  repeated glyph rasterization and palette scans during child recomposition,
  without suppressing original mid-handler animation/presentation hooks.
- Dialog keyboard routing respects `WM_GETDLGCODE`, resource tab/group order,
  visibility and enable state. Buttons use the original `BN_CLICKED` handlers,
  scrollbars send original `WM_HSCROLL`/`WM_VSCROLL` notifications, and nested
  modals restore prior focus. Menu mnemonics come from edition-specific EXE
  captions. This compatibility behavior adds no game input bindings.
- The launcher passes the selected, verified installation straight to the
  in-process runtime. `CDeskcppApp` is scoped to the call, not constructed
  globally before `main`; help/verification/selection do not activate it.
  `ExitInstance` runs while application, file roots, and resources are still
  alive, then application destruction clears the MFC app pointer.
- SDL backends balance their own video/gamepad/audio subsystem references
  rather than calling global `SDL_Quit`. Launcher-owned SDL survives backend
  shutdown. Failure paths also release only backend-owned references; the
  launcher owns final SDL cleanup.
- `--ui console` (runtime `oda::UiMode`) selects the 640x360 controller layout:
  document rectangles, frame size and the (absent) menu bar all come from
  `oda::layout::current()`. Backends fold controllers into neutral `MFXPAD_*`
  transitions; `mfxpad.cpp` maps them to the original keys/commands, with a
  dialog/menu mapping while modal; the right stick is a mouse pointer.
  `src/platform/controller_ui.inl` (included by each runtime) adds inventory
  selection, drag-target and overview cursors by synthesizing the original
  mouse input, drawing highlights through a present-time overlay. Console
  dialogs (`MfxDrawConsolePanel`), the pause menu built from RT_MENU
  (`MfxRunConsoleMenu`) and save slots (`MfxConsoleSlots`) live in microfx and
  only run with `--ui console`. The picker reads the same active layout.
- Yoda-owned declarations/definitions use `oda::yoda`; shared MFC, standard
  library, and WaveMix SDK declarations remain global. Implementation fragments
  close/reopen the namespace at include boundaries so no shared header is
  accidentally nested and no language branch is removed. Original runtime-class
  display names stay unchanged. Engine headers remain private to their own
  translation units; only the runtime entry crosses into the launcher.
- A synthetic second engine deliberately reuses `CDeskcppApp`, `CDeskcppDoc`,
  `CMainFrame`, document/world-file globals, and `WavePumpThread`. Its document
  factory/runtime-class checks and sound-command routing remain separate from
  Yoda's despite identical original class/handler names.

The provided English revision loads 2,123 tiles, 658 zone slots, and 205 puzzles.
Its visible game client uses the shared 525x314 layout. Real macOS and SDL dummy startup/exit paths
have been exercised, including the first briefing's close button and original
exit confirmation under address/undefined-behavior sanitizers. This is not a
recorded adventure replay or Windows/Linux conformance claim.

The opt-in application check now also drives the seeded opening and keyboard
movement, then Save/Load round trips in both city/backup and adventure-world
storage. The original X-Wing exit performs the storage switch. Armed/unarmed
fixtures check stream widths, restored inventory/quests/charges/zone state, picker
cancellation/errors, and re-entry through the original timers. Elapsed-time sign
reversal and history averaging are retained, not repaired. See
[fidelity.md](fidelity.md) for proof boundaries; original-EXE cross-loading and
full adventure replays are still required.

1. Add width/layout assertions for serialized records and focused binary I/O
   tests. Keep host pointers native; do not assume original object offsets remain
   valid on a 64-bit machine. Audit pointer casts, unaligned packed members,
   variadic calls passing `CString`, and any implicit Win16 truncation.
2. Compile microfx independently and fill missing API contracts with observed
   semantics. The borrowed implementation has stubs and behavior choices that
   are not automatically correct for these decompilations. The basic library
   build is complete; audit each additional contract reached by actual engine
   startup. Preserve MFC member-pointer ABI and legacy safe-handle null checks
   under optimized compilers.
3. Keep the single-executable architecture below. Both runtimes are scoped and
   private to their engines; Yoda symbols are namespaced. Runtime-class records
   and application activation stay separate. Do not restore permanent separate
   executables; preserve exit/error reporting.
4. When wiring each actual engine, bind its already validated archive before
   `InitInstance` and keep the `MfxResourceScope` alive until all game consumers
   and windows are destroyed. Do not reopen an unverified EXE or generate
   embedded resource C arrays.
5. Bring up data loading and title screens, then input/timers, world generation,
   dialogs, saving/loading, audio, and full gameplay, in that order.
6. Store settings and saves in per-game OS user-data directories. Never write
   INI files, logs, saves, or extracted assets into the supplied game folders.
   Preserve original serialization independently of storage location.

## Indy portability and headless startup completed

- The optional local [Win16 bitmap oracle](fidelity.md#indy-win16) compares
  original NE code with native C++ on 285 synthetic inputs, including huge-buffer
  selector carries and signed transparency keys. It does not replace full
  frame, WinG, or gameplay comparisons.
- An explicit source list compiles the original bitmap family plus animation,
  tile, and puzzle primitives. Tile construction/destruction moved unchanged
  from `ZENTITY.CPP` to `TILE.CPP` so those real types can still link independently
  from the complete document/script engine.
- `SHORT` preserves signed 16-bit animation fields/frame IDs and puzzle
  IDs/values/text lengths. `DWORD` preserves 32-bit tile/puzzle flags. Native
  object pointers and `CString` use native alignment; original object packing
  is not mistaken for the individually serialized record layout.
- Consume Indy's pending direction key at its declared `SHORT` width. A native
  `UINT &` alias spans the adjacent `noEvt` field, corrupting it and causing later
  keys to repeat the first direction. Real-SDL keyboard checks cover both engines
  and editions, including cardinal/diagonal arrows and keypad equivalents.
- The WinG calls used by Indy delegate to actual GDI DCs, DIB storage, color
  tables, and blits. The game's recommended format is top-down 8-bit RGB.
  `WinGGetDIBPointer` returns direct storage when its format-query parameter is
  null, as in every original call; non-null queries and unsupported formats
  fail explicitly rather than pretending to work.
- Bitmap surfaces use flat pointers and standard memory copies instead of
  huge/segmented addressing. Preserve Indy's requested-width rows, source
  stride, right/bottom clipping, and signed transparency key. Do not reuse
  Yoda's fixed-32-byte row semantics. Row fills cover surfaces larger than
  64 KiB, while `biSizeImage` deliberately retains the original signed Win16
  multiplication overflow. Allocation is based on actual dimensions/pitch,
  not that wrapped field.
- Native construction starts with empty handles and releases partial resources
  on failure. Failed bitmap creation cannot leave a deleted palette for the
  destructor to delete again.
- Portable WaveMix declarations are shared with Yoda; filenames are const
  input. This binds the native SDK packet contract, not original Win16 pointer
  offsets. WAV support is shared with Yoda; native MIDI uses OS instruments where enabled.

The opt-in English data check reads 1,144 tiles, 27 animations, and 157 puzzles
through core record types/readers while preserving chunk boundaries. It does
not invoke `CDeskcppDoc::loadGameData`, world generation, or application startup.
The common halftone palette remains the borrowed approximation; exact original
WinG palette/pixel comparison is still required, not implied by API bring-up.

The application check additionally:

- Constructs the original application only after binding verified resources
  and isolated storage. Original `InitInstance`, SDI creation, `Serialize`,
  first paint, complete data loading, and world generation run. `ExitInstance`
  releases view/frame/document state before the app and scopes disappear.
- Preserves MFC command/control IDs and handlers while replacing compiler-era
  tables and placement factories with portable MFC maps/factories. Resource
  controls for the modeless loading dialog are created by the same parser as
  modal dialogs and owned until destruction. Creation does not re-enter game
  drawing; invalid dialog input cannot close with `IDOK`.
- Uses asset-root paths instead of changing process cwd, skips obsolete Win16
  USER/GDI heap-percentage probes, and removes global app activation. CString
  varargs explicitly pass character pointers, and Win16 for-scope declarations
  are lifted without changing loop order.
- Initial zone-record reading is a real `Zone::read` method, not a call through
  an unrelated empty receiver-view class. Its byte transfers and control flow
  are unchanged; native C++ no longer invokes a member on the wrong object type.
- Keeps serialized words at 16 bits and long fields at 32 bits, including zone
  tiles/hotspots/entities, script instructions, map/save fields, and counts.
  Signed history formatting uses host `long` casts. Signed seed magnitude is
  computed without C++ overflow and then truncated to the original 16-bit
  `srand` argument; the stored seed remains 32 bits.
- Loads 1,144 tiles, 366 zones, 27 animations, and 157 puzzles, captures a 525x314
  title, and exercises the original reset/world-generation path. The original
  `OnDraw` increments `loadCount` before calling `loadGameData`, which increments
  it again: the initialized guard is **2**, not a count of loader invocations.
  Do not call `loadGameData` again merely to inspect startup.

## Indy interactive integration

- `run_indy` receives the verified installation snapshot, scopes paths/resources
  and the original application, then calls `InitInstance`/`Run`/`ExitInstance`.
  The launcher dispatches it directly, with a separate Indy preference directory.
  Shared SDL backend construction now also works when only Indy is enabled.
- Resource edits, scrollbars, and buttons have their real MFC types. Text exchange
  reads actual HWND text instead of casting unrelated generic controls. Horizontal
  scrollbars notify their original handlers on the correct axis.
- Bitmap buttons subclass the resource HWND, load caption-suffixed U/D/F/X faces,
  and use the real bitmap dimensions. Indy button bases are constructed/destructed
  once by normal C++; original handlers and resource IDs are unchanged.
- Client DCs alias screen pixels at the window's client origin while retaining
  root row pitch and the live palette. Window/client conversions and child movement
  honor client insets. Borderless speech dialogs retain their original style.
- Parent teardown destroys rebound child HWNDs before dialog-owned fonts and old
  control objects. Destroyed windows are checked against the live registry; queued
  input is removed before freeing a popup/dialog, including a menu mouse-up that
  previously reached a freed popup during sanitizer checks.
- Modeless loading-dialog creation/teardown paints overlays without invalidating
  the entire game view. A forced view paint during New World's zone reload was
  reading the old, freed loading zone before the original entry timer replaced it.
  Modal dialogs still explicitly repaint on entry/exit. No zone logic was changed.
- Synthetic checks cover typing/DDX, caption visibility, scrollbar notifications,
  subclass transfer, bitmap dimensions, geometry, palette sharing, and teardown.
  The original speech-dialog check scrolls and accepts long text.
- Native Cocoa startup/normal exit and an SDL dummy difficulty-slider/OK/menu-exit
  path, New World confirmation/reload, and the original view heartbeat/first entry
  step have been exercised under address/undefined-behavior sanitizers. Native Yoda
  intro, briefing dismissal, WAV submission, and normal exit were rerun after these
  shared changes. These are bring-up checks, not original-versus-port replay proof.

The original Indy application check now advances all eleven world-entry ticks and
the first idle tick, verifies the player frame, and moves exactly one tile through
keyboard/timer dispatch. A test-only headless video/file-picker backend exercises
the real Save/Load command maps with isolated paths, without replacing shipping
backends or modifying game handlers. Unarmed and machete-equipped fixtures cover cancellation,
signed seeds, quest/map words, duplicate inventory, visited-zone state/tiles,
weapon animation IDs, and loaded-world entry. Independent Win16 byte checks and
re-save comparisons preserve the original elapsed-time sign behavior and lossy
difficulty-history averaging. Native picker UI and cross-loading with the original
Windows executable remain unproven.

Next: exercise full Indy intro/input and actual effects, complete cross-platform MIDI support,
and verify original-executable save compatibility and original-versus-port replays.
Full edit caret/selection behavior and exact font/UI/cursor fidelity also remain open.

Pointer delivery now interleaves each backend event with queued-message dispatch,
in both the main loop and modal waits. Previously a whole event batch advanced
global cursor/button state before handlers ran, so later movement invalidated
button hit tests and capture began after the matching release had been routed.
Menus retain capture through button-up, and modal dialogs block menu activation.
Focused backend-event cases cover menu selection, nested modal close buttons,
cancelled drags and release over menu chrome. The original Indy speech fixture
now scrolls and accepts via real pointer/notification routing, not direct calls
to its handlers. No original game handlers or rules change.

When an Indy map hint opens or closes, the portable view repaints the overview
from the bitmap origin, not the scrolled room viewport. Microfx batches the
erase, view repaint, and child paint so dismissing a hint cannot present a blank
map between those steps. The SDL speech fixture probes presented pixels across
a town hint, including in immediate-presentation mode.

Indy's speech rendering now uses distinct stock-font contracts: a newly acquired
DC carries 16-pixel `SYSTEM_FONT` metrics, while the resource's 8-point GUI font
uses the embedded 13-pixel strike. This restores the original spacing for its
16-pixel bitmap buttons without changing `SPEECH.CPP` layout arithmetic.
Resource dialogs stay hidden through `OnInitDialog`, preventing caption/button
ghosts at temporary positions before subclassing and movement. Hidden ancestors
suppress descendant painting/hit-testing, edit glyphs use clipped client DCs,
and registry removal preserves surviving paint order.

The dialog manager sets initial tab-stop focus when requested; bitmap buttons
paint their original focused/down/disabled faces. A repeat-scroll button disabled
at the last page no longer emits an extra click on release. Local captures cover
one through five and eight lines, left/center/right anchors, both tail directions,
keyboard scrolling, held-button repeat, and closing through original handlers.
Generated captures stay in ignored test-state storage, not packaged game assets.

The supplied Windows 3.1 screenshot replaces the temporary 8-by-16 NE layout
guess with measured font evidence. Its first visible speech line matches all
529 ink pixels of the embedded 13-pixel **Bold** strike; the Regular strike was
the wrong dialog font role. NE dialogs now select that Bold face and derive
their base units from its alphabet extent and height: 7 by 13. PE dialogs keep
the existing Regular face. No fixed NE coordinate grid remains.

The original 120-dialog-unit speech template consequently has a 210-pixel
client width and a 190-pixel white body, with 5 pixels between the 16-pixel
button's right edge and the body's right edge. The text inset and text/button
gap are 8 and 14 pixels. Long-speech body height is 71 pixels; button positions
still use the separate 16-pixel stock DC metrics. These values match the
reference without changing `SPEECH.CPP`. Yoda's PE dialog sizing and independently
drawn speech layout are unchanged.

The reference also fits a 148-pixel first-line advance into the 147-pixel edit:
Win16 wrapping includes its right boundary, while painting remains clipped to
the actual client rectangle. A focused edge-word case and the five visible
reference lines cover that distinction. Captures contain a synthetic continuation
after the visible reference text; neither supplied screenshots nor original
game/font files are checked in. Matching this line and geometry does not establish
pixel identity for every glyph or every Windows font configuration.

Modal entry also releases the owner's existing mouse capture before creating
the dialog. Indy can reach a conversation while mouse navigation owns capture;
previously every speech click went back to that view and the modal filter
discarded it. A real-SDL fixture now opens original one-, five-, and eight-line
modal speech, with and without incoming view capture, then clicks Up, Down, and
OK through the original handlers. The asset-free modal fixture covers the same
capture transition.

Closing a modal queues a fresh `WM_MOUSEMOVE` for the newly exposed window,
using the current pointer location and actual mouse/modifier state. Windows
rehit-tests the pointer when an overlay disappears even without physical mouse
motion. Without that refresh, Indy's movement cleanup could retain its old
NPC navigation target after speech closed. The outer pump now dispatches only
one due timer before yielding to posted input and backend events; draining all
overdue timers synchronously could otherwise restart the conversation before
the refresh was handled. Original mouse handlers clear the navigation state;
no game-state reset, conversation cooldown, or original-code change is added.

The real-SDL fixture also approaches the seeded town's tutorial NPC, releases
the navigation click during original scripted speech, scrolls and closes it
without moving the pointer, then verifies idle gameplay survives subsequent
ticks without another conversation. Asset-free cases cover post-modal hover
delivery and input posted by one timer running before the next overdue timer.

Both engines' original `-14` MS Sans Serif inventory requests use the 16-pixel
Regular bitmap strike restored from the initial microfx dataset. Its 13-pixel ascent,
original character widths and glyph shapes match the native Windows reference;
scaling/hinting the smaller conversion was not enough. Only that inventory font
request selects the legacy strike, for both NE and PE games: speech, menus,
other generated fonts and original game drawing code remain unchanged.

## Native file-picker contracts

SDL documents that its [file-dialog callback](https://wiki.libsdl.org/SDL3/SDL_DialogFileCallback)
may run on another thread. Completion now copies the complete UTF-8 result before
release/acquire publication; SDL's thread-local error is consumed on the callback
thread. Callback file lists are not retained after return. Null lists mean failure,
empty lists mean cancellation, and oversized/empty selections fail explicitly.

The backend distinguishes selected, cancelled, unavailable, and error results.
Only unavailable permits the custom in-window fallback; errors produce a visible
message and preserve the original game handler's cancellation/state-restoration
path. Initial directories/default filenames use untruncated storage and explicit
directory separators. Selected paths still have a 1024-byte output limit and are
rejected, never truncated, when that limit is exceeded.

Asset-free tests cover exact-fit/overflow buffers, UTF-8 publication from worker
threads, error/cancel distinctions, and long initial locations. Original Indy
save/load fixtures also cover picker failures and distinguish unavailable fallback
from error handling. These do not replace native OS panel interaction or original-
executable save compatibility checks.

## SDL3 cursor composition

Software cursors now use the shared AND/XOR pixel contract against an ARGB frame,
before either surface or renderer scaling. This preserves inversion instead of
treating every set AND bit as transparency. Conversion does not alter game DIBs,
their row padding, or palettes. Monochrome values are XOR bits, independent of the
resource's palette ordering.

`YODA_HWCURSOR=1` remains available for background-independent images; cursors
requiring destination XOR use software composition. Hardware cursor resources
are released at backend shutdown, which restores the host's cursor/visibility.
System mode explicitly selects SDL's default cursor instead of keeping the last
hardware image. Synthetic surface/renderer readbacks and macOS Cocoa checks cover
the mask truth table, color XOR, hotspot/clipping/scale, hidden/system modes, and
hardware fallback. Original-game comparisons and other-host conformance remain
separate gates. SDL2 now uses the same RGB composition contract and includes a
scaled inversion readback check.

## SDL2 native MIDI bring-up

`ODA_SDL_VERSION=2` selects the existing SDL2 platform boundary for launcher and both
engines, while the default remains SDL3. A pinned, minimal SDL2_mixer 2.8.2 build
enables native MIDI on supported OS targets and disables bank-based MIDI decoders.
No application SoundFont or external patch set is supplied. Missing native MIDI
is explicit rather than silent; WAV playback remains available.

Launcher initialization/message-box return conventions and entry points are
adapted per SDL API. SDL2 backends balance their own video/audio references rather
than shutting down host SDL. Client cursor composition uses the same RGB AND/XOR
contract before scaling, without retaining obsolete software textures.

The shared MCI adapter resolves music through the scoped asset root, propagates
playback errors, keeps alias identity when stopping/closing, and frees sequencers
before backend teardown. Original game handlers and music requests are unchanged.
Native music plays once and can be stopped/restarted through the original contract.
Synthetic checks cover those contracts and OS-native load/playback without a
supplied bank; no audible playback is required during default CTest runs.

Local macOS testing uses SDL2-compat. Native SDL2, Windows MIDI, and other-host
behavior remain separate conformance gates. This is OS-dependent MIDI, not a
claim of identical instruments across platforms. SDL1.x support remains tentative.

## SDL3 native MIDI

The official [SDL3_mixer migration guide](https://wiki.libsdl.org/SDL3_mixer/README-migration)
points to the separate SDL_native_midi library as its extracted native-MIDI
replacement. SDL3 therefore keeps its existing core WAV streams and uses that
library for OS MIDI, without requiring SDL3_mixer or a SoundFont.

The source is pinned to commit `64236646bc50ba7a196c2cc05dad86f0bde3f55f` and a
verified archive hash. Only the required platform sources are compiled into a
static library, with the upstream license installed. Initial integration enables
macOS and Windows; Linux/ALSA and Haiku need further multi-song/device/lifetime
checks before enabling. Unsupported hosts retain WAV and report unavailable MIDI.
Upstream explicitly describes this library as lightly tested.

Native initialization is lazy, does not gate WAV availability, and is reset at
audio teardown. Song streams are owned by the adapter and closed on success or
failure instead of depending on platform-specific `closeio` behavior. The original
MCI alias/lifetime layer remains unchanged. Synthetic checks cover invalid/missing
files, repeated open/close, host SDL ownership, optional start/stop/restart/EOF,
and loading/freeing inactive songs while another plays. OS/device instruments are
not a cross-platform waveform oracle.

## Single-executable target

**Required shipping architecture: one `open-desktop-adventures` executable** containing
both engines, dispatching only the selected game. Static engine libraries are
build artifacts, not separate installed applications. Headless checks may remain
separate test binaries, but per-game worker executables must not ship.

**Completed for both engines:** direct in-process dispatch, selected-only application
construction, reuse of the verified EXE snapshot, scoped resources/storage,
balanced SDL subsystem ownership, and removal of worker spawning/install rules.
Yoda symbols now live in `oda::yoda`, with independent MFC runtime-class records
and message maps proven against same-named foreign classes. The headless
diagnostic still invokes the same runtime entry without a display.

**Remaining before release packaging:** complete dialog/input/audio/save
verification, real dual-engine selection checks, and replay-backed fidelity.
Only one engine runs per invocation;
returning to the selector and live game switching are not currently supported.

1. Keep Yoda-owned classes, functions, and globals in `oda::yoda` and engine
   headers private. Give Indy its own startup entry; namespace its implementation
   as needed without putting shared microfx/SDL/SDK declarations inside an engine
   namespace. Leave game algorithms and serialized representations unchanged.
2. Audit runtime-class registration and application globals as well as linker
   names when bringing in Indy. Keep Yoda's selected-only application lifecycle;
   keep Indy's global `theApp` removed too. Verification/help must not activate either
   engine's application.
3. Pass the selected, verified installation/resource snapshot directly into
   startup. Scope resource caches, file roots, profiles, and window/document
   teardown to that engine. Keep shared SDL ownership balanced.
   The initial requirement is one game per invocation, not live game switching.
4. Keep worker executables removed. Preserve one/both installation CLI options,
   selection cancellation, per-game writable storage, deferred Spanish handling,
   and explicit error/exit status.
5. Exercise each English engine independently and through the selector; check
   title/intro, input/audio, clean exit, asset isolation, and distinct settings.
   Verify installed output needs no per-game executable. Continue replay-based
   fidelity work independently of packaging.

## Timing, RNG, and audio

microfx already redirects `rand`/`srand` to the MSVC LCG and `clock()` to
monotonic milliseconds. Its LCG state now explicitly wraps at 32 bits on LP64
hosts. Verify these against each game's actual CRT, including
32-bit state wrapping, seed conversion, Win16 `RAND_MAX`, timer intervals, pause
accounting, and busy-wait animation visibility. Do not introduce a new timestep
or "improve" game scheduling.

Keep the video/input and sound backend contracts separate. Yoda now uses SDL3
core video/input/WAV streams. Do not link SDL2 and
SDL3 APIs into the same application; a compatibility implementation may use SDL3
internally. Native MIDI uses OS instruments without a bundled SoundFont:
SDL2_mixer for SDL2 and SDL_native_midi alongside SDL core WAV streams for SDL3.
Yoda uses WAV files in `SFX`. Match WaveMix
channel/LRU/loop semantics and MCI sequencing rather than changing game calls.

Next exit gate: both English games start through the real original application
lifecycle using user-owned assets, with reproducible data/RNG checks and explicit
documentation of any remaining fidelity gaps.
