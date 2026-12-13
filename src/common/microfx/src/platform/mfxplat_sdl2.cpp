// microfx platform/ — the SDL2 video/input backend. Implements the
// mfxplat.h contract: window + present (window-surface blit, or YODA_ACCEL=1 renderer +
// streaming texture), SDL events → MFXPLATEVENT (SDL keycodes → Win32 VKs), cursor display
// (software composite at present time by default, YODA_HWCURSOR=1 for SDL color cursors).
// ALL policy lives in the neutral pump (mfxpump.cpp) — this TU only moves pixels and events.
// Selected by ODA_SDL_VERSION=2.

#include <mfxplat.h>
#include "mfxdisplay_helper.h"
#include "mfxpadfold.h"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#ifdef __vita__
#include <malloc.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/dmac.h>
#endif

static SDL_Window *s_pWin = 0;
static bool s_videoInitialized = false;
static SDL_Cursor *s_previousCursor = nullptr;
static int s_previousVisibility = SDL_ENABLE;
static int s_nScale = 2;
static bool s_controllersInitialized = false;
static MfxPadFold s_pad;
static SDL_JoystickID s_controllerId = -1;
static int MfxControllerGlyphStyle(SDL_JoystickID id)
{
#if defined(__SWITCH__)
    (void)id;
    return MFXGLYPH_NINTENDO;
#elif defined(__vita__) || defined(__PSP__)
    (void)id;
    return MFXGLYPH_PLAYSTATION;
#elif SDL_VERSION_ATLEAST(2, 0, 12)
    SDL_GameController *controller = SDL_GameControllerFromInstanceID(id);
    auto type = controller ? SDL_GameControllerGetType(controller) : SDL_CONTROLLER_TYPE_UNKNOWN;
    if (!controller)
        for (int i = 0; i < SDL_NumJoysticks(); ++i)
            if (SDL_JoystickGetDeviceInstanceID(i) == id) {
                type = SDL_GameControllerTypeForIndex(i);
                break;
            }
    switch (type) {
    case SDL_CONTROLLER_TYPE_PS3:
    case SDL_CONTROLLER_TYPE_PS4: return MFXGLYPH_PLAYSTATION;
#if SDL_VERSION_ATLEAST(2, 0, 14)
    case SDL_CONTROLLER_TYPE_PS5: return MFXGLYPH_PLAYSTATION;
#endif
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO: return MFXGLYPH_NINTENDO;
#if SDL_VERSION_ATLEAST(2, 24, 0)
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return MFXGLYPH_NINTENDO;
#endif
    default: return MFXGLYPH_XBOX;
    }
#else
    (void)id;
    return MFXGLYPH_XBOX;
#endif
}
static int s_windowMode = MfxDisplayDefaultWindowMode();
static int s_scalingMode = MFXPLAT_SCALING_ASPECT_FIT;
static bool s_showFps = false;
static MfxFpsCounter s_fpsCounter;
static int s_nW = 0, s_nH = 0;
static int s_nTexW = 0, s_nTexH = 0;
static bool s_bHasVsync = false;
static bool s_bFrameUploaded = false;
static int s_nTexScaleMode[3] = {-1, -1, -1};
static int s_windowedW = 0, s_windowedH = 0;
static std::vector<SDL_DisplayMode> s_resolutions;
static int s_resolutionIndex = 0;
static int s_desiredResW = 0, s_desiredResH = 0;
static bool s_resolutionsPopulated = false;
// Present placement (output pixels): computed by MfxComputeViewport. Mouse input maps back
// through the exact same transform.
static MfxViewport s_presentViewport{};
static int s_presentFrameW = 0, s_presentFrameH = 0;
static float s_fPixelsPerPoint = 1.0f;

static int MfxPadButton(Uint8 button, int glyphStyle)
{
    const bool nintendo = (glyphStyle == MFXGLYPH_NINTENDO);
    switch (button) {
    case SDL_CONTROLLER_BUTTON_A: return nintendo ? MFXPAD_B : MFXPAD_A;
    case SDL_CONTROLLER_BUTTON_B: return nintendo ? MFXPAD_A : MFXPAD_B;
    case SDL_CONTROLLER_BUTTON_X: return nintendo ? MFXPAD_Y : MFXPAD_X;
    case SDL_CONTROLLER_BUTTON_Y: return nintendo ? MFXPAD_X : MFXPAD_Y;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return MFXPAD_LB;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return MFXPAD_RB;
    case SDL_CONTROLLER_BUTTON_BACK: return MFXPAD_BACK;
    case SDL_CONTROLLER_BUTTON_START: return MFXPAD_START;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: return MFXPAD_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return MFXPAD_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return MFXPAD_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return MFXPAD_RIGHT;
    default: return -1;
    }
}

static int MfxPadAxis(Uint8 axis)
{
    switch (axis) {
    case SDL_CONTROLLER_AXIS_LEFTX: return MFXPAD_AXIS_LEFTX;
    case SDL_CONTROLLER_AXIS_LEFTY: return MFXPAD_AXIS_LEFTY;
    case SDL_CONTROLLER_AXIS_TRIGGERLEFT: return MFXPAD_AXIS_LT;
    case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: return MFXPAD_AXIS_RT;
    case SDL_CONTROLLER_AXIS_RIGHTX: return MFXPAD_AXIS_RIGHTX;
    case SDL_CONTROLLER_AXIS_RIGHTY: return MFXPAD_AXIS_RIGHTY;
    default: return -1;
    }
}

// YODA_ACCEL=1 (opt-in): SDL_Renderer + streaming texture present path. The default path
// (SDL_GetWindowSurface/SDL_UpdateWindowSurface) is a CPU blit that, per SDL2's Cocoa
// backend, effectively syncs with the window compositor on every call — fine for the
// one-present-per-tick cadence the v81 deferred-present pump guarantees. This path makes each
// individual present cheaper (GPU-scaled RenderCopy instead of a CPU BlitScaled + full
// window-surface flush). User-verified working (v81): correct rendering, marginal speed
// difference post-batching — kept opt-in. YODA_VSYNC=1 re-adds SDL_RENDERER_PRESENTVSYNC.
static SDL_Renderer *s_pRen = 0;
static SDL_Texture *s_pFrameTex = 0;
#ifdef __vita__
static SDL_Texture *s_pFrameTexRing[3] = {0, 0, 0};
static int s_nFrameTexIdx = 0;
static uint16_t *s_pVitaRgb565 = 0;
static size_t s_nVitaRgb565Pixels = 0;

static void MfxCompositeImageRgb565(const MFXIMG *image, uint16_t *pixels, int width, int height,
                                    int x0, int y0)
{
    if (!image || !image->pIdx || !pixels) return;
    for (int y = 0; y < image->nHeight; ++y) {
        const int dy = y0 + y;
        if (dy < 0 || dy >= height) continue;
        uint16_t *row = pixels + (size_t)dy * width;
        for (int x = 0; x < image->nWidth; ++x) {
            const int dx = x0 + x;
            if (dx < 0 || dx >= width) continue;
            const size_t n = (size_t)y * image->nWidth + x;
            if (image->pMask && image->pMask[n] && MfxCompositeImagePixel(image, n, 0) == 0)
                continue;
            const uint16_t dst = row[dx];
            const COLORREF bg =
                RGB(((dst >> 11) & 0x1fu) << 3, ((dst >> 5) & 0x3fu) << 2, (dst & 0x1fu) << 3);
            const COLORREF color = MfxCompositeImagePixel(image, n, bg);
            row[dx] = (uint16_t)(((GetRValue(color) >> 3) << 11) | ((GetGValue(color) >> 2) << 5) |
                                 (GetBValue(color) >> 3));
        }
    }
}
#endif

#ifdef __PSP__
// PSP GU enforces a 512x512 max texture size; split wider frames (e.g. 640x360) horizontally.
// For native 480x272 UI + hardware-scaled 288x288 playfield, s_pFrameTex uses ABGR1555 (1-bit
// alpha) at 1:1 nearest over s_pPspPlayTex (BGR565, linear).
static constexpr int kPspMaxTexW = 512;
static SDL_Texture *s_pPspRightTex = 0;
static SDL_Texture *s_pPspPlayTex = 0;
static int s_nPspPlayTexW = 0, s_nPspPlayTexH = 0;
static uint16_t *s_pPspPlayBgr565 = 0;
static size_t s_nPspPlayBgr565Pixels = 0;
static uint16_t s_aPspPlayPal[256] = {};
static bool s_bPspPlayValid = false;
static bool s_bPspPrevPlayActive = false;
static bool s_bPspPlayOverlayClear = false;
static const unsigned char *s_pPspLastDibBits = nullptr;
static const unsigned char *s_pPspPrevCurIdx = nullptr;
static uint8_t s_aPspUiPalUsed[256] = {};
static int s_nPspLeftW = 0;
static int s_nPspRightW = 0;
static uint16_t *s_pPspBgr565 = 0;
static unsigned char *s_pPspPrevDib = 0;
static size_t s_nPspBgr565Pixels = 0;
static uint16_t s_aPspPrevPal[256] = {};
static bool s_bPspPrevValid = false;
static bool s_bPspPrevCursor = false;
static int s_nPspPrevCurY0 = 0, s_nPspPrevCurY1 = 0;
static int s_nPspPrevCurX0 = 0, s_nPspPrevCurX1 = 0;

static void MfxCompositeImageAbgr1555(const MFXIMG *image, uint16_t *pixels, int width, int height,
                                      int x0, int y0)
{
    if (!image || !image->pIdx || !pixels) return;
    for (int y = 0; y < image->nHeight; ++y) {
        const int dy = y0 + y;
        if (dy < 0 || dy >= height) continue;
        uint16_t *row = pixels + (size_t)dy * width;
        for (int x = 0; x < image->nWidth; ++x) {
            const int dx = x0 + x;
            if (dx < 0 || dx >= width) continue;
            const size_t n = (size_t)y * image->nWidth + x;
            if (image->pMask && image->pMask[n] && MfxCompositeImagePixel(image, n, 0) == 0)
                continue;
            const uint16_t dst = row[dx];
            const COLORREF bg =
                RGB((dst & 0x1fu) << 3, ((dst >> 5) & 0x1fu) << 3, ((dst >> 10) & 0x1fu) << 3);
            const COLORREF color = MfxCompositeImagePixel(image, n, bg);
            row[dx] = (uint16_t)(0x8000u | ((GetBValue(color) >> 3) << 10) |
                                 ((GetGValue(color) >> 3) << 5) | (GetRValue(color) >> 3));
        }
    }
}
#endif

