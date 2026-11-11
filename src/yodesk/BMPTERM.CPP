// Origin: fn_00401340
#include "BMPLIFE.H"

namespace oda::yoda
{
GameBitmapSurface::~GameBitmapSurface()
{
    if (dc && previous) {
        SelectObject(dc, previous);
        DeleteObject(bitmap);
        DeleteDC(dc);
        previous = NULL;
        bitmap = NULL;
        dc = NULL;
    } else if (dc && bitmap && !previous) {
        DeleteObject(bitmap);
        DeleteDC(dc);
        dc = NULL;
        bitmap = NULL;
    } else if (bitmap && !dc) {
        DeleteObject(bitmap);
        bitmap = NULL;
    }

    if (palette) DeleteObject(palette);
}
} // namespace oda::yoda
