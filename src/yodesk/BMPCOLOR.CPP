// Origin: fn_00401460
#include "BITMAP.H"

namespace oda::yoda
{
UINT GameBitmapSurface::setColors(UINT firstColor, UINT colorCount, const RGBQUAD *paletteColors)
{
    if (dc == NULL) return 0;

    return SetDIBColorTable(dc, firstColor, colorCount, paletteColors);
}
} // namespace oda::yoda