static void MfxDestroyFrameTextures(void)
{
#ifdef __vita__
    for (int i = 0; i < 3; ++i) {
        if (s_pFrameTexRing[i]) {
            SDL_DestroyTexture(s_pFrameTexRing[i]);
            s_pFrameTexRing[i] = 0;
        }
    }
    s_pFrameTex = 0;
    s_nFrameTexIdx = 0;
#elif defined(__PSP__)
    if (s_pPspPlayTex) {
        SDL_DestroyTexture(s_pPspPlayTex);
        s_pPspPlayTex = 0;
    }
    s_nPspPlayTexW = 0;
    s_nPspPlayTexH = 0;
    s_bPspPlayValid = false;
    s_bPspPrevPlayActive = false;
    s_bPspPlayOverlayClear = false;
    if (s_pPspRightTex) {
        SDL_DestroyTexture(s_pPspRightTex);
        s_pPspRightTex = 0;
    }
    if (s_pFrameTex) {
        SDL_DestroyTexture(s_pFrameTex);
        s_pFrameTex = 0;
    }
    s_nPspLeftW = 0;
    s_nPspRightW = 0;
    s_bPspPrevValid = false;
#else
    if (s_pFrameTex) {
        SDL_DestroyTexture(s_pFrameTex);
        s_pFrameTex = 0;
    }
#endif
    s_nTexW = 0;
    s_nTexH = 0;
    s_bFrameUploaded = false;
    s_nTexScaleMode[0] = -1;
    s_nTexScaleMode[1] = -1;
    s_nTexScaleMode[2] = -1;
}

static bool MfxCreateFrameTextures(int w, int h)
{
    MfxDestroyFrameTextures();
    if (!s_pRen || w <= 0 || h <= 0) return false;
#ifdef __vita__
    for (int i = 0; i < 3; ++i) {
        s_pFrameTexRing[i] =
            SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, w, h);
        if (!s_pFrameTexRing[i]) {
            MfxDestroyFrameTextures();
            return false;
        }
    }
    s_nFrameTexIdx = 0;
    s_pFrameTex = s_pFrameTexRing[0];
    const size_t needPixels = (size_t)w * (size_t)h;
    if (needPixels > s_nVitaRgb565Pixels) {
        free(s_pVitaRgb565);
        s_pVitaRgb565 = (uint16_t *)memalign(64, needPixels * sizeof(uint16_t));
        s_nVitaRgb565Pixels = s_pVitaRgb565 ? needPixels : 0;
        if (!s_pVitaRgb565) {
            MfxDestroyFrameTextures();
            return false;
        }
    }
#elif defined(__PSP__)
    const int leftW = (w > kPspMaxTexW) ? kPspMaxTexW : w;
    const int rightW = (w > kPspMaxTexW) ? (w - kPspMaxTexW) : 0;
    if (rightW > kPspMaxTexW || h > kPspMaxTexW) return false;
    s_pFrameTex =
        SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_ABGR1555, SDL_TEXTUREACCESS_STREAMING, leftW, h);
    if (!s_pFrameTex) {
        MfxDestroyFrameTextures();
        return false;
    }
    if (rightW > 0) {
        s_pPspRightTex = SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_ABGR1555,
                                           SDL_TEXTUREACCESS_STREAMING, rightW, h);
        if (!s_pPspRightTex) {
            MfxDestroyFrameTextures();
            return false;
        }
    }
    const size_t needPixels = (size_t)w * (size_t)h;
    if (needPixels > s_nPspBgr565Pixels) {
        free(s_pPspBgr565);
        free(s_pPspPrevDib);
        s_pPspBgr565 = (uint16_t *)malloc(needPixels * sizeof(uint16_t));
        s_pPspPrevDib = (unsigned char *)malloc(needPixels);
        s_nPspBgr565Pixels = (s_pPspBgr565 && s_pPspPrevDib) ? needPixels : 0;
        if (!s_pPspBgr565 || !s_pPspPrevDib) {
            MfxDestroyFrameTextures();
            return false;
        }
    }
    s_bPspPrevValid = false;
    s_nPspLeftW = leftW;
    s_nPspRightW = rightW;
#else
    s_pFrameTex =
        SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h);
    if (!s_pFrameTex) return false;
#endif
    s_nTexW = w;
    s_nTexH = h;
    return true;
}

static void MfxMapPointer(float wx, float wy, int *px, int *py)
{
    if (s_presentViewport.w > 0 && s_presentViewport.h > 0 && s_presentFrameW > 0 &&
        s_presentFrameH > 0) {
        MfxMapViewportPoint(wx * s_fPixelsPerPoint, wy * s_fPixelsPerPoint, s_presentViewport,
                            s_presentFrameW, s_presentFrameH, px, py);
    } else {
        *px = (int)wx / s_nScale;
        *py = (int)wy / s_nScale;
    }
}

static bool s_touchActive = false;
static SDL_FingerID s_touchFingerId = 0;

static void MfxMapTouch(float nx, float ny, int *px, int *py)
{
    int w = 0, h = 0;
    if (s_pWin) SDL_GetWindowSize(s_pWin, &w, &h);
    if (w <= 0 || h <= 0) {
        w = s_nW * s_nScale;
        h = s_nH * s_nScale;
    }
    MfxMapPointer(nx * (float)w, ny * (float)h, px, py);
}

// soft-cursor state (MfxPlatSetCursor decides; MfxPlatPresent composites)
static MFXIMG s_softCursor{};
static bool s_softCursorActive = false;
static int s_xHot = 0, s_yHot = 0;
static struct {
    const void *pKey;
    SDL_Surface *pSurf;
    SDL_Cursor *pHw;
} aCache[24]{};
static int nCache = 0;

// ── init / teardown ──────────────────────────────────────────────────────────────────────────

// Cached cursors are keyed by the application's HCURSOR values, which die with its resources.
static void MfxForgetCursors(void)
{
    s_softCursorActive = false;
    s_softCursor = {};
    if (nCache) SDL_SetCursor(SDL_GetDefaultCursor());
    for (int i = 0; i < nCache; ++i) {
        if (aCache[i].pHw) SDL_FreeCursor(aCache[i].pHw);
        if (aCache[i].pSurf) SDL_FreeSurface(aCache[i].pSurf);
        aCache[i] = {};
    }
    nCache = 0;
}

// An application handoff: the next application takes over the live window.
static int MfxReuseWindow(const char *pszTitle, int nW, int nH, int nScale)
{
    MfxForgetCursors();
    s_touchActive = false;
    s_nScale = (nScale >= 1) ? nScale : 1;
    s_nW = nW;
    s_nH = nH;
    SDL_SetWindowTitle(s_pWin, pszTitle);
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
    int nOldW = 0, nOldH = 0, x = 0, y = 0;
    SDL_GetWindowSize(s_pWin, &nOldW, &nOldH);
    SDL_GetWindowPosition(s_pWin, &x, &y);
    int nNewW = nW * s_nScale, nNewH = nH * s_nScale;
    s_windowedW = nNewW;
    s_windowedH = nNewH;
    if (s_windowMode == MFXPLAT_WINDOW_WINDOWED && (nNewW != nOldW || nNewH != nOldH)) {
        SDL_SetWindowSize(s_pWin, nNewW, nNewH);
        SDL_SetWindowPosition(s_pWin, x + (nOldW - nNewW) / 2, y + (nOldH - nNewH) / 2);
    }
#endif
    if (s_pRen) {
        if (!MfxCreateFrameTextures(nW, nH)) {
            fprintf(stderr, "microfx: cannot resize frame texture: %s\n", SDL_GetError());
            return -1;
        }
    }
    return 1;
}

// Window chrome (title bar) the fit leaves room for, in screen points.
static const int kMfxTitleAllowance = 64;

static int MfxFitScaleIn(int nAvailW, int nAvailH, int nW, int nH)
{
    if (nW <= 0 || nH <= 0) return 0;
    int nScale = nAvailW / nW;
    if ((nAvailH - kMfxTitleAllowance) / nH < nScale) nScale = (nAvailH - kMfxTitleAllowance) / nH;
    return nScale >= 1 ? nScale : 1;
}

extern "C" int MfxPlatFitScale(int nW, int nH)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    (void)nW;
    (void)nH;
    return 0;
#else
    SDL_Rect bounds;
    int display = s_pWin ? SDL_GetWindowDisplayIndex(s_pWin) : 0;
    if (display < 0 || SDL_GetDisplayUsableBounds(display, &bounds) != 0) return 0;
    return MfxFitScaleIn(bounds.w, bounds.h, nW, nH);
#endif
}

static void MfxEnsureResolutions(void)
{
    if (s_resolutionsPopulated || !s_videoInitialized) return;
    s_resolutions.clear();
    int display = s_pWin ? SDL_GetWindowDisplayIndex(s_pWin) : 0;
    if (display < 0) display = 0;
    int count = SDL_GetNumDisplayModes(display);
    for (int i = 0; i < count; ++i) {
        SDL_DisplayMode mode;
        if (SDL_GetDisplayMode(display, i, &mode) != 0) continue;
        if (mode.w < 640 || mode.h < 480) continue;
        bool dup = false;
        for (const auto &existing : s_resolutions) {
            if (existing.w == mode.w && existing.h == mode.h) {
                dup = true;
                break;
            }
        }
        if (!dup) s_resolutions.push_back(mode);
    }
    SDL_DisplayMode desktop{};
    const bool hasDesktop = SDL_GetDesktopDisplayMode(display, &desktop) == 0;
    if (s_resolutions.empty() && hasDesktop && desktop.w > 0 && desktop.h > 0)
        s_resolutions.push_back(desktop);
    s_resolutionsPopulated = true;
    s_resolutionIndex = 0;
    if (s_desiredResW > 0 && s_desiredResH > 0) {
        for (size_t i = 0; i < s_resolutions.size(); ++i) {
            if (s_resolutions[i].w == s_desiredResW && s_resolutions[i].h == s_desiredResH) {
                s_resolutionIndex = static_cast<int>(i);
                return;
            }
        }
    }
    if (hasDesktop) {
        for (size_t i = 0; i < s_resolutions.size(); ++i) {
            if (s_resolutions[i].w == desktop.w && s_resolutions[i].h == desktop.h) {
                s_resolutionIndex = static_cast<int>(i);
                return;
            }
        }
    }
}

