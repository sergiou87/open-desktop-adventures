// microfx gdi/ — real GDI object layer (H4 M1, docs/phase-h4-sdl.md).
//
// The game's whole render pipeline is 8bpp DIB sections composited in memory DCs (Canvas.cpp),
// then BitBlt'd to the screen DC. This file makes those objects REAL — pure C++, no SDL
// dependency (worldgen_smoke stays headless-buildable): a DIB is pixels + a 256-entry color
// table; a memory DC is a selection slot for one DIB. Presentation (SDL window / BMP dump)
// reads the DIB back out through the microfx.h extension API, with logical width separate
// from DWORD-aligned scanline pitch. The M2 screen DC will be one of
// these DIBs too — BitBlt-to-screen lands in it, and the pump presents it per frame.
//
// Only what the game exercises: 8bpp, DIB_RGB_COLORS, SRCCOPY (every Canvas::BitBlt / OnDraw
// blit is SRCCOPY; the rop argument is otherwise ignored). M4 makes pens/brushes/fonts REAL
// objects with a per-DC draw state (pen/brush/font slots, current position, text/bk colors)
// and implements the HUD/bubble primitives (FillRect/PatBlt/Pie/RoundRect/Polygon/lines/
// pixels). Colors are COLORREFs mapped to the nearest entry of the target DIB's color table
// at draw time — Win32-on-8bpp behavior.

#include <mfxruntime.h>
#include <windows.h>
#include <microfx.h>
#include <mfxfonts.h>
#include <mfxwing.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// ── the objects behind the opaque handles (windows.h: HDC__ / HBITMAP__) ────────────────────
// All carry a magic tag first: SelectObject/DeleteObject take HGDIOBJ (void*) and must
// distinguish our objects from the null/fake handles the remaining stubs hand out.

#define MFX_TAG_DIB 0x42494458 // 'XDIB'
#define MFX_TAG_DC 0x00434458  // 'XDC'
#define MFX_TAG_PAL 0x4c415058 // 'XPAL'
#define MFX_TAG_PEN 0x4e455058 // 'XPEN'
#define MFX_TAG_BRU 0x55524258 // 'XBRU'
#define MFX_TAG_FNT 0x544e4658 // 'XFNT'

struct HBITMAP__ { // an 8bpp DIB section
    unsigned int nTag;
    int nWidth;
    int nHeight; // stored positive; pixels are top-down
    int nPitch;
    unsigned char *pBits;
    RGBQUAD aPal[256];
    RGBQUAD *sharedPal;
    int borrowedPixels;
};

struct HPALETTE__ { // a logical palette (M2: the game's screen palette + cycling)
    unsigned int nTag;
    UINT nEntries;
    PALETTEENTRY aPal[256];
    HDC hdcRealized; // last DC realized into — AnimatePalette writes through to it
};

struct MfxPen { // CreatePen / stock pens (game: PS_SOLID width 1 only)
    unsigned int nTag;
    int nStyle; // PS_SOLID or PS_NULL
    COLORREF cr;
    int bStock;
};

struct MfxBrush { // CreateSolidBrush / stock brushes
    unsigned int nTag;
    int bNull; // NULL_BRUSH: fills are no-ops
    COLORREF cr;
    int bStock;
};

struct MfxFont { // CreateFont (text drawing itself lands with mfxtext.cpp)
    unsigned int nTag;
    int nHeight; // as passed (negative = char height request)
    int nWeight; // 400 normal / 700 bold
    char szFace[32];
    int bStock;
};

struct HDC__ { // a memory DC: one DIB selection slot + full draw state
    unsigned int nTag;
    HBITMAP hDib;     // currently selected DIB (may be 0)
    HPALETTE hPal;    // currently selected palette (may be 0)
    MfxPen *pPen;     // 0 = default BLACK_PEN
    MfxBrush *pBrush; // 0 = default WHITE_BRUSH
    MfxFont *pFont;   // 0 = default system font
    POINT ptCur;      // MoveTo/LineTo current position
    COLORREF crText;  // default black
    COLORREF crBk;    // default white
    int nBkMode;      // default OPAQUE
    HBITMAP windowView;
    uint64_t mappedPaletteVersion;
    const void *mappedPalettePtr;
    COLORREF mappedColors[32];
    BYTE mappedIndices[32], mappedValid[32];
    bool mappedLogical;
};

static uint64_t g_nPaletteVersion = 1;

static RGBQUAD *MfxDibPalette(HBITMAP bitmap)
{
    return bitmap->sharedPal ? bitmap->sharedPal : bitmap->aPal;
}
static int MfxIsDib(void *h) { return h && ((HBITMAP__ *)h)->nTag == MFX_TAG_DIB; }
static int MfxIsDc(HDC h) { return h && h->nTag == MFX_TAG_DC; }
static int MfxIsPal(void *h) { return h && ((HPALETTE__ *)h)->nTag == MFX_TAG_PAL; }
static int MfxIsPen(void *h) { return h && ((MfxPen *)h)->nTag == MFX_TAG_PEN; }
static int MfxIsBrush(void *h) { return h && ((MfxBrush *)h)->nTag == MFX_TAG_BRU; }
static int MfxIsFont(void *h) { return h && ((MfxFont *)h)->nTag == MFX_TAG_FNT; }

// microfx-internal accessors for the text renderer (mfxtext.cpp)
MfxFont *MfxDcFont(HDC hdc) { return MfxIsDc(hdc) ? hdc->pFont : 0; }

// ── stock objects (created on first use; never deletable) ───────────────────────────────────
static MfxPen g_penBlack = {MFX_TAG_PEN, PS_SOLID, RGB(0, 0, 0), 1};
static MfxPen g_penWhite = {MFX_TAG_PEN, PS_SOLID, RGB(255, 255, 255), 1};
static MfxPen g_penNull = {MFX_TAG_PEN, PS_NULL, 0, 1};
static MfxBrush g_brWhite = {MFX_TAG_BRU, 0, RGB(255, 255, 255), 1};
static MfxBrush g_brLtGray = {MFX_TAG_BRU, 0, RGB(192, 192, 192), 1};
static MfxBrush g_brGray = {MFX_TAG_BRU, 0, RGB(128, 128, 128), 1};
static MfxBrush g_brDkGray = {MFX_TAG_BRU, 0, RGB(64, 64, 64), 1};
static MfxBrush g_brBlack = {MFX_TAG_BRU, 0, RGB(0, 0, 0), 1};
static MfxBrush g_brNull = {MFX_TAG_BRU, 1, 0, 1};
// Classic SYSTEM_FONT metrics differ from the 8-point dialog GUI font.
static MfxFont g_fontSystem = {MFX_TAG_FNT, 16, 700, "System", 1};
static MfxFont g_fontDefaultGui = {MFX_TAG_FNT, 13, 400, "MS Sans Serif", 1};

static MfxPen *MfxDcPen(HDC hdc) { return hdc->pPen ? hdc->pPen : &g_penBlack; }
static MfxBrush *MfxDcBrush(HDC hdc) { return hdc->pBrush ? hdc->pBrush : &g_brWhite; }

// ── DC lifecycle ─────────────────────────────────────────────────────────────────────────────

HDC CreateCompatibleDC(HDC)
{
    HDC h = (HDC)calloc(1, sizeof(HDC__));
    if (!h) return 0;
    h->nTag = MFX_TAG_DC;
    h->crText = RGB(0, 0, 0);     // Win32 defaults: black text on white, OPAQUE,
    h->crBk = RGB(255, 255, 255); // BLACK_PEN / WHITE_BRUSH (the 0 slots)
    h->nBkMode = OPAQUE;
    h->pFont = &g_fontSystem;
    return h;
}

BOOL DeleteDC(HDC hdc)
{
    if (!MfxIsDc(hdc)) return FALSE;
    free(hdc->windowView);
    free(hdc); // selected DIB is NOT owned (Win32 semantics: caller deletes)
    return TRUE;
}

extern "C" HDC MfxCreateWindowDC(HDC screen, int x, int y, int width, int height)
{
    if (!MfxIsDc(screen) || !screen->hDib || width <= 0 || height <= 0 || x < 0 || y < 0 ||
        x >= screen->hDib->nWidth || y >= screen->hDib->nHeight) {
        fprintf(stderr,
                "microfx: window DC requires a visible client origin and valid dimensions\n");
        return nullptr;
    }
    HDC dc = CreateCompatibleDC(screen);
    auto *view = static_cast<HBITMAP>(calloc(1, sizeof(HBITMAP__)));
    if (!dc || !view) {
        free(view);
        if (dc) DeleteDC(dc);
        fprintf(stderr, "microfx: cannot allocate window DC metadata\n");
        return nullptr;
    }
    view->nTag = MFX_TAG_DIB;
    view->nWidth = width < screen->hDib->nWidth - x ? width : screen->hDib->nWidth - x;
    view->nHeight = height < screen->hDib->nHeight - y ? height : screen->hDib->nHeight - y;
    view->nPitch = screen->hDib->nPitch;
    view->pBits = screen->hDib->pBits + static_cast<size_t>(y) * view->nPitch + x;
    view->sharedPal = MfxDibPalette(screen->hDib);
    view->borrowedPixels = 1;
    dc->hDib = dc->windowView = view;
    dc->hPal = screen->hPal;
    return dc;
}

// ── DIB sections ─────────────────────────────────────────────────────────────────────────────

HBITMAP CreateDIBSection(HDC, const BITMAPINFO *pbmi, UINT /*DIB_RGB_COLORS*/, void **ppvBits,
                         HANDLE, DWORD)
{
    long w = pbmi->bmiHeader.biWidth;
    long h = pbmi->bmiHeader.biHeight;
    if (h < 0) h = -h; // the game always passes top-down (negative height)
    if (w <= 0 || h <= 0 || pbmi->bmiHeader.biBitCount != 8) {
        if (ppvBits) *ppvBits = 0;
        return 0;
    }
    HBITMAP hDib = (HBITMAP)calloc(1, sizeof(HBITMAP__));
    if (!hDib) {
        if (ppvBits) *ppvBits = 0;
        return 0;
    }
    hDib->nTag = MFX_TAG_DIB;
    hDib->nWidth = (int)w;
    hDib->nHeight = (int)h;
    hDib->nPitch = ((int)w + 3) & ~3;
    hDib->pBits = (unsigned char *)calloc((size_t)hDib->nPitch * (size_t)h, 1);
    if (!hDib->pBits) {
        free(hDib);
        if (ppvBits) *ppvBits = 0;
        return 0;
    }
    // Win32 initializes the DIB color table from bmiColors (Canvas passes its palette[256],
    // which sits right after the header in the object — the cast is load-bearing there)
    DWORD nClr = pbmi->bmiHeader.biClrUsed;
    if (!nClr) nClr = 256;
    if (nClr > 256) nClr = 256;
    memcpy(MfxDibPalette(hDib), pbmi->bmiColors, nClr * sizeof(RGBQUAD));
    if (ppvBits) *ppvBits = hDib->pBits;
    return hDib;
}

