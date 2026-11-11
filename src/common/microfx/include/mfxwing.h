#pragma once
#include <windows.h>

extern "C" {
HDC PASCAL WinGCreateDC(void);
BOOL PASCAL WinGRecommendDIBFormat(BITMAPINFO *info);
HBITMAP PASCAL WinGCreateBitmap(HDC dc, BITMAPINFO *info, void **bits);
void *PASCAL WinGGetDIBPointer(HBITMAP bitmap, BITMAPINFO *info);
HPALETTE PASCAL WinGCreateHalftonePalette(void);
UINT PASCAL WinGSetDIBColorTable(HDC dc, UINT start, UINT count, const RGBQUAD *colors);
BOOL PASCAL WinGBitBlt(HDC dest, int destX, int destY, int width, int height, HDC source,
                       int sourceX, int sourceY);
}