static void MfxApplyWindowMode(void)
{
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
    if (!s_pWin || !MfxDisplaySupportsWindowMode()) return;
    switch (s_windowMode) {
    case MFXPLAT_WINDOW_WINDOWED: {
        SDL_SetWindowFullscreen(s_pWin, 0);
        int w = s_windowedW > 0 ? s_windowedW : (s_nW * s_nScale);
        int h = s_windowedH > 0 ? s_windowedH : (s_nH * s_nScale);
        if (w > 0 && h > 0) SDL_SetWindowSize(s_pWin, w, h);
        SDL_SetWindowPosition(s_pWin, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        break;
    }
    case MFXPLAT_WINDOW_BORDERLESS:
        SDL_SetWindowFullscreen(s_pWin, SDL_WINDOW_FULLSCREEN_DESKTOP);
        break;
    case MFXPLAT_WINDOW_FULLSCREEN:
        MfxEnsureResolutions();
        if (!s_resolutions.empty() && s_resolutionIndex >= 0 &&
            s_resolutionIndex < static_cast<int>(s_resolutions.size())) {
            SDL_SetWindowDisplayMode(s_pWin, &s_resolutions[s_resolutionIndex]);
            SDL_SetWindowFullscreen(s_pWin, SDL_WINDOW_FULLSCREEN);
        } else {
            SDL_SetWindowFullscreen(s_pWin, SDL_WINDOW_FULLSCREEN_DESKTOP);
        }
        break;
    }
#endif
}

extern "C" int MfxPlatSupportsWindowMode(void) { return MfxDisplaySupportsWindowMode(); }
extern "C" int MfxPlatDefaultWindowMode(void) { return MfxDisplayDefaultWindowMode(); }
extern "C" int MfxPlatGetWindowMode(void) { return s_windowMode; }
extern "C" const char *MfxPlatWindowModeName(int nMode) { return MfxDisplayWindowModeName(nMode); }

extern "C" void MfxPlatSetWindowMode(int nMode)
{
    if (nMode < 0 || nMode >= MFXPLAT_WINDOW_MODE_COUNT) return;
    if (!MfxDisplaySupportsWindowMode()) return;
    if (s_pWin && s_windowMode == MFXPLAT_WINDOW_WINDOWED && nMode != MFXPLAT_WINDOW_WINDOWED) {
        int curW = 0, curH = 0;
        SDL_GetWindowSize(s_pWin, &curW, &curH);
        if (curW > 0 && curH > 0) {
            s_windowedW = curW;
            s_windowedH = curH;
        }
    }
    s_windowMode = nMode;
    MfxApplyWindowMode();
}

extern "C" int MfxPlatGetResolutionCount(void)
{
    MfxEnsureResolutions();
    return static_cast<int>(s_resolutions.size());
}

extern "C" int MfxPlatGetResolutionIndex(void)
{
    MfxEnsureResolutions();
    return s_resolutionIndex;
}

extern "C" void MfxPlatSetResolutionIndex(int nIndex)
{
    MfxEnsureResolutions();
    if (nIndex < 0 || nIndex >= static_cast<int>(s_resolutions.size())) return;
    s_resolutionIndex = nIndex;
    s_desiredResW = s_resolutions[nIndex].w;
    s_desiredResH = s_resolutions[nIndex].h;
    if (s_pWin && s_windowMode == MFXPLAT_WINDOW_FULLSCREEN) MfxApplyWindowMode();
}

extern "C" void MfxPlatGetResolution(int *pnWidth, int *pnHeight)
{
    MfxEnsureResolutions();
    int w = s_desiredResW;
    int h = s_desiredResH;
    if (!s_resolutions.empty() && s_resolutionIndex >= 0 &&
        s_resolutionIndex < static_cast<int>(s_resolutions.size())) {
        w = s_resolutions[s_resolutionIndex].w;
        h = s_resolutions[s_resolutionIndex].h;
    }
    if (pnWidth) *pnWidth = w;
    if (pnHeight) *pnHeight = h;
}

extern "C" void MfxPlatSetResolution(int nWidth, int nHeight)
{
    s_desiredResW = nWidth > 0 ? nWidth : 0;
    s_desiredResH = nHeight > 0 ? nHeight : 0;
    if (s_resolutionsPopulated && nWidth > 0 && nHeight > 0) {
        for (size_t i = 0; i < s_resolutions.size(); ++i) {
            if (s_resolutions[i].w == nWidth && s_resolutions[i].h == nHeight) {
                s_resolutionIndex = static_cast<int>(i);
                if (s_pWin && s_windowMode == MFXPLAT_WINDOW_FULLSCREEN) MfxApplyWindowMode();
                break;
            }
        }
    }
}

extern "C" int MfxPlatGetScalingMode(void) { return s_scalingMode; }
extern "C" void MfxPlatSetScalingMode(int nMode)
{
    if (nMode >= 0 && nMode < MFXPLAT_SCALING_COUNT) s_scalingMode = nMode;
}
extern "C" const char *MfxPlatScalingModeName(int nMode)
{
    return MfxDisplayScalingModeName(nMode);
}

extern "C" int MfxPlatGetShowFps(void) { return s_showFps ? 1 : 0; }
extern "C" void MfxPlatSetShowFps(int bEnabled)
{
    s_showFps = bEnabled != 0;
    if (!s_showFps) s_fpsCounter.reset();
}

extern "C" void MfxPlatSetFullscreen(int bOn)
{
    MfxPlatSetWindowMode(bOn ? MFXPLAT_WINDOW_BORDERLESS : MFXPLAT_WINDOW_WINDOWED);
}

extern "C" int MfxPlatGetFullscreen(void) { return s_windowMode != MFXPLAT_WINDOW_WINDOWED; }
extern "C" int MfxPlatCanSelectFolder(void) { return 0; }
extern "C" int MfxPlatShowFolderDialog(const char *, char *, int)
{
    return MFXPLAT_FILE_DIALOG_UNAVAILABLE;
}

extern "C" int MfxPlatControllerGlyphStyle(void)
{
#if defined(__SWITCH__)
    return MFXGLYPH_NINTENDO;
#elif defined(__vita__) || defined(__PSP__)
    return MFXGLYPH_PLAYSTATION;
#else
    if (!SDL_WasInit(SDL_INIT_GAMECONTROLLER)) return MFXGLYPH_XBOX;
    auto *last = s_controllerId >= 0 ? SDL_GameControllerFromInstanceID(s_controllerId) : nullptr;
    if (last && SDL_GameControllerGetAttached(last)) return MfxControllerGlyphStyle(s_controllerId);
    const int count = SDL_NumJoysticks();
    if (count < 0) SDL_Log("Cannot enumerate game controllers: %s", SDL_GetError());
    for (int i = 0; i < count; ++i)
        if (SDL_IsGameController(i))
            return MfxControllerGlyphStyle(SDL_JoystickGetDeviceInstanceID(i));
    return MFXGLYPH_XBOX;
#endif
}

extern "C" int MfxPlatInit(const char *pszTitle, int nW, int nH, int nScale)
{
    if (s_pWin) return MfxReuseWindow(pszTitle, nW, nH, nScale);
    s_nScale = (nScale >= 1) ? nScale : 1;
    s_nW = nW;
    s_nH = nH;
    SDL_SetMainReady();
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "microfx: SDL_Init: %s\n", SDL_GetError());
        return -1;
    }
    s_videoInitialized = true;
    // Like SDL3, neutral MFXPAD_* events describe physical positions, not printed letters.
#ifdef SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS
    SDL_SetHintWithPriority(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0", SDL_HINT_OVERRIDE);
#endif
    // Route touch events directly to left-click/drag so we never double-fire with SDL's
    // synthesized mouse events and can filter secondary fingers / Vita rear touchpad.
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
    s_touchActive = false;
    s_controllersInitialized = SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0;
    if (!s_controllersInitialized)
        fprintf(stderr, "microfx: game controllers unavailable: %s\n", SDL_GetError());
    s_previousCursor = SDL_GetCursor();
    s_previousVisibility = SDL_ShowCursor(SDL_QUERY);

#if defined(__SWITCH__)
    int initW = 1280, initH = 720;
    Uint32 winFlags = SDL_WINDOW_FULLSCREEN;
#elif defined(__vita__)
    int initW = 960, initH = 544;
    Uint32 winFlags = SDL_WINDOW_FULLSCREEN;
#elif defined(__PSP__)
    int initW = 480, initH = 272;
    Uint32 winFlags = SDL_WINDOW_FULLSCREEN;
#else
    int initW = nW * s_nScale, initH = nH * s_nScale;
    Uint32 winFlags = MfxDisplaySupportsWindowMode() ? SDL_WINDOW_RESIZABLE : 0;
#endif
    s_windowedW = initW;
    s_windowedH = initH;
    s_pWin = SDL_CreateWindow(pszTitle, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, initW,
                              initH, winFlags);
    if (!s_pWin) {
        fprintf(stderr, "microfx: SDL_CreateWindow: %s\n", SDL_GetError());
        MfxPlatShutdown();
        return -1;
    }
    MfxEnsureResolutions();
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
    if (s_windowMode != MFXPLAT_WINDOW_WINDOWED) MfxApplyWindowMode();
    SDL_StartTextInput(); // MFXPLAT_EV_CHAR synthesis (cheat-code buffer)
#endif

    bool wantRenderer = getenv("YODA_ACCEL") != nullptr;
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    wantRenderer = true;
#endif
    if (wantRenderer) {
#if defined(__vita__) || defined(__PSP__)
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1"); // linear — readable 1px fonts below 2x
#else
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); // nearest — chunky pixel-art look
#endif
#ifdef __vita__
        // VitaSDK's sdl2_vitagl lists opengles2 before VITA gxm; force native GXM so
        // RGB565 streaming textures map directly to VRAM without glTexSubImage2D overhead.
        // Explicitly re-enable render batching: setting SDL_HINT_RENDER_DRIVER otherwise
        // disables it and forces a full sceGxmBeginScene/sceGxmEndScene per draw call.
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "VITA gxm");
        SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1");
#endif
        Uint32 nRenFlags = SDL_RENDERER_ACCELERATED;
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
        nRenFlags |= SDL_RENDERER_PRESENTVSYNC;
#else
        if (getenv("YODA_VSYNC")) nRenFlags |= SDL_RENDERER_PRESENTVSYNC;
#endif
        s_pRen = SDL_CreateRenderer(s_pWin, -1, nRenFlags);
        s_bHasVsync = false;
        if (s_pRen) {
            SDL_RendererInfo rinfo{};
            if ((nRenFlags & SDL_RENDERER_PRESENTVSYNC) ||
                (SDL_GetRendererInfo(s_pRen, &rinfo) == 0 &&
                 (rinfo.flags & SDL_RENDERER_PRESENTVSYNC)))
                s_bHasVsync = true;
            MfxCreateFrameTextures(nW, nH);
        }
        if (!s_pRen || !s_pFrameTex) {
            fprintf(stderr,
                    "microfx: YODA_ACCEL renderer init failed (%s) — "
                    "falling back to window-surface present\n",
                    SDL_GetError());
            MfxDestroyFrameTextures();
            s_bHasVsync = false;
            if (s_pRen) {
                SDL_DestroyRenderer(s_pRen);
                s_pRen = 0;
            }
        }
    }
    return 1;
}

