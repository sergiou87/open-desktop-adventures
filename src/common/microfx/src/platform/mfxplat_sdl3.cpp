// microfx platform/ — the SDL3 video/input backend (proof of the mfxplat.h modularity: this TU
// was added WITHOUT touching the neutral pump). Same shape as mfxplat_sdl2.cpp, ported to the
// SDL3 API: window + present (window-surface blit, or YODA_ACCEL=1 renderer + streaming
// texture), SDL3 events → MFXPLATEVENT (SDL keycodes → Win32 VKs), cursor display (software
// AND/XOR composite at present time, YODA_HWCURSOR=1 for compatible SDL color cursors).
// Selected by cmake/PortableSDL.cmake when SDL3 is found (preferred over SDL2).

#include <mfxplat.h>
#include "mfxdisplay_helper.h"
#include "mfxpadfold.h"
#include <cstddef>
#include <string>
#include <vector>
#include "mfxfiledialog.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// This TU is ALSO the wasm backend (GOAL 4): emscripten ships an SDL3 port (--use-port=sdl3),
// so the browser is just another SDL3 platform — the __EMSCRIPTEN__ deltas below are the whole
// difference (yield to the browser via emscripten_sleep; no native file-picker panel). The
// blocking modal loops work because ASYNCIFY turns every MfxPlatDelay into a real browser yield.
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

// Android (GOAL 5 — the touch port): this TU is ALSO the Android backend. SDL3 ships a full
// Android port, so — exactly as with wasm — the phone is just another SDL3 platform. The
// __ANDROID__ deltas below are the whole difference: assets are extracted from the APK into
// private internal storage (the game's data dir), the present path is a fullscreen letterbox
// renderer (touch↔game coords via SDL_RenderCoordinatesFromWindow), and a multitouch on-screen
// button overlay synthesizes VK_SHIFT (Push/Pull) + VK_SPACE (Attack). __ANDROID__ is defined
// automatically by the NDK clang. See cmake/Android.cmake + docs BUILDING.md "Android".
#ifdef __ANDROID__
#include <sys/stat.h>
#include <stdio.h>
#endif

static SDL_Window *s_pWin = 0;
static bool s_bVideoInitialized = false;
static bool s_bGamepadInitialized = false;
static MfxPadFold s_pad;
static SDL_JoystickID s_controllerId = 0;
static int MfxControllerGlyphStyle(SDL_JoystickID id)
{
#if MFX_FIXED_CONTROLLER_GLYPHS
    (void)id;
    return MFXGLYPH_DEFAULT;
#else
    switch (SDL_GetGamepadTypeForID(id)) {
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
    case SDL_GAMEPAD_TYPE_PS5: return MFXGLYPH_PLAYSTATION;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return MFXGLYPH_NINTENDO;
    default: return MFXGLYPH_XBOX;
    }
#endif
}
static int s_windowMode = MfxDisplayDefaultWindowMode();
static int s_scalingMode = MFXPLAT_SCALING_ASPECT_FIT;
static bool s_showFps = false;
static MfxFpsCounter s_fpsCounter;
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
static SDL_Cursor *s_previousCursor = nullptr;
static bool s_previousCursorVisible = true;
static int s_nScale = 2;
static int s_nW = 0, s_nH = 0;       // game-pixel present size passed to MfxPlatInit
static int s_nTexW = 0, s_nTexH = 0; // current streaming-texture size

// Input-modality tracking (Android): the on-screen touch buttons follow the LAST-used input —
// shown while the player is touching, hidden once a keyboard/mouse/controller is used, re-shown
// on the next touch. Default 1 (touch is the assumed input on a phone at launch).
static int s_bTouchActive = 1;

// Hardware cursor scale; software cursors are composed before scaling the game frame.
static int MfxCursorScale(void)
{
#ifdef __ANDROID__
    return 1;
#else
    return s_nScale;
#endif
}

// YODA_ACCEL=1 (opt-in): SDL_Renderer + streaming texture present path (see the SDL2 twin
// for the full rationale). YODA_VSYNC=1 re-adds vsync via SDL_SetRenderVSync.
static SDL_Renderer *s_pRen = 0;
static SDL_Texture *s_pFrameTex = 0;

// soft-cursor state (MfxPlatSetCursor decides; MfxPlatPresent composites)
static MFXIMG s_softCursor{};
static bool s_bSoftCursor = false;
static int s_xHot = 0, s_yHot = 0;
static struct {
    const void *key;
    SDL_Cursor *cursor;
    int xHot, yHot;
} s_cursorCache[24]{};
static int s_cursorCount = 0;

// ── Android: data dir + APK-asset extraction ─────────────────────────────────────────────────
// The game derives its data directory from GetModuleFileNameA (mfxstubs.cpp), which on Android
// calls MfxAndroidDataDir() below: private internal storage, into which the APK's baked assets
// (DTA/DAW + sfx + starter yoda.INI, listed in assets/manifest.txt) are copied on first launch.
// Copyrighted game data thus lands in the app sandbox; writable state (INI/saves) lives there too.
#ifdef __ANDROID__
static void MfxMkdirP(const char *path)
{
    char tmp[1024];
    size_t n = strlen(path);
    if (n == 0 || n >= sizeof tmp) return;
    memcpy(tmp, path, n + 1);
    for (char *p = tmp + 1; *p; p++)
        if (*p == '/') {
            *p = 0;
            mkdir(tmp, 0770);
            *p = '/';
        }
    mkdir(tmp, 0770); // the final component too
}

static int MfxExtractAsset(const char *rel, const char *pszDir)
{
    char szDest[1024];
    snprintf(szDest, sizeof szDest, "%s%s", pszDir, rel);
    struct stat st;
    if (stat(szDest, &st) == 0 && st.st_size > 0) return 1; // already extracted → keep user edits

    char szParent[1024];
    strncpy(szParent, szDest, sizeof szParent - 1);
    szParent[sizeof szParent - 1] = 0;
    char *pSlash = strrchr(szParent, '/');
    if (pSlash) {
        *pSlash = 0;
        MfxMkdirP(szParent);
    }

    SDL_IOStream *pIn = SDL_IOFromFile(rel, "rb"); // relative path → APK AAssetManager
    if (!pIn) {
        SDL_Log("microfx: APK asset '%s' not found", rel);
        return 0;
    }
    size_t nLen = 0;
    void *pBuf = SDL_LoadFile_IO(pIn, &nLen, true); // true = close pIn
    if (!pBuf) return 0;
    FILE *pf = fopen(szDest, "wb");
    if (pf) {
        if (nLen) fwrite(pBuf, 1, nLen, pf);
        fclose(pf);
    } else
        SDL_Log("microfx: cannot write '%s'", szDest);
    SDL_free(pBuf);
    return pf != 0;
}

