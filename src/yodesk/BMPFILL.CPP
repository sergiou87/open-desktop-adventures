// Origin: fn_004014d0, fn_00401530
#include "BITMAP.H"
#include <string.h>

namespace oda::yoda
{
void GameBitmapSurface::clear()
{
    unsigned char color = 0;
    short width, height;
    extent(&width, &height);

    unsigned char *pixelBase = pixels;
    for (int row = 0; row < height; ++row)
        memset(pixelBase + (long)width * row, color, (UINT)width);
}

void GameBitmapSurface::clear(unsigned char color)
{
    short width, height;
    extent(&width, &height);

    unsigned char *pixelBase = pixels;
    for (int row = 0; row < height; ++row)
        memset(pixelBase + (long)width * row, color, (UINT)width);
}
} // namespace oda::yoda
