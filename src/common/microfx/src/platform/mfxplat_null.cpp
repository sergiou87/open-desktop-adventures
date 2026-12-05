// microfx platform/ — the null video/input backend: no display, by design. MfxPlatInit
// returns 0, so CWinThread::Run returns immediately and modal GetMessage loops auto-bail
// (dialogs cancel deterministically) — the headless contract worldgen_smoke/game_walk/
// dlg_smoke rely on. Selected by cmake/PortableSDL.cmake when SDL2 is absent.

#include <mfxplat.h>
#include "mfxdisplay_helper.h"

namespace
{
int s_windowMode = MfxDisplayDefaultWindowMode();
int s_scalingMode = MFXPLAT_SCALING_ASPECT_FIT;
int s_showFps = 0;
int s_resW = 0;
int s_resH = 0;
} // namespace

extern "C" {

int MfxPlatInit(const char *, int, int, int) { return 0; } // 0 = no display by design
void MfxPlatShutdown(void) {}
int MfxPlatFitScale(int, int) { return 0; }
void MfxPlatSetFullscreen(int bOn)
{
    s_windowMode = bOn ? MFXPLAT_WINDOW_BORDERLESS : MFXPLAT_WINDOW_WINDOWED;
}
int MfxPlatGetFullscreen(void) { return s_windowMode != MFXPLAT_WINDOW_WINDOWED; }
int MfxPlatSupportsWindowMode(void) { return MfxDisplaySupportsWindowMode(); }
int MfxPlatDefaultWindowMode(void) { return MfxDisplayDefaultWindowMode(); }
int MfxPlatGetWindowMode(void) { return s_windowMode; }
void MfxPlatSetWindowMode(int nMode)
{
    if (nMode >= 0 && nMode < MFXPLAT_WINDOW_MODE_COUNT) s_windowMode = nMode;
}
const char *MfxPlatWindowModeName(int nMode) { return MfxDisplayWindowModeName(nMode); }
int MfxPlatGetResolutionCount(void) { return 0; }
int MfxPlatGetResolutionIndex(void) { return 0; }
void MfxPlatSetResolutionIndex(int) {}
void MfxPlatGetResolution(int *pnWidth, int *pnHeight)
{
    if (pnWidth) *pnWidth = s_resW;
    if (pnHeight) *pnHeight = s_resH;
}
void MfxPlatSetResolution(int nWidth, int nHeight)
{
    s_resW = nWidth > 0 ? nWidth : 0;
    s_resH = nHeight > 0 ? nHeight : 0;
}
int MfxPlatGetScalingMode(void) { return s_scalingMode; }
void MfxPlatSetScalingMode(int nMode)
{
    if (nMode >= 0 && nMode < MFXPLAT_SCALING_COUNT) s_scalingMode = nMode;
}
const char *MfxPlatScalingModeName(int nMode) { return MfxDisplayScalingModeName(nMode); }
int MfxPlatGetShowFps(void) { return s_showFps; }
void MfxPlatSetShowFps(int bEnabled) { s_showFps = bEnabled ? 1 : 0; }
int MfxPlatCanSelectFolder(void) { return 0; }
int MfxPlatShowFolderDialog(const char *, char *, int) { return MFXPLAT_FILE_DIALOG_UNAVAILABLE; }
int MfxPlatControllerGlyphStyle(void) { return MFXGLYPH_DEFAULT; }
int MfxPlatPollEvent(MFXPLATEVENT *pEv)
{
    pEv->nType = MFXPLAT_EV_NONE;
    return 0;
}
void MfxPlatPresent(const MFXDIB *, int, int) {}
int MfxPlatRepresent(void) { return 0; }
int MfxPlatHasVsync(void) { return 0; }
void MfxPlatSetCursor(int, const MFXIMG *, const void *, int, int) {}
void MfxPlatDelay(unsigned) {}
void MfxPlatMinimize(void) {}
int MfxPlatShowFileDialog(int, const char *, const char *, const char *, char *, int) { return -1; }

} // extern "C"