extern "C" const char *MfxAndroidDataDir(void)
{
    static char s_szDir[1024];
    static int s_bDone = 0;
    if (s_bDone) return s_szDir;
    s_bDone = 1;

    const char *pszISP = SDL_GetAndroidInternalStoragePath();
    if (pszISP && *pszISP) {
        strncpy(s_szDir, pszISP, sizeof s_szDir - 2);
        s_szDir[sizeof s_szDir - 2] = 0;
    } else {
        strcpy(s_szDir, "/data/local/tmp"); // last-ditch (should never happen)
    }
    size_t n = strlen(s_szDir);
    if (n == 0 || s_szDir[n - 1] != '/') strcat(s_szDir, "/");

    // Copy every asset the manifest lists (generated at build time by tools/android_apk.sh).
    SDL_IOStream *pM = SDL_IOFromFile("manifest.txt", "rb");
    if (pM) {
        size_t nM = 0;
        char *pTxt = (char *)SDL_LoadFile_IO(pM, &nM, true);
        if (pTxt) {
            char *pSave = 0;
            for (char *pLine = strtok_r(pTxt, "\r\n", &pSave); pLine;
                 pLine = strtok_r(0, "\r\n", &pSave)) {
                while (*pLine == ' ' || *pLine == '\t')
                    pLine++;
                if (*pLine) MfxExtractAsset(pLine, s_szDir);
            }
            SDL_free(pTxt);
        }
    } else {
        SDL_Log("microfx: no assets/manifest.txt in APK — no game data to extract");
    }
    SDL_Log("microfx: Android data dir = %s", s_szDir);
    return s_szDir;
}
#endif // __ANDROID__

// ── init / teardown ──────────────────────────────────────────────────────────────────────────

// Cached cursors are keyed by the application's HCURSOR values, which die with its resources.
static void MfxForgetCursors(void)
{
    s_bSoftCursor = false;
    s_softCursor = {};
    if (s_cursorCount) SDL_SetCursor(SDL_GetDefaultCursor());
    for (int i = 0; i < s_cursorCount; ++i)
        SDL_DestroyCursor(s_cursorCache[i].cursor);
    s_cursorCount = 0;
}

static void MfxResetTouch(void);

// An application handoff: the next application takes over the live window.
static int MfxReuseWindow(const char *pszTitle, int nW, int nH, int nScale)
{
    MfxForgetCursors();
    MfxResetTouch();
    s_nScale = (nScale >= 1) ? nScale : 1;
    s_nW = nW;
    s_nH = nH;
    SDL_SetWindowTitle(s_pWin, pszTitle);
#ifndef __ANDROID__
    int nOldW = 0, nOldH = 0, x = 0, y = 0;
    SDL_GetWindowSize(s_pWin, &nOldW, &nOldH);
    SDL_GetWindowPosition(s_pWin, &x, &y);
    int nNewW = nW * s_nScale, nNewH = nH * s_nScale;
    if (s_windowMode == MFXPLAT_WINDOW_WINDOWED && (nNewW != nOldW || nNewH != nOldH)) {
        s_windowedW = nNewW;
        s_windowedH = nNewH;
        SDL_SetWindowSize(s_pWin, nNewW, nNewH);
        SDL_SetWindowPosition(s_pWin, x + (nOldW - nNewW) / 2, y + (nOldH - nNewH) / 2);
        if (!SDL_SyncWindow(s_pWin)) {
            fprintf(stderr, "microfx: cannot synchronize resized window: %s\n", SDL_GetError());
            return -1;
        }
    }
#endif
    if (s_pRen) {
        if (s_pFrameTex) SDL_DestroyTexture(s_pFrameTex);
        s_pFrameTex = SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_ARGB8888,
                                        SDL_TEXTUREACCESS_STREAMING, nW, nH);
        if (!s_pFrameTex) {
            fprintf(stderr, "microfx: cannot resize frame texture: %s\n", SDL_GetError());
            return -1;
        }
        SDL_SetTextureScaleMode(s_pFrameTex, SDL_SCALEMODE_NEAREST);
        s_nTexW = nW;
        s_nTexH = nH;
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
#if defined(__ANDROID__) || defined(__EMSCRIPTEN__)
    (void)nW;
    (void)nH;
    return 0;
#else
    SDL_Rect bounds;
    SDL_DisplayID display = s_pWin ? SDL_GetDisplayForWindow(s_pWin) : SDL_GetPrimaryDisplay();
    if (!display || !SDL_GetDisplayUsableBounds(display, &bounds)) return 0;
    return MfxFitScaleIn(bounds.w, bounds.h, nW, nH);
#endif
}

static void MfxEnsureResolutions(void)
{
    if (s_resolutionsPopulated || !s_bVideoInitialized) return;
    s_resolutions.clear();
    SDL_DisplayID display = s_pWin ? SDL_GetDisplayForWindow(s_pWin) : SDL_GetPrimaryDisplay();
    if (!display) return;
    int count = 0;
    SDL_DisplayMode **modes = SDL_GetFullscreenDisplayModes(display, &count);
    if (modes) {
        for (int i = 0; i < count; ++i) {
            if (!modes[i] || modes[i]->w < 640 || modes[i]->h < 480) continue;
            bool dup = false;
            for (const auto &existing : s_resolutions) {
                if (existing.w == modes[i]->w && existing.h == modes[i]->h) {
                    dup = true;
                    break;
                }
            }
            if (!dup) s_resolutions.push_back(*modes[i]);
        }
        SDL_free(modes);
    }
    const SDL_DisplayMode *desktop = SDL_GetDesktopDisplayMode(display);
    if (s_resolutions.empty() && desktop && desktop->w > 0 && desktop->h > 0)
        s_resolutions.push_back(*desktop);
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
    if (desktop) {
        for (size_t i = 0; i < s_resolutions.size(); ++i) {
            if (s_resolutions[i].w == desktop->w && s_resolutions[i].h == desktop->h) {
                s_resolutionIndex = static_cast<int>(i);
                return;
            }
        }
    }
}