// WinG's segmented bitmap access becomes direct access to the same GDI allocation.
HDC PASCAL WinGCreateDC(void)
{
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) fprintf(stderr, "microfx WinG: cannot create memory DC\n");
    return dc;
}

BOOL PASCAL WinGRecommendDIBFormat(BITMAPINFO *info)
{
    if (!info) {
        fprintf(stderr, "microfx WinG: missing format output\n");
        return FALSE;
    }
    info->bmiHeader = {};
    info->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info->bmiHeader.biWidth = 1;
    info->bmiHeader.biHeight = -1;
    info->bmiHeader.biPlanes = 1;
    info->bmiHeader.biBitCount = 8;
    info->bmiHeader.biCompression = BI_RGB;
    return TRUE;
}

HBITMAP PASCAL WinGCreateBitmap(HDC dc, BITMAPINFO *info, void **bits)
{
    if (bits) *bits = nullptr;
    if (!MfxIsDc(dc) || !info || info->bmiHeader.biSize != sizeof(BITMAPINFOHEADER) ||
        info->bmiHeader.biWidth <= 0 || info->bmiHeader.biWidth > INT32_MAX - 3 ||
        info->bmiHeader.biHeight >= 0 || info->bmiHeader.biHeight == INT32_MIN ||
        info->bmiHeader.biPlanes != 1 || info->bmiHeader.biBitCount != 8 ||
        info->bmiHeader.biCompression != BI_RGB || info->bmiHeader.biClrUsed > 256) {
        fprintf(stderr, "microfx WinG: expected a top-down 8-bit RGB DIB and valid memory DC\n");
        return nullptr;
    }
    const auto pitch = (static_cast<uint64_t>(info->bmiHeader.biWidth) + 3) & ~uint64_t(3);
    const auto height = static_cast<uint64_t>(-static_cast<int64_t>(info->bmiHeader.biHeight));
    if (pitch * height > SIZE_MAX) {
        fprintf(stderr, "microfx WinG: bitmap exceeds addressable storage\n");
        return nullptr;
    }
    HBITMAP bitmap = CreateDIBSection(dc, info, DIB_RGB_COLORS, bits, nullptr, 0);
    if (!bitmap) fprintf(stderr, "microfx WinG: cannot allocate bitmap\n");
    return bitmap;
}

void *PASCAL WinGGetDIBPointer(HBITMAP bitmap, BITMAPINFO *info)
{
    if (!MfxIsDib(bitmap) || bitmap->borrowedPixels || info) {
        fprintf(stderr, "microfx WinG: direct access requires a bitmap and null format query\n");
        return nullptr;
    }
    return bitmap->pBits;
}

HPALETTE PASCAL WinGCreateHalftonePalette(void)
{
    HPALETTE palette = CreateHalftonePalette(nullptr);
    if (!palette) fprintf(stderr, "microfx WinG: cannot allocate palette\n");
    return palette;
}

UINT PASCAL WinGSetDIBColorTable(HDC dc, UINT start, UINT count, const RGBQUAD *colors)
{
    const auto written = SetDIBColorTable(dc, start, count, colors);
    if (count && !written) fprintf(stderr, "microfx WinG: cannot set bitmap color table\n");
    return written;
}

BOOL PASCAL WinGBitBlt(HDC dest, int destX, int destY, int width, int height, HDC source,
                       int sourceX, int sourceY)
{
    const auto copied =
        BitBlt(dest, destX, destY, width, height, source, sourceX, sourceY, SRCCOPY);
    if (!copied) fprintf(stderr, "microfx WinG: bitmap blit failed\n");
    return copied;
}

// The drag save-under (CDeskcppView::UpdateDragCursor) is the one CreateBitmap caller:
// a 32x32 "device-dependent" bitmap it round-trips with Set/GetBitmapBits and BitBlts
// against the screen DC. Our device is the 8bpp DIB world, so a DDB is just a DIB with
// no color table of its own — same HBITMAP__ object, same SelectObject/BitBlt/DeleteObject
// paths. At 8bpp a DDB scanline is bytes==width (32 is WORD-aligned), matching our pitch.
HBITMAP CreateBitmap(int nWidth, int nHeight, UINT nPlanes, UINT nBitCount, const void *lpBits)
{
    if (nWidth <= 0 || nHeight <= 0 || nPlanes != 1 || nBitCount != 8) return 0;
    HBITMAP hBmp = (HBITMAP)calloc(1, sizeof(HBITMAP__));
    if (!hBmp) return 0;
    hBmp->nTag = MFX_TAG_DIB;
    hBmp->nWidth = nWidth;
    hBmp->nHeight = nHeight;
    hBmp->nPitch = (nWidth + 1) & ~1;
    hBmp->pBits = (unsigned char *)calloc((size_t)hBmp->nPitch * (size_t)nHeight, 1);
    if (!hBmp->pBits) {
        free(hBmp);
        return 0;
    }
    if (lpBits) memcpy(hBmp->pBits, lpBits, (size_t)hBmp->nPitch * (size_t)nHeight);
    return hBmp;
}

LONG SetBitmapBits(HBITMAP hbm, DWORD cb, const void *pvBits)
{
    if (!MfxIsDib(hbm) || !pvBits) return 0;
    if (hbm->borrowedPixels) {
        fprintf(stderr, "microfx: raw bitmap writes require an owned bitmap, not a window view\n");
        return 0;
    }
    size_t nMax = (size_t)hbm->nPitch * (size_t)hbm->nHeight;
    if (cb > nMax) cb = (DWORD)nMax;
    memcpy(hbm->pBits, pvBits, cb);
    return (LONG)cb;
}

LONG GetBitmapBits(HBITMAP hbm, LONG cb, LPVOID pvBits)
{
    if (!MfxIsDib(hbm) || !pvBits || cb < 0) return 0;
    if (hbm->borrowedPixels) {
        fprintf(stderr, "microfx: raw bitmap reads require an owned bitmap, not a window view\n");
        return 0;
    }
    size_t nMax = (size_t)hbm->nPitch * (size_t)hbm->nHeight;
    if ((size_t)cb > nMax) cb = (LONG)nMax;
    memcpy(pvBits, hbm->pBits, (size_t)cb);
    return cb;
}

BOOL DeleteObject(HGDIOBJ h)
{
    if (MfxIsDib(h)) {
        HBITMAP hDib = (HBITMAP)h;
        if (hDib->borrowedPixels) {
            fprintf(stderr, "microfx: window bitmap views are owned by their DC\n");
            return FALSE;
        }
        free(hDib->pBits);
        free(hDib);
    } else if (MfxIsPal(h)) {
        ((HPALETTE__ *)h)->nTag = 0;
        free(h);
    } else if ((MfxIsPen(h) && !((MfxPen *)h)->bStock) ||
               (MfxIsBrush(h) && !((MfxBrush *)h)->bStock) ||
               (MfxIsFont(h) && !((MfxFont *)h)->bStock)) {
        *(unsigned int *)h = 0;
        free(h);
    }
    return TRUE;
}

DWORD GetObjectType(HGDIOBJ object)
{
    if (MfxIsDib(object)) return OBJ_BITMAP;
    if (MfxIsPal(object)) return OBJ_PAL;
    if (MfxIsPen(object)) return OBJ_PEN;
    if (MfxIsBrush(object)) return OBJ_BRUSH;
    if (MfxIsFont(object)) return OBJ_FONT;
    return 0;
}

HGDIOBJ SelectObject(HDC hdc, HGDIOBJ h)
{
    if (!MfxIsDc(hdc)) return h;
    if (MfxIsDib(h)) {
        HGDIOBJ hOld = (HGDIOBJ)hdc->hDib;
        hdc->hDib = (HBITMAP)h;
        return hOld; // 0 on the first select — Canvas's dtor handles that arm
    }
    if (MfxIsPen(h)) {
        MfxPen *pOld = MfxDcPen(hdc);
        hdc->pPen = (MfxPen *)h;
        return (HGDIOBJ)pOld;
    }
    if (MfxIsBrush(h)) {
        MfxBrush *pOld = MfxDcBrush(hdc);
        hdc->pBrush = (MfxBrush *)h;
        return (HGDIOBJ)pOld;
    }
    if (MfxIsFont(h)) {
        MfxFont *pOld = hdc->pFont;
        hdc->pFont = (MfxFont *)h;
        return (HGDIOBJ)pOld; // 0 on the first select (default font)
    }
    return h; // foreign/null handles: pass-through
}

// ── color table ──────────────────────────────────────────────────────────────────────────────

UINT SetDIBColorTable(HDC hdc, UINT iStart, UINT cEntries, const RGBQUAD *prgbq)
{
    if (!MfxIsDc(hdc) || !hdc->hDib || iStart >= 256) return 0;
    if (iStart + cEntries > 256) cEntries = 256 - iStart;
    memcpy(MfxDibPalette(hdc->hDib) + iStart, prgbq, cEntries * sizeof(RGBQUAD));
    ++g_nPaletteVersion;
    return cEntries;
}

UINT GetDIBColorTable(HDC hdc, UINT iStart, UINT cEntries, RGBQUAD *prgbq)
{
    if (!MfxIsDc(hdc) || !hdc->hDib || iStart >= 256) return 0;
    if (iStart + cEntries > 256) cEntries = 256 - iStart;
    memcpy(prgbq, MfxDibPalette(hdc->hDib) + iStart, cEntries * sizeof(RGBQUAD));
    return cEntries;
}