extern "C" void MfxPlatShutdown(void)
{
    s_softCursorActive = false;
    s_softCursor = {};
    if (s_videoInitialized) {
        SDL_SetCursor(s_previousCursor);
        SDL_ShowCursor(s_previousVisibility);
    }
    for (int i = 0; i < nCache; ++i) {
        if (aCache[i].pHw) SDL_FreeCursor(aCache[i].pHw);
        if (aCache[i].pSurf) SDL_FreeSurface(aCache[i].pSurf);
    }
    nCache = 0;
    s_previousCursor = nullptr;
    MfxDestroyFrameTextures();
#ifdef __vita__
    free(s_pVitaRgb565);
    s_pVitaRgb565 = 0;
    s_nVitaRgb565Pixels = 0;
#elif defined(__PSP__)
    free(s_pPspBgr565);
    free(s_pPspPrevDib);
    s_pPspBgr565 = 0;
    s_pPspPrevDib = 0;
    s_nPspBgr565Pixels = 0;
    s_bPspPrevValid = false;
#endif
    if (s_pRen) {
        SDL_DestroyRenderer(s_pRen);
        s_pRen = 0;
    }
    if (s_pWin) {
        SDL_DestroyWindow(s_pWin);
        s_pWin = 0;
    }
    if (s_controllersInitialized) SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    s_controllersInitialized = false;
    s_pad = {};
    if (s_videoInitialized) SDL_QuitSubSystem(SDL_INIT_VIDEO);
    s_videoInitialized = false;
    s_resolutions.clear();
    s_resolutionsPopulated = false;
    s_presentViewport = {};
    s_presentFrameW = s_presentFrameH = 0;
    s_fpsCounter.reset();
}

extern "C" void MfxPlatMinimize(void)
{
    if (s_pWin) SDL_MinimizeWindow(s_pWin);
}

// SDL2 has no common-file-dialog API — return -1 so CFileDialog uses microfx's own in-window
// row-list picker (SDL3's native panel is the only backend that overrides it).
extern "C" int MfxPlatShowFileDialog(int, const char *, const char *, const char *, char *, int)
{
    return -1;
}

// ── events ───────────────────────────────────────────────────────────────────────────────────

// SDL keycode → Win32 VK (only what the game's OnKeyDown/OnKeyUp/GetAsyncKeyState read)
static int MfxKeyToVk(SDL_Keycode sym)
{
    switch (sym) {
    case SDLK_UP:
    case SDLK_KP_8: return VK_UP;
    case SDLK_DOWN:
    case SDLK_KP_2: return VK_DOWN;
    case SDLK_LEFT:
    case SDLK_KP_4: return VK_LEFT;
    case SDLK_RIGHT:
    case SDLK_KP_6: return VK_RIGHT;
    case SDLK_HOME:
    case SDLK_KP_7: return VK_HOME; // up-left
    case SDLK_END:
    case SDLK_KP_1: return VK_END; // down-left
    case SDLK_PAGEUP:
    case SDLK_KP_9: return VK_PRIOR; // up-right
    case SDLK_PAGEDOWN:
    case SDLK_KP_3: return VK_NEXT; // down-right
    case SDLK_SPACE: return VK_SPACE;
    case SDLK_INSERT:
    case SDLK_KP_0: return VK_INSERT;
    case SDLK_DELETE: return VK_DELETE;
    case SDLK_RETURN: return VK_RETURN;
    case SDLK_BACKSPACE: return VK_BACK;
    case SDLK_TAB: return VK_TAB;
    case SDLK_ESCAPE: return VK_ESCAPE;
    case SDLK_LEFTBRACKET: return VK_OEM_4;
    case SDLK_RIGHTBRACKET: return VK_OEM_6;
    case SDLK_LSHIFT:
    case SDLK_RSHIFT: return VK_SHIFT;
    case SDLK_LCTRL:
    case SDLK_RCTRL: return VK_CONTROL;
    case SDLK_LALT:
    case SDLK_RALT: return VK_MENU;
    default:
        if (sym >= SDLK_a && sym <= SDLK_z) return 'A' + (int)(sym - SDLK_a);
        if (sym >= SDLK_0 && sym <= SDLK_9) return '0' + (int)(sym - SDLK_0);
        if (sym >= SDLK_F1 && sym <= SDLK_F10) return VK_F1 + (int)(sym - SDLK_F1);
        return 0;
    }
}

extern "C" int MfxPlatPollEvent(MFXPLATEVENT *pEv)
{
    // one SDL_TEXTINPUT can carry several chars — drain them one MFXPLAT_EV_CHAR at a time
    static char s_szTextPend[32];
    static int s_nTextPend = 0;

    pEv->nType = MFXPLAT_EV_NONE;
    pEv->nVk = pEv->nChar = pEv->x = pEv->y = 0;

    if (s_pad.pop(pEv)) return 1;

    if (s_nTextPend > 0 && s_szTextPend[0]) {
        pEv->nType = MFXPLAT_EV_CHAR;
        pEv->nChar = (unsigned char)s_szTextPend[0];
        memmove(s_szTextPend, s_szTextPend + 1, --s_nTextPend);
        s_szTextPend[s_nTextPend] = 0;
        return 1;
    }

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_QUIT: pEv->nType = MFXPLAT_EV_QUIT; return 1;
        case SDL_WINDOWEVENT:
            if (ev.window.event == SDL_WINDOWEVENT_EXPOSED)
                pEv->nType = MFXPLAT_EV_EXPOSED;
            else if (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                     ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                if (s_pWin && s_windowMode == MFXPLAT_WINDOW_WINDOWED) {
                    int w = 0, h = 0;
                    SDL_GetWindowSize(s_pWin, &w, &h);
                    if (w > 0 && h > 0) {
                        s_windowedW = w;
                        s_windowedH = h;
                    }
                }
                pEv->nType = MFXPLAT_EV_EXPOSED;
            } else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
                pEv->nType = MFXPLAT_EV_FOCUS;
            else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                s_touchActive = false;
                pEv->nType = MFXPLAT_EV_UNFOCUS;
            }
            if (pEv->nType != MFXPLAT_EV_NONE) return 1;
            break; // other window events: keep polling
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            if (ev.key.keysym.sym == SDLK_F11) { // fullscreen toggle; the games never see F11
                if (ev.type == SDL_KEYDOWN && !ev.key.repeat)
                    MfxPlatSetFullscreen(!MfxPlatGetFullscreen());
                pEv->nType = ev.type == SDL_KEYDOWN ? MFXPLAT_EV_KEYDOWN : MFXPLAT_EV_EXPOSED;
                pEv->x = ev.key.repeat;
                return 1;
            }
            int vk = MfxKeyToVk(ev.key.keysym.sym);
            if (!vk && ev.type != SDL_KEYDOWN) break;
            pEv->nType = (ev.type == SDL_KEYDOWN) ? MFXPLAT_EV_KEYDOWN : MFXPLAT_EV_KEYUP;
            pEv->nVk = vk;
            pEv->x = ev.key.repeat;
            return 1;
        }
        case SDL_TEXTINPUT: {
            int n = 0;
            for (const char *p = ev.text.text; *p && n + 1 < (int)sizeof s_szTextPend; p++)
                if ((unsigned char)*p < 0x80) s_szTextPend[n++] = *p;
            s_szTextPend[n] = 0;
            if (!n) break;
            pEv->nType = MFXPLAT_EV_CHAR;
            pEv->nChar = (unsigned char)s_szTextPend[0];
            memmove(s_szTextPend, s_szTextPend + 1, n); // includes the NUL
            s_nTextPend = n - 1;
            return 1;
        }
        case SDL_CONTROLLERDEVICEADDED:
            SDL_GameControllerOpen(ev.cdevice.which);
            pEv->nType = MFXPLAT_EV_EXPOSED;
            return 1;
        case SDL_CONTROLLERDEVICEREMOVED: {
            SDL_GameController *controller = SDL_GameControllerFromInstanceID(ev.cdevice.which);
            if (controller) SDL_GameControllerClose(controller);
            s_pad.release_all();
            pEv->nType = MFXPLAT_EV_EXPOSED;
            return 1;
        }
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            if (ev.type == SDL_CONTROLLERBUTTONDOWN &&
                SDL_GameControllerFromInstanceID(ev.cbutton.which))
                s_controllerId = ev.cbutton.which;
            s_pad.glyphStyle = MfxControllerGlyphStyle(ev.cbutton.which);
            int pad = MfxPadButton(ev.cbutton.button, s_pad.glyphStyle);
            if (pad >= 0) s_pad.button(pad, ev.type == SDL_CONTROLLERBUTTONDOWN);
            if (s_pad.pop(pEv)) return 1;
            break;
        }
        case SDL_CONTROLLERAXISMOTION: {
            if (abs(ev.caxis.value) > 8000 && SDL_GameControllerFromInstanceID(ev.caxis.which))
                s_controllerId = ev.caxis.which;
            s_pad.glyphStyle = MfxControllerGlyphStyle(ev.caxis.which);
            int axis = MfxPadAxis(ev.caxis.axis);
            if (axis >= 0) s_pad.motion(axis, ev.caxis.value);
            if (s_pad.pop(pEv)) return 1;
            break;
        }
        case SDL_FINGERDOWN:
#ifdef __vita__
            if (ev.tfinger.touchId != 0) break; // ignore rear touchpad
#endif
            if (!s_touchActive) {
                s_touchActive = true;
                s_touchFingerId = ev.tfinger.fingerId;
                pEv->nType = MFXPLAT_EV_LDOWN;
                MfxMapTouch(ev.tfinger.x, ev.tfinger.y, &pEv->x, &pEv->y);
                return 1;
            }
            break;
        case SDL_FINGERMOTION:
#ifdef __vita__
            if (ev.tfinger.touchId != 0) break;
#endif
            if (s_touchActive && ev.tfinger.fingerId == s_touchFingerId) {
                pEv->nType = MFXPLAT_EV_MOUSEMOVE;
                MfxMapTouch(ev.tfinger.x, ev.tfinger.y, &pEv->x, &pEv->y);
                return 1;
            }
            break;
        case SDL_FINGERUP:
#ifdef __vita__
            if (ev.tfinger.touchId != 0) break;