static void MfxApplyWindowMode(void)
{
#ifndef __ANDROID__
    if (!s_pWin || !MfxDisplaySupportsWindowMode()) return;
    switch (s_windowMode) {
    case MFXPLAT_WINDOW_WINDOWED: {
        SDL_SetWindowFullscreen(s_pWin, false);
        int w = s_windowedW > 0 ? s_windowedW : (s_nW * s_nScale);
        int h = s_windowedH > 0 ? s_windowedH : (s_nH * s_nScale);
        if (w > 0 && h > 0) SDL_SetWindowSize(s_pWin, w, h);
        SDL_SetWindowPosition(s_pWin, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        SDL_SyncWindow(s_pWin);
        break;
    }
    case MFXPLAT_WINDOW_BORDERLESS:
        SDL_SetWindowFullscreenMode(s_pWin, nullptr);
        SDL_SetWindowFullscreen(s_pWin, true);
        SDL_SyncWindow(s_pWin);
        break;
    case MFXPLAT_WINDOW_FULLSCREEN:
        MfxEnsureResolutions();
        if (!s_resolutions.empty() && s_resolutionIndex >= 0 &&
            s_resolutionIndex < static_cast<int>(s_resolutions.size()))
            SDL_SetWindowFullscreenMode(s_pWin, &s_resolutions[s_resolutionIndex]);
        else
            SDL_SetWindowFullscreenMode(s_pWin, nullptr);
        SDL_SetWindowFullscreen(s_pWin, true);
        SDL_SyncWindow(s_pWin);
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

extern "C" int MfxPlatControllerGlyphStyle(void)
{
#if MFX_FIXED_CONTROLLER_GLYPHS
    return MFXGLYPH_DEFAULT;
#else
    if (!SDL_WasInit(SDL_INIT_GAMEPAD)) return MFXGLYPH_XBOX;
    if (s_controllerId && SDL_IsGamepad(s_controllerId))
        return MfxControllerGlyphStyle(s_controllerId);
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    if (!ids) {
        SDL_Log("Cannot enumerate game controllers: %s", SDL_GetError());
        return MFXGLYPH_XBOX;
    }
    const int style = count ? MfxControllerGlyphStyle(ids[0]) : MFXGLYPH_XBOX;
    SDL_free(ids);
    return style;
#endif
}

extern "C" int MfxPlatInit(const char *pszTitle, int nW, int nH, int nScale)
{
    if (s_pWin) return MfxReuseWindow(pszTitle, nW, nH, nScale);
    s_nScale = (nScale >= 1) ? nScale : 1;
    s_nW = nW;
    s_nH = nH;
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        fprintf(stderr, "microfx: SDL_Init: %s\n", SDL_GetError());
        return -1;
    }
    s_bVideoInitialized = true;
    s_previousCursor = SDL_GetCursor();
    s_previousCursorVisible = SDL_CursorVisible();
    s_bGamepadInitialized = SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    if (!s_bGamepadInitialized)
        fprintf(stderr, "microfx: optional gamepad initialization: %s\n", SDL_GetError());

    // Route touch events directly to left-click/drag on all platforms so we never double-fire
    // with SDL's synthesized mouse events (and on Android, corner buttons claim touches first).
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
    SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");

    Uint32 nWinFlags = 0;
#ifdef __ANDROID__
    nWinFlags = SDL_WINDOW_FULLSCREEN; // Android ignores the requested size → fullscreen
#else
    if (MfxDisplaySupportsWindowMode()) nWinFlags |= SDL_WINDOW_RESIZABLE;
#endif
    s_windowedW = nW * s_nScale;
    s_windowedH = nH * s_nScale;
    s_pWin = SDL_CreateWindow(pszTitle, s_windowedW, s_windowedH, nWinFlags);
    if (!s_pWin) {
        fprintf(stderr, "microfx: SDL_CreateWindow: %s\n", SDL_GetError());
        MfxPlatShutdown();
        return -1;
    }
    MfxEnsureResolutions();
#ifndef __ANDROID__
    if (s_windowMode != MFXPLAT_WINDOW_WINDOWED) MfxApplyWindowMode();
#endif
    if (!SDL_SyncWindow(s_pWin)) {
        fprintf(stderr, "microfx: cannot synchronize new window: %s\n", SDL_GetError());
        MfxPlatShutdown();
        return -1;
    }
#ifndef __ANDROID__
    SDL_StartTextInput(s_pWin); // MFXPLAT_EV_CHAR synthesis (cheat-code buffer)
    // Android: do NOT raise the soft keyboard on launch — it would cover the game, and touch has
    // no cheat-code entry. A hardware keyboard still delivers VK_* via SDL_EVENT_KEY_DOWN (the
    // arrows/Space/Shift the game actually reads); only the CHAR-based cheat buffer is forgone.
#endif

    // Android ALWAYS uses the renderer/letterbox path (the window is a fullscreen size unrelated
    // to the game's pixels, so the integer window-surface scale can't work); desktop opts in with
    // YODA_ACCEL.
    int bWantRenderer = (getenv("YODA_ACCEL") != 0);
#ifdef __ANDROID__
    bWantRenderer = 1;
#endif
    if (bWantRenderer) {
        s_pRen = SDL_CreateRenderer(s_pWin, NULL);
        if (s_pRen) {
            if (getenv("YODA_VSYNC")) SDL_SetRenderVSync(s_pRen, 1);
            s_pFrameTex = SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_ARGB8888,
                                            SDL_TEXTUREACCESS_STREAMING, nW, nH);
            if (s_pFrameTex) SDL_SetTextureScaleMode(s_pFrameTex, SDL_SCALEMODE_NEAREST);
            s_nTexW = nW;
            s_nTexH = nH;
        }
        if (!s_pRen || !s_pFrameTex) {
            fprintf(stderr,
                    "microfx: renderer init failed (%s) — "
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
    MfxResetTouch();
    s_bSoftCursor = false;
    s_softCursor = {};
    if (s_bVideoInitialized) {
        SDL_SetCursor(s_previousCursor);
        if (s_previousCursorVisible)
            SDL_ShowCursor();
        else
            SDL_HideCursor();
    }
    for (int i = 0; i < s_cursorCount; ++i)
        SDL_DestroyCursor(s_cursorCache[i].cursor);
    s_cursorCount = 0;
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
    if (s_bGamepadInitialized) {
        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
        s_bGamepadInitialized = false;
    }
    s_pad = {};
    if (s_bVideoInitialized) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        s_bVideoInitialized = false;
    }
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

// ── native file dialog (SDL3 SDL_ShowOpen/SaveFileDialog) ──────────────────────────────────────
// SDL may invoke the callback on another thread. Publish the completed buffer before waking
// the synchronous MFC caller, and consume SDL's thread-local error on the callback thread.

static void SDLCALL MfxSdl3FileCb(void *pUser, const char *const *paList, int /*nFilter*/)
{
    static_cast<MfxFileDialogResult *>(pUser)->complete(paList, paList ? nullptr : SDL_GetError());
}

#if !defined(__EMSCRIPTEN__) && !defined(__ANDROID__)
static int MfxSdl3WaitDialog(MfxFileDialogResult &result)
{
    while (result.status() == MfxFileDialogResult::pending) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    // Drop focus churn accumulated by the native panel, then reactivate its parent.
    // A stale lone FOCUS_LOST can otherwise leave the original game paused indefinitely.
    SDL_PumpEvents();
    SDL_FlushEvent(SDL_EVENT_WINDOW_FOCUS_LOST);
    SDL_FlushEvent(SDL_EVENT_WINDOW_FOCUS_GAINED);
    SDL_RaiseWindow(s_pWin);
    return result.status();
}
#endif

extern "C" int MfxPlatCanSelectFolder(void)
{
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
    return 0;
#else
    return 1;
#endif
}

extern "C" int MfxPlatShowFolderDialog(const char *directory, char *output, int capacity)
{
    if (!output || capacity <= 0) {
        SDL_Log("Folder dialog requires a valid output buffer");
        return MFXPLAT_FILE_DIALOG_ERROR;
    }
    output[0] = 0;
    if (!s_pWin) return MFXPLAT_FILE_DIALOG_UNAVAILABLE;
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
    return MFXPLAT_FILE_DIALOG_UNAVAILABLE;
#else
    MfxFileDialogResult result(output, static_cast<std::size_t>(capacity));
    SDL_ShowOpenFolderDialog(MfxSdl3FileCb, &result, s_pWin,
                             directory && *directory ? directory : nullptr, false);
    return MfxSdl3WaitDialog(result);
#endif
}

extern "C" int MfxPlatShowFileDialog(int bOpen, const char *pszDir, const char *pszExt,
                                     const char *pszDef, char *pszOut, int nOutSize)
{
    if (!pszOut || nOutSize <= 0) {
        fprintf(stderr, "microfx: native file dialog requires a valid output buffer\n");
        return MFXPLAT_FILE_DIALOG_ERROR;
    }
    pszOut[0] = 0;
    if (!s_pWin) return MFXPLAT_FILE_DIALOG_UNAVAILABLE;
#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
    // No usable native picker here → CFileDialog's in-window row-list fallback.
    //  · browser: SDL3 has no picker.
    //  · Android: SDL3's picker uses the Storage Access Framework, which pre-creates the chosen
    //    file (0 bytes) and hands back a content:// URI — NOT a filesystem path our fopen-based
    //    CFile can open, so every save produced an empty file + a write error. The in-window
    //    picker instead resolves a real path in the app's writable internal storage
    //    (MfxAndroidDataDir), where saves also persist and Load can find them.
    return MFXPLAT_FILE_DIALOG_UNAVAILABLE;
#else
    const std::string description = std::string(pszExt && *pszExt ? pszExt : "wld") + " files";
    SDL_DialogFileFilter aFilters[2];
    aFilters[0].name = description.c_str();
    aFilters[0].pattern = (pszExt && *pszExt) ? pszExt : "wld";
    aFilters[1].name = "All files";
    aFilters[1].pattern = "*";

    // SDL wants an absolute default LOCATION; for Save, seed it with dir + default name so the
    // native panel pre-fills the slot name.
    const auto location = MfxFileDialogLocation(bOpen != 0, pszDir, pszDef);

    MfxFileDialogResult res(pszOut, static_cast<std::size_t>(nOutSize));
    if (bOpen)
        SDL_ShowOpenFileDialog(MfxSdl3FileCb, &res, s_pWin, aFilters, 2, location.c_str(), false);
    else
        SDL_ShowSaveFileDialog(MfxSdl3FileCb, &res, s_pWin, aFilters, 2, location.c_str());

    return MfxSdl3WaitDialog(res);
#endif // !__EMSCRIPTEN__
}

// ── window → game-pixel coordinate mapping ───────────────────────────────────────────────────
// Invert the exact viewport rectangle used by MfxPlatPresent / MfxPresentAccel.
static void MfxScaleXY(float rx, float ry, int *px, int *py)
{
    if (s_presentViewport.w > 0 && s_presentViewport.h > 0 && s_presentFrameW > 0 &&
        s_presentFrameH > 0) {
        MfxMapViewportPoint(rx * s_fPixelsPerPoint, ry * s_fPixelsPerPoint, s_presentViewport,
                            s_presentFrameW, s_presentFrameH, px, py);
    } else {
        *px = (int)rx / s_nScale;
        *py = (int)ry / s_nScale;
    }
}

// ── Android touch: on-screen Push/Pull (Shift) + Attack (Space) buttons, multitouch ─────────
#ifdef __ANDROID__
// Two thumb targets clustered at the bottom-right (window/point space): Attack in the corner and
// Push/Pull a short diagonal up-and-left of it (a gamepad-style A/B pair, both under one thumb).
// The rest of the screen is free for tap/drag = mouse walk+interact, and a finger can hold Shift
// or Space while another taps.
struct MfxTouchBtn {
    float cx, cy, r;
};
static void MfxComputeButtons(MfxTouchBtn *pShift, MfxTouchBtn *pSpace)
{
    int w = 0, h = 0;
    SDL_GetWindowSize(s_pWin, &w, &h);
    float r = (float)(w < h ? w : h) * 0.07f;
    if (r < 46.0f) r = 46.0f; // never smaller than a fingertip
    float m = r * 0.3f;       // margin from the screen edge
    float d = r * 1.6f;       // diagonal offset of Push/Pull from Attack
    pSpace->cx = w - m - r;
    pSpace->cy = h - m - r;
    pSpace->r = r; // Attack  (corner)
    pShift->cx = pSpace->cx - (d * 1.3);
    pShift->cy = pSpace->cy - (d * 0.7);
    pShift->r = r; // Push/Pull (↖ of it)
}
static int MfxInBtn(const MfxTouchBtn *b, float x, float y)
{
    float dx = x - b->cx, dy = y - b->cy;
    return dx * dx + dy * dy <= b->r * b->r;
}
#endif // __ANDROID__

// finger ownership (multitouch): primary finger drives left-click/drag on all touchscreens;
// on Android, Shift/Space overlay buttons claim corner fingers too.
static SDL_FingerID s_fidMouse = 0;
static int s_bMouse = 0;
#ifdef __ANDROID__
static SDL_FingerID s_fidShift = 0, s_fidSpace = 0;
static int s_bShift = 0, s_bSpace = 0;           // is that role currently held?
static int s_bPressShift = 0, s_bPressSpace = 0; // overlay highlight state
#endif

static void MfxResetTouch(void)
{
    s_bMouse = 0;
#ifdef __ANDROID__
    s_bShift = s_bSpace = 0;
    s_bPressShift = s_bPressSpace = 0;
#endif
}

// A finger event → at most one neutral event. Returns 1 if pEv was filled.
static int MfxHandleFinger(const SDL_TouchFingerEvent *tf, int nType, MFXPLATEVENT *pEv)
{
    int w = 0, h = 0;
    if (s_pWin) SDL_GetWindowSize(s_pWin, &w, &h);
    if (w <= 0 || h <= 0) {
        w = s_nW * s_nScale;
        h = s_nH * s_nScale;
    }
    float wx = tf->x * w, wy = tf->y * h; // normalised → window points
#ifdef __ANDROID__
    s_bTouchActive = 1; // touch is the active input → show the overlay
    MfxTouchBtn bShift, bSpace;
    MfxComputeButtons(&bShift, &bSpace);
#endif

    if (nType == 0) { // FINGER_DOWN
#ifdef __ANDROID__
        if (!s_bShift && MfxInBtn(&bShift, wx, wy)) {
            s_bShift = 1;
            s_fidShift = tf->fingerID;
            s_bPressShift = 1;
            pEv->nType = MFXPLAT_EV_KEYDOWN;
            pEv->nVk = VK_SHIFT;
            return 1;
        }
        if (!s_bSpace && MfxInBtn(&bSpace, wx, wy)) {
            s_bSpace = 1;
            s_fidSpace = tf->fingerID;
            s_bPressSpace = 1;
            pEv->nType = MFXPLAT_EV_KEYDOWN;
            pEv->nVk = VK_SPACE;
            return 1;
        }
#endif
        if (!s_bMouse) { // first free finger drives the cursor (walk/interact/drag)
            s_bMouse = 1;
            s_fidMouse = tf->fingerID;
            MfxScaleXY(wx, wy, &pEv->x, &pEv->y);
            pEv->nType = MFXPLAT_EV_LDOWN;
            return 1;
        }
        return 0;
    }
    if (nType == 1) { // FINGER_MOTION
        if (s_bMouse && tf->fingerID == s_fidMouse) {
            MfxScaleXY(wx, wy, &pEv->x, &pEv->y);
            pEv->nType = MFXPLAT_EV_MOUSEMOVE;
            return 1;
        }
        return 0; // a button or secondary finger sliding: ignore
    }
    // nType == 2 → FINGER_UP / FINGER_CANCELED
#ifdef __ANDROID__
    if (s_bShift && tf->fingerID == s_fidShift) {
        s_bShift = 0;
        s_bPressShift = 0;
        pEv->nType = MFXPLAT_EV_KEYUP;
        pEv->nVk = VK_SHIFT;
        return 1;
    }
    if (s_bSpace && tf->fingerID == s_fidSpace) {
        s_bSpace = 0;
        s_bPressSpace = 0;
        pEv->nType = MFXPLAT_EV_KEYUP;
        pEv->nVk = VK_SPACE;
        return 1;
    }
#endif
    if (s_bMouse && tf->fingerID == s_fidMouse) {
        s_bMouse = 0;
        MfxScaleXY(wx, wy, &pEv->x, &pEv->y);
        pEv->nType = MFXPLAT_EV_LUP;
        return 1;
    }
    return 0;
}

// ── game controller (all platforms) ─────────────────────────────────────────────────────────
// Controllers produce neutral MFXPAD_* transitions (s_pad); the game mapping is mfxpad.cpp's.

static int MfxPadButton(Uint8 button, int glyphStyle)
{
    const bool nintendo = (glyphStyle == MFXGLYPH_NINTENDO);
    switch (button) {
    case SDL_GAMEPAD_BUTTON_SOUTH: return nintendo ? MFXPAD_B : MFXPAD_A;
    case SDL_GAMEPAD_BUTTON_EAST: return nintendo ? MFXPAD_A : MFXPAD_B;
    case SDL_GAMEPAD_BUTTON_WEST: return nintendo ? MFXPAD_Y : MFXPAD_X;
    case SDL_GAMEPAD_BUTTON_NORTH: return nintendo ? MFXPAD_X : MFXPAD_Y;
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return MFXPAD_LB;
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return MFXPAD_RB;
    case SDL_GAMEPAD_BUTTON_BACK: return MFXPAD_BACK;
    case SDL_GAMEPAD_BUTTON_START: return MFXPAD_START;
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return MFXPAD_UP;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return MFXPAD_DOWN;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return MFXPAD_LEFT;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return MFXPAD_RIGHT;
    default: return -1;
    }
}

static int MfxPadAxis(Uint8 axis)
{
    switch (axis) {
    case SDL_GAMEPAD_AXIS_LEFTX: return MFXPAD_AXIS_LEFTX;
    case SDL_GAMEPAD_AXIS_LEFTY: return MFXPAD_AXIS_LEFTY;
    case SDL_GAMEPAD_AXIS_LEFT_TRIGGER: return MFXPAD_AXIS_LT;
    case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER: return MFXPAD_AXIS_RT;
    case SDL_GAMEPAD_AXIS_RIGHTX: return MFXPAD_AXIS_RIGHTX;
    case SDL_GAMEPAD_AXIS_RIGHTY: return MFXPAD_AXIS_RIGHTY;
    default: return -1;
    }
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
        if (sym >= SDLK_A && sym <= SDLK_Z) return 'A' + (int)(sym - SDLK_A);
        if (sym >= SDLK_0 && sym <= SDLK_9) return '0' + (int)(sym - SDLK_0);
        if (sym >= SDLK_F1 && sym <= SDLK_F10) return VK_F1 + (int)(sym - SDLK_F1);
        return 0;
    }
}

extern "C" int MfxPlatPollEvent(MFXPLATEVENT *pEv)
{
    // one SDL_EVENT_TEXT_INPUT can carry several chars — drain one MFXPLAT_EV_CHAR at a time
    static char s_szTextPend[32];
    static int s_nTextPend = 0;

#ifdef __EMSCRIPTEN__
    // last delivered pointer position (post-scale, whole-window space) + outstanding button
    // state — used to synthesize the button-up that a wasm drag leaving the canvas never sends.
    static int s_lastX = 0, s_lastY = 0;
    static int s_bLBtnDown = 0, s_bRBtnDown = 0;
#endif

    pEv->nType = MFXPLAT_EV_NONE;
    pEv->nVk = pEv->nChar = pEv->x = pEv->y = 0;

#ifdef __EMSCRIPTEN__
    // The shell's Win95 titlebar X button (mfx_shell.html) sets a JS flag instead of calling
    // into wasm — a JS event handler firing while Asyncify has the stack unwound must not
    // re-enter exports. Polled here (normal wasm execution) and turned into the same QUIT
    // event a window close produces → the game's own exit-confirmation modal.
    if (EM_ASM_INT({
            if (window.__mfxCloseReq) {
                window.__mfxCloseReq = 0;
                return 1;
            }
            return 0;
        })) {
        pEv->nType = MFXPLAT_EV_QUIT;
        return 1;
    }

    // Stuck-mouse fix: SDL3's emscripten backend listens for mouse events on the canvas, and
    // SDL_CaptureMouse does not reliably retarget the browser under wasm. So a press that starts
    // on the canvas and releases elsewhere on the page fires `mouseup` on the page — SDL never
    // sees it and the game is left with the button stuck down (walk/drag/capture never ends).
    // Install (once) a window-level mouseup listener that records releases occurring OFF the
    // canvas, and synthesize the matching up here. Releases over the canvas reach SDL normally
    // and are ignored by the handler, so there's no double delivery; blur covers a release after
    // the tab loses focus (its mouseup is delivered to no one).
    {
        static int s_bUpHookInstalled = 0;
        if (!s_bUpHookInstalled) {
            s_bUpHookInstalled = 1;
            EM_ASM({
                window.__mfxUpBits = 0; // bit0 = left released off-canvas, bit1 = right
                window.addEventListener(
                    'mouseup',
                    function(e) {
                        var cv = Module['canvas'];
                        if (cv &&e.target == = cv) return; // over canvas → SDL delivers it
                        window.__mfxUpBits |= (e.button == = 2) ? 2 : 1;
                    },
                    true);
                window.addEventListener('blur', function() { window.__mfxUpBits |= 3; });
            });
        }
        int bits = EM_ASM_INT({
            var b = window.__mfxUpBits | 0;
            window.__mfxUpBits = 0;
            return b;
        });
        if ((bits & 1) && s_bLBtnDown) {
            s_bLBtnDown = 0;
            if (!s_bRBtnDown) SDL_CaptureMouse(false);
            pEv->nType = MFXPLAT_EV_LUP;
            pEv->x = s_lastX;
            pEv->y = s_lastY;
            return 1;
        }
        if ((bits & 2) && s_bRBtnDown) {
            s_bRBtnDown = 0;
            if (!s_bLBtnDown) SDL_CaptureMouse(false);
            pEv->nType = MFXPLAT_EV_RUP;
            pEv->x = s_lastX;
            pEv->y = s_lastY;
            return 1;
        }
    }
#endif

    if (s_pad.pop(pEv)) return 1; // folded controller transitions first

    if (s_nTextPend > 0 && s_szTextPend[0]) {
        pEv->nType = MFXPLAT_EV_CHAR;
        pEv->nChar = (unsigned char)s_szTextPend[0];
        memmove(s_szTextPend, s_szTextPend + 1, --s_nTextPend);
        s_szTextPend[s_nTextPend] = 0;
        return 1;
    }

    SDL_Event ev;
    // A poll sentinel may end the previous batch before releases received during painting
    // are pumped. Start the next batch before reporting idle to the controller repeat timer.
    while (SDL_PollEvent(&ev) || SDL_PollEvent(&ev)) {
        switch (ev.type) {
        case SDL_EVENT_QUIT: pEv->nType = MFXPLAT_EV_QUIT; return 1;
        case SDL_EVENT_WINDOW_EXPOSED: pEv->nType = MFXPLAT_EV_EXPOSED; return 1;
        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            if (s_pWin && s_windowMode == MFXPLAT_WINDOW_WINDOWED) {
                int w = 0, h = 0;
                SDL_GetWindowSize(s_pWin, &w, &h);
                if (w > 0 && h > 0) {
                    s_windowedW = w;
                    s_windowedH = h;
                }
            }
            pEv->nType = MFXPLAT_EV_EXPOSED;
            return 1;
        case SDL_EVENT_WINDOW_FOCUS_GAINED: pEv->nType = MFXPLAT_EV_FOCUS; return 1;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            MfxResetTouch();
            pEv->nType = MFXPLAT_EV_UNFOCUS;
            return 1;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP: {
#ifndef __ANDROID__
            if (ev.key.key == SDLK_F11) { // fullscreen toggle; the games never see F11
                if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat)
                    MfxPlatSetFullscreen(!MfxPlatGetFullscreen());
                pEv->nType =
                    ev.type == SDL_EVENT_KEY_DOWN ? MFXPLAT_EV_KEYDOWN : MFXPLAT_EV_EXPOSED;
                pEv->x = ev.key.repeat;
                return 1;
            }
#endif
            int vk = MfxKeyToVk(ev.key.key);
            if (getenv("YODA_KEYLOG"))
                fprintf(stderr, "KEYLOG %s sdlkey=0x%x scancode=0x%x mod=0x%x -> vk=0x%x\n",
                        ev.type == SDL_EVENT_KEY_DOWN ? "DOWN" : "UP ", (unsigned)ev.key.key,
                        (unsigned)ev.key.scancode, (unsigned)ev.key.mod, vk);
            if (!vk && ev.type != SDL_EVENT_KEY_DOWN) break;
            s_bTouchActive = 0; // hardware keyboard → hide the touch overlay
            pEv->nType = (ev.type == SDL_EVENT_KEY_DOWN) ? MFXPLAT_EV_KEYDOWN : MFXPLAT_EV_KEYUP;
            pEv->nVk = vk;
            pEv->x = ev.key.repeat;
            return 1;
        }
        case SDL_EVENT_TEXT_INPUT: {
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
        case SDL_EVENT_GAMEPAD_ADDED:
            SDL_OpenGamepad(ev.gdevice.which); // must open to receive its button/axis events
            s_bTouchActive = 0;
            pEv->nType = MFXPLAT_EV_EXPOSED;
            return 1;
        case SDL_EVENT_GAMEPAD_REMOVED: {
            SDL_Gamepad *pGp = SDL_GetGamepadFromID(ev.gdevice.which);
            if (pGp) SDL_CloseGamepad(pGp);
            s_pad.release_all();
            pEv->nType = MFXPLAT_EV_EXPOSED;
            return 1;
        }
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP: {
            s_bTouchActive = 0;
            if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && SDL_IsGamepad(ev.gbutton.which))
                s_controllerId = ev.gbutton.which;
            s_pad.glyphStyle = MfxControllerGlyphStyle(ev.gbutton.which);
            int nPad = MfxPadButton(ev.gbutton.button, s_pad.glyphStyle);
            if (nPad >= 0) s_pad.button(nPad, ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
            if (s_pad.pop(pEv)) return 1;
            break;
        }
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            s_bTouchActive = 0;
            if (abs(ev.gaxis.value) > 8000 && SDL_IsGamepad(ev.gaxis.which))
                s_controllerId = ev.gaxis.which;
            s_pad.glyphStyle = MfxControllerGlyphStyle(ev.gaxis.which);
            int nAxis = MfxPadAxis(ev.gaxis.axis);
            if (nAxis >= 0) s_pad.motion(nAxis, ev.gaxis.value);
            if (s_pad.pop(pEv)) return 1;
            break;
        }
        case SDL_EVENT_FINGER_DOWN:
            if (MfxHandleFinger(&ev.tfinger, 0, pEv)) return 1;
            break;
        case SDL_EVENT_FINGER_MOTION:
            if (MfxHandleFinger(&ev.tfinger, 1, pEv)) return 1;
            break;
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED:
            if (MfxHandleFinger(&ev.tfinger, 2, pEv)) return 1;
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (ev.motion.which == SDL_TOUCH_MOUSEID) break;
            pEv->nType = MFXPLAT_EV_MOUSEMOVE;
            s_bTouchActive = 0; // a real mouse → hide the touch overlay
            MfxScaleXY(ev.motion.x, ev.motion.y, &pEv->x, &pEv->y);
#ifdef __EMSCRIPTEN__
            s_lastX = pEv->x;
            s_lastY = pEv->y;
#endif
            return 1;
        case SDL_EVENT_MOUSE_WHEEL:
            pEv->nType = MFXPLAT_EV_WHEEL;
            pEv->y =
                int(ev.wheel.y * 120) * (ev.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1);
            return 1;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            if (ev.button.which == SDL_TOUCH_MOUSEID) break;
            int bDown = (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
            s_bTouchActive = 0;
            int bLeft = (ev.button.button == SDL_BUTTON_LEFT);
            if (bLeft)
                pEv->nType = bDown ? MFXPLAT_EV_LDOWN : MFXPLAT_EV_LUP;
            else if (ev.button.button == SDL_BUTTON_RIGHT)
                pEv->nType = bDown ? MFXPLAT_EV_RDOWN : MFXPLAT_EV_RUP;
            else
                break; // other buttons: keep polling
#ifdef __EMSCRIPTEN__
            // A release delivered here happened over the canvas; if the off-canvas hook above
            // already synthesized the up (button flag cleared), swallow this duplicate.
            if (!bDown && (bLeft ? !s_bLBtnDown : !s_bRBtnDown)) break;
            if (bLeft)
                s_bLBtnDown = bDown;
            else
                s_bRBtnDown = bDown;
#endif
            // Capture the pointer for the duration of a drag so motion + the button-up keep
            // arriving even when the drag leaves the window (else a release outside strands the
            // game in its capture/walk state — most visible under wasm, where the browser stops
            // delivering events past the canvas edge). Release capture once no button remains down.
            if (bDown)
                SDL_CaptureMouse(true);
            else if (!(SDL_GetMouseState(0, 0) & (SDL_BUTTON_LMASK | SDL_BUTTON_RMASK)))
                SDL_CaptureMouse(false);
            MfxScaleXY(ev.button.x, ev.button.y, &pEv->x, &pEv->y);
#ifdef __EMSCRIPTEN__
            s_lastX = pEv->x;
            s_lastY = pEv->y;
#endif
            return 1;
        }
        }
    }

    return 0;
}

// ── present ──────────────────────────────────────────────────────────────────────────────────

#ifdef __ANDROID__
// One translucent round button: soft-edged light disc + dark ring + a simple role glyph
//   glyph 0 = Push/Pull → up & down triangles (⇕, blue);  glyph 1 = Attack → a diamond (◆, red).
static SDL_Texture *MfxMakeButtonTex(int D, int nGlyph)
{
    SDL_Surface *pS = SDL_CreateSurface(D, D, SDL_PIXELFORMAT_ARGB8888);
    if (!pS) return 0;
    Uint32 *px = (Uint32 *)pS->pixels;
    int pitch = pS->pitch / 4;
    float c = (D - 1) * 0.5f, R = c;
    int gr = nGlyph ? 235 : 120, gg = nGlyph ? 90 : 150, gb = nGlyph ? 80 : 235; // glyph colour
    for (int y = 0; y < D; y++)
        for (int x = 0; x < D; x++) {
            float dx = x - c, dy = y - c, d = SDL_sqrtf(dx * dx + dy * dy);
            Uint32 v = 0;
            if (d <= R) {
                int a = 200, rr = 245, gg2 = 245, bb = 245; // light disc body
                if (d >= R - 3.0f) {
                    rr = gg2 = bb = 40;
                    a = 235;
                } // dark rim ring
                float nx = dx / (R * 0.62f), ny = dy / (R * 0.62f); // glyph box −1..1
                int bGlyph;
                if (nGlyph == 0) {
                    float ay = SDL_fabsf(ny);
                    bGlyph = (ay > 0.18f && ay < 0.92f && SDL_fabsf(nx) < ay - 0.10f);
                } else {
                    bGlyph = (SDL_fabsf(nx) + SDL_fabsf(ny) < 0.85f);
                }
                if (bGlyph) {
                    rr = gr;
                    gg2 = gg;
                    bb = gb;
                    a = 255;
                }
                v = ((Uint32)a << 24) | ((Uint32)rr << 16) | ((Uint32)gg2 << 8) | bb;
            }
            px[y * pitch + x] = v;
        }
    SDL_Texture *pT = SDL_CreateTextureFromSurface(s_pRen, pS);
    SDL_DestroySurface(pS);
    if (pT) {
        SDL_SetTextureBlendMode(pT, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(pT, SDL_SCALEMODE_LINEAR);
    }
    return pT;
}

// Composite the two corner buttons in OUTPUT pixels (letterbox transform off), then restore it so
// the very next frame's touch↔game mapping (SDL_RenderCoordinatesFromWindow) is correct again.
static void MfxDrawTouchOverlay(void)
{
    if (!s_bTouchActive) return; // hidden while a keyboard/mouse/controller is used
    static SDL_Texture *s_pTexShift = 0, *s_pTexSpace = 0;
    static int s_nBtnD = 0;
    MfxTouchBtn bShift, bSpace;
    MfxComputeButtons(&bShift, &bSpace);
    int D = (int)(bShift.r * 2.0f);
    if (D < 8) return;
    if (D != s_nBtnD) { // build once / rebuild on rotation
        if (s_pTexShift) SDL_DestroyTexture(s_pTexShift);
        if (s_pTexSpace) SDL_DestroyTexture(s_pTexSpace);
        s_pTexShift = MfxMakeButtonTex(D, 0);
        s_pTexSpace = MfxMakeButtonTex(D, 1);
        s_nBtnD = D;
    }
    struct {
        SDL_Texture *t;
        MfxTouchBtn *b;
        int pressed;
    } aB[2] = {{s_pTexShift, &bShift, s_bPressShift}, {s_pTexSpace, &bSpace, s_bPressSpace}};
    for (int i = 0; i < 2; i++) {
        if (!aB[i].t) continue;
        SDL_SetTextureAlphaMod(aB[i].t, aB[i].pressed ? 245 : 120);
        SDL_FRect dst = {aB[i].b->cx - aB[i].b->r, aB[i].b->cy - aB[i].b->r, aB[i].b->r * 2.0f,
                         aB[i].b->r * 2.0f};
        SDL_RenderTexture(s_pRen, aB[i].t, 0, &dst);
    }
}
#endif // __ANDROID__

static void MfxDrawFpsRenderer(SDL_Renderer *ren, unsigned fps, const MfxViewport &vp, int outH)
{
    const auto layout = MfxLayoutFpsOverlay(fps, vp, outH);
    const auto &font = MfxFpsFont3x5();
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 180);
    SDL_FRect bg = {(float)layout.bg.x, (float)layout.bg.y, (float)layout.bg.w, (float)layout.bg.h};
    SDL_RenderFillRect(ren, &bg);

    SDL_SetRenderDrawColor(ren, 255, 235, 64, 255);
    int cx = layout.bg.x + layout.padX;
    int cy = layout.bg.y + layout.padY;
    for (int i = 0; i < layout.len; ++i) {
        const int glyph = MfxFpsGlyphIndex(layout.text[i]);
        if (glyph >= 0) {
            for (int r = 0; r < 5; ++r) {
                const unsigned char row = font[glyph][r];
                for (int c = 0; c < 3; ++c) {
                    if (row & (1u << (2 - c))) {
                        SDL_FRect px = {(float)(cx + c * layout.scale),
                                        (float)(cy + r * layout.scale), (float)layout.scale,
                                        (float)layout.scale};
                        SDL_RenderFillRect(ren, &px);
                    }
                }
            }
        }
        cx += 4 * layout.scale;
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
}

static void MfxDrawFpsSurface(SDL_Surface *winSurf, unsigned fps, const MfxViewport &vp)
{
    const auto layout = MfxLayoutFpsOverlay(fps, vp, winSurf->h);
    const auto &font = MfxFpsFont3x5();
    SDL_Surface *badge = SDL_CreateSurface(layout.bg.w, layout.bg.h, SDL_PIXELFORMAT_ARGB8888);
    if (!badge) return;
    SDL_SetSurfaceBlendMode(badge, SDL_BLENDMODE_BLEND);
    SDL_FillSurfaceRect(badge, nullptr, SDL_MapSurfaceRGBA(badge, 0, 0, 0, 180));
    const Uint32 yellow = SDL_MapSurfaceRGBA(badge, 255, 235, 64, 255);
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
                        SDL_FillSurfaceRect(badge, &px, yellow);
                    }
                }
            }
        }
        cx += 4 * layout.scale;
    }
    SDL_Rect dst = {layout.bg.x, layout.bg.y, layout.bg.w, layout.bg.h};
    SDL_BlitSurface(badge, nullptr, winSurf, &dst);
    SDL_DestroySurface(badge);
}

