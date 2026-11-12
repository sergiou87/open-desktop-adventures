# Compile-time bitmap fonts

## Confirmed requirement

The user selected [MARTYR-X-LTD/ms-w98-ui](https://github.com/MARTYR-X-LTD/ms-w98-ui),
Regular and Bold, and explicitly requires fonts to be converted **at compile
time and included with the game**, not supplied as runtime parameters.
For Indy inventory labels, the user subsequently requested restoration of the
original bitmap-font data already present in the repository's first commit.

The normal CMake build handles the entire pipeline automatically. There is no
font-loading command-line option, font installation step, or runtime dependency
on TTF files or FreeType.

## Source and provenance

Inputs are pinned to revision `1333c17aa54f547025679ea05a37eee5a2a26429`.
`assets/known-fonts.tsv` records filenames, sizes, and SHA-256 fingerprints.
CMake fetches source TTFs into hash-keyed build-cache directories, checks both
size and hash, and checks them again before compilation. Failed downloads,
corrupt cache entries, or rasterization errors stop the build.

The upstream README says "The release is free." There is no separate LICENSE
file or embedded font-license grant in the selected files; their metadata
attributes the original font to Microsoft, conversion to LR-Soft, and fixes to
MARTYR X LTD. This source is the user's explicit choice. Preserve provenance
without presenting it as an OFL/CC0 license, and seek explicit clarification of
redistribution terms before publishing release packages.

Source TTFs and generated C++ data are build artifacts, not checked-in font
binaries. `mfxfont_data.c` is restored from initial commit `82b7fac`, retaining
its original extraction/provenance comment and Microsoft copyright notice.
Only its 16-pixel Regular strike is used, for Indy's original `-14` MS Sans
Serif inventory request; its 13-pixel data is not used by current text rendering.
No `.FON` file from the user's Windows installation is added. Retaining an
existing dataset or its notice is not a new redistribution-license grant;
release-package licensing review must cover both font sources.

## Conversion and runtime format

1. The build-only `oda_font_compiler` uses FreeType to rasterize Regular/Bold
   glyphs for the legacy 13-/16-pixel cells. Character sizes are 11 and 13 pixels
   with 2 and 3 pixels of leading. The larger Regular strike uses monochrome
   grid fitting: unhinted scaling produced uneven/doubled strokes in inventory
   labels. The 13-pixel GUI strikes and 16-pixel Bold strike retain their
   previous unhinted glyphs. No antialiasing, shaping, ligatures, or automatic
   kerning are introduced.
2. All 256 Windows-1252 slots are converted for each of the four strikes. An
   absent source glyph uses its question-mark glyph. Bold uses the actual Bold
   font instead of the old one-pixel smear.
3. Glyphs are packed as 1-bit rows, with advance, bearing, dimension, and offset
   tables. A generated header records the pinned source and rasterizer version.
   Generation is deterministic for the same inputs and rasterizer.
4. The generated tables are compiled into GDI. Runtime decoding reads only
   built-in arrays and expands masks into a process-lifetime cache; it never
   opens fonts or invokes FreeType.
5. GDI draws the cached masks into indexed DIBs. The games see the existing GDI
   text API, so there is no need to recreate a Windows `.FNT` container.

Synthetic fixtures test the rasterizer and exact GDI pixel placement separately.
A round-trip check compares every embedded glyph and its metrics with the
build-time rasterizer's output, covering all 1024 slots.
Focused larger-Regular cases reject duplicated top strokes in `R` and `O`.
Both original inventory routines keep their existing `CreateFont(-14, ...)`
request and positions. Yoda retains the generated, grid-fitted Regular strike.
Indy uses the restored native 10-point bitmap strike: 16-pixel height,
13-pixel ascent, and 3-pixel internal leading, with original character widths.
The original Windows installation was used only as a read-only reference;
every printable ASCII glyph in the first-commit strike matches it exactly.
The native `M` diagonals, three-row `p` descender, baseline and spacing cannot
be recovered merely by scaling the smaller outline conversion.

## Remaining fidelity and build gates

- The selected fonts are edited outline conversions, not the original bitmap
  strikes. Keeping cell heights is not proof of identical widths, baselines,
  speech wrapping, or dialog geometry. Compare against original games.
- FreeType versions may affect generated pixels. Record/pin the release
  rasterizer version before freezing release output across build hosts.
- Cross-compilation currently needs `CMAKE_CROSSCOMPILING_EMULATOR` so the
  build-time generator can run. A separate native host-tool build is future
  work; do not silently attempt to run foreign binaries.
- Reuse verified cache inputs for offline rebuilds. Do not reintroduce
  user-facing font parameters or external runtime font dependencies.
