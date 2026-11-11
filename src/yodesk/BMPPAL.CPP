// Origin: fn_00401410
#include "BITMAP.H"

namespace oda::yoda
{
BOOL GameBitmapSurface::initializePalette()
{
    palette = CreateHalftonePalette(GetDC(GetActiveWindow()));
    if (palette) {
        GetPaletteEntries(palette, 0, sizeof colors / sizeof colors[0], (PALETTEENTRY *)colors);
        // PALETTEENTRY is RGB, RGBQUAD is BGR; only the first 26 are swapped.
        for (int colorIndex = 0; colorIndex < 26; colorIndex++) {
            BYTE red = colors[colorIndex].rgbBlue;
            colors[colorIndex].rgbBlue = colors[colorIndex].rgbRed;
            colors[colorIndex].rgbRed = red;
        }
        return TRUE;
    }
    return FALSE;
}
} // namespace oda::yoda