static void MfxPresentAccel(const MFXDIB *pDib, int xCur, int yCur)
{
    if (!s_pFrameTex || s_nTexW != pDib->nWidth || s_nTexH != pDib->nHeight) {
        if (s_pFrameTex) SDL_DestroyTexture(s_pFrameTex);
        s_pFrameTex = SDL_CreateTexture(s_pRen, SDL_PIXELFORMAT_ARGB8888,
                                        SDL_TEXTUREACCESS_STREAMING, pDib->nWidth, pDib->nHeight);
        if (s_pFrameTex) SDL_SetTextureScaleMode(s_pFrameTex, SDL_SCALEMODE_NEAREST);
        s_nTexW = pDib->nWidth;
        s_nTexH = pDib->nHeight;
    }
    if (!s_pFrameTex) return;
    Uint32 aArgb[256];
    for (int i = 0; i < 256; i++)
        aArgb[i] = 0xff000000u | ((Uint32)pDib->pPal[i].rgbRed << 16) |
                   ((Uint32)pDib->pPal[i].rgbGreen << 8) | pDib->pPal[i].rgbBlue;

    void *pPix;
    int nPitch;
    if (!SDL_LockTexture(s_pFrameTex, 0, &pPix, &nPitch)) {
        fprintf(stderr, "microfx: cannot lock frame texture: %s\n", SDL_GetError());
        return;
    }
    for (int y = 0; y < pDib->nHeight; y++) {
        Uint32 *pDstRow = (Uint32 *)((Uint8 *)pPix + (size_t)y * nPitch);
        const unsigned char *pSrcRow = pDib->pBits + (size_t)y * MfxDIBPitch(pDib);
        for (int x = 0; x < pDib->nWidth; x++)
            pDstRow[x] = aArgb[pSrcRow[x]];
    }
    if (s_bSoftCursor)
        MfxCompositeImageArgb(&s_softCursor, pPix, pDib->nWidth, pDib->nHeight, nPitch,
                              xCur - s_xHot, yCur - s_yHot);
    SDL_UnlockTexture(s_pFrameTex);

    int outW = 0, outH = 0, ptsW = 0, ptsH = 0;
    SDL_GetCurrentRenderOutputSize(s_pRen, &outW, &outH);
    SDL_GetWindowSize(s_pWin, &ptsW, &ptsH);
    s_fPixelsPerPoint = ptsW > 0 ? (float)outW / ptsW : 1.0f;
    const MfxViewport vp =
        MfxComputeViewport(outW, outH, pDib->nWidth, pDib->nHeight, s_scalingMode);
    s_presentViewport = vp;
    s_presentFrameW = pDib->nWidth;
    s_presentFrameH = pDib->nHeight;

    SDL_SetTextureScaleMode(s_pFrameTex,
                            MfxDisplayNeedsLinearFilter(pDib->nWidth, pDib->nHeight, vp)
                                ? SDL_SCALEMODE_LINEAR
                                : SDL_SCALEMODE_NEAREST);

    SDL_SetRenderDrawColor(s_pRen, 0, 0, 0, 255);
    SDL_RenderClear(s_pRen);
    SDL_FRect dst = {(float)vp.x, (float)vp.y, (float)vp.w, (float)vp.h};
    SDL_RenderTexture(s_pRen, s_pFrameTex, 0, &dst);

    if (s_showFps) {
        const unsigned fps = s_fpsCounter.update(SDL_GetTicks());
        MfxDrawFpsRenderer(s_pRen, fps, vp, outH);
    }

#ifdef __ANDROID__
    MfxDrawTouchOverlay(); // the multitouch Push/Pull + Attack buttons, over everything
#endif
    SDL_RenderPresent(s_pRen);
}

