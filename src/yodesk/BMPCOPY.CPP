// Origin: fn_004015a0, fn_004016d0; portable equivalents of the original tile blitters.
#include <afxwin.h>
#include "BITMAP.H"

#include <cstring>

namespace oda::yoda
{
void GameBitmapSurface::copyPixels(const unsigned char *source, int, short height,
                                   short sourceStride, short x, short y)
{
    short bitmapWidth, bitmapHeight;
    extent(&bitmapWidth, &bitmapHeight);
    auto *destination = pixels + (LONG(bitmapWidth) * y + x);
    if (height + y - 1 >= bitmapHeight) height = static_cast<short>(bitmapHeight - y);
    auto rows = static_cast<DWORD>(height);
    // Both original x86 paths copy a fixed 32-byte tile row, ignoring width.
    do {
        std::memcpy(destination, source, 32);
        source += static_cast<WORD>(sourceStride);
        destination += static_cast<WORD>(bitmapWidth);
    } while (--rows);
}

void GameBitmapSurface::copyTransparent(const unsigned char *source, short sourceStride,
                                        short height, short x, short y,
                                        unsigned char transparentKey)
{
    short bitmapWidth, bitmapHeight;
    extent(&bitmapWidth, &bitmapHeight);
    auto *destination = pixels + (LONG(bitmapWidth) * y + x);
    if (height + y - 1 >= bitmapHeight) height = static_cast<short>(bitmapHeight - y);
    auto rows = static_cast<DWORD>(height);
    do {
        for (int column = 0; column < 32; ++column)
            if (source[column] != transparentKey) destination[column] = source[column];
        source += static_cast<WORD>(sourceStride);
        destination += static_cast<WORD>(bitmapWidth);
    } while (--rows);
}
} // namespace oda::yoda
