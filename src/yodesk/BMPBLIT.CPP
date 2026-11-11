// Origin: fn_00401490
#include <afxwin.h>
#include "BITMAP.H"

namespace oda::yoda
{
BOOL GameBitmapSurface::blitTo(CDC *pDestDC, int destX, int destY, int width, int height,
                               int sourceX, int sourceY)
{
    if (dc == 0) return FALSE;

    HDC hDestDC = pDestDC->m_hDC;
    return BitBlt(hDestDC, destX, destY, width, height, dc, sourceX, sourceY, SRCCOPY);
}
} // namespace oda::yoda
