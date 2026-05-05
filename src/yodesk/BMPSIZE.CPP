// Origin: fn_004013f0
#include "BMPDECL.H"

void GameBitmapSurface::extent(short *pWidth, short *pHeight)
{
    if (bitmap) {
        *pWidth = (short)info.biWidth;
        *pHeight = -(short)info.biHeight;
    }
}
