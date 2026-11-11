#include "BMPLIFE.H"
#include "WINGAPI.H"

// Refresh the cache; native pointers also cover surfaces larger than 64K.
unsigned char *GameBitmapSurface::dibPixels()
{
    pixels = (unsigned char *)WinGGetDIBPointer(bitmap, NULL);
    return pixels;
}