// ── blitting ─────────────────────────────────────────────────────────────────────────────────

// Present-on-screen-write hook (M2 tail). Win32 makes a BitBlt to the screen DC visible
// IMMEDIATELY; our pump presents only between handler returns. The game animates by blitting
// to the screen inside one handler with clock() busy-waits (ScrollZoneTransition 0x411180,
// StartGame's X-Wing STUP flight) — without this, every intermediate frame lands in the
// screen DIB unseen and the animation collapses to its final state. The pump registers its
// present function; BitBlt fires it after any write to the registered screen DC. Kept as a
// raw function pointer so gdi/ stays SDL-free (headless harnesses never register one).
static HDC g_hdcScreenWrite = 0;
static void (*g_pfnScreenWrite)(void) = 0;
static HDC g_hdcOverlay = 0;
static void (*g_pfnOverlay)(void) = 0;

void MfxSetScreenWriteHook(HDC hdcScreen, void (*pfn)(void))
{
    g_hdcScreenWrite = hdcScreen;
    g_pfnScreenWrite = pfn;
}

void MfxSetScreenOverlayHook(HDC hdcScreen, void (*pfn)(void))
{
    g_hdcOverlay = hdcScreen;
    g_pfnOverlay = pfn;
}

// Every primitive that writes pixels calls this with its target DC. Two hooks fire, guarded
// against reentry (the overlay itself draws through these primitives):
//  1. overlay — mfxwnd re-composites visible child controls. Win32 children are separate
//     windows a screen blit can't erase; in our one-surface model a canvas blit (DrawGameArea)
//     would wipe the bubble edit/buttons, so they re-lay after every screen write.
//  2. present — the pump shows the frame (M4 chrome must present mid-handler like BitBlt).
static int g_nTouchHold = 0;

void MfxTouch(HDC hdc)
{
    static int bInTouch = 0;
    if (bInTouch || g_nTouchHold) return;
    bInTouch = 1;
    if (hdc == g_hdcOverlay && g_pfnOverlay) g_pfnOverlay();
    if (hdc == g_hdcScreenWrite && g_pfnScreenWrite) g_pfnScreenWrite();
    bInTouch = 0;
}

// Batch many primitives into ONE hook fire (control painting: a scrollbar is hundreds of
// SetPixels — presenting per primitive would be pathological). Hold/Release nest.
void MfxTouchHold(void) { g_nTouchHold++; }
void MfxTouchRelease(HDC hdc)
{
    if (--g_nTouchHold < 0) g_nTouchHold = 0;
    if (g_nTouchHold == 0) MfxTouch(hdc);
}

#ifdef __PSP__
static int s_pspPlayActive = 0;
static RECT s_pspPlayDst = {0, 0, 0, 0};
static int s_pspPlaySrcW = 0;
static int s_pspPlaySrcH = 0;
static unsigned char *s_pspPlayBits = 0;
static size_t s_pspPlayBitsCap = 0;
static unsigned char *s_pspOpaqueMask = 0;
static size_t s_pspOpaqueMaskCap = 0;
static int s_pspOpaqueAny = 0;
static int s_pspOpaqueMinY = 0x7fffffff;
static int s_pspOpaqueMaxY = 0;
static int s_pspPlayDirty = 0;
static int s_pspUiDirty = 1;
static int s_pspUiRightDirty = 1;
static RECT s_pspTouchDirty = {0x7fffffff, 0x7fffffff, 0, 0};
static int s_pspOverlayInPlayfield = 0;
static MFXPSPPLAYLAYER s_pspPlayLayer = {};

static void MfxPspMarkOpaqueSpan(HBITMAP__ *pDib, int x0, int x1, int y)
{
    if (!MfxIsDc(g_hdcOverlay) || !g_hdcOverlay->hDib) return;
    HBITMAP__ *scr = g_hdcOverlay->hDib;
    int sx0 = x0, sx1 = x1, sy = y;
    if (pDib != scr) {
        if (!pDib->borrowedPixels || pDib->nPitch != scr->nPitch) return;
        const ptrdiff_t diff = pDib->pBits - scr->pBits;
        if (diff < 0 || diff >= (ptrdiff_t)scr->nPitch * scr->nHeight) return;
        const int ox = (int)(diff % scr->nPitch);
        const int oy = (int)(diff / scr->nPitch);
        sx0 += ox;
        sx1 += ox;
        sy += oy;
    }
    s_pspUiDirty = 1;
    if (sx1 >= 256) s_pspUiRightDirty = 1;
    if (sx0 < s_pspTouchDirty.left) s_pspTouchDirty.left = sx0;
    if (sx1 + 1 > s_pspTouchDirty.right) s_pspTouchDirty.right = sx1 + 1;
    if (sy < s_pspTouchDirty.top) s_pspTouchDirty.top = sy;
    if (sy + 1 > s_pspTouchDirty.bottom) s_pspTouchDirty.bottom = sy + 1;
    if (!s_pspPlayActive || !s_pspOpaqueMask) return;
    if (sy < s_pspPlayDst.top || sy >= s_pspPlayDst.bottom) return;
    if (sx0 < s_pspPlayDst.left) sx0 = s_pspPlayDst.left;
    if (sx1 >= s_pspPlayDst.right) sx1 = s_pspPlayDst.right - 1;
    if (sx0 > sx1) return;
    const int dstW = s_pspPlayDst.right - s_pspPlayDst.left;
    memset(s_pspOpaqueMask + (size_t)(sy - s_pspPlayDst.top) * dstW + (sx0 - s_pspPlayDst.left), 1,
           (size_t)(sx1 - sx0 + 1));
    if (sy < s_pspOpaqueMinY) s_pspOpaqueMinY = sy;
    if (sy + 1 > s_pspOpaqueMaxY) s_pspOpaqueMaxY = sy + 1;
    s_pspOpaqueAny = 1;
}

extern "C" void MfxPspEnablePlayLayer(RECT dstRect, int srcW, int srcH)
{
    const int dstW = dstRect.right - dstRect.left;
    const int dstH = dstRect.bottom - dstRect.top;
    if (dstW <= 0 || dstH <= 0 || srcW <= 0 || srcH <= 0) {
        s_pspPlayActive = 0;
        return;
    }
    const size_t bitsNeed = (size_t)srcW * (size_t)srcH;
    if (bitsNeed > s_pspPlayBitsCap) {
        free(s_pspPlayBits);
        s_pspPlayBits = (unsigned char *)calloc(bitsNeed, 1);
        s_pspPlayBitsCap = s_pspPlayBits ? bitsNeed : 0;
    } else if (s_pspPlayBits) {
        memset(s_pspPlayBits, 0, bitsNeed);
    }
    const size_t maskNeed = (size_t)dstW * (size_t)dstH;
    if (maskNeed > s_pspOpaqueMaskCap) {
        free(s_pspOpaqueMask);
        s_pspOpaqueMask = (unsigned char *)calloc(maskNeed, 1);
        s_pspOpaqueMaskCap = s_pspOpaqueMask ? maskNeed : 0;
    } else if (s_pspOpaqueMask) {
        memset(s_pspOpaqueMask, 0, maskNeed);
    }
    if (!s_pspPlayBits || !s_pspOpaqueMask) {
        s_pspPlayActive = 0;
        return;
    }
    s_pspPlayDst = dstRect;
    s_pspPlaySrcW = srcW;
    s_pspPlaySrcH = srcH;
    s_pspPlayActive = 1;
    s_pspOpaqueAny = 0;
    s_pspOpaqueMinY = 0x7fffffff;
    s_pspOpaqueMaxY = 0;
    s_pspPlayDirty = 1;
    s_pspUiDirty = 1;
    s_pspUiRightDirty = 1;
}

extern "C" void MfxPspDisablePlayLayer(void)
{
    s_pspPlayActive = 0;
    s_pspOpaqueAny = 0;
    s_pspOpaqueMinY = 0x7fffffff;
    s_pspOpaqueMaxY = 0;
    s_pspPlayDirty = 0;
    s_pspUiDirty = 1;
    s_pspUiRightDirty = 1;
}

extern "C" int MfxPspPlayLayerActive(void) { return s_pspPlayActive; }

