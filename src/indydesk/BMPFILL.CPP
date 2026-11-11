#include "BMPLIFE.H"
#include <string.h>

// Row-sized fills avoid overflowing Win16's 16-bit size_t on large surfaces.
void GameBitmapSurface::clear()
{
    int width, height;
    this->extent(&width, &height);

    unsigned char *pixelBase = this->pixels;
    for (int row = 0; row < height; ++row)
        memset(pixelBase + (LONG)width * row, 0, (UINT)width);
}

void GameBitmapSurface::clear(unsigned char color)
{
    int width, height;
    this->extent(&width, &height);

    unsigned char *pixelBase = this->pixels;
    for (int row = 0; row < height; ++row)
        memset(pixelBase + (LONG)width * row, color, (UINT)width);
}
