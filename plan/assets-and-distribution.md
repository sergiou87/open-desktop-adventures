# Assets, resources, and distribution

## Original files

Maintain a strict allowlist of known edition fingerprints. Treat the EXE, data,
and referenced audio as one coherent installation; reject mixed editions,
missing files, ambiguous case-insensitive names, and mismatched SHA-256 values.
Do not silently enable unknown/modded versions or label editions by folder name.

The initial inventory comes from each data file's `SNDS` chunk, plus explicit
filenames in game code. Indy also references `EEP.WAV`, `EERIE.MID`, and the
Win3.x `THEMW3.MID` fallback. Keep that fallback fingerprinted even though the
first portable runtime is expected to use the Win95 path. Yoda's 64 sound slots
contain repeated names and one empty slot; fingerprint each distinct referenced
file, not every file in `SFX`.

Do not require installers, uninstallers, help/index files, wallpaper, unused
sound files, or original Windows DLLs for native gameplay. If original help is
later supported, add its dependencies and hashes deliberately.

## Resource integration backlog

`src/common/resources` reads original EXEs without executing them. It keeps
numeric/named resources and language IDs, normalizes NE string/menu/dialog/
accelerator templates to Win32 forms, and preserves image resource bytes.

Remaining work:

- The archive is now connected to `microfx/src/res/mfxres.cpp`; carry the
  `MfxResourceScope` binding into actual engine startup/teardown. Use each game's
  own resources and IDs, never Yoda substitutes for Indy. Both English engines now
  bind their archives for the full native engine lifetime.
- String consumers convert UTF-16 to Windows-1252, including punctuation in the
  0x80..0x9f range. Indexed 1/4/8-bit DIBs, RGBTRIPLE core bitmaps, RLE4/RLE8,
  cursor hotspots, and separate XOR/AND planes have synthetic checks. All
  effective image groups/bitmaps and string tables in all four catalogued
  editions pass through these consumers. Verify their subsequent GDI drawing
  and display-backend conversion against original pixels.
- `MFXIMG::bMonochrome` identifies 1bpp icon/cursor XOR/AND planes. GDI now uses
  their AND/XOR truth table, including inversion, with synthetic pixel checks.
  Pure transparency preserves the original destination palette index, including
  duplicate-color entries. Shipping SDL3 software cursors now compose against the
  converted RGB frame before scaling, using the same truth table in surface and
  renderer paths. Inversion and colored XOR fall back to software even when
  `YODA_HWCURSOR=1`; background-independent images may still use hardware cursors.
  Synthetic readbacks cover exact pixels, hotspots, clipping, pitch, scaling, and
  host cursor restoration on SDL dummy and native macOS Cocoa paths. Game DIBs
  and palettes remain untouched. SDL2 now uses the same RGB composition contract,
  with a scaled inversion readback check in its native audio/lifetime diagnostic.
  Original-game pixel comparisons remain required before claiming complete
  icon/cursor fidelity.
- Icon/cursor group lookup still uses the first member, matching the borrowed
  implementation. Audit size/depth selection if supporting multi-image groups;
  current original-game verification does not prove general Win32 selection.
- Verify standard and extended PE dialogs, NE normalized controls, command
  routing, accelerators, font selection, and modal lifecycle against originals.
- Keep executable reads bounded. Preserve the 64 MiB input/payload and
  directory/nesting limits when extending parsing.
- Do not persist extracted resource caches by default. If caching is later
  needed, keep it in user storage, keyed by source hash, never in the repository
  or redistributable packages.

## Built-in fonts and provenance

The user selected MS W98 UI Regular/Bold and requires conversion and embedding
at compile time. The build verifies pinned TTF inputs, rasterizes monochrome
strikes, and compiles their bitmap/metric tables into the binary. No runtime font
parameters, files, installation, or FreeType are required. Source TTFs and
generated source tables remain ignored build artifacts. The old Microsoft `SSERIFE.FON`
byte arrays have been removed. See [fonts.md](fonts.md) for source provenance,
the upstream "free" statement, conversion details, and redistribution/fidelity
limitations. Do not equate the compatibility layer's upstream CC0 declaration
with a license for any third-party font.

Record source provenance/licenses for microfx, SDL, OpenSSL, FreeType, and future
dependencies. Confirm a project-wide source license before publishing release
packages; do not assume the decompiled game source and upstream compatibility
code have identical licensing.

## Later milestones

- Package one executable containing launcher and both engines for
  macOS/Linux/Windows, with no copyrighted game data, original Windows DLLs, or
  per-game worker executables. Both engines now run inside the launcher; diagnostic
  binaries are not installed. Complete the remaining
  [fidelity gates](native-engines.md#single-executable-target) before release
  packaging. Verify clean-machine dependency loading and installation.
- Keep release CI synthetic and asset-free; local integration stays opt-in.
- Add Spanish gameplay only after English fidelity gates pass. Existing
  `_SPANISH` branches remain untouched in the meantime, and known Spanish
  fingerprints can be verified without claiming gameplay support.