static int MfxPspBlitPlayfieldImpl(HDC hdcSrc, int dstOffX, int dstOffY, int w, int h, int srcX,
                                   int srcY, int keepOpaque)
{
    if (!s_pspPlayActive || !s_pspPlayBits || !MfxIsDc(hdcSrc) || !hdcSrc->hDib) return 0;
    HBITMAP__ *pSrc = hdcSrc->hDib;
    int dx = dstOffX, dy = dstOffY, cx = w, cy = h, sx = srcX, sy = srcY;
    if (dx < 0) {
        cx += dx;
        sx -= dx;
        dx = 0;
    }
    if (dy < 0) {
        cy += dy;
        sy -= dy;
        dy = 0;
    }
    if (sx < 0) {
        cx += sx;
        dx -= sx;
        sx = 0;
    }
    if (sy < 0) {
        cy += sy;
        dy -= sy;
        sy = 0;
    }
    if (cx > s_pspPlaySrcW - dx) cx = s_pspPlaySrcW - dx;
    if (cy > s_pspPlaySrcH - dy) cy = s_pspPlaySrcH - dy;
    if (cx > pSrc->nWidth - sx) cx = pSrc->nWidth - sx;
    if (cy > pSrc->nHeight - sy) cy = pSrc->nHeight - sy;
    if (cx <= 0 || cy <= 0) return 1;

    for (int row = 0; row < cy; ++row)
        memcpy(s_pspPlayBits + (size_t)(dy + row) * s_pspPlaySrcW + dx,
               pSrc->pBits + (size_t)(sy + row) * pSrc->nPitch + sx, (size_t)cx);

    if (keepOpaque) {
        s_pspPlayDirty = 1;
        if (g_pfnScreenWrite) g_pfnScreenWrite();
        return 1;
    }

    const int hadOpaque = s_pspOpaqueAny;
    const int dstW = s_pspPlayDst.right - s_pspPlayDst.left;
    const int dstH = s_pspPlayDst.bottom - s_pspPlayDst.top;
    if (dx == 0 && dy == 0 && cx >= s_pspPlaySrcW && cy >= s_pspPlaySrcH) {
        if (s_pspOpaqueAny) {
            int y0 = s_pspOpaqueMinY - s_pspPlayDst.top;
            int y1 = s_pspOpaqueMaxY - s_pspPlayDst.top;
            if (y0 < 0) y0 = 0;
            if (y1 > dstH) y1 = dstH;
            if (y1 > y0) memset(s_pspOpaqueMask + (size_t)y0 * dstW, 0, (size_t)(y1 - y0) * dstW);
            s_pspOpaqueAny = 0;
            s_pspOpaqueMinY = 0x7fffffff;
            s_pspOpaqueMaxY = 0;
        }
    } else if (s_pspOpaqueAny) {
        int mx0 = (dx * dstW) / s_pspPlaySrcW;
        int mx1 = ((dx + cx) * dstW + s_pspPlaySrcW - 1) / s_pspPlaySrcW;
        int my0 = (dy * dstH) / s_pspPlaySrcH;
        int my1 = ((dy + cy) * dstH + s_pspPlaySrcH - 1) / s_pspPlaySrcH;
        if (mx0 < 0) mx0 = 0;
        if (my0 < 0) my0 = 0;
        if (mx1 > dstW) mx1 = dstW;
        if (my1 > dstH) my1 = dstH;
        if (mx1 > mx0)
            for (int row = my0; row < my1; ++row)
                memset(s_pspOpaqueMask + (size_t)row * dstW + mx0, 0, (size_t)(mx1 - mx0));
    }

    s_pspPlayDirty = 1;
    if (hadOpaque) {
        if (s_pspPlayDst.left < s_pspTouchDirty.left) s_pspTouchDirty.left = s_pspPlayDst.left;
        if (s_pspPlayDst.right > s_pspTouchDirty.right) s_pspTouchDirty.right = s_pspPlayDst.right;
        if (s_pspPlayDst.top < s_pspTouchDirty.top) s_pspTouchDirty.top = s_pspPlayDst.top;
        if (s_pspPlayDst.bottom > s_pspTouchDirty.bottom)
            s_pspTouchDirty.bottom = s_pspPlayDst.bottom;
        if (g_hdcOverlay) MfxTouch(g_hdcOverlay);
    } else if (g_pfnScreenWrite) {
        g_pfnScreenWrite();
    }
    return 1;
}

extern "C" int MfxPspBlitPlayfield(HDC hdcSrc, int dstOffX, int dstOffY, int w, int h, int srcX,
                                   int srcY)
{
    return MfxPspBlitPlayfieldImpl(hdcSrc, dstOffX, dstOffY, w, h, srcX, srcY, 0);
}

extern "C" int MfxPspBlitPlayfieldKeepOpaque(HDC hdcSrc, int dstOffX, int dstOffY, int w, int h,
                                             int srcX, int srcY)
{
    return MfxPspBlitPlayfieldImpl(hdcSrc, dstOffX, dstOffY, w, h, srcX, srcY, 1);
}

extern "C" const MFXPSPPLAYLAYER *MfxPspGetPlayLayer(void)
{
    if (!s_pspPlayActive || !s_pspPlayBits || !s_pspOpaqueMask) return nullptr;
    s_pspPlayLayer.pBits = s_pspPlayBits;
    s_pspPlayLayer.nSrcW = s_pspPlaySrcW;
    s_pspPlayLayer.nSrcH = s_pspPlaySrcH;
    s_pspPlayLayer.dstRect = s_pspPlayDst;
    s_pspPlayLayer.pOpaqueMask = s_pspOpaqueMask;
    if (MfxIsDc(g_hdcOverlay) && g_hdcOverlay->hDib) {
        s_pspPlayLayer.pScreenBase = g_hdcOverlay->hDib->pBits;
        s_pspPlayLayer.nScreenPitch = g_hdcOverlay->hDib->nPitch;
    } else {
        s_pspPlayLayer.pScreenBase = nullptr;
        s_pspPlayLayer.nScreenPitch = 0;
    }
    s_pspPlayLayer.bDirty = s_pspPlayDirty;
    s_pspPlayLayer.bHasOpaque = s_pspOpaqueAny;
    s_pspPlayLayer.nOpaqueMinY = s_pspOpaqueMinY;
    s_pspPlayLayer.nOpaqueMaxY = s_pspOpaqueMaxY;
    return &s_pspPlayLayer;
}

extern "C" void MfxPspClearPlayDirty(void) { s_pspPlayDirty = 0; }
extern "C" int MfxPspConsumeUiDirty(void)
{
    const int d = s_pspUiDirty;
    s_pspUiDirty = 0;
    return d;
}
extern "C" int MfxPspConsumeUiRightDirty(void)
{
    const int d = s_pspUiRightDirty;
    s_pspUiRightDirty = 0;
    return d;
}
extern "C" int MfxPspConsumeTouchDirtyRect(RECT *pOut)
{
    if (s_pspTouchDirty.left >= s_pspTouchDirty.right ||
        s_pspTouchDirty.top >= s_pspTouchDirty.bottom)
        return 0;
    if (pOut) *pOut = s_pspTouchDirty;
    s_pspTouchDirty = {0x7fffffff, 0x7fffffff, 0, 0};
    return 1;
}
extern "C" void MfxPspMarkUiDirty(void)
{
    s_pspUiDirty = 1;
    s_pspUiRightDirty = 1;
}
extern "C" void MfxPspSetOverlayInPlayfield(int bActive)
{
    s_pspOverlayInPlayfield = bActive ? 1 : 0;
}
extern "C" int MfxPspOverlayInPlayfield(void) { return s_pspOverlayInPlayfield; }
#endif

BOOL BitBlt(HDC hdcDst, int x, int y, int cx, int cy, HDC hdcSrc, int sx, int sy, DWORD /*rop*/)
{
    if (!MfxIsDc(hdcDst) || !hdcDst->hDib) return FALSE;
    if (!MfxIsDc(hdcSrc) || !hdcSrc->hDib) return FALSE;
#ifdef __PSP__
    if (s_pspPlayActive && s_pspPlayBits && MfxIsDc(g_hdcOverlay) && g_hdcOverlay->hDib) {
        HBITMAP__ *scr = g_hdcOverlay->hDib;
        auto screenOffset = [&](HBITMAP__ *dib, int &ox, int &oy) -> bool {
            if (dib == scr) {
                ox = oy = 0;
                return true;
            }
            if (!dib->borrowedPixels || dib->nPitch != scr->nPitch) return false;
            const ptrdiff_t diff = dib->pBits - scr->pBits;
            if (diff < 0 || diff >= (ptrdiff_t)scr->nPitch * scr->nHeight) return false;
            ox = (int)(diff % scr->nPitch);
            oy = (int)(diff / scr->nPitch);
            return true;
        };
        int dstOx = 0, dstOy = 0, srcOx = 0, srcOy = 0;
        const bool dstIsScreen = screenOffset(hdcDst->hDib, dstOx, dstOy);
        if (dstIsScreen) {
            const bool srcIsScreen = screenOffset(hdcSrc->hDib, srcOx, srcOy);
            const int dx = x + dstOx - s_pspPlayDst.left;
            const int dy = y + dstOy - s_pspPlayDst.top;
            if (srcIsScreen && dx >= 0 && dy >= 0 && dx < s_pspPlaySrcW && dy < s_pspPlaySrcH) {
                int ox = sx + srcOx - s_pspPlayDst.left;
                int oy = sy + srcOy - s_pspPlayDst.top;
                int ddx = dx, ddy = dy, w = cx, h = cy;
                if (ddx < 0) {
                    w += ddx;
                    ox -= ddx;
                    ddx = 0;
                }
                if (ddy < 0) {
                    h += ddy;
                    oy -= ddy;
                    ddy = 0;
                }
                if (ox < 0) {
                    w += ox;
                    ddx -= ox;
                    ox = 0;
                }
                if (oy < 0) {
                    h += oy;
                    ddy -= oy;
                    oy = 0;
                }
                if (w > s_pspPlaySrcW - ddx) w = s_pspPlaySrcW - ddx;
                if (h > s_pspPlaySrcH - ddy) h = s_pspPlaySrcH - ddy;
                if (w > s_pspPlaySrcW - ox) w = s_pspPlaySrcW - ox;
                if (h > s_pspPlaySrcH - oy) h = s_pspPlaySrcH - oy;
                if (w > 0 && h > 0) {
                    if (ddy > oy)
                        for (int row = h - 1; row >= 0; row--)
                            memmove(s_pspPlayBits + (size_t)(ddy + row) * s_pspPlaySrcW + ddx,
                                    s_pspPlayBits + (size_t)(oy + row) * s_pspPlaySrcW + ox,
                                    (size_t)w);
                    else
                        for (int row = 0; row < h; row++)
                            memmove(s_pspPlayBits + (size_t)(ddy + row) * s_pspPlaySrcW + ddx,
                                    s_pspPlayBits + (size_t)(oy + row) * s_pspPlaySrcW + ox,
                                    (size_t)w);
                    s_pspPlayDirty = 1;
                    MfxTouch(g_hdcOverlay);
                }
                return TRUE;
            }
            if (!srcIsScreen && hdcSrc->hDib->nWidth >= s_pspPlaySrcW &&
                hdcSrc->hDib->nHeight >= s_pspPlaySrcH && dx >= 0 && dy >= 0 &&
                dx < s_pspPlaySrcW && dy < s_pspPlaySrcH) {
                return MfxPspBlitPlayfield(hdcSrc, dx, dy, cx, cy, sx, sy) ? TRUE : FALSE;
            }
        }
    }
#endif
    HBITMAP__ *pDst = hdcDst->hDib;
    HBITMAP__ *pSrc = hdcSrc->hDib;

    // clip against both surfaces (the game blits partially-offscreen during scroll transitions)
    if (x < 0) {
        cx += x;
        sx -= x;
        x = 0;
    }
    if (y < 0) {
        cy += y;
        sy -= y;
        y = 0;
    }
    if (sx < 0) {
        cx += sx;
        x -= sx;
        sx = 0;
    }
    if (sy < 0) {
        cy += sy;
        y -= sy;
        sy = 0;
    }
    if (cx > pDst->nWidth - x) cx = pDst->nWidth - x;
    if (cy > pDst->nHeight - y) cy = pDst->nHeight - y;
    if (cx > pSrc->nWidth - sx) cx = pSrc->nWidth - sx;
    if (cy > pSrc->nHeight - sy) cy = pSrc->nHeight - sy;
    if (cx <= 0 || cy <= 0) return TRUE;

    // Overlap-aware row order: ScrollZoneTransition (0x411180) scrolls by blitting the screen
    // OVER ITSELF (same DIB, overlapping src/dst). memmove covers horizontal overlap within a
    // row, but a downward self-blit (dst below src) must copy bottom-up or later source rows
    // are clobbered before they're read.
    if (pDst->pBits == pSrc->pBits && y > sy)
        for (int row = cy - 1; row >= 0; row--)
            memmove(pDst->pBits + (size_t)(y + row) * pDst->nPitch + x,
                    pSrc->pBits + (size_t)(sy + row) * pSrc->nPitch + sx, (size_t)cx);
    else
        for (int row = 0; row < cy; row++)
            memmove(pDst->pBits + (size_t)(y + row) * pDst->nPitch + x,
                    pSrc->pBits + (size_t)(sy + row) * pSrc->nPitch + sx, (size_t)cx);
#ifdef __PSP__
    for (int row = 0; row < cy; row++)
        MfxPspMarkOpaqueSpan(pDst, x, x + cx - 1, y + row);
#endif
    MfxTouch(hdcDst);
    return TRUE;
}