#ifdef __EMSCRIPTEN__
// A presented frame only reaches the canvas when the browser gets control, and the game's
// busy-wait animation loops (zone transitions, palette flashes — they present via the clock
// hook, throttled) never pass through MfxPlatDelay. Yield right after each present so
// mid-handler animation frames actually display; presents are already throttled (~8ms), so
// this adds at most one browser turn per frame.
static void MfxWasmPresentYield(void) { emscripten_sleep(0); }
#else
static void MfxWasmPresentYield(void) {}
#endif

extern "C" void MfxPlatPresent(const MFXDIB *pDib, int xCur, int yCur)
{
    if (!s_pWin) return;
    if (s_pRen && s_pFrameTex) {
        MfxPresentAccel(pDib, xCur, yCur);
        MfxWasmPresentYield();
        return;
    }

    SDL_Surface *pSrc = SDL_CreateSurfaceFrom(pDib->nWidth, pDib->nHeight, SDL_PIXELFORMAT_INDEX8,
                                              pDib->pBits, MfxDIBPitch(pDib));
    if (!pSrc) return;
    SDL_Palette *pPal = SDL_CreateSurfacePalette(pSrc);
    if (pPal) {
        SDL_Color aColors[256];
        for (int i = 0; i < 256; i++) {
            aColors[i].r = pDib->pPal[i].rgbRed;
            aColors[i].g = pDib->pPal[i].rgbGreen;
            aColors[i].b = pDib->pPal[i].rgbBlue;
            aColors[i].a = 255;
        }
        SDL_SetPaletteColors(pPal, aColors, 0, 256);
    }
    if (s_bSoftCursor) {
        SDL_Surface *colorFrame = SDL_ConvertSurface(pSrc, SDL_PIXELFORMAT_ARGB8888);
        SDL_DestroySurface(pSrc);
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
            SDL_FillSurfaceRect(pWinSurf, 0, SDL_MapSurfaceRGB(pWinSurf, 0, 0, 0));
        SDL_Rect dst = {vp.x, vp.y, vp.w, vp.h};
        if (vp.w == pSrc->w && vp.h == pSrc->h && vp.x >= 0 && vp.y >= 0)
            SDL_BlitSurface(pSrc, 0, pWinSurf, &dst);
        else
            SDL_BlitSurfaceScaled(pSrc, 0, pWinSurf, &dst, SDL_SCALEMODE_NEAREST);
        if (s_showFps) {
            const unsigned fps = s_fpsCounter.update(SDL_GetTicks());
            MfxDrawFpsSurface(pWinSurf, fps, vp);
        }
        SDL_UpdateWindowSurface(s_pWin);
    }
    SDL_DestroySurface(pSrc);
    MfxWasmPresentYield();
}

