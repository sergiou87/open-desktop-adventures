#include "BMPLIFE.H"
#include "WINGAPI.H"

// Eight-bit WinG surface; the color table immediately follows its DIB header.
GameBitmapSurface::GameBitmapSurface(int width, int height)
    : dc(nullptr), bitmap(nullptr), previous(nullptr), palette(nullptr), info{}, colors{},
      pixels(nullptr)
{
    if (!WinGRecommendDIBFormat((BITMAPINFO *)&info)) {
        dc = 0;
        bitmap = 0;
        pixels = 0;
        return;
    }

    info.biHeight *= height;
    if (info.biHeight > 0) info.biHeight = -info.biHeight;
    info.biWidth = width;
    info.biClrUsed = sizeof colors / sizeof colors[0];
    // Original overflow: multiply as 16-bit int, then sign-extend to DWORD.
    const DWORD imageBytes = (static_cast<DWORD>(height) * static_cast<DWORD>(width)) & 0xffffu;
    info.biSizeImage = imageBytes & 0x8000u ? imageBytes | 0xffff0000u : imageBytes;

    dc = WinGCreateDC();
    if (dc) {
        if (!initializePalette()) {
            DeleteDC(dc);
            dc = 0;
            return;
        }
        bitmap = WinGCreateBitmap(dc, (BITMAPINFO *)&info, 0);
        if (bitmap) {
            previous = SelectObject(dc, bitmap);
            pixels = dibPixels();
        } else {
            DeleteDC(dc);
            if (palette) DeleteObject(palette);
            palette = 0;
            dc = 0;
        }
    }
}