// ── color mapping + drawing primitives (M4) ─────────────────────────────────────────────────
// A COLORREF is resolved against the DC's palette at draw time (exact match fast path, else
// nearest by squared RGB distance) — Win32-on-8bpp-display behavior. CRITICAL: entries with
// peFlags & PC_RESERVED (1) are SKIPPED, exactly like GDI — the game marks its palette-cycling
// ring entries reserved, and matching into a ring makes solid fills (the health dial!) change
// color as CyclePalette animates. DCs without a selected palette (the Canvas memory DCs) fall
// back to their DIB color table with no flag knowledge — the game only draws UI solids there
// in stable colors (bubble white/black).

static BYTE MfxMapColor(HDC hdc, COLORREF cr)
{
    int r = (int)(cr & 0xff), g = (int)((cr >> 8) & 0xff), b = (int)((cr >> 16) & 0xff);
    long nBestDist = 0x7fffffff;
    int nBest = 0;
    HPALETTE hPal = MfxIsPal(hdc->hPal) ? hdc->hPal : 0;
    const RGBQUAD *dibColors = hPal ? nullptr : MfxDibPalette(hdc->hDib);
    const void *palette = hPal ? static_cast<const void *>(hPal->aPal) : dibColors;
    static_assert(sizeof(PALETTEENTRY) == sizeof(RGBQUAD), "palette entries must be four bytes");
    // Window DCs share DIB palettes; another DC can change the mapping source.
    // Track global palette mutation version + source pointer instead of memcmp'ing 1 KB per call.
    if (hdc->mappedPaletteVersion != g_nPaletteVersion || hdc->mappedPalettePtr != palette ||
        hdc->mappedLogical != bool(hPal)) {
        memset(hdc->mappedValid, 0, sizeof hdc->mappedValid);
        hdc->mappedPaletteVersion = g_nPaletteVersion;
        hdc->mappedPalettePtr = palette;
        hdc->mappedLogical = bool(hPal);
    }
    cr &= 0x00ffffff;
    const unsigned slot = (cr * 2654435761u) >> 27;
    if (hdc->mappedValid[slot] && hdc->mappedColors[slot] == cr) return hdc->mappedIndices[slot];
    for (int i = 0; i < 256; i++) {
        int pr, pg, pb;
        if (hPal) {
            if (hPal->aPal[i].peFlags & 1) continue; // PC_RESERVED: never matched
            pr = hPal->aPal[i].peRed;
            pg = hPal->aPal[i].peGreen;
            pb = hPal->aPal[i].peBlue;
        } else {
            pr = dibColors[i].rgbRed;
            pg = dibColors[i].rgbGreen;
            pb = dibColors[i].rgbBlue;
        }
        long dr = r - pr, dg = g - pg, db = b - pb;
        long d = dr * dr + dg * dg + db * db;
        if (d == 0) {
            nBest = i;
            break;
        }
        if (d < nBestDist) {
            nBestDist = d;
            nBest = i;
        }
    }
    hdc->mappedColors[slot] = cr;
    hdc->mappedIndices[slot] = (BYTE)nBest;
    hdc->mappedValid[slot] = 1;
    return (BYTE)nBest;
}

static void MfxPutPixel(HBITMAP__ *pDib, int x, int y, BYTE ix)
{
    if (x < 0 || y < 0 || x >= pDib->nWidth || y >= pDib->nHeight) return;
    pDib->pBits[(size_t)y * pDib->nPitch + x] = ix;
#ifdef __PSP__
    MfxPspMarkOpaqueSpan(pDib, x, x, y);
#endif
}

static void MfxHLine(HBITMAP__ *pDib, int x0, int x1, int y, BYTE ix)
{
    if (y < 0 || y >= pDib->nHeight) return;
    if (x0 > x1) {
        int t = x0;
        x0 = x1;
        x1 = t;
    }
    if (x0 < 0) x0 = 0;
    if (x1 >= pDib->nWidth) x1 = pDib->nWidth - 1;
    if (x0 > x1) return;
    memset(pDib->pBits + (size_t)y * pDib->nPitch + x0, ix, (size_t)(x1 - x0 + 1));
#ifdef __PSP__
    MfxPspMarkOpaqueSpan(pDib, x0, x1, y);
#endif
}

static void MfxFillRectIx(HBITMAP__ *pDib, int l, int t, int r, int b, BYTE ix)
{
    for (int y = t; y < b; y++)
        MfxHLine(pDib, l, r - 1, y, ix);
}

// Bresenham. bLast=0 = Win32 LineTo semantics (the final endpoint is NOT drawn) — the
// DrawRect bevel mitres depend on it: with an inclusive line the top/bottom bevel rows
// overshoot one pixel into the right column (user-visible off-by-one, v79 playtest).
static void MfxLineIx(HBITMAP__ *pDib, int x0, int y0, int x1, int y1, BYTE ix, int bLast)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        if (x0 == x1 && y0 == y1) {
            if (bLast) MfxPutPixel(pDib, x0, y0, ix);
            break;
        }
        MfxPutPixel(pDib, x0, y0, ix);
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

DWORD GetSysColor(int nIndex)
{
    switch (nIndex) {                   // classic Win95 scheme — the game palette's UI
    case 15: return RGB(192, 192, 192); // COLOR_3DFACE   → sysPalette[1] (HUD gray)
    case 16: return RGB(128, 128, 128); // COLOR_3DSHADOW → sysPalette[2]
    case 20: return RGB(255, 255, 255); // COLOR_3DHILIGHT→ sysPalette[3]
    case COLOR_WINDOWTEXT:
    case COLOR_BTNTEXT: return RGB(0, 0, 0);
    case 5: return RGB(255, 255, 255);  // COLOR_WINDOW
    case 13: return RGB(0, 0, 128);     // COLOR_HIGHLIGHT (menu selection bar)
    case 14: return RGB(255, 255, 255); // COLOR_HIGHLIGHTTEXT
    case 17: return RGB(128, 128, 128); // COLOR_GRAYTEXT (disabled menu items)
    default: return RGB(192, 192, 192);
    }
}

HGDIOBJ GetStockObject(int nIndex)
{
    switch (nIndex) {
    case WHITE_PEN: return (HGDIOBJ)&g_penWhite;
    case BLACK_PEN: return (HGDIOBJ)&g_penBlack;
    case NULL_PEN: return (HGDIOBJ)&g_penNull;
    case WHITE_BRUSH: return (HGDIOBJ)&g_brWhite;
    case LTGRAY_BRUSH: return (HGDIOBJ)&g_brLtGray;
    case GRAY_BRUSH: return (HGDIOBJ)&g_brGray;
    case DKGRAY_BRUSH: return (HGDIOBJ)&g_brDkGray;
    case BLACK_BRUSH: return (HGDIOBJ)&g_brBlack;
    case NULL_BRUSH: return (HGDIOBJ)&g_brNull;
    case SYSTEM_FONT: return (HGDIOBJ)&g_fontSystem;
    case DEFAULT_GUI_FONT: return (HGDIOBJ)&g_fontDefaultGui;
    default: return 0;
    }
}

HPEN CreatePen(int nStyle, int /*nWidth*/, COLORREF cr)
{
    MfxPen *p = (MfxPen *)calloc(1, sizeof(MfxPen));
    if (!p) return 0;
    p->nTag = MFX_TAG_PEN;
    p->nStyle = nStyle;
    p->cr = cr;
    return (HPEN)p;
}

HBRUSH CreateSolidBrush(COLORREF cr)
{
    MfxBrush *p = (MfxBrush *)calloc(1, sizeof(MfxBrush));
    if (!p) return 0;
    p->nTag = MFX_TAG_BRU;
    p->cr = cr;
    return (HBRUSH)p;
}

HFONT CreateFontA(int nHeight, int, int, int, int nWeight, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD,
                  DWORD, DWORD, LPCSTR pszFace)
{
    MfxFont *p = (MfxFont *)calloc(1, sizeof(MfxFont));
    if (!p) return 0;
    p->nTag = MFX_TAG_FNT;
    p->nHeight = nHeight;
    p->nWeight = nWeight;
    if (pszFace) {
        strncpy(p->szFace, pszFace, sizeof(p->szFace) - 1);
    }
    return (HFONT)p;
}

COLORREF SetTextColor(HDC hdc, COLORREF c)
{
    if (!MfxIsDc(hdc)) return c;
    COLORREF o = hdc->crText;
    hdc->crText = c;
    return o;
}
COLORREF SetBkColor(HDC hdc, COLORREF c)
{
    if (!MfxIsDc(hdc)) return c;
    COLORREF o = hdc->crBk;
    hdc->crBk = c;
    return o;
}
int SetBkMode(HDC hdc, int m)
{
    if (!MfxIsDc(hdc)) return m;
    int o = hdc->nBkMode;
    hdc->nBkMode = m;
    return o;
}

