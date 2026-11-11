#ifndef BMPLIFE_H
#define BMPLIFE_H

#include <afxwin.h>
#include "GAMESIZE.H"

// Owned eight-bit WinG surface; native pointers replace segmented huge addressing.
class GameBitmapSurface
{
  public:
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ previous;
    HPALETTE palette;
    BITMAPINFOHEADER info;
    RGBQUAD colors[DIB_COLOR_COUNT];
    unsigned char *pixels;

    GameBitmapSurface(int width, int height);
    ~GameBitmapSurface();
    void extent(int *width, int *height);
    BOOL initializePalette();
    unsigned char *dibPixels();
    UINT setColors(UINT start, UINT count, const RGBQUAD *colors);
    void copyPixels(const unsigned char *source, int width, int height, int sourceStride, int x,
                    int y);
    void copyTransparent(const unsigned char *source, int width, int height, int x, int y,
                         signed char key);
    void clear();
    void clear(unsigned char color);
    BOOL blitTo(CDC *dc, int destX, int destY, int width, int height, int sourceX, int sourceY);
};

#endif