#endif
            if (s_touchActive && ev.tfinger.fingerId == s_touchFingerId) {
                s_touchActive = false;
                pEv->nType = MFXPLAT_EV_LUP;
                MfxMapTouch(ev.tfinger.x, ev.tfinger.y, &pEv->x, &pEv->y);
                return 1;
            }
            break;
        case SDL_MOUSEMOTION:
            if (ev.motion.which == SDL_TOUCH_MOUSEID) break;
            pEv->nType = MFXPLAT_EV_MOUSEMOVE;
            MfxMapPointer((float)ev.motion.x, (float)ev.motion.y, &pEv->x, &pEv->y);
            return 1;
        case SDL_MOUSEWHEEL: pEv->nType = MFXPLAT_EV_WHEEL;
#if SDL_VERSION_ATLEAST(2, 0, 18)
            pEv->y = int(ev.wheel.preciseY * 120);
            if (!pEv->y) pEv->y = ev.wheel.y * 120;
            pEv->y *= ev.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1;
#else
            pEv->y = ev.wheel.y * 120 * (ev.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1);
#endif
            return 1;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: {
            if (ev.button.which == SDL_TOUCH_MOUSEID) break;
            int bDown = (ev.type == SDL_MOUSEBUTTONDOWN);
            if (ev.button.button == SDL_BUTTON_LEFT)
                pEv->nType = bDown ? MFXPLAT_EV_LDOWN : MFXPLAT_EV_LUP;
            else if (ev.button.button == SDL_BUTTON_RIGHT)
                pEv->nType = bDown ? MFXPLAT_EV_RDOWN : MFXPLAT_EV_RUP;
            else
                break; // other buttons: keep polling
            // capture the pointer across a drag so motion + button-up keep arriving even outside
            // the window (a release outside would otherwise strand the game's capture/walk state)
            if (bDown)
                SDL_CaptureMouse(SDL_TRUE);
            else if (!(SDL_GetMouseState(0, 0) &
                       (SDL_BUTTON(SDL_BUTTON_LEFT) | SDL_BUTTON(SDL_BUTTON_RIGHT))))
                SDL_CaptureMouse(SDL_FALSE);
            MfxMapPointer((float)ev.button.x, (float)ev.button.y, &pEv->x, &pEv->y);
            return 1;
        }
        }
    }
    return 0;
}

// ── present ──────────────────────────────────────────────────────────────────────────────────

static void MfxDrawFpsRenderer(SDL_Renderer *ren, unsigned fps, const MfxViewport &vp, int outH)
{
    const auto layout = MfxLayoutFpsOverlay(fps, vp, outH);
    const auto &font = MfxFpsFont3x5();
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 180);
    SDL_Rect bg = {layout.bg.x, layout.bg.y, layout.bg.w, layout.bg.h};
    SDL_RenderFillRect(ren, &bg);

    SDL_SetRenderDrawColor(ren, 255, 235, 64, 255);
    SDL_Rect rects[16 * 15];
    int rectCount = 0;
    int cx = layout.bg.x + layout.padX;
    int cy = layout.bg.y + layout.padY;
    for (int i = 0; i < layout.len; ++i) {
        const int glyph = MfxFpsGlyphIndex(layout.text[i]);
        if (glyph >= 0) {
            for (int r = 0; r < 5; ++r) {
                const unsigned char row = font[glyph][r];
                for (int c = 0; c < 3; ++c) {
                    if ((row & (1u << (2 - c))) &&
                        rectCount < (int)(sizeof(rects) / sizeof(rects[0]))) {
                        rects[rectCount++] = {cx + c * layout.scale, cy + r * layout.scale,
                                              layout.scale, layout.scale};
                    }
                }
            }
        }
        cx += 4 * layout.scale;
    }
    if (rectCount > 0) SDL_RenderFillRects(ren, rects, rectCount);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
}

static void MfxDrawFpsSurface(SDL_Surface *winSurf, unsigned fps, const MfxViewport &vp)
{
    const auto layout = MfxLayoutFpsOverlay(fps, vp, winSurf->h);
    const auto &font = MfxFpsFont3x5();
    SDL_Surface *badge =
        SDL_CreateRGBSurfaceWithFormat(0, layout.bg.w, layout.bg.h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!badge) return;
    SDL_SetSurfaceBlendMode(badge, SDL_BLENDMODE_BLEND);
    SDL_FillRect(badge, nullptr, SDL_MapRGBA(badge->format, 0, 0, 0, 180));
    const Uint32 yellow = SDL_MapRGBA(badge->format, 255, 235, 64, 255);
    int cx = layout.padX;
    int cy = layout.padY;
    for (int i = 0; i < layout.len; ++i) {
        const int glyph = MfxFpsGlyphIndex(layout.text[i]);
        if (glyph >= 0) {
            for (int r = 0; r < 5; ++r) {
                const unsigned char row = font[glyph][r];
                for (int c = 0; c < 3; ++c) {
                    if (row & (1u << (2 - c))) {
                        SDL_Rect px = {cx + c * layout.scale, cy + r * layout.scale, layout.scale,
                                       layout.scale};
                        SDL_FillRect(badge, &px, yellow);
                    }
                }
            }
        }
        cx += 4 * layout.scale;
    }
    SDL_Rect dst = {layout.bg.x, layout.bg.y, layout.bg.w, layout.bg.h};
    SDL_BlitSurface(badge, nullptr, winSurf, &dst);
    SDL_FreeSurface(badge);
}

static void MfxDrawFrameTexture(int frameW, int frameH);

