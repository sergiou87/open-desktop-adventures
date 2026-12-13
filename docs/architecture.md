# Architecture

## Fidelity and portability

Game mechanics are unchanged; game source edits are platform/ABI adaptations
(Win16/Win32 field widths, native object lifetimes, legacy C++ scope, raw sentinels, and equivalent grid
addressing). Portable sources omit decompilation-only symbol-phase reservations and volume
fillers; [indydesk-decomp](https://github.com/sergiou87/indydesk-decomp) and
[yodesk-decomp](https://github.com/sergiou87/yodesk-decomp) remain the byte-matching references.

Edition-specific language/data handling is selected at runtime from
the verified originals; equivalent English/Spanish source uses the English baseline.
Indy's typed speech/dialog controls and bitmap buttons use native C++
ownership and window-client drawing coordinates.

## Resource reader (`src/common/resources`)

`src/common/resources` is independent of MFC, SDL, and Windows. It reads Indy NE
and Yoda PE containers, preserves numeric/named resources and language IDs, and
normalizes NE strings, menus, dialogs, and accelerators to Win32 forms. Image
payloads are retained for decoding by microfx. No extracted resources
are written to disk. EXE fingerprinting and parsing share the same bounded
in-memory snapshot, so resource consumers cannot accidentally reopen different
bytes after verification.

## microfx (`src/common/microfx`)

`src/common/microfx` was borrowed from
[shinyquagsire23/Yodecomp](https://github.com/shinyquagsire23/Yodecomp), whose
top-level license is CC0. Its embedded resource-blob dependency has been removed.
The microfx core builds independently, with Windows scalar/DIB layout assertions
and raw binary I/O, MSVC RNG, and millisecond clock contract checks.

- `MfxResourceScope` owns the selected EXE archive and decoded shared handles for
  one runtime; ending its lifetime clears the game resource cache.
- Most text uses build-generated MS W98 UI bitmap strikes; both inventories use
  the original bitmap dataset restored from initial microfx.
- Core, GDI, and portable window/control/pump libraries build separately, with
  explicit null video/audio backends for headless compatibility checks.
- Both engines link the selected SDL display/input/WAV backend and their original
  MFC lifecycles.

## Cursors

SDL3 software cursors apply the original AND/XOR mask against the converted RGB
frame before scaling, including inversion and colored XOR. Game pixels and
palettes remain unchanged. `YODA_HWCURSOR=1` permits hardware cursors only when
their pixels are background-independent; other cursors retain exact software
composition. Backend shutdown restores the host cursor and its visibility.
In console mode (`--ui console`), the cursor is always hidden on every platform.

## Single executable

The shipping target is **one executable containing both engines**. Both are linked
into the launcher, without worker executables or process handoffs.
Help and verification do not activate a game application. Yoda-owned classes, functions,
and globals live in `oda::yoda`, keeping them separate from Indy's original
names. Shared MFC/SDK APIs remain outside that namespace; game headers stay
private to engine translation units. See the
[single-executable migration plan](../plan/native-engines.md#single-executable-target).
Yoda's tile-copy routines are portable C++; assembly and CPU/MMX probes are removed.
