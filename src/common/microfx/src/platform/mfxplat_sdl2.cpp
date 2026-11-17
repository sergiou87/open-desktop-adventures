// microfx platform/ — the SDL2 video/input backend. Implements the
// mfxplat.h contract: window + present (window-surface blit, or YODA_ACCEL=1 renderer +
// streaming texture), SDL events → MFXPLATEVENT (SDL keycodes → Win32 VKs), cursor display
// (software composite at present time by default, YODA_HWCURSOR=1 for SDL color cursors).
// ALL policy lives in the neutral pump (mfxpump.cpp) — this TU only moves pixels and events.
// Selected by ODA_SDL_VERSION=2.

#include <mfxplat.h>
#include "mfxpadfold.h"

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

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
#if SDL_VERSION_ATLEAST(2, 0, 12)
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
static bool s_bFullscreen = false;
// Window-surface present placement: the frame is integer-scaled and centered, so a fullscreen
// window letterboxes it. Mouse input maps back through the same transform. (The YODA_ACCEL
// renderer's logical size already letterboxes and converts mouse coordinates in SDL2.)
static int s_nPresentScale = 0, s_nPresentX = 0, s_nPresentY = 0;

static int MfxPadButton(Uint8 button)
{
    switch (button) {
    case SDL_CONTROLLER_BUTTON_A: return MFXPAD_A;
    case SDL_CONTROLLER_BUTTON_B: return MFXPAD_B;
    case SDL_CONTROLLER_BUTTON_X: return MFXPAD_X;
    case SDL_CONTROLLER_BUTTON_Y: return MFXPAD_Y;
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

static void MfxMapPointer(int wx, int wy, int *px, int *py)
{
    if (!s_pRen && s_nPresentScale > 0) {
        *px = (wx - s_nPresentX) / s_nPresentScale;
        *py = (wy - s_nPresentY) / s_nPresentScale;
    } else {
        *px = wx / s_nScale;
        *py = wy / s_nScale;
    }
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
    s_nScale = (nScale >= 1) ? nScale : 1;
    SDL_SetWindowTitle(s_pWin, pszTitle);
    int nOldW = 0, nOldH = 0, x = 0, y = 0;
    SDL_GetWindowSize(s_pWin, &nOldW, &nOldH);
    SDL_GetWindowPosition(s_pWin, &x, &y);
    int nNewW = nW * s_nScale, nNewH = nH * s_nScale;
    if (!s_bFullscreen && (nNewW != nOldW || nNewH != nOldH)) {
        SDL_SetWindowSize(s_pWin, nNewW, nNewH);
        SDL_SetWindowPosition(s_pWin, x + (nOldW - nNewW) / 2, y + (nOldH - nNewH) / 2);
    }
    if (s_pRen) {
        SDL_RenderSetLogicalSize(s_pRen, nNewW, nNewH);
        if (s_pFrameTex) SDL_DestroyTexture(s_pFrameTex);
        s_pFrameTex = SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_ARGB8888,
                                        SDL_TEXTUREACCESS_STREAMING, nW, nH);
        if (!s_pFrameTex) {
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
    SDL_Rect bounds;
    int display = s_pWin ? SDL_GetWindowDisplayIndex(s_pWin) : 0;
    if (display < 0 || SDL_GetDisplayUsableBounds(display, &bounds) != 0) return 0;
    return MfxFitScaleIn(bounds.w, bounds.h, nW, nH);
}

extern "C" void MfxPlatSetFullscreen(int bOn)
{
    s_bFullscreen = bOn != 0;
    if (s_pWin) SDL_SetWindowFullscreen(s_pWin, s_bFullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

extern "C" int MfxPlatGetFullscreen(void) { return s_bFullscreen; }
extern "C" int MfxPlatCanSelectFolder(void) { return 0; }
extern "C" int MfxPlatShowFolderDialog(const char *, char *, int)
{
    return MFXPLAT_FILE_DIALOG_UNAVAILABLE;
}

extern "C" int MfxPlatControllerGlyphStyle(void)
{
    if (!SDL_WasInit(SDL_INIT_GAMECONTROLLER)) return MFXGLYPH_XBOX;
    auto *last = s_controllerId >= 0 ? SDL_GameControllerFromInstanceID(s_controllerId) : nullptr;
    if (last && SDL_GameControllerGetAttached(last)) return MfxControllerGlyphStyle(s_controllerId);
    const int count = SDL_NumJoysticks();
    if (count < 0) SDL_Log("Cannot enumerate game controllers: %s", SDL_GetError());
    for (int i = 0; i < count; ++i)
        if (SDL_IsGameController(i))
            return MfxControllerGlyphStyle(SDL_JoystickGetDeviceInstanceID(i));
    return MFXGLYPH_XBOX;
}

extern "C" int MfxPlatInit(const char *pszTitle, int nW, int nH, int nScale)
{
    if (s_pWin) return MfxReuseWindow(pszTitle, nW, nH, nScale);
    s_nScale = (nScale >= 1) ? nScale : 1;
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
    s_controllersInitialized = SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0;
    if (!s_controllersInitialized)
        fprintf(stderr, "microfx: game controllers unavailable: %s\n", SDL_GetError());
    s_previousCursor = SDL_GetCursor();
    s_previousVisibility = SDL_ShowCursor(SDL_QUERY);
    s_pWin =
        SDL_CreateWindow(pszTitle, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, nW * s_nScale,
                         nH * s_nScale, s_bFullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    if (!s_pWin) {
        fprintf(stderr, "microfx: SDL_CreateWindow: %s\n", SDL_GetError());
        MfxPlatShutdown();
        return -1;
    }
    SDL_StartTextInput(); // MFXPLAT_EV_CHAR synthesis (cheat-code buffer)

    if (getenv("YODA_ACCEL")) {
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); // nearest — chunky pixel-art look
        Uint32 nRenFlags = SDL_RENDERER_ACCELERATED;
        if (getenv("YODA_VSYNC")) nRenFlags |= SDL_RENDERER_PRESENTVSYNC;
        s_pRen = SDL_CreateRenderer(s_pWin, -1, nRenFlags);
        if (s_pRen) {
            SDL_RenderSetLogicalSize(s_pRen, nW * s_nScale, nH * s_nScale);
            s_pFrameTex = SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_ARGB8888,
                                            SDL_TEXTUREACCESS_STREAMING, nW, nH);
        }
        if (!s_pRen || !s_pFrameTex) {
            fprintf(stderr,
                    "microfx: YODA_ACCEL renderer init failed (%s) — "
                    "falling back to window-surface present\n",
                    SDL_GetError());
            if (s_pFrameTex) {
                SDL_DestroyTexture(s_pFrameTex);
                s_pFrameTex = 0;
            }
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
    if (s_pFrameTex) {
        SDL_DestroyTexture(s_pFrameTex);
        s_pFrameTex = 0;
    }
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
            else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
                pEv->nType = MFXPLAT_EV_FOCUS;
            else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                pEv->nType = MFXPLAT_EV_UNFOCUS;
            if (pEv->nType != MFXPLAT_EV_NONE) return 1;
            break; // other window events: keep polling
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            if (ev.key.keysym.sym == SDLK_F11) { // fullscreen toggle; the games never see F11
                if (ev.type == SDL_KEYDOWN && !ev.key.repeat) MfxPlatSetFullscreen(!s_bFullscreen);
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
            int pad = MfxPadButton(ev.cbutton.button);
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
        case SDL_MOUSEMOTION:
            pEv->nType = MFXPLAT_EV_MOUSEMOVE;
            MfxMapPointer(ev.motion.x, ev.motion.y, &pEv->x, &pEv->y);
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
            MfxMapPointer(ev.button.x, ev.button.y, &pEv->x, &pEv->y);
            return 1;
        }
        }
    }
    return 0;
}

// ── present ──────────────────────────────────────────────────────────────────────────────────

static void MfxPresentAccel(const MFXDIB *pDib, int xCur, int yCur)
{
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
    SDL_RenderClear(s_pRen);
    SDL_RenderCopy(s_pRen, s_pFrameTex, 0, 0);

    SDL_RenderPresent(s_pRen);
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
        int nFit = pWinSurf->w / pSrc->w;
        if (pWinSurf->h / pSrc->h < nFit) nFit = pWinSurf->h / pSrc->h;
        if (nFit >= 1) { // whole-pixel scale, centered (letterboxed when fullscreen)
            SDL_Rect dst = {(pWinSurf->w - pSrc->w * nFit) / 2, (pWinSurf->h - pSrc->h * nFit) / 2,
                            pSrc->w * nFit, pSrc->h * nFit};
            if (dst.x > 0 || dst.y > 0)
                SDL_FillRect(pWinSurf, 0, SDL_MapRGB(pWinSurf->format, 0, 0, 0));
            s_nPresentScale = nFit;
            s_nPresentX = dst.x;
            s_nPresentY = dst.y;
            if (nFit == 1)
                SDL_BlitSurface(pSrc, 0, pWinSurf, &dst);
            else
                SDL_BlitScaled(pSrc, 0, pWinSurf, &dst);
        } else {
            s_nPresentScale = 0;
            SDL_BlitScaled(pSrc, 0, pWinSurf, 0);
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