int GetClipBox(HDC hdc, LPRECT r)
{
    if (!r) return 0;
    if (!MfxIsDc(hdc) || !hdc->hDib) {
        SetRect(r, 0, 0, 0, 0);
        return 1;
    } // NULLREGION
    SetRect(r, 0, 0, hdc->hDib->nWidth, hdc->hDib->nHeight);
    return 2; // SIMPLEREGION
}

int FillRect(HDC hdc, const RECT *prc, HBRUSH hbr)
{
    if (!MfxIsDc(hdc) || !hdc->hDib || !prc) return 0;
    MfxBrush *pBr = MfxIsBrush(hbr) ? (MfxBrush *)hbr : &g_brWhite;
    if (pBr->bNull) return 1;
    MfxFillRectIx(hdc->hDib, prc->left, prc->top, prc->right, prc->bottom,
                  MfxMapColor(hdc, pBr->cr));
    MfxTouch(hdc);
    return 1;
}

BOOL PatBlt(HDC hdc, int x, int y, int cx, int cy, DWORD rop)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return FALSE;
    HBITMAP__ *pDib = hdc->hDib;
    if (rop == PATCOPY) {
        MfxBrush *pBr = MfxDcBrush(hdc);
        if (!pBr->bNull) MfxFillRectIx(pDib, x, y, x + cx, y + cy, MfxMapColor(hdc, pBr->cr));
    } else if (rop == BLACKNESS)
        MfxFillRectIx(pDib, x, y, x + cx, y + cy, MfxMapColor(hdc, RGB(0, 0, 0)));
    else if (rop == WHITENESS)
        MfxFillRectIx(pDib, x, y, x + cx, y + cy, MfxMapColor(hdc, RGB(255, 255, 255)));
    MfxTouch(hdc);
    return TRUE;
}

BOOL MoveToEx(HDC hdc, int x, int y, LPPOINT pOld)
{
    if (!MfxIsDc(hdc)) return FALSE;
    if (pOld) *pOld = hdc->ptCur;
    hdc->ptCur.x = x;
    hdc->ptCur.y = y;
    return TRUE;
}

BOOL LineTo(HDC hdc, int x, int y)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return FALSE;
    MfxPen *pPen = MfxDcPen(hdc);
    if (pPen->nStyle != PS_NULL)
        MfxLineIx(hdc->hDib, hdc->ptCur.x, hdc->ptCur.y, x, y, MfxMapColor(hdc, pPen->cr), 0);
    hdc->ptCur.x = x;
    hdc->ptCur.y = y;
    MfxTouch(hdc);
    return TRUE;
}

COLORREF SetPixel(HDC hdc, int x, int y, COLORREF c)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return c;
    MfxPutPixel(hdc->hDib, x, y, MfxMapColor(hdc, c));
    MfxTouch(hdc);
    return c;
}

COLORREF GetPixel(HDC hdc, int x, int y)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return (COLORREF)-1;
    HBITMAP__ *pDib = hdc->hDib;
    if (x < 0 || y < 0 || x >= pDib->nWidth || y >= pDib->nHeight) return (COLORREF)-1;
    RGBQUAD *pQ = &MfxDibPalette(pDib)[pDib->pBits[(size_t)y * pDib->nPitch + x]];
    return RGB(pQ->rgbRed, pQ->rgbGreen, pQ->rgbBlue);
}

BOOL Rectangle(HDC hdc, int l, int t, int r, int b)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return FALSE;
    HBITMAP__ *pDib = hdc->hDib;
    MfxBrush *pBr = MfxDcBrush(hdc);
    if (!pBr->bNull) MfxFillRectIx(pDib, l + 1, t + 1, r - 1, b - 1, MfxMapColor(hdc, pBr->cr));
    MfxPen *pPen = MfxDcPen(hdc);
    if (pPen->nStyle != PS_NULL) {
        BYTE ix = MfxMapColor(hdc, pPen->cr);
        MfxHLine(pDib, l, r - 1, t, ix);
        MfxHLine(pDib, l, r - 1, b - 1, ix);
        MfxLineIx(pDib, l, t, l, b - 1, ix, 1);
        MfxLineIx(pDib, r - 1, t, r - 1, b - 1, ix, 1);
    }
    MfxTouch(hdc);
    return TRUE;
}

// RoundRect via per-scanline inset from the corner ellipses (rw/rh = corner ellipse size).
// The bubble frame is a white box with a black 1px outline — pen + brush both honored.
BOOL RoundRect(HDC hdc, int l, int t, int r, int b, int rw, int rh)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return FALSE;
    HBITMAP__ *pDib = hdc->hDib;
    if (r <= l || b <= t) return TRUE;
    int ra = rw / 2, rb = rh / 2; // corner radii
    if (ra > (r - l) / 2) ra = (r - l) / 2;
    if (rb > (b - t) / 2) rb = (b - t) / 2;
    MfxBrush *pBr = MfxDcBrush(hdc);
    MfxPen *pPen = MfxDcPen(hdc);
    BYTE ixBr = pBr->bNull ? 0 : MfxMapColor(hdc, pBr->cr);
    BYTE ixPen = MfxMapColor(hdc, pPen->cr);
    int bPen = pPen->nStyle != PS_NULL;
    const auto insetAt = [=](int y) {
        if (ra <= 0 || rb <= 0) return 0;
        const int fromTop = y - t, fromBottom = b - 1 - y;
        const int edge = fromTop < fromBottom ? fromTop : fromBottom;
        if (edge >= rb) return 0;
        // Sample pixel centers symmetrically between the top and exclusive bottom edge.
        const double fy = (rb - edge - 0.5) / rb;
        return (int)((1.0 - sqrt(1.0 - fy * fy)) * ra + 0.5);
    };
    for (int y = t; y < b; y++) {
        int inset = insetAt(y);
        int xl = l + inset, xr = r - 1 - inset;
        if (!pBr->bNull) MfxHLine(pDib, xl, xr, y, ixBr);
        if (bPen) {
            if (y == t || y == b - 1)
                MfxHLine(pDib, xl, xr, y, ixPen);
            else {
                // Both neighbors define the stair-step outline, not only the previous row.
                int borderInset = insetAt(y - 1), nextInset = insetAt(y + 1);
                if (borderInset < nextInset) borderInset = nextInset;
                int leftEnd = l + borderInset - 1, rightStart = r - borderInset;
                if (leftEnd < xl) leftEnd = xl;
                if (rightStart > xr) rightStart = xr;
                MfxHLine(pDib, xl, leftEnd, y, ixPen);
                MfxHLine(pDib, rightStart, xr, y, ixPen);
            }
        }
    }
    MfxTouch(hdc);
    return TRUE;
}

// Even-odd scanline polygon fill + pen outline (the bubble tail triangle).
BOOL Polygon(HDC hdc, const POINT *apt, int n)
{
    if (!MfxIsDc(hdc) || !hdc->hDib || !apt || n < 2) return FALSE;
    HBITMAP__ *pDib = hdc->hDib;
    MfxBrush *pBr = MfxDcBrush(hdc);
    if (!pBr->bNull && n >= 3) {
        BYTE ix = MfxMapColor(hdc, pBr->cr);
        int yMin = apt[0].y, yMax = apt[0].y;
        for (int i = 1; i < n; i++) {
            if (apt[i].y < yMin) yMin = apt[i].y;
            if (apt[i].y > yMax) yMax = apt[i].y;
        }
        for (int y = yMin; y <= yMax; y++) {
            int aX[16];
            int nX = 0;
            for (int i = 0; i < n; i++) {
                const POINT *p0 = &apt[i], *p1 = &apt[(i + 1) % n];
                if ((p0->y <= y && p1->y > y) || (p1->y <= y && p0->y > y)) {
                    if (nX < 16)
                        aX[nX++] = (int)floor(
                            p0->x + (double)(y - p0->y) * (p1->x - p0->x) / (p1->y - p0->y) + 0.5);
                }
            }
            for (int i = 1; i < nX; i++) // insertion sort the crossings
                for (int j = i; j > 0 && aX[j - 1] > aX[j]; j--) {
                    int t2 = aX[j];
                    aX[j] = aX[j - 1];
                    aX[j - 1] = t2;
                }
            for (int i = 0; i + 1 < nX; i += 2)
                MfxHLine(pDib, aX[i], aX[i + 1], y, ix);
        }
    }
    MfxPen *pPen = MfxDcPen(hdc);
    if (pPen->nStyle != PS_NULL) {
        BYTE ix = MfxMapColor(hdc, pPen->cr);
        for (int i = 0; i < n; i++)
            MfxLineIx(pDib, apt[i].x, apt[i].y, apt[(i + 1) % n].x, apt[(i + 1) % n].y, ix, 1);
    }
    MfxTouch(hdc);
    return TRUE;
}

// Images from the res/ loader (icons/cursors/bitmap-button faces): draw with per-pixel
// mapping of the image's OWN color table into the DC palette and AND/XOR composition.
// Tiny surfaces (16x16/32x32) — the per-pixel MfxMapColor cost is irrelevant.
void MfxDrawImage(HDC hdc, int x, int y, const MFXIMG *pImg)
{
    if (!MfxIsDc(hdc) || !hdc->hDib || !pImg || !pImg->pIdx) return;
    HBITMAP__ *pDib = hdc->hDib;
    for (int row = 0; row < pImg->nHeight; row++)
        for (int col = 0; col < pImg->nWidth; col++) {
            int dest_x = x + col, dest_y = y + row;
            if (dest_x < 0 || dest_y < 0 || dest_x >= pDib->nWidth || dest_y >= pDib->nHeight)
                continue;
            size_t n = (size_t)row * pImg->nWidth + col;
            if (pImg->pMask && pImg->pMask[n] && MfxCompositeImagePixel(pImg, n, 0) == 0) continue;
            size_t destination = (size_t)dest_y * pDib->nPitch + dest_x;
            const auto &background = MfxDibPalette(pDib)[pDib->pBits[destination]];
            auto color = MfxCompositeImagePixel(
                pImg, n, RGB(background.rgbRed, background.rgbGreen, background.rgbBlue));
            MfxPutPixel(pDib, dest_x, dest_y, MfxMapColor(hdc, color));
        }
    MfxTouch(hdc);
}