static void MfxPresentAccel(const MFXDIB *pDib, int xCur, int yCur)
{
    if (!s_pFrameTex || s_nTexW != pDib->nWidth || s_nTexH != pDib->nHeight)
        MfxCreateFrameTextures(pDib->nWidth, pDib->nHeight);
    if (!s_pFrameTex) return;

#ifdef __vita__
    // Convert 8-bit indexed DIB into 64-byte-aligned cached RAM as RGB565, then burst-DMA
    // into alternating double-buffered GXM streaming textures to avoid uncached CDRAM writes
    // and GPU present stalls.
    uint16_t aRgb565[256];
    for (int i = 0; i < 256; i++)
        aRgb565[i] =
            (uint16_t)(((pDib->pPal[i].rgbRed >> 3) << 11) | ((pDib->pPal[i].rgbGreen >> 2) << 5) |
                       (pDib->pPal[i].rgbBlue >> 3));

    const int dibPitch = MfxDIBPitch(pDib);
    if ((pDib->nWidth & 3) == 0 && (dibPitch & 3) == 0 && (((uintptr_t)pDib->pBits) & 3u) == 0) {
        const int quads = pDib->nWidth >> 2;
        for (int y = 0; y < pDib->nHeight; y++) {
            const auto *pSrc32 =
                reinterpret_cast<const uint32_t *>(pDib->pBits + (size_t)y * dibPitch);
            auto *pDst32 = reinterpret_cast<uint32_t *>(s_pVitaRgb565 + (size_t)y * pDib->nWidth);
            for (int x = 0; x < quads; x++) {
                const uint32_t idx = pSrc32[x];
                const uint32_t p0 = aRgb565[idx & 0xffu];
                const uint32_t p1 = aRgb565[(idx >> 8) & 0xffu];
                const uint32_t p2 = aRgb565[(idx >> 16) & 0xffu];
                const uint32_t p3 = aRgb565[idx >> 24];
                pDst32[0] = p0 | (p1 << 16);
                pDst32[1] = p2 | (p3 << 16);
                pDst32 += 2;
            }
        }
    } else if ((pDib->nWidth & 1) == 0) {
        const int pairs = pDib->nWidth >> 1;
        for (int y = 0; y < pDib->nHeight; y++) {
            const unsigned char *pSrcRow = pDib->pBits + (size_t)y * dibPitch;
            auto *pDst32 = reinterpret_cast<uint32_t *>(s_pVitaRgb565 + (size_t)y * pDib->nWidth);
            for (int x = 0; x < pairs; x++) {
                const uint32_t p0 = aRgb565[pSrcRow[0]];
                const uint32_t p1 = aRgb565[pSrcRow[1]];
                pDst32[x] = p0 | (p1 << 16);
                pSrcRow += 2;
            }
        }
    } else {
        for (int y = 0; y < pDib->nHeight; y++) {
            const unsigned char *pSrcRow = pDib->pBits + (size_t)y * dibPitch;
            uint16_t *pDstRow = s_pVitaRgb565 + (size_t)y * pDib->nWidth;
            for (int x = 0; x < pDib->nWidth; x++)
                pDstRow[x] = aRgb565[pSrcRow[x]];
        }
    }
    if (s_softCursorActive)
        MfxCompositeImageRgb565(&s_softCursor, s_pVitaRgb565, pDib->nWidth, pDib->nHeight,
                                xCur - s_xHot, yCur - s_yHot);

    s_nFrameTexIdx = (s_nFrameTexIdx + 1) % 3;
    s_pFrameTex = s_pFrameTexRing[s_nFrameTexIdx];
    void *pPix;
    int nPitch;
    if (SDL_LockTexture(s_pFrameTex, 0, &pPix, &nPitch) == 0) {
        const size_t rowBytes = (size_t)pDib->nWidth * sizeof(uint16_t);
        if ((size_t)nPitch == rowBytes) {
            sceDmacMemcpy(pPix, s_pVitaRgb565, rowBytes * (size_t)pDib->nHeight);
        } else {
            for (int y = 0; y < pDib->nHeight; y++)
                sceClibMemcpy((Uint8 *)pPix + (size_t)y * nPitch,
                              s_pVitaRgb565 + (size_t)y * pDib->nWidth, rowBytes);
        }
        SDL_UnlockTexture(s_pFrameTex);
    } else {
        fprintf(stderr, "microfx: cannot lock frame texture: %s\n", SDL_GetError());
        return;
    }
#elif defined(__PSP__)
    const MFXPSPPLAYLAYER *play = MfxPspGetPlayLayer();
    const bool playActive = (play != nullptr);
    if (playActive != s_bPspPrevPlayActive) {
        s_bPspPrevValid = false;
        s_bPspPrevPlayActive = playActive;
        s_bPspPlayOverlayClear = false;
    }

    if (playActive) {
        if (!s_pPspPlayTex || s_nPspPlayTexW != play->nSrcW || s_nPspPlayTexH != play->nSrcH) {
            if (s_pPspPlayTex) SDL_DestroyTexture(s_pPspPlayTex);
            s_pPspPlayTex =
                SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_BGR565, SDL_TEXTUREACCESS_STREAMING,
                                  play->nSrcW, play->nSrcH);
            if (s_pPspPlayTex) {
#if SDL_VERSION_ATLEAST(2, 0, 12)
                SDL_SetTextureScaleMode(s_pPspPlayTex, SDL_ScaleModeLinear);
#endif
                s_nPspPlayTexW = play->nSrcW;
                s_nPspPlayTexH = play->nSrcH;
                s_bPspPlayValid = false;
            }
            const size_t playNeed = (size_t)play->nSrcW * (size_t)play->nSrcH;
            if (playNeed > s_nPspPlayBgr565Pixels) {
                free(s_pPspPlayBgr565);
                s_pPspPlayBgr565 = (uint16_t *)malloc(playNeed * sizeof(uint16_t));
                s_nPspPlayBgr565Pixels = s_pPspPlayBgr565 ? playNeed : 0;
            }
        }
        uint16_t aPlay565[256];
        for (int i = 0; i < 256; i++)
            aPlay565[i] =
                (uint16_t)(((pDib->pPal[i].rgbBlue >> 3) << 11) |
                           ((pDib->pPal[i].rgbGreen >> 2) << 5) | (pDib->pPal[i].rgbRed >> 3));
        const bool playPalChanged =
            !s_bPspPlayValid || memcmp(aPlay565, s_aPspPlayPal, sizeof(aPlay565)) != 0;
        if (s_pPspPlayTex && s_pPspPlayBgr565 && (play->bDirty || playPalChanged)) {
            const int pw = play->nSrcW;
            const int ph = play->nSrcH;
            void *pPlayPix = nullptr;
            int nPlayPitch = 0;
            if (SDL_LockTexture(s_pPspPlayTex, nullptr, &pPlayPix, &nPlayPitch) == 0) {
                if (nPlayPitch == pw * (int)sizeof(uint16_t)) {
                    const int quads = (pw * ph) >> 2;
                    const auto *pSrc32 = reinterpret_cast<const uint32_t *>(play->pBits);
                    auto *pDst32 = reinterpret_cast<uint32_t *>(pPlayPix);
                    for (int q = 0; q < quads; q++) {
                        const uint32_t idx = pSrc32[q];
                        const uint32_t p0 = aPlay565[idx & 0xffu];
                        const uint32_t p1 = aPlay565[(idx >> 8) & 0xffu];
                        const uint32_t p2 = aPlay565[(idx >> 16) & 0xffu];
                        const uint32_t p3 = aPlay565[idx >> 24];
                        pDst32[0] = p0 | (p1 << 16);
                        pDst32[1] = p2 | (p3 << 16);
                        pDst32 += 2;
                    }
                } else {
                    const int rowQuads = pw >> 2;
                    for (int y = 0; y < ph; y++) {
                        const auto *pSrc32 =
                            reinterpret_cast<const uint32_t *>(play->pBits + (size_t)y * pw);
                        auto *pDst32 = reinterpret_cast<uint32_t *>((uint8_t *)pPlayPix +
                                                                    (size_t)y * nPlayPitch);
                        for (int q = 0; q < rowQuads; q++) {
                            const uint32_t idx = pSrc32[q];
                            const uint32_t p0 = aPlay565[idx & 0xffu];
                            const uint32_t p1 = aPlay565[(idx >> 8) & 0xffu];
                            const uint32_t p2 = aPlay565[(idx >> 16) & 0xffu];
                            const uint32_t p3 = aPlay565[idx >> 24];
                            pDst32[0] = p0 | (p1 << 16);
                            pDst32[1] = p2 | (p3 << 16);
                            pDst32 += 2;
                        }
                    }
                }
                SDL_UnlockTexture(s_pPspPlayTex);
            } else {
                const int quads = (pw * ph) >> 2;
                const auto *pSrc32 = reinterpret_cast<const uint32_t *>(play->pBits);
                auto *pDst32 = reinterpret_cast<uint32_t *>(s_pPspPlayBgr565);
                for (int q = 0; q < quads; q++) {
                    const uint32_t idx = pSrc32[q];
                    const uint32_t p0 = aPlay565[idx & 0xffu];
                    const uint32_t p1 = aPlay565[(idx >> 8) & 0xffu];
                    const uint32_t p2 = aPlay565[(idx >> 16) & 0xffu];
                    const uint32_t p3 = aPlay565[idx >> 24];
                    pDst32[0] = p0 | (p1 << 16);
                    pDst32[1] = p2 | (p3 << 16);
                    pDst32 += 2;
                }
                SDL_UpdateTexture(s_pPspPlayTex, nullptr, s_pPspPlayBgr565,
                                  pw * (int)sizeof(uint16_t));
            }
            memcpy(s_aPspPlayPal, aPlay565, sizeof(aPlay565));
            s_bPspPlayValid = true;
            MfxPspClearPlayDirty();
        }
    }

    uint16_t aBgr565[256];
    for (int i = 0; i < 256; i++)
        aBgr565[i] = (uint16_t)(0x8000u | ((pDib->pPal[i].rgbBlue >> 3) << 10) |
                                ((pDib->pPal[i].rgbGreen >> 3) << 5) | (pDib->pPal[i].rgbRed >> 3));

    const int dibPitch = MfxDIBPitch(pDib);
    const int w = pDib->nWidth;
    const int h = pDib->nHeight;
    const bool palChanged =
        !s_bPspPrevValid || memcmp(aBgr565, s_aPspPrevPal, sizeof(aBgr565)) != 0;
    uint8_t aPalDirty[256];
    int dirtyPalMin = 256;
    if (palChanged) {
        if (!s_bPspPrevValid) {
            memset(aPalDirty, 1, sizeof(aPalDirty));
            dirtyPalMin = 0;
        } else {
            for (int i = 0; i < 256; i++) {
                if (aBgr565[i] != s_aPspPrevPal[i]) {
                    aPalDirty[i] = 1;
                    if (i < dirtyPalMin) dirtyPalMin = i;
                } else {
                    aPalDirty[i] = 0;
                }
            }
        }
        memcpy(s_aPspPrevPal, aBgr565, sizeof(aBgr565));
    }
    const bool dirtyPalHighOnly = palChanged && (dirtyPalMin >= 128);

    // Include previous and current software cursor bands so erased/drawn cursor pixels update.
    int curX0 = 0, curX1 = 0, curY0 = 0, curY1 = 0;
    if (s_softCursorActive && s_softCursor.pIdx) {
        curX0 = xCur - s_xHot;
        curY0 = yCur - s_yHot;
        curX1 = curX0 + s_softCursor.nWidth;
        curY1 = curY0 + s_softCursor.nHeight;
    }

    int leftMinX = s_nPspLeftW, leftMaxX = -1;
    int leftMinY = h, leftMaxY = -1;
    int rightMinY = h, rightMaxY = -1;
    const bool alignedQuads =
        ((w & 3) == 0 && (dibPitch & 3) == 0 && (((uintptr_t)pDib->pBits) & 3u) == 0);

    auto convert_span = [&](int y, int xStart, int xEnd) {
        const unsigned char *pSrcRow = pDib->pBits + (size_t)y * dibPitch;
        uint16_t *pDstRow = s_pPspBgr565 + (size_t)y * w;
        if (alignedQuads && (xStart & 3) == 0 && (xEnd & 3) == 0) {
            const auto *pSrc32 = reinterpret_cast<const uint32_t *>(pSrcRow + xStart);
            auto *pDst32 = reinterpret_cast<uint32_t *>(pDstRow + xStart);
            const int quads = (xEnd - xStart) >> 2;
            for (int q = 0; q < quads; q++) {
                const uint32_t idx = pSrc32[q];
                const uint32_t i0 = idx & 0xffu;
                const uint32_t i1 = (idx >> 8) & 0xffu;
                const uint32_t i2 = (idx >> 16) & 0xffu;
                const uint32_t i3 = idx >> 24;
                s_aPspUiPalUsed[i0] = 1;
                s_aPspUiPalUsed[i1] = 1;
                s_aPspUiPalUsed[i2] = 1;
                s_aPspUiPalUsed[i3] = 1;
                pDst32[0] = aBgr565[i0] | ((uint32_t)aBgr565[i1] << 16);
                pDst32[1] = aBgr565[i2] | ((uint32_t)aBgr565[i3] << 16);
                pDst32 += 2;
            }
        } else {
            for (int x = xStart; x < xEnd; x++) {
                const unsigned char ix = pSrcRow[x];
                s_aPspUiPalUsed[ix] = 1;
                pDstRow[x] = aBgr565[ix];
            }
        }
    };

    auto word_dirty = [&](uint32_t s, uint32_t p) -> bool {
        if (s != p) return true;
        if (!palChanged) return false;
        if (dirtyPalHighOnly && (s & 0x80808080u) == 0) return false;
        return (aPalDirty[s & 0xffu] | aPalDirty[(s >> 8) & 0xffu] | aPalDirty[(s >> 16) & 0xffu] |
                aPalDirty[s >> 24]) != 0;
    };

    auto find_dirty_range = [&](const unsigned char *src, const unsigned char *prev, int len,
                                bool forceAll, int &outX0, int &outX1) -> bool {
        if (forceAll) {
            outX0 = 0;
            outX1 = len;
            return len > 0;
        }
        if (alignedQuads && (len & 3) == 0) {
            const auto *s32 = reinterpret_cast<const uint32_t *>(src);
            const auto *p32 = reinterpret_cast<const uint32_t *>(prev);
            const int quads = len >> 2;
            int q0 = quads;
            for (int q = 0; q < quads; q++) {
                if (word_dirty(s32[q], p32[q])) {
                    q0 = q;
                    break;
                }
            }
            if (q0 == quads) return false;
            int q1 = q0;
            for (int q = quads - 1; q > q0; q--) {
                if (word_dirty(s32[q], p32[q])) {
                    q1 = q;
                    break;
                }
            }
            outX0 = q0 << 2;
            outX1 = (q1 + 1) << 2;
            return true;
        }
        int x0 = len;
        for (int x = 0; x < len; x++) {
            if (src[x] != prev[x] || (palChanged && aPalDirty[src[x]])) {
                x0 = x;
                break;
            }
        }
        if (x0 == len) return false;
        int x1 = x0 + 1;
        for (int x = len - 1; x > x0; x--) {
            if (src[x] != prev[x] || (palChanged && aPalDirty[src[x]])) {
                x1 = x + 1;
                break;
            }
        }
        outX0 = x0 & ~3;
        outX1 = (x1 + 3) & ~3;
        if (outX1 > len) outX1 = len;
        return outX1 > outX0;
    };

    const bool playHasBaseDiff = playActive && play->pScreenBase &&
                                 pDib->pBits != play->pScreenBase &&
                                 MfxPspOverlayInPlayfield() != 0;
    const bool playHasOverlay = playActive && (play->bHasOpaque != 0 || playHasBaseDiff);
    if (!s_bPspPrevValid) {
        s_bPspPlayOverlayClear = false;
        memset(s_aPspUiPalUsed, 0, sizeof(s_aPspUiPalUsed));
    }

    static uint8_t s_aPspOverlayRowNonEmpty[272] = {};
    if (!s_bPspPrevValid) memset(s_aPspOverlayRowNonEmpty, 0, sizeof(s_aPspOverlayRowNonEmpty));

    const bool uiDirty = MfxPspConsumeUiDirty() != 0;
    const bool uiRightDirty = MfxPspConsumeUiRightDirty() != 0;
    const bool curNow = s_softCursorActive && s_softCursor.pIdx != 0;
    const bool curChanged = (curNow != s_bPspPrevCursor) ||
                            (curNow && (s_softCursor.pIdx != s_pPspPrevCurIdx ||
                                        curX0 != s_nPspPrevCurX0 || curY0 != s_nPspPrevCurY0 ||
                                        curX1 != s_nPspPrevCurX1 || curY1 != s_nPspPrevCurY1));
    bool uiPalAffected = false;
    if (palChanged && s_bPspPrevValid) {
        for (int i = 0; i < 256; i++) {
            if (aPalDirty[i] && s_aPspUiPalUsed[i]) {
                uiPalAffected = true;
                break;
            }
        }
    }
    const bool needOverlayClear = playActive && !playHasOverlay && !s_bPspPlayOverlayClear;
    const bool needUiScan = !s_bPspPrevValid || uiDirty || uiPalAffected || curChanged ||
                            needOverlayClear || playHasBaseDiff ||
                            (pDib->pBits != s_pPspLastDibBits);
    const bool needRightScan = !s_bPspPrevValid || uiRightDirty || uiPalAffected || curChanged ||
                               (pDib->pBits != s_pPspLastDibBits);

    if (needUiScan) {
        for (int y = 0; y < h; y++) {
            const unsigned char *pSrcRow = pDib->pBits + (size_t)y * dibPitch;
            unsigned char *pPrevRow = s_pPspPrevDib + (size_t)y * w;
            const bool prevCurRow = s_bPspPrevCursor && y >= s_nPspPrevCurY0 && y < s_nPspPrevCurY1;
            const bool nowCurRow = s_softCursorActive && y >= curY0 && y < curY1;
            const bool curLeft =
                (prevCurRow && s_nPspPrevCurX0 < s_nPspLeftW) || (nowCurRow && curX0 < s_nPspLeftW);
            if (playActive && y >= play->dstRect.top && y < play->dstRect.bottom) {
                const int px0 = play->dstRect.left;
                const int px1 =
                    play->dstRect.right < s_nPspLeftW ? play->dstRect.right : s_nPspLeftW;
                // Convert only the thin UI margins outside the hardware-scaled playfield rect.
                auto update_margin = [&](int mx0, int mx1) {
                    if (mx1 <= mx0) return;
                    int dirty0 = mx1, dirty1 = mx0;
                    const bool force = !s_bPspPrevValid || curLeft;
                    for (int x = mx0; x < mx1; x++) {
                        if (force || pSrcRow[x] != pPrevRow[x] ||
                            (palChanged && aPalDirty[pSrcRow[x]])) {
                            if (x < dirty0) dirty0 = x;
                            dirty1 = x + 1;
                        }
                    }
                    if (dirty1 > dirty0) {
                        memcpy(pPrevRow + dirty0, pSrcRow + dirty0, (size_t)(dirty1 - dirty0));
                        convert_span(y, dirty0, dirty1);
                        if (dirty0 < leftMinX) leftMinX = dirty0;
                        if (dirty1 > leftMaxX) leftMaxX = dirty1;
                        if (y < leftMinY) leftMinY = y;
                        if (y > leftMaxY) leftMaxY = y;
                    }
                };
                update_margin(0, px0);
                update_margin(px1, s_nPspLeftW);

                const bool rowHasOpaque =
                    playHasBaseDiff ||
                    (play->bHasOpaque != 0 && y >= play->nOpaqueMinY && y < play->nOpaqueMaxY);
                if (rowHasOpaque || !s_bPspPrevValid || (y < 272 && s_aPspOverlayRowNonEmpty[y]) ||
                    curLeft) {
                    uint16_t *pDstRow = s_pPspBgr565 + (size_t)y * w;
                    int rowMinX = px1, rowMaxX = -1;
                    if (!rowHasOpaque) {
                        for (int x = px0; x < px1; x++) {
                            if (!s_bPspPrevValid || pDstRow[x] != 0u) {
                                pDstRow[x] = 0u;
                                if (x < rowMinX) rowMinX = x;
                                if (x + 1 > rowMaxX) rowMaxX = x + 1;
                            }
                        }
                        if (y < 272) s_aPspOverlayRowNonEmpty[y] = 0;
                    } else {
                        const int dstW = play->dstRect.right - play->dstRect.left;
                        const unsigned char *maskRow =
                            play->pOpaqueMask + (size_t)(y - play->dstRect.top) * dstW;
                        const unsigned char *baseRow =
                            playHasBaseDiff ? (play->pScreenBase + (size_t)y * play->nScreenPitch)
                                            : nullptr;
                        bool anyOpaque = false;
                        for (int x = px0; x < px1; x++) {
                            const bool opaque =
                                maskRow[x - px0] != 0 || (baseRow && pSrcRow[x] != baseRow[x]);
                            if (opaque) {
                                anyOpaque = true;
                                s_aPspUiPalUsed[pSrcRow[x]] = 1;
                            }
                            const uint16_t val = opaque ? aBgr565[pSrcRow[x]] : 0u;
                            if (!s_bPspPrevValid || pDstRow[x] != val) {
                                pDstRow[x] = val;
                                if (x < rowMinX) rowMinX = x;
                                if (x + 1 > rowMaxX) rowMaxX = x + 1;
                            }
                        }
                        if (y < 272) s_aPspOverlayRowNonEmpty[y] = anyOpaque ? 1 : 0;
                    }
                    if (rowMaxX > rowMinX) {
                        if (rowMinX < leftMinX) leftMinX = rowMinX;
                        if (rowMaxX > leftMaxX) leftMaxX = rowMaxX;
                        if (y < leftMinY) leftMinY = y;
                        if (y > leftMaxY) leftMaxY = y;
                    }
                }
            } else {
                int lx0 = 0, lx1 = 0;
                if (find_dirty_range(pSrcRow, pPrevRow, s_nPspLeftW, !s_bPspPrevValid || curLeft,
                                     lx0, lx1)) {
                    memcpy(pPrevRow + lx0, pSrcRow + lx0, (size_t)(lx1 - lx0));
                    convert_span(y, lx0, lx1);
                    if (lx0 < leftMinX) leftMinX = lx0;
                    if (lx1 > leftMaxX) leftMaxX = lx1;
                    if (y < leftMinY) leftMinY = y;
                    leftMaxY = y;
                }
            }
            if (s_nPspRightW > 0 && needRightScan) {
                const bool curRight = (prevCurRow && s_nPspPrevCurX1 > s_nPspLeftW) ||
                                      (nowCurRow && curX1 > s_nPspLeftW);
                int rx0 = 0, rx1 = 0;
                if (find_dirty_range(pSrcRow + s_nPspLeftW, pPrevRow + s_nPspLeftW, s_nPspRightW,
                                     !s_bPspPrevValid || curRight, rx0, rx1)) {
                    memcpy(pPrevRow + s_nPspLeftW + rx0, pSrcRow + s_nPspLeftW + rx0,
                           (size_t)(rx1 - rx0));
                    convert_span(y, s_nPspLeftW + rx0, s_nPspLeftW + rx1);
                    if (y < rightMinY) rightMinY = y;
                    rightMaxY = y;
                }
            }
        }
        s_bPspPlayOverlayClear = playActive && !playHasOverlay;
        s_bPspPrevValid = true;
        s_pPspLastDibBits = pDib->pBits;
        s_bPspPrevCursor = curNow;
        s_pPspPrevCurIdx = curNow ? s_softCursor.pIdx : nullptr;
        s_nPspPrevCurX0 = curX0;
        s_nPspPrevCurX1 = curX1;
        s_nPspPrevCurY0 = curY0;
        s_nPspPrevCurY1 = curY1;

        if (s_softCursorActive)
            MfxCompositeImageAbgr1555(&s_softCursor, s_pPspBgr565, w, h, curX0, curY0);
    }

    const int srcPitch = w * (int)sizeof(uint16_t);
    if (leftMaxY >= leftMinY && leftMaxX > leftMinX) {
        SDL_Rect r = {leftMinX, leftMinY, leftMaxX - leftMinX, leftMaxY - leftMinY + 1};
        if (SDL_UpdateTexture(s_pFrameTex, &r, s_pPspBgr565 + (size_t)leftMinY * w + leftMinX,
                              srcPitch) != 0) {
            fprintf(stderr, "microfx: cannot update PSP left frame texture: %s\n", SDL_GetError());
            return;
        }
    }
    if (s_pPspRightTex && s_nPspRightW > 0 && rightMaxY >= rightMinY) {
        SDL_Rect r = {0, rightMinY, s_nPspRightW, rightMaxY - rightMinY + 1};
        if (SDL_UpdateTexture(s_pPspRightTex, &r,
                              s_pPspBgr565 + (size_t)rightMinY * w + s_nPspLeftW, srcPitch) != 0) {
            fprintf(stderr, "microfx: cannot update PSP right frame texture: %s\n", SDL_GetError());
            return;
        }
    }
