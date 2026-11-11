// Origin: none (shared declarations)
#ifndef BITMAP_H
#define BITMAP_H

#include <windows.h>

class CDC;

namespace oda::yoda
{
class GameBitmapSurface
{
  public:
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ previous;
    HPALETTE palette;
    BITMAPINFOHEADER info;
    RGBQUAD colors[256];
    unsigned char *pixels;

    GameBitmapSurface(int width, int height);
    ~GameBitmapSurface();
    unsigned char *dibPixels();
    void extent(short *width, short *height);
    BOOL initializePalette();
    UINT setColors(UINT firstColor, UINT colorCount, const RGBQUAD *paletteColors);
    BOOL blitTo(CDC *dc, int destX, int destY, int width, int height, int sourceX, int sourceY);
    void clear();
    void clear(unsigned char color);
    void copyPixels(const unsigned char *source, int width, short height, short sourceStride,
                    short x, short y);
    void copyTransparent(const unsigned char *source, short sourceStride, short height, short x,
                         short y, unsigned char transparentKey);
};

} // namespace oda::yoda
#endif
