# Compile-time bitmap fonts

## Confirmed requirement

The user selected [MARTYR-X-LTD/ms-w98-ui](https://github.com/MARTYR-X-LTD/ms-w98-ui),
Regular and Bold, and explicitly requires fonts to be converted **at compile
time and included with the game**, not supplied as runtime parameters.
For both games' inventory labels, the user subsequently requested restoration
of the original bitmap-font data already present in the repository's first commit.

All bitmap artifacts are checked in. Normal builds compile them directly and
do not need font source files, downloads, FreeType, or a host font generator.
There is no font-loading command-line option or font installation step.

## Source and provenance

Inputs are pinned to revision `1333c17aa54f547025679ea05a37eee5a2a26429`.
`assets/known-fonts.tsv` records filenames, sizes, and SHA-256 fingerprints.
Explicit regeneration fetches source TTFs into hash-keyed cache directories,
checks both size and hash, and checks them again before rasterization. Failed
downloads, corrupt cache entries, or rasterization errors stop regeneration.

The upstream README says "The release is free." There is no separate LICENSE
file or embedded font-license grant in the selected files; their metadata
attributes the original font to Microsoft, conversion to LR-Soft, and fixes to
MARTYR X LTD. This source is the user's explicit choice. Preserve provenance
without presenting it as an OFL/CC0 license, and seek explicit clarification of
redistribution terms before publishing release packages.

Source TTFs are not checked in. Their generated `mfxfont_bitmap.h` tables are
versioned, including generator, input-source and FreeType-version provenance.
`mfxfont_data.c` is restored from initial commit `82b7fac`, retaining
its original extraction/provenance comment and Microsoft copyright notice.
Only its 16-pixel Regular strike is used, for both games' original `-14` MS Sans
Serif inventory requests; its 13-pixel data is not used by current text rendering.
No `.FON` file from the user's Windows installation is added. Retaining an
existing dataset or its notice is not a new redistribution-license grant;
release-package licensing review must cover both font sources.

## Conversion and runtime format

1. The optional `oda_font_compiler` uses FreeType to rasterize Regular/Bold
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
4. The checked-in tables are compiled into GDI. Runtime decoding reads only
   built-in arrays and expands masks into a process-lifetime cache; it never
   opens fonts or invokes FreeType.
5. GDI draws the cached masks into indexed DIBs. The games see the existing GDI
   text API, so there is no need to recreate a Windows `.FNT` container.

Synthetic fixtures test the rasterizer and exact GDI pixel placement separately.
A maintainer round-trip check compares every embedded glyph and its metrics
with the rasterizer's output, covering all 1024 slots.
Focused larger-Regular cases reject duplicated top strokes in `R` and `O`.
Both original inventory routines keep their existing `CreateFont(-14, ...)`
request and positions. Both games use the restored native 10-point bitmap
strike: 16-pixel height, 13-pixel ascent, and 3-pixel internal leading, with
original character widths.
The original Windows installation was used only as a read-only reference;
every printable ASCII glyph in the first-commit strike matches it exactly.
The native `M` diagonals, three-row `p` descender, baseline and spacing cannot
be recovered merely by scaling the smaller outline conversion.

The portable Help and Controls viewers use the native 13-pixel GUI cell, like
dialogs, with a separate regular chrome font and topic fonts retaining their
emphasis. WinHelp point sizes are reflowed at this size rather than accidentally
selecting the enlarged 16-pixel conversion or the inventory-only legacy strike.
Keycap ink measurement grows its scratch bitmap to the full label width, so
long names such as `Backspace` retain every letter inside the border.

## Remaining fidelity and build gates

- The selected fonts are edited outline conversions, not the original bitmap
  strikes. Keeping cell heights is not proof of identical widths, baselines,
  speech wrapping, or dialog geometry. Compare against original games.
- FreeType versions may affect regeneration. Use the version recorded in the
  checked-in header for byte-identical reproduction; review bitmap changes.
  Ordinary and cross builds consume the same frozen data and need no generator.
- Cross-compiling the optional regeneration tools requires an emulator or a
  separate native tool build. Normal cross builds do not.
- Do not reintroduce user-facing font parameters or external runtime font dependencies.

## Explicit regeneration

```sh
cmake -S . -B build-font-tools -DODA_BUILD_FONT_TOOLS=ON \
  -DODA_BUILD_LAUNCHER=OFF -DODA_BUILD_INDY=OFF -DODA_BUILD_YODA=OFF
cmake --build build-font-tools --target regenerate-font-bitmaps
cmake --build build-font-tools --target embedded_fonts_tests font_rasterizer_tests
ctest --test-dir build-font-tools -R 'font' --output-on-failure
```

Only this opt-in tool configuration requires FreeType. vcpkg users can enable
the `font-tools` feature. The MS W98 UI inputs and their fingerprints are in
`assets/known-fonts.tsv`; the header records the source revision and generator.

`tools/fon2c.py` regenerates both legacy raw FNT arrays from a user-supplied
Microsoft MS Sans Serif `SSERIFE.FON`:

```sh
python3 tools/fon2c.py /path/to/SSERIFE.FON \
  src/common/microfx/src/gdi/mfxfont_data.c
cmake -DFIX=ON -P tools/format.cmake
```

The current legacy dataset came from a Windows 1998 font version, as recorded
in its preserved copyright metadata. Use that source version for byte-identical
raw-array reproduction; other Windows versions can have different metadata or
code-page glyphs even when printable ASCII matches. The script does not download
Windows fonts or add their source files to the repository.
