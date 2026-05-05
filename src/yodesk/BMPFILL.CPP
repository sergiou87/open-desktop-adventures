// Origin: fn_004014d0, fn_00401530
#include "MMX.H"
#include <string.h>

#pragma intrinsic(memset)

#if !_SPANISH
extern int symbolPhaseMs3restoreCityCells094, symbolPhaseMs3restoreCityCells095;

#endif
#if _SPANISH
extern int symbolPhaseStart034, symbolPhaseStart035;

#endif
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
#if !_SPANISH
    // Unknown original locals; unused, zero credit (AGENTS.md).
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2,
        symbolPhaseLocal3, symbolPhaseLocal4, symbolPhaseLocal5;
#endif
    short width, height;
    extent(&width, &height);

    unsigned char *pixelBase = pixels;
    for (int row = 0; row < height; ++row)
        memset(pixelBase + (long)width * row, color, (UINT)width);
}