#else
    Uint32 aArgb[256];
    for (int i = 0; i < 256; i++)
        aArgb[i] = 0xff000000u | ((Uint32)pDib->pPal[i].rgbRed << 16) |
                   ((Uint32)pDib->pPal[i].rgbGreen << 8) | pDib->pPal[i].rgbBlue;

    void *pPix;
    int nPitch;
    if (SDL_LockTexture(s_pFrameTex, 0, &pPix, &nPitch) == 0) {
        for (int y = 0; y < pDib->nHeight; y++) {
            Uint32 *pDstRow = (Uint32 *)((Uint8 *)pPix + (size_t)y * nPitch);
            const unsigned char *pSrcRow = pDib->pBits + (size_t)y * MfxDIBPitch(pDib);
            for (int x = 0; x < pDib->nWidth; x++)
                pDstRow[x] = aArgb[pSrcRow[x]];
        }
        if (s_softCursorActive)
            MfxCompositeImageArgb(&s_softCursor, pPix, pDib->nWidth, pDib->nHeight, nPitch,
                                  xCur - s_xHot, yCur - s_yHot);
        SDL_UnlockTexture(s_pFrameTex);
    } else {
        fprintf(stderr, "microfx: cannot lock frame texture: %s\n", SDL_GetError());
        return;
    }
#endif

    s_bFrameUploaded = true;
    MfxDrawFrameTexture(pDib->nWidth, pDib->nHeight);
}

