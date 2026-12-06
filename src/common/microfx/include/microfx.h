// microfx extension API — NOT part of the Win32/MFC surface. Harnesses and the (M2+) platform
// layer use these to reach behind the GDI handles (present a DC's DIB, dump it to disk).
// Game TUs must never include this header.
#ifndef MICROFX_H
#define MICROFX_H

#include <windows.h>
#include <time.h>

extern "C" {

// Snapshot view of the DIB currently selected into a memory DC. Pointers alias the live
// object — valid until the bitmap is deleted or another bitmap is selected.
typedef struct MFXDIB {
    int nWidth;
    int nHeight;
    unsigned char *pBits; // 8bpp, top-down
    const RGBQUAD *pPal;  // 256 entries (BGRA byte order, Win32 RGBQUAD)
#ifdef __cplusplus
    int nPitch = 0; // 0 denotes tightly packed externally supplied pixels
#else
    int nPitch;
#endif
} MFXDIB;

static inline int MfxDIBPitch(const MFXDIB *dib) { return dib->nPitch ? dib->nPitch : dib->nWidth; }

// Fill *pOut from hdc's selected DIB. Returns 1 on success, 0 if hdc has no DIB selected.
int MfxGetDCDib(HDC hdc, MFXDIB *pOut);
// Window-client view of the same pixels/palette. Deleting its DC releases only view metadata.
HDC MfxCreateWindowDC(HDC screen, int x, int y, int width, int height);

// Write hdc's selected DIB as an 8-bit indexed .bmp (palette included). 1 on success.
int MfxWriteDibBMP(HDC hdc, const char *pszPath);

// Write an already-fetched MFXDIB (e.g. a synthetic composed buffer with no owning HDC — the
// menu-bar-plus-game-view compose in mfxpump.cpp) as an 8-bit indexed .bmp. 1 on success.
int MfxWriteMFXDIBToBMP(const MFXDIB *pDib, const char *pszPath);

// Present-on-screen-write hook: after any primitive whose destination is hdcScreen, gdi calls
// pfn. The pump registers a dirty-marker here (presents are deferred and flushed per pump
// iteration / via the clock hook below) so game code that animates the screen inside a single
// handler (clock() busy-wait loops) is shown per frame, matching Win32's immediate screen-DC
// visibility, without paying a full window present per primitive. Pass (0, 0) to unregister.
void MfxSetScreenWriteHook(HDC hdcScreen, void (*pfn)(void));

// Clock hook: mfx_clock() (the game's clock(), afxwin.h tail #define) calls pfn on every poll.
// The pump registers its throttled present-flush here — busy-wait animation loops poll clock()
// right after each frame's draws, so a deferred present still reaches the window mid-handler.
// Pass 0 to unregister.
void MfxSetClockHook(void (*pfn)(void));
// Optional time inputs for scoped diagnostics; null restores each host source.
void MfxSetTimeSources(time_t (*seconds)(void), clock_t (*milliseconds)(void));

// Observe the full MSVC RNG state without advancing it.
DWORD MfxGetRandomState(void);
// Optional diagnostics after seeding/drawing. Null disables observation.
void MfxSetRandomHook(void (*hook)(int seeded, DWORD state, int value));

// 1 once MfxPlatInit has succeeded (the pump is live; modal GetMessageA waits can complete).
int MfxPumpIsUp(void);

// Presentation-only fade: the palette handed to the platform is scaled from nFromPct to nToPct
// (0 = black, 100 = unchanged) over nMs, then held at nToPct. DIB pixels and color tables are
// never modified, so no application-visible palette state changes.
void MfxBeginPresentFade(int nFromPct, int nToPct, unsigned nMs);
int MfxPresentFadeDone(void);

// Application handoff (launcher → game): request before the running application's Run() ends.
// The platform window then survives the session; the next Run() takes it over (retitled and
// resized to its own frame) and fades its complete startup frame in over nFadeInMs before
// dispatching queued input or starting application timers at their original intervals.
void MfxHandOffWindow(unsigned nFadeInMs);
// Like MfxHandOffWindow, armed for the current application's exit without overwriting an
// incoming handoff fade-in.
void MfxHandOffWindowOnExit(unsigned nFadeInMs);
// Close a window retained by MfxHandOffWindow when no application took it over.
void MfxReleaseHandedOffWindow(void);

// In-window Win95-style message box (mfxdlg.cpp, same control kit as CDialog::DoModal).
// Returns IDOK/IDCANCEL/IDYES/IDNO; -1 when no interactive platform is up — the caller
// (AfxMessageBox / MessageBoxA in core/) then falls back to the headless auto-answer.
int MfxShowMessageBox(const char *pszText, const char *pszCaption, unsigned nType);

// Overlay hook: fired BEFORE the present hook on every screen-DC write — the window layer
// re-composites visible child controls over the view (they're not separate surfaces here).
void MfxSetScreenOverlayHook(HDC hdcScreen, void (*pfn)(void));

// Batch many primitives into one hook fire (control painting). Hold/Release nest;
// Release at depth 0 fires the hooks for hdc.
void MfxTouchHold(void);
void MfxTouchRelease(HDC hdc);

// ── M4 resources: decoded image view of an HICON/HCURSOR/resource-bitmap handle ─────────────
// (res/mfxres.cpp decodes the bound EXE archive; gdi/mfxgdi.cpp draws the images.)
typedef struct MFXIMG {
    int nWidth;
    int nHeight;
    int xHot, yHot;             // cursors; 0 for icons/bitmaps
    int nSysCursor;             // != 0: a system cursor (IDC_* id), no pixels
    const unsigned char *pIdx;  // color-table indices, top-down, pitch == nWidth
    const unsigned char *pMask; // AND plane (null for bitmaps); see bMonochrome
    const RGBQUAD *pPal;        // the image's OWN color table
    int bMonochrome;            // 1bpp icon/cursor: pIdx is XOR, pMask is AND
} MFXIMG;

// Raw Win32-layout resource data. Aliases the active MfxResourceScope.
const unsigned char *MfxFindResourceData(unsigned nType, unsigned nId, unsigned *pnSize);

// Decode handle → image view. Returns 1 if the handle is a res/ image object.
int MfxGetImage(const void *hImg, MFXIMG *pOut);

// Win32 AND/XOR composition for a validated image pixel, in COLORREF RGB order.
// nPixel must be in bounds; bitmaps without a mask overwrite the destination.
COLORREF MfxCompositeImagePixel(const MFXIMG *pImg, size_t nPixel, COLORREF background);

// Composite a validated image into native ARGB8888 words, clipping at the frame edges.
// Pitch is in bytes; destination alpha and source image storage are preserved.
void MfxCompositeImageArgb(const MFXIMG *image, void *pixels, int width, int height, int pitch,
                           int x, int y);

// Draw an image into a DC with per-pixel color mapping into the DC palette (mask honored).
void MfxDrawImage(HDC hdc, int x, int y, const MFXIMG *pImg);

#ifdef __PSP__
// Native 480x272 UI/HUD layer + hardware-scaled 288x288 playfield layer on PSP.
typedef struct MFXPSPPLAYLAYER {
    const unsigned char *pBits;       // 8bpp top-down playfield buffer (nSrcW x nSrcH)
    int nSrcW;
    int nSrcH;
    RECT dstRect;                     // destination rect in the 480x272 UI frame
    const unsigned char *pOpaqueMask; // 1 byte per pixel in dstRect (1 = UI on top, 0 = playfield)
    const unsigned char *pScreenBase; // g_hdcOverlay->hDib->pBits (for present-overlay diff)
    int nScreenPitch;
    int bDirty;
    int bHasOpaque;
    int nOpaqueMinY;
    int nOpaqueMaxY;
} MFXPSPPLAYLAYER;

void MfxPspEnablePlayLayer(RECT dstRect, int srcW, int srcH);
void MfxPspDisablePlayLayer(void);
int MfxPspPlayLayerActive(void);
int MfxPspBlitPlayfield(HDC hdcSrc, int dstOffX, int dstOffY, int w, int h, int srcX, int srcY);
int MfxPspBlitPlayfieldKeepOpaque(HDC hdcSrc, int dstOffX, int dstOffY, int w, int h, int srcX,
                                  int srcY);
const MFXPSPPLAYLAYER *MfxPspGetPlayLayer(void);
void MfxPspClearPlayDirty(void);
int MfxPspConsumeUiDirty(void);
int MfxPspConsumeUiRightDirty(void);
int MfxPspConsumeTouchDirtyRect(RECT *pOut);
void MfxPspMarkUiDirty(void);
void MfxPspSetOverlayInPlayfield(int bActive);
int MfxPspOverlayInPlayfield(void);
#endif

} // extern "C"

#endif
