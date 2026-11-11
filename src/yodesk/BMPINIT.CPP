// Origin: fn_00401280
#include "BITMAP.H"
#include "GAMESIZE.H"

namespace oda::yoda
{
GameBitmapSurface::GameBitmapSurface(int width, int height)
{
    info.biSize = sizeof info;
    info.biPlanes = 1;
    info.biBitCount = DIB_BIT_COUNT;
    info.biCompression = BI_RGB;
    info.biXPelsPerMeter = 0;
    info.biYPelsPerMeter = 0;
    info.biClrImportant = 0;
    info.biHeight = height;
    if (info.biHeight > 0) info.biHeight = -info.biHeight;
    info.biWidth = width;
    info.biSizeImage = height * width;
    info.biClrUsed = sizeof colors / sizeof colors[0];

    dc = CreateCompatibleDC(NULL);
    if (dc) {
        initializePalette();
        bitmap =
            CreateDIBSection(dc, (BITMAPINFO *)&info, DIB_RGB_COLORS, (void **)&pixels, NULL, 0);
        if (bitmap) {
            previous = SelectObject(dc, bitmap);
        } else {
            DeleteDC(dc);
            if (palette) DeleteObject(palette);
            dc = 0;
        }
    }
}
} // namespace oda::yoda