static void MfxDrawFrameTexture(int frameW, int frameH)
{
    int outW = 0, outH = 0, ptsW = 0, ptsH = 0;
    SDL_GetRendererOutputSize(s_pRen, &outW, &outH);
    SDL_GetWindowSize(s_pWin, &ptsW, &ptsH);
    s_fPixelsPerPoint = ptsW > 0 ? (float)outW / ptsW : 1.0f;
    const MfxViewport vp = MfxComputeViewport(outW, outH, frameW, frameH, s_scalingMode);
    s_presentViewport = vp;
    s_presentFrameW = frameW;
    s_presentFrameH = frameH;

#if SDL_VERSION_ATLEAST(2, 0, 12)
    const int scaleMode = MfxDisplayNeedsLinearFilter(frameW, frameH, vp)
                              ? (int)SDL_ScaleModeLinear
                              : (int)SDL_ScaleModeNearest;
#ifdef __vita__
    const int slot = s_nFrameTexIdx % 3;
#else
    const int slot = 0;
#endif
    if (s_nTexScaleMode[slot] != scaleMode) {
        SDL_SetTextureScaleMode(s_pFrameTex, (SDL_ScaleMode)scaleMode);
        s_nTexScaleMode[slot] = scaleMode;
    }
#ifdef __PSP__
    if (s_pPspRightTex && s_nTexScaleMode[1] != scaleMode) {
        SDL_SetTextureScaleMode(s_pPspRightTex, (SDL_ScaleMode)scaleMode);
        s_nTexScaleMode[1] = scaleMode;
    }
#endif
#endif

    SDL_SetRenderDrawColor(s_pRen, 0, 0, 0, 255);
    SDL_RenderClear(s_pRen);
#ifdef __PSP__
    const MFXPSPPLAYLAYER *play = MfxPspGetPlayLayer();
    if (play && s_pPspPlayTex) {
        SDL_Rect playDst = {
            vp.x + (play->dstRect.left * vp.w) / frameW,
            vp.y + (play->dstRect.top * vp.h) / frameH,
            ((play->dstRect.right - play->dstRect.left) * vp.w) / frameW,
            ((play->dstRect.bottom - play->dstRect.top) * vp.h) / frameH,
        };
        SDL_RenderCopy(s_pRen, s_pPspPlayTex, 0, &playDst);
        SDL_SetTextureBlendMode(s_pFrameTex, SDL_BLENDMODE_BLEND);
    } else {
        SDL_SetTextureBlendMode(s_pFrameTex, SDL_BLENDMODE_NONE);
    }
    if (s_pPspRightTex && s_nPspRightW > 0) {
        const int leftDstW = (vp.w * s_nPspLeftW + frameW / 2) / frameW;
        SDL_Rect dstL = {vp.x, vp.y, leftDstW, vp.h};
        SDL_Rect dstR = {vp.x + leftDstW, vp.y, vp.w - leftDstW, vp.h};
        SDL_RenderCopy(s_pRen, s_pFrameTex, 0, &dstL);
        SDL_RenderCopy(s_pRen, s_pPspRightTex, 0, &dstR);
    } else {
        SDL_Rect dst = {vp.x, vp.y, vp.w, vp.h};
        SDL_RenderCopy(s_pRen, s_pFrameTex, 0, &dst);
    }
#else
    SDL_Rect dst = {vp.x, vp.y, vp.w, vp.h};
    SDL_RenderCopy(s_pRen, s_pFrameTex, 0, &dst);
#endif

    if (s_showFps) {
        const unsigned fps = s_fpsCounter.update(SDL_GetTicks());
        MfxDrawFpsRenderer(s_pRen, fps, vp, outH);
    }

    SDL_RenderPresent(s_pRen);
}

extern "C" int MfxPlatHasVsync(void) { return s_bHasVsync ? 1 : 0; }

extern "C" int MfxPlatRepresent(void)
{
    if (!s_pWin || !s_pRen || !s_pFrameTex || !s_bFrameUploaded || s_nTexW <= 0 || s_nTexH <= 0)
        return 0;
    MfxDrawFrameTexture(s_nTexW, s_nTexH);
    return 1;
}

extern "C" void MfxPlatPresent(const MFXDIB *pDib, int xCur, int yCur)
{
    if (!s_pWin) return;
    if (s_pRen && s_pFrameTex) {
        MfxPresentAccel(pDib, xCur, yCur);
        return;
    }

    SDL_Surface *pSrc = SDL_CreateRGBSurfaceWithFormatFrom(
        pDib->pBits, pDib->nWidth, pDib->nHeight, 8, MfxDIBPitch(pDib), SDL_PIXELFORMAT_INDEX8);
    if (!pSrc) return;
    SDL_Color aColors[256];
    for (int i = 0; i < 256; i++) {
        aColors[i].r = pDib->pPal[i].rgbRed;
        aColors[i].g = pDib->pPal[i].rgbGreen;
        aColors[i].b = pDib->pPal[i].rgbBlue;
        aColors[i].a = 255;
    }
    SDL_SetPaletteColors(pSrc->format->palette, aColors, 0, 256);
    if (s_softCursorActive) {
        auto *colorFrame = SDL_ConvertSurfaceFormat(pSrc, SDL_PIXELFORMAT_ARGB8888, 0);
        SDL_FreeSurface(pSrc);
        if (!colorFrame) {
            fprintf(stderr, "microfx: cursor frame conversion: %s\n", SDL_GetError());
            return;
        }
        MfxCompositeImageArgb(&s_softCursor, colorFrame->pixels, colorFrame->w, colorFrame->h,
                              colorFrame->pitch, xCur - s_xHot, yCur - s_yHot);
        pSrc = colorFrame;
    }
    SDL_Surface *pWinSurf = SDL_GetWindowSurface(s_pWin);
    if (pWinSurf) {
        int nPointsW = 0, nPointsH = 0;
        SDL_GetWindowSize(s_pWin, &nPointsW, &nPointsH);
        s_fPixelsPerPoint = nPointsW > 0 ? (float)pWinSurf->w / nPointsW : 1.0f;
        const MfxViewport vp =
            MfxComputeViewport(pWinSurf->w, pWinSurf->h, pSrc->w, pSrc->h, s_scalingMode);
        s_presentViewport = vp;
        s_presentFrameW = pSrc->w;
        s_presentFrameH = pSrc->h;
        if (vp.x > 0 || vp.y > 0 || vp.w < pWinSurf->w || vp.h < pWinSurf->h)
            SDL_FillRect(pWinSurf, 0, SDL_MapRGB(pWinSurf->format, 0, 0, 0));
        SDL_Rect dst = {vp.x, vp.y, vp.w, vp.h};
        if (vp.w == pSrc->w && vp.h == pSrc->h && vp.x >= 0 && vp.y >= 0)
            SDL_BlitSurface(pSrc, 0, pWinSurf, &dst);
        else
            SDL_BlitScaled(pSrc, 0, pWinSurf, &dst);
        if (s_showFps) {
            const unsigned fps = s_fpsCounter.update(SDL_GetTicks());
            MfxDrawFpsSurface(pWinSurf, fps, vp);
        }
        SDL_UpdateWindowSurface(s_pWin);
    }
    SDL_FreeSurface(pSrc);
}

// ── cursor display ───────────────────────────────────────────────────────────────────────────
// DEFAULT: a SOFTWARE cursor — the decoded image is composited over the frame at present time
// (chunky at the window scale, matches the game pixels). YODA_HWCURSOR=1 opts into SDL
// hardware color cursors. SYSTEM/HIDDEN come from the neutral decision layer.

static SDL_Surface *MfxMakeCursorSurface(const MFXIMG *pImg, int nScale)
{
    int w = pImg->nWidth * nScale, h = pImg->nHeight * nScale;
    SDL_Surface *pSurf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!pSurf) return 0;
    Uint32 *pPix = (Uint32 *)pSurf->pixels;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            size_t n = (size_t)(y / nScale) * pImg->nWidth + (x / nScale);
            Uint32 v = 0;
            if (!pImg->pMask || !pImg->pMask[n]) {
                const auto color = MfxCompositeImagePixel(pImg, n, 0);
                v = 0xff000000u | (GetRValue(color) << 16) | (GetGValue(color) << 8) |
                    GetBValue(color);
            }
            pPix[(size_t)y * (pSurf->pitch / 4) + x] = v;
        }
    return pSurf;
}

extern "C" void MfxPlatSetCursor(int nMode, const MFXIMG *pImg, const void *pKey, int xHot,
                                 int yHot)
{
    s_softCursorActive = false;

    if (nMode == MFXPLAT_CURSOR_SYSTEM) {
        SDL_SetCursor(SDL_GetDefaultCursor());
        SDL_ShowCursor(SDL_ENABLE);
        return;
    }
    if (nMode == MFXPLAT_CURSOR_HIDDEN || !pImg) {
        SDL_ShowCursor(SDL_DISABLE);
        return;
    }
    bool needsBackground = false;
    if (pImg->pMask)
        for (size_t i = 0; i < (size_t)pImg->nWidth * pImg->nHeight; ++i)
            if (pImg->pMask[i] && MfxCompositeImagePixel(pImg, i, 0)) {
                needsBackground = true;
                break;
            }
    const bool nHwMode = getenv("YODA_HWCURSOR") && !needsBackground;
    if (!nHwMode) {
        s_softCursor = *pImg;
        s_softCursorActive = true;
        s_xHot = xHot;
        s_yHot = yHot;
        SDL_ShowCursor(SDL_DISABLE);
        return;
    }
    int nHit = -1;
    for (int i = 0; i < nCache; i++)
        if (aCache[i].pKey == pKey) {
            nHit = i;
            break;
        }
    if (nHit < 0 && nCache < 24) {
        nHit = nCache;
        aCache[nHit].pKey = pKey;
        aCache[nHit].pSurf = MfxMakeCursorSurface(pImg, s_nScale);
        aCache[nHit].pHw =
            nHwMode && aCache[nHit].pSurf
                ? SDL_CreateColorCursor(aCache[nHit].pSurf, xHot * s_nScale, yHot * s_nScale)
                : 0;
        nCache++;
    }
    if (nHit >= 0 && aCache[nHit].pHw) {
        SDL_SetCursor(aCache[nHit].pHw);
        SDL_ShowCursor(SDL_ENABLE);
    } else {
        s_softCursor = *pImg;
        s_softCursorActive = true;
        s_xHot = xHot;
        s_yHot = yHot;
        SDL_ShowCursor(SDL_DISABLE); // we draw it ourselves
    }
}

extern "C" void MfxPlatDelay(unsigned nMs) { SDL_Delay(nMs); }
