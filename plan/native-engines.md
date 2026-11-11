# Native engine integration

## First audit

The current build links the English Yoda engine into `desktop-adventures` and
dispatches it directly using SDL3 display/input and core WAV streams.
Original data loading/title rendering, world generation, the first scene/briefing,
and exit work.
Headless checks use explicit null backends and separate state directories.
Indy integration and full original-game equivalence remain pending. There is no
installed Yoda worker executable; only the headless diagnostic remains separate.
Indy's complete engine now builds as `oda_indy_engine`, retaining its independently
testable `oda_indy_core`. Its real MFC lifecycle renders the title, loads original
data, and generates worlds in a headless check. It is not yet a playable launcher
option, and the diagnostic executable is not installed as a worker.

Before integration, inventory every platform dependency and distinguish it from
game logic. Relevant observations from the current sources:

| Area | Evidence | Required work |
| --- | --- | --- |
| Indy ABI | `GAME.H`, `PUZZLE.H`, `TILE.H`, `DESKDOC.H`, `ZENTITY.H`, `ZACTION.H`, `DOCDATA.INL`, `DOCSAVE.INL` | Record/document/map/entity/script words and transfers now use `SHORT`; long scalars use `LONG`/`ULONG`/`DWORD`. RNG seeds retain Win16 truncation, and native objects are not packed. Replay/save/arithmetic equivalence still needs proof; compilation is not that proof. |
| Yoda ABI | `TILE.H`, `ZENTITY.H`, `DESKDOC.CPP` | Original Win32 `long` is 32 bits; macOS/Linux LP64 `long` is 64 bits. Fix field widths and arithmetic without changing algorithms. |
| Indy MFC | `DESKDOC.CPP`, `DESKVIEW.CPP`, `SPEECH.CPP` | Real entries now use native maps/factories with original IDs/handlers; segmented metadata/packing is removed. SDI opening, modeless loading dialogs, message peeking and validation are wired. Typed interactive dialog/control and lifetime behavior still need native playthrough checks. |
| Yoda drawing | `BMPCOPY.CPP` | Portable C++ now replaces the original x86/MMX loops. CPU probing, assembly files, and MMX-only declarations are removed. Preserve original clipping and fixed-width row behavior; full pixel/replay comparison remains a fidelity gate. |
| WinG | `indydesk/WINGAPI.H`, `microfx/include/mfxwing.h` | The game's top-down 8-bit RGB calls now use portable GDI objects directly. No original DLL is needed. Broader format/query support and exact halftone palette parity remain open. |
| Source composition | `yodesk/SPEECH.CPP`, `ZENTITY.CPP` | Some `.CPP`/`.INL` files are included by another translation unit. Use explicit source lists, not a glob that introduces duplicate definitions. |
| Paths | Both `DESKCPP.CPP` files, microfx `CFile`/profile code | Indy uses cwd; Yoda uses module filename. Supply validated asset roots through platform adapters rather than copying files next to binaries or globally changing cwd. |

## Integration order

Completed prerequisites: Windows scalar and DIB resource layout assertions,
raw 16-/32-bit binary I/O fixtures, a known MSVC RNG sequence plus wrapping/seed
checks, and wall-clock millisecond/present-hook checks. UI message-box
implementations live separately so core tests need no fake window implementation
or proprietary font bytes. These checks cover compatibility contracts, not game
object layouts or proof against an original game replay.

The runtime resource bridge is also complete: `MfxResourceScope` owns one
`ExecutableResources` archive and its decoded handles, with explicit language
selection and lifetime cleanup. `CString::LoadString`, numeric/named
`LoadIconA`/`LoadCursorA`/`LoadBitmapA`, and raw `MfxFindResourceData` now use that
archive; no embedded `.res` array or fake string-table fallback remains.
The launcher exercises these consumers during verification, including both
catalogued Spanish editions without enabling Spanish gameplay.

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
- The launcher passes the selected, verified installation straight to the
  in-process runtime. `CDeskcppApp` is scoped to the call, not constructed
  globally before `main`; help/verification/selection do not activate it.
  `ExitInstance` runs while application, file roots, and resources are still
  alive, then application destruction clears the MFC app pointer.
- SDL backends balance their own video/gamepad/audio subsystem references
  rather than calling global `SDL_Quit`. Launcher-owned SDL survives backend
  shutdown. Failure paths also release only backend-owned references; the
  launcher owns final SDL cleanup.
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
Its visible game client is 525x310. Real macOS and SDL dummy startup/exit paths
have been exercised, including the first briefing's close button and original
exit confirmation under address/undefined-behavior sanitizers. This is not a
recorded adventure replay or Windows/Linux conformance claim.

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
3. Finish the single-executable architecture below. Yoda's worker handoff is
   removed, application startup is scoped, and its symbols are namespaced.
   Bring Indy in through its own private implementation/runtime entry, keeping
   runtime-class records and application activation separate; do not restore
   permanent separate executables. Preserve exit/error reporting.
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

- An explicit source list compiles the original bitmap family plus animation,
  tile, and puzzle primitives. Tile construction/destruction moved unchanged
  from `ZENTITY.CPP` to `TILE.CPP` so those real types can still link independently
  from the complete document/script engine.
- `SHORT` preserves signed 16-bit animation fields/frame IDs and puzzle
  IDs/values/text lengths. `DWORD` preserves 32-bit tile/puzzle flags. Native
  object pointers and `CString` use native alignment; original object packing
  is not mistaken for the individually serialized record layout.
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
  offsets. Indy audio/MIDI sequencing is not yet integrated.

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
- Loads 1,144 tiles, 366 zones, 27 animations, and 157 puzzles, captures a 509x314
  title, and exercises the original reset/world-generation path. The original
  `OnDraw` increments `loadCount` before calling `loadGameData`, which increments
  it again: the initialized guard is **2**, not a count of loader invocations.
  Do not call `loadGameData` again merely to inspect startup.

Next: verify typed interactive dialog/control and native lifetime behavior,
intro/input, WAV/MIDI sequencing and save round-trips before adding the Indy
entry to the launcher. Keep those checks separate from recorded original-versus-
port fidelity comparisons; the headless result is not a claim of full gameplay.

## Single-executable target

**Required shipping architecture: one `desktop-adventures` executable** containing
both engines, dispatching only the selected game. Static engine libraries are
build artifacts, not separate installed applications. Headless checks may remain
separate test binaries, but per-game worker executables must not ship.

**Completed for Yoda:** direct in-process dispatch, selected-only application
construction, reuse of the verified EXE snapshot, scoped resources/storage,
balanced SDL subsystem ownership, and removal of worker spawning/install rules.
Yoda symbols now live in `oda::yoda`, with independent MFC runtime-class records
and message maps proven against same-named foreign classes. The headless
diagnostic still invokes the same runtime entry without a display.

**Remaining before combined Indy/Yoda packaging:** interactive Indy runtime
integration, dialog/input/audio/save verification, and real dual-engine selection
checks. Indy now has scoped headless startup. Only one engine runs per invocation;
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
SDL3 into the same process. Indy needs WAV plus MIDI and may need a user-supplied
or freely redistributable soundfont; Yoda uses WAV files in `SFX`. Match WaveMix
channel/LRU/loop semantics and MCI sequencing rather than changing game calls.

Next exit gate: both English games start through the real original application
lifecycle using user-owned assets, with reproducible data/RNG checks and explicit
documentation of any remaining fidelity gaps.
