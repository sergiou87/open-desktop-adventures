# Native engine integration

## First audit

The current build compiles the English Yoda engine and starts it through
`oda-yodesk`, a separate process using SDL3 display/input and core WAV streams.
Original data loading/title rendering, world generation, the first scene/briefing,
and exit work.
Headless checks use explicit null backends and separate state directories.
Indy integration and full original-game equivalence remain pending.

Before integration, inventory every platform dependency and distinguish it from
game logic. Relevant observations from the current sources:

| Area | Evidence | Required work |
| --- | --- | --- |
| Indy ABI | `DESKDOC.H`, `DOCDATA.INL`, `DOCSAVE.INL` | Original Win16 `int` is 16 bits and `long` is 32 bits. Serialized counts, arrays, save fields, signed conversions, and overflow need explicit-width treatment. A global textual replacement is not a proof of equivalence. |
| Yoda ABI | `TILE.H`, `ZENTITY.H`, `DESKDOC.CPP` | Original Win32 `long` is 32 bits; macOS/Linux LP64 `long` is 64 bits. Fix field widths and arithmetic without changing algorithms. |
| Indy MFC | `DESKDOC.CPP`, `DESKVIEW.CPP`, `SPEECH.CPP` | Hand-expanded MFC 1.x message maps, placement construction, near/far/segment annotations, and inline SDK headers differ from microfx's MFC 4.2 interface. Preserve routing and command IDs. |
| Yoda drawing | `DESKCPP.CPP`, `BMPCOPY.CPP` | Missing `CPUPROBE.H`/`BMPMMX.H` and x86 assembly must be replaced or gated. Prove scalar copies and transparency match actual assembly, including clipping and fixed-width row behavior. |
| WinG | `indydesk/WINGAPI.H` | Implement WinG over the portable DIB backend; original DLLs must not be required. |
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
  key handling. All original game transparency calls use key zero. MMX probing
  remains in non-portable source; native portable builds select equivalent
  scalar drawing rather than executing x86 assembly.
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
3. Link each game into its own runtime process initially. Both define
   `CDeskcppApp`, `theApp`, and similarly named classes; linking together would
   collide and sharing global MFC state would be unsafe. Keep launch handoff
   explicit and preserve exit/error reporting.
4. When wiring each actual engine, bind its already validated archive before
   `InitInstance` and keep the `MfxResourceScope` alive until all game consumers
   and windows are destroyed. Do not reopen an unverified EXE or generate
   embedded resource C arrays.
5. Bring up data loading and title screens, then input/timers, world generation,
   dialogs, saving/loading, audio, and full gameplay, in that order.
6. Store settings and saves in per-game OS user-data directories. Never write
   INI files, logs, saves, or extracted assets into the supplied game folders.
   Preserve original serialization independently of storage location.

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
