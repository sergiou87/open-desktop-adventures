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
  own resources and IDs, never Yoda substitutes for Indy. The launcher currently
  exercises resource consumption but does not instantiate game windows.
- String consumers convert UTF-16 to Windows-1252, including punctuation in the
  0x80..0x9f range. Indexed 1/4/8-bit DIBs, RGBTRIPLE core bitmaps, RLE4/RLE8,
  cursor hotspots, and separate XOR/AND planes have synthetic checks. All
  effective image groups/bitmaps and string tables in all four catalogued
  editions pass through these consumers. Verify their subsequent GDI drawing
  and display-backend conversion against original pixels.
- `MFXIMG::bMonochrome` identifies 1bpp icon/cursor XOR/AND planes. The borrowed
  GDI and SDL drawing code still treats every set AND bit as transparency;
  AND=1/XOR=1 must invert destination pixels instead. Preserve the decoded planes
  and fix/prove compositing before claiming accurate icon/cursor rendering.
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

## Font/provenance blocker before engine distribution

The borrowed `microfx/src/gdi/mfxfont_data.c` describes itself as extracted
Microsoft `SSERIFE.FON` strikes and contains a Microsoft copyright notice.
The foundation deliberately does not compile or distribute these bytes in its
launcher. Audit/remediate this before shipping an engine: either load fonts the
user is entitled to supply at runtime, or use a properly licensed replacement
and document/measure its rendering differences. The original game EXEs do not
provide those external Windows font strikes. Upstream's overall CC0 declaration
is not sufficient evidence that third-party font bytes are redistributable.

Record source provenance/licenses for microfx, SDL, OpenSSL, and future
dependencies. Confirm a project-wide source license before publishing release
packages; do not assume the decompiled game source and upstream compatibility
code have identical licensing.

## Later milestones

- Package launcher plus separate engine runtimes for macOS/Linux/Windows, with
  no copyrighted game data or Windows DLLs. Verify clean-machine dependency
  loading and installation behavior.
- Keep release CI synthetic and asset-free; local integration stays opt-in.
- Add Spanish gameplay only after English fidelity gates pass. Existing
  `_SPANISH` branches remain untouched in the meantime, and known Spanish
  fingerprints can be verified without claiming gameplay support.