// ── cursor display ───────────────────────────────────────────────────────────────────────────
// Background-dependent XOR pixels must remain software even with YODA_HWCURSOR=1.

static SDL_Surface *MfxMakeCursorSurface(const MFXIMG *pImg, int nScale)
{
    int w = pImg->nWidth * nScale, h = pImg->nHeight * nScale;
    SDL_Surface *pSurf = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ARGB8888);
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
    s_bSoftCursor = false;
    if (nMode == MFXPLAT_CURSOR_SYSTEM) {
        SDL_SetCursor(SDL_GetDefaultCursor());
        SDL_ShowCursor();
        return;
    }
    if (nMode == MFXPLAT_CURSOR_HIDDEN || !pImg) {
        SDL_HideCursor();
        return;
    }
    bool needsBackground = false;
    if (pImg->pMask)
        for (std::size_t i = 0; i < std::size_t(pImg->nWidth) * pImg->nHeight; ++i)
            if (pImg->pMask[i] && MfxCompositeImagePixel(pImg, i, 0)) {
                needsBackground = true;
                break;
            }
    if (getenv("YODA_HWCURSOR") && !needsBackground) {
        int hit = -1;
        for (int i = 0; i < s_cursorCount; ++i)
            if (s_cursorCache[i].key == pKey && s_cursorCache[i].xHot == xHot &&
                s_cursorCache[i].yHot == yHot) {
                hit = i;
                break;
            }
        if (hit < 0 && s_cursorCount < 24) {
            auto *surface = MfxMakeCursorSurface(pImg, MfxCursorScale());
            auto *cursor = surface ? SDL_CreateColorCursor(surface, xHot * MfxCursorScale(),
                                                           yHot * MfxCursorScale())
                                   : nullptr;
            if (surface) SDL_DestroySurface(surface);
            if (cursor) {
                hit = s_cursorCount++;
                s_cursorCache[hit] = {pKey, cursor, xHot, yHot};
            } else {
                fprintf(stderr, "microfx: hardware cursor unavailable, using software: %s\n",
                        SDL_GetError());
            }
        }
        if (hit >= 0) {
            if (SDL_SetCursor(s_cursorCache[hit].cursor)) {
                SDL_ShowCursor();
                return;
            }
            fprintf(stderr, "microfx: cannot select hardware cursor, using software: %s\n",
                    SDL_GetError());
        }
    }
    s_softCursor = *pImg;
    s_bSoftCursor = true;
    s_xHot = xHot;
    s_yHot = yHot;
    SDL_HideCursor();
}

extern "C" int MfxPlatRepresent(void) { return 0; }
extern "C" int MfxPlatHasVsync(void) { return 0; }

#ifdef __EMSCRIPTEN__
// Explicit emscripten_sleep (not SDL_Delay) so the yield does not depend on the SDL port's
// internal ASYNCIFY handling: this is THE point where the browser's event loop gets control —
// CWinThread::Run and every modal GetMessageA wait end their spin here.
extern "C" void MfxPlatDelay(unsigned nMs) { emscripten_sleep(nMs); }
#else
extern "C" void MfxPlatDelay(unsigned nMs) { SDL_Delay(nMs); }
#endif