BOOL DrawIcon(HDC hdc, int x, int y, HICON hIcon)
{
    MFXIMG img;
    if (!MfxGetImage(hIcon, &img)) return FALSE;
    MfxDrawImage(hdc, x, y, &img);
    return TRUE;
}

// Retain legacy 13/16-pixel cell selection; glyphs are rasterized during the build.
static int MfxFontCell(HDC hdc, bool *pbBold)
{
    MfxFont *pFont = hdc->pFont;
    std::int64_t nReq = pFont ? pFont->nHeight : 0;
    if (nReq < 0) nReq = -nReq;
    if (pbBold) *pbBold = pFont && pFont->nWeight >= 600;
    if (!pFont || nReq == 0) return 13;
    int nBest = 13;
    std::int64_t nBestDist = 0x7fffffffffffffffLL;
    for (int i = 0; i < 2; i++) {
        int height = i ? 16 : 13;
        int nCand = pFont->nHeight < 0 ? (i ? 13 : 11) : height;
        auto d = nCand > nReq ? nCand - nReq : nReq - nCand;
        if (d < nBestDist) {
            nBestDist = d;
            nBest = height;
        }
    }
    return nBest;
}

static bool MfxUseLegacyInventoryFont(HDC hdc)
{
    const auto *font = hdc->pFont;
    return font && font->nHeight == -14 && font->nWeight < 600 &&
           strcmp(font->szFace, "MS Sans Serif") == 0;
}

BOOL GetTextMetricsA(HDC hdc, LPTEXTMETRIC tm)
{
    if (!tm || !MfxIsDc(hdc)) return FALSE;
    bool bBold = false;
    int cell = MfxFontCell(hdc, &bBold);
    const auto metrics =
        MfxUseLegacyInventoryFont(hdc) ? MfxGetLegacyFontMetrics() : MfxGetFontMetrics(cell, bBold);
    memset(tm, 0, sizeof *tm);
    tm->tmHeight = metrics.height;
    tm->tmAscent = metrics.ascent;
    tm->tmDescent = metrics.height - metrics.ascent;
    tm->tmInternalLeading = metrics.leading;
    tm->tmAveCharWidth = metrics.average_width;
    tm->tmMaxCharWidth = metrics.max_width;
    return TRUE;
}

BOOL GetTextExtentPoint32A(HDC hdc, LPCSTR psz, int n, LPSIZE pSize)
{
    if (!pSize || !MfxIsDc(hdc) || !psz || n < 0) return FALSE;
    bool bBold = false;
    int cell = MfxFontCell(hdc, &bBold);
    const bool legacy = MfxUseLegacyInventoryFont(hdc);
    long cx = 0;
    for (int i = 0; i < n; i++)
        cx += (legacy ? MfxGetLegacyFontGlyph((unsigned char)psz[i])
                      : MfxGetFontGlyph(cell, bBold, (unsigned char)psz[i]))
                  .advance;
    pSize->cx = cx;
    pSize->cy = cell;
    return TRUE;
}

BOOL TextOutA(HDC hdc, int x, int y, LPCSTR psz, int n)
{
    if (!MfxIsDc(hdc) || !hdc->hDib || !psz || n < 0) return FALSE;
    HBITMAP__ *pDib = hdc->hDib;
    bool bBold = false;
    int cell = MfxFontCell(hdc, &bBold);
    const bool legacy = MfxUseLegacyInventoryFont(hdc);
    const auto metrics = legacy ? MfxGetLegacyFontMetrics() : MfxGetFontMetrics(cell, bBold);
    BYTE ixText = MfxMapColor(hdc, hdc->crText);
    if (hdc->nBkMode == OPAQUE) {
        SIZE sz;
        if (!GetTextExtentPoint32A(hdc, psz, n, &sz)) return FALSE;
        MfxFillRectIx(pDib, x, y, x + (int)sz.cx, y + metrics.height, MfxMapColor(hdc, hdc->crBk));
    }
    for (int i = 0; i < n; i++) {
        const auto &glyph = legacy ? MfxGetLegacyFontGlyph((unsigned char)psz[i])
                                   : MfxGetFontGlyph(cell, bBold, (unsigned char)psz[i]);
        for (int row = 0; row < glyph.height; ++row)
            for (int col = 0; col < glyph.width; ++col)
                if (glyph.mask[std::size_t(row) * glyph.width + col])
                    MfxPutPixel(pDib, x + glyph.left + col, y + metrics.ascent - glyph.top + row,
                                ixText);
        x += glyph.advance;
    }
    MfxTouch(hdc);
    return TRUE;
}

// Pie: fill the elliptical sector swept COUNTERCLOCKWISE (in y-up math terms, GDI default
// arc direction) from the (x1,y1) radial to the (x2,y2) radial. Coincident radials = the
// full ellipse (the health dial's "full disc" first call). Pen == brush color in every game
// call site, so the outline is covered by the fill.
// Chord: the ellipse segment between the CCW arc a1→a2 and the straight chord joining the
// arc's endpoints. Scanline fill = inside the ellipse AND on the arc's side of the chord
// line (the side holding the arc's midpoint angle). Sole game use: DrawHealthDial's 3D rim —
// a highlight half + a shadow half (pen == brush color there, so brush fill covers the look;
// the green Pie disc then draws over the middle leaving the 2px bevel ring).
BOOL Chord(HDC hdc, int l, int t, int r, int b, int x1, int y1, int x2, int y2)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return FALSE;
    HBITMAP__ *pDib = hdc->hDib;
    MfxBrush *pBr = MfxDcBrush(hdc);
    if (pBr->bNull) return TRUE;
    BYTE ix = MfxMapColor(hdc, pBr->cr);
    double cx = (l + r - 1) / 2.0, cy = (t + b - 1) / 2.0;
    double ra = (r - l) / 2.0, rb2 = (b - t) / 2.0;
    if (ra <= 0 || rb2 <= 0) return TRUE;
    double a1 = atan2(cy - y1, x1 - cx); // y flipped → math angles (as Pie)
    double a2 = atan2(cy - y2, x2 - cx);
    double sweep = a2 - a1;
    const double PI2 = 6.28318530717958647692;
    while (sweep < 0)
        sweep += PI2;
    if (sweep < 1e-9) sweep = PI2; // start == end → full ellipse
    // chord endpoints on the ellipse + the arc midpoint (which side to fill)
    double p1x = cx + ra * cos(a1), p1y = cy - rb2 * sin(a1);
    double p2x = cx + ra * cos(a2), p2y = cy - rb2 * sin(a2);
    double am = a1 + sweep / 2;
    double mx = cx + ra * cos(am), my = cy - rb2 * sin(am);
    double dx = p2x - p1x, dy = p2y - p1y;
    double sideArc = dx * (my - p1y) - dy * (mx - p1x);
    for (int y = t; y < b; y++) {
        double fy = (y - cy) / rb2;
        if (fy < -1 || fy > 1) continue;
        double half = ra * sqrt(1.0 - fy * fy);
        int xl = (int)ceil(cx - half), xr = (int)floor(cx + half);
        for (int x = xl; x <= xr; x++) {
            double side = dx * (y - p1y) - dy * (x - p1x);
            if (side * sideArc >= 0) MfxPutPixel(pDib, x, y, ix);
        }
    }
    MfxTouch(hdc);
    return TRUE;
}

BOOL Pie(HDC hdc, int l, int t, int r, int b, int x1, int y1, int x2, int y2)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return FALSE;
    HBITMAP__ *pDib = hdc->hDib;
    MfxBrush *pBr = MfxDcBrush(hdc);
    if (pBr->bNull) return TRUE;
    BYTE ix = MfxMapColor(hdc, pBr->cr);
    double cx = (l + r - 1) / 2.0, cy = (t + b - 1) / 2.0;
    double ra = (r - l) / 2.0, rb2 = (b - t) / 2.0;
    if (ra <= 0 || rb2 <= 0) return TRUE;
    double a1 = atan2(cy - y1, x1 - cx); // y flipped → math angles
    double a2 = atan2(cy - y2, x2 - cx);
    double sweep = a2 - a1;
    const double PI2 = 6.28318530717958647692;
    while (sweep < 0)
        sweep += PI2;
    if (sweep < 1e-9) sweep = PI2; // start == end → full ellipse
    for (int y = t; y < b; y++) {
        double fy = (y - cy) / rb2;
        if (fy < -1 || fy > 1) continue;
        double half = ra * sqrt(1.0 - fy * fy);
        int xl = (int)ceil(cx - half), xr = (int)floor(cx + half);
        for (int x = xl; x <= xr; x++) {
            double ang = atan2(cy - y, x - cx) - a1;
            while (ang < 0)
                ang += PI2;
            if (ang <= sweep) MfxPutPixel(pDib, x, y, ix);
        }
    }
    MfxTouch(hdc);
    return TRUE;
}

// ── palettes (M2) ────────────────────────────────────────────────────────────────────────────
// The game builds ONE CPalette from CDeskcppDoc::sysPalette and realizes it into the screen DC
// on every paint (OnDraw / the CMainFrame WM_PALETTE* handlers); CyclePalette animates ring
// ranges each tick. Model: a palette is 256 PALETTEENTRYs; RealizePalette copies them into the
// DC's selected-DIB color table (the render truth); AnimatePalette writes through to the last
// DC the palette was realized into, so cycling shows up without a re-realize — Win32-faithful
// for the game's single-screen use.

static void MfxPalToDib(HPALETTE hPal, HDC hdc, UINT iStart, UINT nCount)
{
    if (!MfxIsDc(hdc) || !hdc->hDib) return;
    if (iStart >= 256) return;
    if (iStart + nCount > 256) nCount = 256 - iStart;
    RGBQUAD *pDst = MfxDibPalette(hdc->hDib) + iStart;
    const PALETTEENTRY *pSrc = hPal->aPal + iStart;
    int bChanged = 0;
    for (UINT i = 0; i < nCount; i++) {
        if (pDst[i].rgbRed != pSrc[i].peRed || pDst[i].rgbGreen != pSrc[i].peGreen ||
            pDst[i].rgbBlue != pSrc[i].peBlue) {
            pDst[i].rgbRed = pSrc[i].peRed;
            pDst[i].rgbGreen = pSrc[i].peGreen;
            pDst[i].rgbBlue = pSrc[i].peBlue;
            pDst[i].rgbReserved = 0;
            bChanged = 1;
        }
    }
    if (!bChanged) return;
    ++g_nPaletteVersion;
    // a palette write changes what's on screen without touching pixels — on hardware-palette
    // Win95 it shows immediately, so fire the hooks like any other screen-DC write (palette
    // flash effects busy-wait on clock() and rely on the pump's clock-hook flush)
    MfxTouch(hdc);
}

HPALETTE CreatePalette(const LOGPALETTE *plpal)
{
    if (!plpal) return 0;
    HPALETTE h = (HPALETTE)calloc(1, sizeof(HPALETTE__));
    if (!h) return 0;
    h->nTag = MFX_TAG_PAL;
    h->nEntries = plpal->palNumEntries;
    if (h->nEntries > 256) h->nEntries = 256;
    memcpy(h->aPal, plpal->palPalEntry, h->nEntries * sizeof(PALETTEENTRY));
    return h;
}

HPALETTE CreateHalftonePalette(HDC)
{
    // 6x6x6 color cube + gray tail — close enough to Win32's; Canvas overwrites its DIB table
    // with the game palette (SetPalette) right after sampling this.
    HPALETTE h = (HPALETTE)calloc(1, sizeof(HPALETTE__));
    if (!h) return 0;
    h->nTag = MFX_TAG_PAL;
    h->nEntries = 256;
    for (int i = 0; i < 216; i++) {
        h->aPal[i].peRed = (BYTE)((i / 36) * 51);
        h->aPal[i].peGreen = (BYTE)(((i / 6) % 6) * 51);
        h->aPal[i].peBlue = (BYTE)((i % 6) * 51);
    }
    for (int i = 216; i < 256; i++)
        h->aPal[i].peRed = h->aPal[i].peGreen = h->aPal[i].peBlue = (BYTE)((i - 216) * 255 / 39);
    return h;
}

HPALETTE SelectPalette(HDC hdc, HPALETTE hPal, BOOL /*bForceBackground*/)
{
    if (!MfxIsDc(hdc)) return hPal;
    HPALETTE hOld = hdc->hPal;
    hdc->hPal = MfxIsPal(hPal) ? hPal : 0;
    return hOld;
}

UINT RealizePalette(HDC hdc)
{
    if (!MfxIsDc(hdc) || !MfxIsPal(hdc->hPal)) return 0;
    hdc->hPal->hdcRealized = hdc;
    MfxPalToDib(hdc->hPal, hdc, 0, hdc->hPal->nEntries);
    return hdc->hPal->nEntries;
}

BOOL AnimatePalette(HPALETTE hPal, UINT iStart, UINT nEntries, const PALETTEENTRY *ppe)
{
    if (!MfxIsPal(hPal) || !ppe || iStart >= 256) return FALSE;
    if (iStart + nEntries > 256) nEntries = 256 - iStart;
    memcpy(hPal->aPal + iStart, ppe, nEntries * sizeof(PALETTEENTRY));
    ++g_nPaletteVersion;
    if (MfxIsDc(hPal->hdcRealized) && hPal->hdcRealized->hPal == hPal)
        MfxPalToDib(hPal, hPal->hdcRealized, iStart, nEntries);
    return TRUE;
}

UINT GetPaletteEntries(HPALETTE hPal, UINT iStart, UINT nEntries, LPPALETTEENTRY ppe)
{
    if (!MfxIsPal(hPal) || !ppe || iStart >= 256) return 0;
    if (iStart + nEntries > 256) nEntries = 256 - iStart;
    memcpy(ppe, hPal->aPal + iStart, nEntries * sizeof(PALETTEENTRY));
    return nEntries;
}

UINT SetPaletteEntries(HPALETTE hPal, UINT iStart, UINT nEntries, const PALETTEENTRY *ppe)
{
    if (!MfxIsPal(hPal) || !ppe || iStart >= 256) return 0;
    if (iStart + nEntries > 256) nEntries = 256 - iStart;
    memcpy(hPal->aPal + iStart, ppe, nEntries * sizeof(PALETTEENTRY));
    ++g_nPaletteVersion;
    return nEntries;
}

UINT GetSystemPaletteEntries(HDC, UINT iStart, UINT nEntries, LPPALETTEENTRY ppe)
{
    // the Win95 8-bit static palette: 10 low + 10 high system colors, middle zeroed
    static const BYTE aStatic[20][3] = {
        {0x00, 0x00, 0x00}, {0x80, 0x00, 0x00}, {0x00, 0x80, 0x00}, {0x80, 0x80, 0x00},
        {0x00, 0x00, 0x80}, {0x80, 0x00, 0x80}, {0x00, 0x80, 0x80}, {0xc0, 0xc0, 0xc0},
        {0xc0, 0xdc, 0xc0}, {0xa6, 0xca, 0xf0}, {0xff, 0xfb, 0xf0}, {0xa0, 0xa0, 0xa4},
        {0x80, 0x80, 0x80}, {0xff, 0x00, 0x00}, {0x00, 0xff, 0x00}, {0xff, 0xff, 0x00},
        {0x00, 0x00, 0xff}, {0xff, 0x00, 0xff}, {0x00, 0xff, 0xff}, {0xff, 0xff, 0xff},
    };
    if (!ppe || iStart >= 256) return 0;
    if (iStart + nEntries > 256) nEntries = 256 - iStart;
    for (UINT i = 0; i < nEntries; i++) {
        UINT n = iStart + i;
        int nStatic = (n < 10) ? (int)n : (n >= 246 ? (int)(n - 246 + 10) : -1);
        ppe[i].peRed = nStatic >= 0 ? aStatic[nStatic][0] : 0;
        ppe[i].peGreen = nStatic >= 0 ? aStatic[nStatic][1] : 0;
        ppe[i].peBlue = nStatic >= 0 ? aStatic[nStatic][2] : 0;
        ppe[i].peFlags = 0;
    }
    return nEntries;
}

UINT GetNearestPaletteIndex(HPALETTE hPal, COLORREF cr)
{
    if (!MfxIsPal(hPal)) return 0;
    int r = (int)(cr & 0xff), g = (int)((cr >> 8) & 0xff), b = (int)((cr >> 16) & 0xff);
    UINT nBest = 0;
    long nBestDist = 0x7fffffff;
    for (UINT i = 0; i < hPal->nEntries; i++) {
        long dr = r - hPal->aPal[i].peRed, dg = g - hPal->aPal[i].peGreen,
             db = b - hPal->aPal[i].peBlue;
        long d = dr * dr + dg * dg + db * db;
        if (d < nBestDist) {
            nBestDist = d;
            nBest = i;
        }
    }
    return nBest;
}

// ── extension API (microfx.h) — presentation reads the DIB back out ────────────────────────

extern "C" int MfxGetDCDib(HDC hdc, MFXDIB *pOut)
{
    if (!MfxIsDc(hdc) || !hdc->hDib || !pOut) return 0;
    pOut->nWidth = hdc->hDib->nWidth;
    pOut->nHeight = hdc->hDib->nHeight;
    pOut->pBits = hdc->hDib->pBits;
    pOut->pPal = MfxDibPalette(hdc->hDib);
    pOut->nPitch = hdc->hDib->nPitch;
    return 1;
}

extern "C" int MfxWriteMFXDIBToBMP(const MFXDIB *pDib, const char *pszPath)
{
    if (!pDib || !pDib->pBits) return 0;
    const auto path = MfxResolvePath(pszPath, true);
    if (path.empty()) return 0;
#ifdef _WIN32
    FILE *f = _wfopen(path.c_str(), L"wb");
#else
    FILE *f = fopen(path.c_str(), "wb");
#endif
    if (!f) {
        fprintf(stderr, "microfx: cannot create framebuffer file: %s\n", pszPath);
        return 0;
    }

    const unsigned nPalBytes = 256 * 4;
    const unsigned nOffBits = 14 + 40 + nPalBytes;
    const unsigned filePitch = ((unsigned)pDib->nWidth + 3) & ~3u;
    const unsigned nImage = filePitch * (unsigned)pDib->nHeight;
    unsigned char hdr[14 + 40] = {'B', 'M'};
    unsigned nSize = nOffBits + nImage;
    memcpy(hdr + 2, &nSize, 4);
    memcpy(hdr + 10, &nOffBits, 4);
    unsigned n40 = 40;
    memcpy(hdr + 14, &n40, 4);
    int w = pDib->nWidth;
    memcpy(hdr + 18, &w, 4);
    int h = pDib->nHeight;
    memcpy(hdr + 22, &h, 4); // positive = bottom-up
    unsigned short one = 1, bpp = 8;
    memcpy(hdr + 26, &one, 2);
    memcpy(hdr + 28, &bpp, 2);
    unsigned nClr = 256;
    memcpy(hdr + 34, &nImage, 4);
    memcpy(hdr + 46, &nClr, 4);
    bool written = fwrite(hdr, 1, sizeof(hdr), f) == sizeof(hdr) &&
                   fwrite(pDib->pPal, 1, nPalBytes, f) == nPalBytes;
    const unsigned char padding[3] = {};
    for (int row = pDib->nHeight - 1; row >= 0; row--) // our bits are top-down; BMP wants bottom-up
        if (written) {
            written = fwrite(pDib->pBits + (size_t)row * MfxDIBPitch(pDib), 1, (size_t)pDib->nWidth,
                             f) == (size_t)pDib->nWidth &&
                      fwrite(padding, 1, filePitch - pDib->nWidth, f) == filePitch - pDib->nWidth;
        }
    if (fclose(f) != 0) written = false;
    if (!written) fprintf(stderr, "microfx: framebuffer write failed: %s\n", pszPath);
    return written ? 1 : 0;
}

extern "C" int MfxWriteDibBMP(HDC hdc, const char *pszPath)
{
    MFXDIB dib;
    if (!MfxGetDCDib(hdc, &dib)) return 0;
    return MfxWriteMFXDIBToBMP(&dib, pszPath);
}
