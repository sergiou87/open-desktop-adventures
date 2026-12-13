// microfx app/ — the platform-NEUTRAL event pump (H4 M2, made backend-agnostic for the DS-port
// direction; docs/phase-h4-sdl.md). CWinThread::Run: backend events (mfxplat.h MFXPLATEVENT) →
// WM_* synthesis → the game's EXISTING message maps (via mfxwnd.cpp's dispatch engine); a real
// timer heartbeat (SetTimer 0x1d1d → WM_TIMER → CDeskcppView::OnTimer = the game loop); and
// per-tick presentation of the screen DC's 8bpp DIB through MfxPlatPresent.
//
// This TU contains NO platform calls except the MfxPlat* contract — all policy lives here
// (deferred presents + clock-hook flush, WM synthesis, focus/capture routing, accelerator
// translation, modal-loop GetMessage, quit/teardown order, debug oracles), so a new backend
// (microfx/src/platform/mfxplat_*.cpp) only moves pixels and events. With the null backend
// MfxPlatInit returns 0 → Run() no-ops and GetMessageA bails: the headless contract.

#include "mfxwnd.h"
#include <mfxpad.h>
#include <microfx.h>
#include <mfxplat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_bMfxPlatUp = 0;          // MfxPlatInit succeeded — presents/modal waits are live
static int g_bMfxPlatformFocused = 0; // native focus survives an application/window handoff
static DWORD g_tMfxRunStart = 0; // Run() epoch — YODA_AUTOKEY/AUTOCMD/SHOT times are run-relative

static DWORD MfxRunMs(void) { return GetTickCount() - g_tMfxRunStart; }

// mouse-button state tracked from backend events (WM_* wParam MK_ flags; Win32 semantics:
// the DOWN message already carries its button, the UP message no longer does)
static UINT g_nMouseBtns = 0;
static BYTE g_aMenuKeys[256];

// 1 while the pointer sits over the menu-bar chrome strip; combined with MfxMenuActive() (a popup
// tracking) it makes MfxApplyCursor force the OS arrow — the game's image cursor (directional/wand)
// must not bleed onto the menu bar or an open popup (real Win32 shows the arrow while a menu owns
// the pointer). Set/cleared from the pump's mouse-move routing below.
static int g_bMenuBarHover = 0;

static UINT MfxMouseFlags(void)
{
    UINT nFlags = g_nMouseBtns;
    if (g_mfxKeyState[VK_SHIFT] & 0x80) nFlags |= MK_SHIFT;
    if (g_mfxKeyState[VK_CONTROL] & 0x80) nFlags |= MK_CONTROL;
    return nFlags;
}

// Deferred presents (v81, the GOAL-0 batching fix): presenting per screen-DC write cost a full
// window present PER PRIMITIVE (~vsync each on macOS's window-surface path), so any handler
// drawing many primitives visibly stepped through its draws and stalled input. Now a screen
// write only marks the frame dirty; the pending present is flushed
//   (a) once per pump iteration (CWinThread::Run's MfxPresentFrame),
//   (b) in modal GetMessage loops (MfxIdle),
//   (c) inside mfx_clock() via MfxSetClockHook, throttled to g_nPresentMs — busy-wait
//       animation loops (ScrollZoneTransition, IACT CMD_WaitTicks, palette flashes) poll
//       clock() right after each frame's draws, so mid-handler animations still present
//       per frame with no per-primitive cost.
// YODA_PRESENT_MS tunes the clock-flush throttle; 0 restores legacy present-per-write.
static int g_nPresentMs = 8;
static int g_bPresentPending = 0;
static int g_bFrameDirty = 1;
static int g_nLastCurX = -1, g_nLastCurY = -1;
static DWORD g_tLastPresent = 0;

// Menu-bar compositing: the chrome strip (mfxmenu.cpp) is a SEPARATE small DIB, never part of
// the game's screen DC (so no game coordinate assumption in src/ ever moves). Stitched into one
// buffer here, right before presenting, by copying whole scanlines — cheap (a few KB) and only
// runs once per present (already throttled). Falls back to the bare game DIB if the menu bar
// hasn't initialized yet (defensive; MfxMenuInit always runs before the first present in Run()).
static unsigned char *g_pComposedBuf = 0;
static int g_nComposedCap = 0;

// Presentation-only fade (MfxBeginPresentFade): scales the palette handed to the backend, never
// the DIB's own color table, so game palette logic and pixels stay untouched.
static int g_nFadeFrom = 100, g_nFadeTo = 100;
static unsigned g_nFadeMs = 0;
static DWORD g_tFadeStart = 0;

static int MfxPresentFadeLevel(void)
{
    if (!g_nFadeMs) return g_nFadeTo;
    DWORD elapsed = GetTickCount() - g_tFadeStart;
    if (elapsed >= g_nFadeMs) return g_nFadeTo;
    return g_nFadeFrom + (int)((g_nFadeTo - g_nFadeFrom) * (long)elapsed / (long)g_nFadeMs);
}

extern "C" void MfxBeginPresentFade(int nFromPct, int nToPct, unsigned nMs)
{
    g_nFadeFrom = nFromPct < 0 ? 0 : (nFromPct > 100 ? 100 : nFromPct);
    g_nFadeTo = nToPct < 0 ? 0 : (nToPct > 100 ? 100 : nToPct);
    g_nFadeMs = nMs;
    g_tFadeStart = GetTickCount();
}

extern "C" int MfxPresentFadeDone(void)
{
    return !g_nFadeMs || GetTickCount() - g_tFadeStart >= g_nFadeMs;
}

// Window handoff (MfxHandOffWindow): the platform window outlives one application's Run() so
// the next application can take it over without the window closing and reopening.
static int g_bHandOffRequested = 0;
static int g_bHandOffOnExit = 0;
static int g_bWindowRetained = 0;
static unsigned g_nHandOffFadeInMs = 0;
static unsigned g_nHandOffOnExitFadeInMs = 0;

extern "C" void MfxHandOffWindow(unsigned nFadeInMs)
{
    g_bHandOffRequested = 1;
    g_nHandOffFadeInMs = nFadeInMs;
}

extern "C" void MfxHandOffWindowOnExit(unsigned nFadeInMs)
{
    g_bHandOffOnExit = 1;
    g_nHandOffOnExitFadeInMs = nFadeInMs;
}

extern "C" void MfxReleaseHandedOffWindow(void)
{
    g_bHandOffRequested = 0;
    g_bHandOffOnExit = 0;
    g_nHandOffOnExitFadeInMs = 0;
    if (!g_bWindowRetained) return;
    g_bWindowRetained = 0;
    g_bMfxPlatformFocused = 0;
    MfxPlatShutdown();
}

// debug oracle: YODA_RECORD=<prefix> writes every presented frame, as the window shows it
// (presentation fades applied), to <prefix>NNNNN.bmp at most every 40ms — scripted recordings.
static void MfxRecordPresent(const MFXDIB *pDib)
{
    const char *pszPrefix = getenv("YODA_RECORD");
    if (!pszPrefix) return;
    static int nFrames = 0;
    static DWORD tLast = 0;
    DWORD now = GetTickCount();
    if (nFrames && now - tLast < 40) return;
    tLast = now;
    char szPath[512];
    snprintf(szPath, sizeof szPath, "%s%05d.bmp", pszPrefix, nFrames++);
    MfxWriteMFXDIBToBMP(pDib, szPath);
}

static void MfxPresentDib(const MFXDIB *pDib, int xCur, int yCur)
{
    int nLevel = MfxPresentFadeLevel();
    if (nLevel >= 100) {
        MfxRecordPresent(pDib);
        MfxPlatPresent(pDib, xCur, yCur);
        return;
    }
    RGBQUAD aFaded[256];
    for (int i = 0; i < 256; i++) {
        aFaded[i].rgbRed = (BYTE)(pDib->pPal[i].rgbRed * nLevel / 100);
        aFaded[i].rgbGreen = (BYTE)(pDib->pPal[i].rgbGreen * nLevel / 100);
        aFaded[i].rgbBlue = (BYTE)(pDib->pPal[i].rgbBlue * nLevel / 100);
        aFaded[i].rgbReserved = 0;
    }
    MFXDIB faded = *pDib;
    faded.pPal = aFaded;
    MfxRecordPresent(&faded);
    MfxPlatPresent(&faded, xCur, yCur);
}

// Fills *pOut with the menu-bar-plus-game-view buffer when the menu bar is ready; returns 0 (and
// leaves *pOut untouched) if the caller should just present/dump the bare game DIB instead.
static int MfxComposeWindowDib(MFXDIB *pOut)
{
    MFXDIB dib;
    if (!MfxGetDCDib(MfxScreenDC(), &dib) || dib.nWidth <= 0) return 0;
    MFXDIB dibChrome;
    if (!MfxMenuGetChromeDib(&dibChrome) || dibChrome.nWidth != dib.nWidth) return 0;
    int nNeed = dib.nWidth * (dibChrome.nHeight + dib.nHeight);
    if (nNeed > g_nComposedCap) {
        free(g_pComposedBuf);
        g_pComposedBuf = (unsigned char *)malloc((size_t)nNeed);
        g_nComposedCap = g_pComposedBuf ? nNeed : 0;
    }
    if (!g_pComposedBuf) return 0;
    for (int row = 0; row < dibChrome.nHeight; ++row)
        memcpy(g_pComposedBuf + row * dib.nWidth, dibChrome.pBits + row * MfxDIBPitch(&dibChrome),
               dib.nWidth);
    for (int row = 0; row < dib.nHeight; ++row)
        memcpy(g_pComposedBuf + (row + dibChrome.nHeight) * dib.nWidth,
               dib.pBits + row * MfxDIBPitch(&dib), dib.nWidth);
    pOut->nWidth = dib.nWidth;
    pOut->nHeight = dibChrome.nHeight + dib.nHeight;
    pOut->pBits = g_pComposedBuf;
    pOut->pPal = dib.pPal;
    pOut->nPitch = dib.nWidth;
    return 1;
}

static MFXPRESENTOVERLAY g_pfnPresentOverlay = 0;
static unsigned char *g_pOverlayBuf = 0;
static size_t g_nOverlayCap = 0;

static void MfxPresentFrame(void)
{
    if (!g_bMfxPlatUp) return;
    if (g_mfxCursorPos.x != g_nLastCurX || g_mfxCursorPos.y != g_nLastCurY) g_bFrameDirty = 1;
    if (!g_bFrameDirty && !g_bPresentPending && MfxPresentFadeDone() && !getenv("YODA_RECORD") &&
        MfxPlatRepresent()) {
        g_tLastPresent = GetTickCount();
        return;
    }
    MFXDIB dib;
    if (!MfxGetDCDib(MfxScreenDC(), &dib)) return;
    g_bPresentPending = 0; // every present clears the deferred-flush state
    g_bFrameDirty = 0;
    g_nLastCurX = g_mfxCursorPos.x;
    g_nLastCurY = g_mfxCursorPos.y;
    g_tLastPresent = GetTickCount();

    MFXDIB dibComposed;
    int nChromeH = 0;
    const int bComposed = MfxComposeWindowDib(&dibComposed);
    if (bComposed) {
        nChromeH = dibComposed.nHeight - dib.nHeight;
        dib = dibComposed;
    }
    if (g_pfnPresentOverlay) {
#ifdef __PSP__
        MfxPspSetOverlayInPlayfield(0);
#endif
        if (bComposed) {
            // g_pComposedBuf is already a fresh private copy; draw overlay directly into it.
            g_pfnPresentOverlay(&dib, nChromeH);
        } else {
            // Overlays draw on a private copy; the game's screen DC never sees them.
            const int nPitch = MfxDIBPitch(&dib);
            const size_t nNeed = (size_t)nPitch * dib.nHeight;
            if (nNeed > g_nOverlayCap) {
                free(g_pOverlayBuf);
                g_pOverlayBuf = (unsigned char *)malloc(nNeed);
                g_nOverlayCap = g_pOverlayBuf ? nNeed : 0;
            }
            if (g_pOverlayBuf) {
                memcpy(g_pOverlayBuf, dib.pBits, nNeed);
                dib.pBits = g_pOverlayBuf;
                dib.nPitch = nPitch;
                g_pfnPresentOverlay(&dib, nChromeH);
            }
        }
    }
    MfxPresentDib(&dib, g_mfxCursorPos.x, g_mfxCursorPos.y + nChromeH);
}

void MfxSetPresentOverlay(MFXPRESENTOVERLAY pfnOverlay)
{
    g_pfnPresentOverlay = pfnOverlay;
    g_bFrameDirty = 1;
}

// present-on-screen-write hook target (MfxSetScreenWriteHook): fired by gdi for every write
// to the screen DC. Marks the frame dirty instead of presenting; single-handler animations
// reach the window through the clock-hook flush below — the pump loop's own MfxPresentFrame
// never runs mid-handler.
static void MfxPresentOnScreenWrite(void)
{
    if (!g_bMfxPlatUp) return;
    g_bFrameDirty = 1;
    if (g_nPresentMs <= 0) {
        MfxPresentFrame();
        return;
    } // legacy per-write
    g_bPresentPending = 1;
}

// clock-hook target (MfxSetClockHook): the game's busy-wait loops poll clock() between
// animation frames — flush the deferred present there, throttled, so a frame's completed
// draws show while the handler is still running.
static void MfxFlushPendingPresent(void)
{
    if ((!g_bPresentPending && MfxPresentFadeDone()) || !g_bMfxPlatUp) return;
    if (GetTickCount() - g_tLastPresent < (DWORD)g_nPresentMs) return;
    MfxPresentFrame();
}

// ── cursor DECISION (M4): the game's SetCursor state → a MfxPlatSetCursor mode ──────────────
// The game drives cursor choice via WM_SETCURSOR → CDeskcppView::OnSetCursor → ::SetCursor
// (11 directional/interaction .res cursors + IDC_ARROW + hide-in-keyboard-mode/drag NULL).
// Win32 fidelity rules (all neutral): before the game's first SetCursor the class arrow shows
// (SYSTEM); SetCursor(NULL) hides; IDC_ARROW/system cursors keep the platform arrow. HOW a
// cursor is displayed (software composite vs hardware) is the backend's business.
static HCURSOR g_hLastAppliedCursor = (HCURSOR)(ULONG_PTR)-1;
static int g_bLastMenuArrow = -1;
static int g_bLastCursorEverSet = -1;
static int g_bLastConsoleHide = -1;
static void MfxApplyCursor(void)
{
    const int bConsoleHide = oda::console_ui() ? 1 : 0;
    // The menu bar / an open popup owns the pointer → show the OS arrow, never the game's image
    // cursor (which the game keeps set while its own logic is idle). Folded into the change-cache
    // key so a hover on/off the bar re-applies even when g_mfxCursor itself hasn't changed.
    int bMenuArrow = g_bMenuBarHover || MfxMenuActive() || g_mfxModalDepth > 0;
    if (g_mfxCursor == g_hLastAppliedCursor && bMenuArrow == g_bLastMenuArrow &&
        g_mfxCursorEverSet == g_bLastCursorEverSet && bConsoleHide == g_bLastConsoleHide)
        return;
    g_hLastAppliedCursor = g_mfxCursor;
    g_bLastMenuArrow = bMenuArrow;
    g_bLastCursorEverSet = g_mfxCursorEverSet;
    g_bLastConsoleHide = bConsoleHide;
    g_bFrameDirty = 1;

    if (bConsoleHide) { // console UI never displays a mouse cursor on any platform
        MfxPlatSetCursor(MFXPLAT_CURSOR_HIDDEN, 0, 0, 0, 0);
        return;
    }
    if (bMenuArrow) { // menu owns the pointer: OS arrow
        MfxPlatSetCursor(MFXPLAT_CURSOR_SYSTEM, 0, 0, 0, 0);
        return;
    }
    if (!g_mfxCursorEverSet) { // boot: class arrow (the OS one)
        MfxPlatSetCursor(MFXPLAT_CURSOR_SYSTEM, 0, 0, 0, 0);
        return;
    }
    if (!g_mfxCursor) { // SetCursor(NULL) = hidden (faithful)
        MfxPlatSetCursor(MFXPLAT_CURSOR_HIDDEN, 0, 0, 0, 0);
        return;
    }
    MFXIMG img;
    if (!MfxGetImage(g_mfxCursor, &img) || img.nSysCursor) {
        MfxPlatSetCursor(MFXPLAT_CURSOR_SYSTEM, 0, 0, 0, 0); // IDC_ARROW/WAIT: OS arrow
        return;
    }
    MfxPlatSetCursor(MFXPLAT_CURSOR_IMAGE, &img, (const void *)g_mfxCursor, img.xHot, img.yHot);
}

// ── the shared event core (M4): backend events → MSGs in the posted queue ───────────────────
// Both CWinThread::Run AND the game's own modal loops (TextDialog::Run via GetMessageA)
// retrieve messages from ONE queue, Win32-style. Direct-send stays for window housekeeping
// (activation, SC_CLOSE); input becomes queued MSGs so modal loops can filter/dispatch them.
static int g_nMfxQuitRequests = 0;

static void MfxQueueInput(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PostMessageA(hWnd, message, wParam, lParam); // stamps time + pt (screen == client)
}

void MfxRefreshPointer()
{
    if (!g_bMfxPlatUp || !MfxRootWnd() || g_bMenuBarHover || MfxMenuActive()) return;
    auto *frame = static_cast<CFrameWnd *>(MfxRootWnd()->pWnd);
    auto *view = frame->GetActiveView();
    HWND target = g_mfxCapture ? g_mfxCapture : MfxWndFromPoint(g_mfxCursorPos);
    if (!target && view && MfxIsWnd(view->m_hWnd) && ::PtInRect(&view->m_hWnd->rc, g_mfxCursorPos))
        target = view->m_hWnd;
    if (target)
        MfxQueueInput(target, WM_MOUSEMOVE, MfxMouseFlags(),
                      MAKELPARAM(g_mfxCursorPos.x, g_mfxCursorPos.y));
}

int MfxPumpPlatformEvent()
{
    // Capture, focus and cursor state must reflect handlers from the previous event.
    CFrameWnd *pFrame = MfxRootWnd() ? (CFrameWnd *)MfxRootWnd()->pWnd : 0;
    CView *pView = pFrame ? pFrame->GetActiveView() : 0;
    HWND hFrame = pFrame ? pFrame->m_hWnd : 0;
    HWND hView = pView ? pView->m_hWnd : 0;
    HWND hFocus = g_mfxFocus ? g_mfxFocus : hView;

    MFXPLATEVENT ev;
    if (g_mfxQuit) return 0;
    // Drain translated edges first, but process physical releases before generating repeats.
    // A slow paint must not turn a completed tap into another navigation/movement step.
    if (!MfxPadNext(&ev, false)) {
        if (MfxPlatPollEvent(&ev)) {
            if (ev.nType == MFXPLAT_EV_KEYDOWN || ev.nType == MFXPLAT_EV_KEYUP) {
#if !MFX_FIXED_CONTROLLER_GLYPHS
                if (ev.nType == MFXPLAT_EV_KEYDOWN && !ev.x)
                    MfxSetInputGlyphStyle(MFXGLYPH_KEYBOARD);
#endif
                if (!ev.nVk) return 1; // unmapped physical key still selects keyboard hints
                if (MfxPadKeyboard(ev.nVk, ev.nType == MFXPLAT_EV_KEYDOWN)) return 1;
            }
            if (ev.nType == MFXPLAT_EV_PADDOWN || ev.nType == MFXPLAT_EV_PADUP ||
                ev.nType == MFXPLAT_EV_PADAXIS) {
                MfxPadInput(&ev);
                if (!MfxPadNext(&ev, false)) return 1;
            }
        } else if (!MfxPadNext(&ev)) {
            return 0;
        }
    }
    // menu bar (mfxmenu.cpp): its chrome strip is composited ABOVE the game's screen DC
    // (MfxPresentFrame), so backend mouse coords arrive in WHOLE-WINDOW space here — events
    // landing in the top MFX_MENUBAR_H rows belong to the bar/popup subsystem, never the
    // game (real Win32 doesn't deliver client WM_MOUSEMOVE for menu-bar hits either); every
    // other mouse event gets ev.y shifted back into game-DC space, unmodified from here on.
    if (ev.nType == MFXPLAT_EV_MOUSEMOVE || ev.nType == MFXPLAT_EV_LDOWN ||
        ev.nType == MFXPLAT_EV_LUP || ev.nType == MFXPLAT_EV_RDOWN || ev.nType == MFXPLAT_EV_RUP) {
        // A drag that began in the game area (a button is down and no menu popup is up) owns
        // the pointer the Win32 way — a captured window receives every move and the final
        // button-up regardless of position. So its events must reach the game even when the
        // pointer wanders up into, or the release lands in, the menu-bar band. Divert to the
        // bar ONLY when no such drag is in flight; otherwise a vertical drag up into the strip
        // strands the button down forever — the up matches neither sub-case below and is eaten
        // by chrome routing.
        int bGameDrag = (g_nMouseBtns & (MK_LBUTTON | MK_RBUTTON)) && !MfxMenuActive();
        if (ev.y < MFX_MENUBAR_H && !bGameDrag) {
            if (ev.nType == MFXPLAT_EV_MOUSEMOVE) {
                g_bMenuBarHover = 1; // over the bar → MfxApplyCursor shows the OS arrow
                if (!g_mfxModalDepth) {
                    MfxMenuHandleMouse(WM_MOUSEMOVE, ev.x, ev.y);
                    g_bFrameDirty = 1;
                }
            } else if (ev.nType == MFXPLAT_EV_LDOWN && !g_mfxModalDepth) {
                MfxMenuHandleMouse(WM_LBUTTONDOWN, ev.x, ev.y);
                g_bFrameDirty = 1;
            }
            return 1;
        }
        if (ev.nType == MFXPLAT_EV_LDOWN || ev.nType == MFXPLAT_EV_RDOWN) {
            MfxMenuHandleMouse(ev.nType == MFXPLAT_EV_LDOWN ? WM_LBUTTONDOWN : WM_RBUTTONDOWN, ev.x,
                               ev.y);
            g_bFrameDirty = 1;
        }
        if (ev.nType == MFXPLAT_EV_MOUSEMOVE) g_bMenuBarHover = 0; // back in the game area
        ev.y -= MFX_MENUBAR_H;
    }
    switch (ev.nType) {
    case MFXPLAT_EV_QUIT:
        // window close → WM_SYSCOMMAND SC_CLOSE: the game intercepts and runs its
        // exit confirmation (auto-Yes headless). Second request = hard quit.
        if (++g_nMfxQuitRequests >= 2)
            g_mfxQuit = 1;
        else
            MfxSendMsg(hFrame, WM_SYSCOMMAND, SC_CLOSE, 0);
        break;
    case MFXPLAT_EV_EXPOSED:
        MfxSetDirty();
        g_bFrameDirty = 1;
        break;
    case MFXPLAT_EV_FOCUS:
        g_bMfxPlatformFocused = 1;
        MfxSendMsg(hFrame, WM_ACTIVATE, MAKELONG(WA_ACTIVE, 0), 0);
        break;
    case MFXPLAT_EV_UNFOCUS:
        g_bMfxPlatformFocused = 0;
        MfxMenuEscape();
        memset(g_aMenuKeys, 0, sizeof g_aMenuKeys);
        g_mfxKeyState[VK_MENU] = 0;
        MfxSendMsg(g_mfxFocus, WM_KILLFOCUS, 0, 0);
        // A drag that leaves the window and releases outside never delivers its button-up
        // (most visible under wasm: the browser stops sending events past the canvas edge),
        // so the game would stay stuck in its walk/inventory-drag capture. Synthesize the
        // release for any button still down before deactivating, at the last known position.
        if (g_nMouseBtns & (MK_LBUTTON | MK_RBUTTON)) {
            HWND hTarget = g_mfxCapture ? g_mfxCapture : MfxWndFromPoint(g_mfxCursorPos);
            if (!hTarget) hTarget = hView;
            LPARAM lPos = MAKELPARAM(g_mfxCursorPos.x, g_mfxCursorPos.y);
            if (g_nMouseBtns & MK_LBUTTON) {
                g_nMouseBtns &= ~(UINT)MK_LBUTTON;
                MfxQueueInput(hTarget, WM_LBUTTONUP, MfxMouseFlags(), lPos);
            }
            if (g_nMouseBtns & MK_RBUTTON)
                g_nMouseBtns &= ~(UINT)MK_RBUTTON; // no WM_RBUTTONUP handler; just clear state
        }
        MfxSendMsg(hFrame, WM_ACTIVATE, MAKELONG(WA_INACTIVE, 0), 0);
        break;
    case MFXPLAT_EV_KEYDOWN:
        if (ev.nVk == VK_F10 && g_aMenuKeys[VK_F10]) break;
        g_mfxKeyState[ev.nVk & 0xff] |= 0x80;
        if (MfxMenuKey(WM_KEYDOWN, ev.nVk)) {
            g_aMenuKeys[ev.nVk & 0xff] = 1;
            g_bFrameDirty = 1;
            break;
        }
        MfxQueueInput(hFocus, WM_KEYDOWN, (WPARAM)ev.nVk, 1);
        // Ctrl+D → the F8 debug-info dialog. The game opens it on Ctrl+F8
        // (CDeskcppView::OnKeyDown's VK_F8 case, gated on GetAsyncKeyState(VK_CONTROL)),
        // but macOS reserves the Ctrl+F8 CHORD as a system shortcut ("move focus to status
        // menus") and eats it before SDL sees it (user-confirmed 2026-07-11: plain F8 DOES
        // reach the app — only the Ctrl+F8 combo is grabbed). Ctrl+D ('D' for debug —
        // unused by the game, not a macOS shortcut) is a Mac-safe alias: real Ctrl is held,
        // so injecting a synthetic VK_F8 WM_KEYDOWN makes the game's own handler run
        // unchanged with no key-state faking. Harmless on Windows (Ctrl+F8 still native).
        if ((ev.nVk == 'D') && (g_mfxKeyState[VK_CONTROL] & 0x80))
            MfxQueueInput(hFocus, WM_KEYDOWN, (WPARAM)VK_F8, 1);
        break;
    case MFXPLAT_EV_KEYUP:
        g_mfxKeyState[ev.nVk & 0xff] &= (BYTE)~0x80;
        if (MfxMenuKey(WM_KEYUP, ev.nVk)) g_bFrameDirty = 1;
        if (g_aMenuKeys[ev.nVk & 0xff]) {
            g_aMenuKeys[ev.nVk & 0xff] = 0;
            g_bFrameDirty = 1;
            break;
        }
        MfxQueueInput(hFocus, WM_KEYUP, (WPARAM)ev.nVk, 1);
        break;
    case MFXPLAT_EV_CHAR:
        if (MfxMenuKey(WM_CHAR, ev.nChar))
            g_bFrameDirty = 1;
        else
            MfxQueueInput(hFocus, WM_CHAR, (WPARAM)ev.nChar, 1);
        break;
    case MFXPLAT_EV_WHEEL:
        MfxQueueInput(hFocus, WM_MOUSEWHEEL, MAKELONG(MfxMouseFlags(), ev.y),
                      MAKELPARAM(g_mfxCursorPos.x, g_mfxCursorPos.y));
        break;
    case MFXPLAT_EV_MOUSEMOVE: {
        g_mfxCursorPos.x = ev.x;
        g_mfxCursorPos.y = ev.y;
        // Win32 sends WM_SETCURSOR ahead of the move — CDeskcppView::OnSetCursor picks the
        // directional/interaction cursor (SetCursor → g_mfxCursor). Only do this while the game
        // actually owns the pointer: during a modal dialog or an open menu the game must NOT
        // process WM_SETCURSOR — it would re-show its image cursor and, worse, repaint the game
        // area right over the dialog (the game doesn't tick during a modal, so this synchronous
        // send is the only thing that would). MfxApplyCursor shows the OS arrow in those
        // states. Windows also omits WM_SETCURSOR while the mouse is captured: the capture
        // owner receives movement, but keeps its cursor until capture ends.
        if (!g_mfxCapture && g_mfxModalDepth == 0 && !MfxMenuActive())
            MfxSendMsg(hView, WM_SETCURSOR, (WPARAM)hView, MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        HWND hTarget = g_mfxCapture ? g_mfxCapture : MfxWndFromPoint(g_mfxCursorPos);
        MfxQueueInput(hTarget ? hTarget : hView, WM_MOUSEMOVE, MfxMouseFlags(),
                      MAKELPARAM(ev.x, ev.y));
        break;
    }
    case MFXPLAT_EV_LDOWN:
    case MFXPLAT_EV_LUP:
    case MFXPLAT_EV_RDOWN:
    case MFXPLAT_EV_RUP: {
        g_mfxCursorPos.x = ev.x;
        g_mfxCursorPos.y = ev.y;
        // update button state FIRST: Win32 down-messages carry their own MK_ bit,
        // up-messages already exclude it
        if (ev.nType == MFXPLAT_EV_LDOWN)
            g_nMouseBtns |= MK_LBUTTON;
        else if (ev.nType == MFXPLAT_EV_LUP)
            g_nMouseBtns &= ~(UINT)MK_LBUTTON;
        else if (ev.nType == MFXPLAT_EV_RDOWN)
            g_nMouseBtns |= MK_RBUTTON;
        else
            g_nMouseBtns &= ~(UINT)MK_RBUTTON;
        UINT nMsg = 0;
        if (ev.nType == MFXPLAT_EV_LDOWN)
            nMsg = WM_LBUTTONDOWN;
        else if (ev.nType == MFXPLAT_EV_LUP)
            nMsg = WM_LBUTTONUP;
        else if (ev.nType == MFXPLAT_EV_RDOWN)
            nMsg = WM_RBUTTONDOWN;
        if (nMsg) {
            HWND hTarget = g_mfxCapture ? g_mfxCapture : MfxWndFromPoint(g_mfxCursorPos);
            MfxQueueInput(hTarget ? hTarget : hView, nMsg, MfxMouseFlags(), MAKELPARAM(ev.x, ev.y));
        }
        break;
    }
    }
    return 1;
}

// idle housekeeping shared by Run and modal GetMessage waits
static void MfxIdle(void)
{
    MfxPaintIfDirty();
    MfxApplyCursor();
    MfxPresentFrame();
}

// ── the Win32 message API, real (M4) — modal loops in game code work unmodified ─────────────
// debug oracles (AUTOMOD/AUTOKEY/AUTOCMD/AUTOCLICK/SHOT) — see the implementation after Run().
// Declared here so the modal GetMessageA wait can pump them too (v86): a blocking modal loop
// (CDialog/CFileDialog/AfxMessageBox/the game's intro) owns the thread for most of a live run,
// so oracles that only ran in CWinThread::Run could never drive (or answer) a dialog — the v86
// "headless dialog-trigger oracles fail" limitation. Per-phase statics make double-pumping safe.
static void MfxDebugOracles(void);
static void MfxEndPumpSession(void);

BOOL WaitMessage(void)
{
    if (!g_bMfxPlatUp) return FALSE;
    for (;;) {
        if (g_mfxQuit) return FALSE;
        MSG message;
        if (PeekMessageA(&message, nullptr, 0, 0, PM_NOREMOVE)) return TRUE;
        if (MfxPumpPlatformEvent()) continue;
        if (MfxNextDueTimer(&message)) {
            return PostMessageA(message.hwnd, message.message, message.wParam, message.lParam);
        }
        MfxPlatDelay(5);
    }
}

BOOL GetMessageA(LPMSG pMsg, HWND, UINT, UINT)
{
    // headless (null backend / before Run): no user input can ever arrive, so a modal wait
    // would hang forever; bail like the old stub → dialogs auto-dismiss deterministically
    if (!g_bMfxPlatUp) return 0;
    for (;;) {
        if (g_mfxQuit) return 0; // WM_QUIT → caller's <1 bail path
        if (MfxGetPostedMsg(pMsg)) return TRUE;
        if (MfxPumpPlatformEvent()) continue;
        MfxDebugOracles();
        if (MfxGetPostedMsg(pMsg)) return TRUE;
        if (MfxNextDueTimer(pMsg)) return TRUE;
        MfxIdle();
        if (!MfxPlatHasVsync()) MfxPlatDelay(5);
    }
}

BOOL TranslateMessage(const MSG *) { return FALSE; } // WM_CHAR comes pre-made (EV_CHAR)

LRESULT DispatchMessageA(const MSG *pMsg)
{
    if (!pMsg) return 0;
    return MfxSendMsg(pMsg->hwnd, pMsg->message, pMsg->wParam, pMsg->lParam);
}

// 1 once MfxPlatInit has succeeded — modal GetMessageA waits can complete. Lets the message-box
// backend (mfxdlg.cpp MfxShowMessageBox) decide up-front between the in-window modal and the
// headless auto-answer fallback (an auto-CANCEL from a dead GetMessageA would be the WRONG
// fallback: the M-era stubs answer IDOK/IDYES, and the smoke harnesses depend on that).
int MfxPumpIsUp(void) { return g_bMfxPlatUp; }

// ── keyboard accelerators (M5): the game's real ACCEL table (RT_ACCELERATOR id 2) maps Ctrl+
// chords to menu commands — Ctrl+A About, Ctrl+C/G/W the option sliders, etc. Translate a
// modifier-chord WM_KEYDOWN into a WM_COMMAND to the frame (Win32 TranslateAccelerator), so
// every menu command is reachable without an OS menu bar. Only in CWinThread::Run — NOT in
// modal GetMessage loops (a modal dialog doesn't translate the frame's accelerators).
extern "C" const unsigned char *MfxFindResourceData(unsigned nType, unsigned nId, unsigned *pnSize);

static const unsigned char *g_pAccel = 0;
static unsigned g_nAccelSize = 0;
static int g_bAccelLoaded = 0;

static int MfxTranslateAccel(const MSG *pMsg, HWND hFrame)
{
    if (pMsg->message != WM_KEYDOWN || !hFrame) return 0;
    if (!g_bAccelLoaded) {
        g_pAccel = MfxFindResourceData(9 /*RT_ACCELERATOR*/, 2, &g_nAccelSize);
        g_bAccelLoaded = 1;
    }
    const unsigned char *pAccel = g_pAccel;
    unsigned nAccelSize = g_nAccelSize;
    if (!pAccel) return 0;
    int vk = (int)pMsg->wParam;
    int bCtrl = (g_mfxKeyState[VK_CONTROL] & 0x80) != 0;
    const bool alt = (g_mfxKeyState[VK_MENU] & 0x80) != 0;
    const bool shift = (g_mfxKeyState[VK_SHIFT] & 0x80) != 0;
    for (unsigned off = 0; off + 8 <= nAccelSize; off += 8) {
        WORD fFlags, key, cmd;
        memcpy(&fFlags, pAccel + off, 2);
        memcpy(&key, pAccel + off + 2, 2);
        memcpy(&cmd, pAccel + off + 4, 2);
        int bWantCtrl = (fFlags & 0x08) != 0; // FCONTROL
        if ((fFlags & 0x01) && key == vk && bWantCtrl == bCtrl && bool(fFlags & 0x10) == alt &&
            bool(fFlags & 0x04) == shift) {
            PostMessageA(hFrame, WM_COMMAND, MAKELONG(cmd, 0), 0);
            return 1;
        }
        if (fFlags & 0x80) break; // last entry
    }
    return 0;
}

static int MfxChooseWindowScale(int nW, int nH)
{
    int nScale = 2;
    // The console layout fills as much of the display as whole-pixel scaling allows.
    if (oda::console_ui())
        if (int nFit = MfxPlatFitScale(nW, nH)) nScale = nFit > 8 ? 8 : nFit;
    if (const char *psz = getenv("YODA_SCALE")) {
        nScale = atoi(psz);
        if (nScale < 1) nScale = 1;
        if (nScale > 8) nScale = 8;
    }
    return nScale;
}

static CString MfxWindowTitle()
{
    CWinApp *pApp = AfxGetApp();
    CString strTitle;
    if (pApp && pApp->m_pszAppName)
        strTitle = pApp->m_pszAppName;
    else
        strTitle.LoadString(0xE000);
    return strTitle;
}

void MfxApplyUiModeResize()
{
    if (!g_bMfxPlatUp) return;
    HWND hRoot = MfxRootWnd();
    if (!hRoot) return;
    int nW = hRoot->rc.right - hRoot->rc.left;
    int nH = hRoot->rc.bottom - hRoot->rc.top;
    if (nW <= 0 || nH <= 0) return;

    const int nTotalH = nH + MFX_MENUBAR_H;
    const int nScale = MfxChooseWindowScale(nW, nTotalH);
    const CString strTitle = MfxWindowTitle();
    const char *pszTitle = !strTitle.IsEmpty() ? (const char *)strTitle : "microfx";
    MfxPlatInit(pszTitle, nW, nTotalH, nScale);
    g_bMenuBarHover = 0;
    g_bFrameDirty = 1;
    MfxApplyCursor();
}

int CWinThread::Run()
{
    HWND hRoot = MfxRootWnd();
    if (!hRoot) return 0; // no main window (headless bootstrap) — nothing to run
    int nW = hRoot->rc.right - hRoot->rc.left;
    int nH = hRoot->rc.bottom - hRoot->rc.top;
    if (nW <= 0 || nH <= 0) {
        nW = 640;
        nH = 480;
    }

    int nScale = MfxChooseWindowScale(nW, nH + MFX_MENUBAR_H);

    if (const char *pszPms = getenv("YODA_PRESENT_MS"))
        g_nPresentMs = atoi(pszPms); // clock-flush throttle; 0 = legacy per-write
    else
        g_nPresentMs = 8;

    CWinApp *pApp = AfxGetApp();
    // window/tab title = app name, else the AFX_IDS_APP_TITLE string (0xE000 — "Yoda Stories" /
    // "Desktop Adventures"), else the library name — the same fallback chain as the
    // AfxMessageBox caption (mfxcore.cpp). Visible as the browser TAB title under wasm.
    CString strTitle = MfxWindowTitle();
    const char *pszTitle = !strTitle.IsEmpty() ? (const char *)strTitle : "microfx";
    // the window is MFX_MENUBAR_H rows taller than the game's screen DC — the menu bar chrome
    // is composited above it at present time (MfxPresentFrame), never inside it (mfxmenu.cpp).
    const int bWindowRetained = g_bWindowRetained;
    int nUp = MfxPlatInit(pszTitle, nW, nH + MFX_MENUBAR_H, nScale);
    g_bWindowRetained = 0;
    if (nUp < 0) return 1;  // backend error (it logged the cause)
    if (nUp == 0) return 0; // null backend: headless no-op, the M0 contract
    g_bMfxPlatUp = 1;
    g_bFrameDirty = 1;
    if (oda::console_ui()) MfxApplyCursor();
    if (!getenv("YODA_PRESENT_MS") && MfxPlatHasVsync()) g_nPresentMs = 16;
    const unsigned nStartupFadeMs = g_nHandOffFadeInMs;
    g_nHandOffFadeInMs = 0;
    g_tMfxRunStart = GetTickCount();
    MfxPadReset();
    MfxSetScreenWriteHook(MfxScreenDC(), MfxPresentOnScreenWrite);
    MfxSetClockHook(MfxFlushPendingPresent);
    MfxMenuInit();

    // The screen DIB is born with the Win95 static colors (MfxCreateScreenDib), so the boot
    // phase renders chrome gray until the game realizes its palette. Run() must not reseed it:
    // Indy paints (and realizes its palette) synchronously before Run() starts.

    // Reusing an already-focused native window produces no new focus-gained event. Activate
    // its new logical frame/view too; queued native focus changes below still take precedence.
    if (bWindowRetained && g_bMfxPlatformFocused)
        MfxSendMsg(hRoot, WM_ACTIVATE, MAKELONG(WA_ACTIVE, 0), 0);

    // Let the native window settle and paint the complete startup image before an overdue
    // timer can erase it. Loading still runs normally inside InitInstance/OnDraw. Only timer
    // and queued-input dispatch wait for this first frame and the presentation-only fade.
    while (MfxPumpPlatformEvent()) {
    }
    MfxPaintIfDirty();
    // OnDraw can finish loading after drawing the splash, leaving temporary loading controls
    // on the shared screen DC. Repaint the loaded state before revealing or animating it.
    MfxSetDirty();
    MfxPaintIfDirty();
    if (nStartupFadeMs) MfxBeginPresentFade(0, 100, nStartupFadeMs);
    for (;;) {
        MfxApplyCursor();
        MfxPresentFrame();
        if (g_mfxQuit || MfxPresentFadeDone()) break;
        if (!MfxPlatHasVsync()) MfxPlatDelay(5);
        while (MfxPumpPlatformEvent()) {
            g_bFrameDirty = 1;
        }
        MfxPaintIfDirty();
    }
    MfxRearmTimers();

    while (!g_mfxQuit) {
        CView *pViewNow = MfxRootWnd() ? ((CFrameWnd *)MfxRootWnd()->pWnd)->GetActiveView() : 0;
        HWND hView = pViewNow ? pViewNow->m_hWnd : 0;

        MSG msg;
        while (!g_mfxQuit) {
            if (!MfxGetPostedMsg(&msg)) {
                if (MfxPumpPlatformEvent()) continue;
                break;
            }
            HWND hFrameNow = MfxRootWnd() ? MfxRootWnd()->pWnd->m_hWnd : 0;
            if (MfxTranslateAccel(&msg, hFrameNow)) continue; // Ctrl-chord → WM_COMMAND
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        if (g_mfxQuit) break;
        MfxPumpTimers();   // WM_TIMER 0x1d1d → OnTimer → the game tick
        MfxPaintIfDirty(); // WM_PAINT → CView::OnPaint → OnDraw
        MfxApplyCursor();  // SetCursor state → backend cursor
        MfxPresentFrame(); // screen DIB → the platform window

        MfxDebugOracles(); // AUTOMOD/AUTOKEY/AUTOCMD/AUTOCLICK/SHOT (v86:
                           // shared with the modal GetMessageA wait)
        if (!MfxPlatHasVsync()) MfxPlatDelay(5);
    }

    MfxSetClockHook(0);
    MfxSetScreenWriteHook(0, 0);
    g_bMfxPlatUp = 0;

    // real window teardown (M4e): the polite-exit path previously never ran the view dtor,
    // so ~CDeskcppView's WaveMixCloseSession was unreached (audio reclaimed by the OS).
    // MFC shape: destroy the view window (WM_DESTROY kills the game timer + scrollbar),
    // delete the view (dtor closes the sound session), then the frame.
    if (MfxRootWnd()) {
        CFrameWnd *pFrame = (CFrameWnd *)MfxRootWnd()->pWnd;
        CView *pView = pFrame ? pFrame->GetActiveView() : 0;
        if (pView) {
            pView->DestroyWindow();
            delete pView;
        }
        if (pFrame) {
            pFrame->DestroyWindow();
            delete pFrame;
            if (pApp) pApp->m_pMainWnd = nullptr;
        }
    }

    const int nQuitCode = g_mfxQuitCode;
    MfxEndPumpSession();
    const int bHandOff = g_bHandOffRequested || g_bHandOffOnExit;
    const unsigned nExitFadeMs =
        g_bHandOffRequested ? g_nHandOffFadeInMs : g_nHandOffOnExitFadeInMs;
    g_bHandOffRequested = 0;
    g_bHandOffOnExit = 0;
    g_nHandOffOnExitFadeInMs = 0;
    if (bHandOff) {
        g_bWindowRetained = 1;
        g_nHandOffFadeInMs = nExitFadeMs;
        // The soft cursor aliases this application's resources, which are about to go away.
        MfxPlatSetCursor(oda::console_ui() ? MFXPLAT_CURSOR_HIDDEN : MFXPLAT_CURSOR_SYSTEM, 0, 0, 0,
                         0);
        return nQuitCode;
    }
    g_bMfxPlatformFocused = 0;
    MfxPlatShutdown();
    return nQuitCode;
}

// Forget everything one application taught the pump, menu bar and window layer, so the next
// application in this process starts exactly like a fresh launch (including the CRT seed).
static void MfxEndPumpSession(void)
{
#ifdef __PSP__
    MfxPspDisablePlayLayer();
#endif
    MfxMenuShutdown();
    MfxResetWindowSession();
    MfxPadSetHandler(0);
    MfxConsoleMenuReset();
    g_pfnPresentOverlay = 0;
    g_nMouseBtns = 0;
    memset(g_aMenuKeys, 0, sizeof g_aMenuKeys);
    g_bMenuBarHover = 0;
    g_nMfxQuitRequests = 0;
    g_bPresentPending = 0;
    g_bFrameDirty = 1;
    g_nLastCurX = -1;
    g_nLastCurY = -1;
    g_hLastAppliedCursor = (HCURSOR)(ULONG_PTR)-1;
    g_bLastMenuArrow = -1;
    g_bLastCursorEverSet = -1;
    g_bLastConsoleHide = -1;
    g_pAccel = 0;
    g_nAccelSize = 0;
    g_bAccelLoaded = 0;
    if (!g_bHandOffRequested && !g_bHandOffOnExit) MfxBeginPresentFade(100, 100, 0);
    mfx_srand(1);
}

// the debug-oracle pump shared by CWinThread::Run and the modal GetMessageA wait (v86 — a
// blocking modal loop owns the thread for most of a live run; oracles that only ran in Run
// could never drive a dialog). All state is per-phase static, so double-pumping is harmless.
static void MfxDebugOracles(void)
{
    CView *pViewNow = MfxRootWnd() ? ((CFrameWnd *)MfxRootWnd()->pWnd)->GetActiveView() : 0;
    HWND hView = pViewNow ? pViewNow->m_hWnd : 0;
    HWND hFrameNow = MfxRootWnd() ? MfxRootWnd()->pWnd->m_hWnd : 0;

    // debug oracle: YODA_AUTOMOD=<startms>:<vk>:<durms> holds a MODIFIER key's state (no
    // WM_KEYDOWN dispatch — just GetAsyncKeyState) so YODA_AUTOKEY can test a chord
    // (e.g. Ctrl+F8 debug dialog) headlessly.
    if (const char *pszMod = getenv("YODA_AUTOMOD")) {
        static int nModPhase = 0;
        int nStart = 0, nVk = 0, nDur = 0;
        if (sscanf(pszMod, "%d:%d:%d", &nStart, &nVk, &nDur) == 3 && nVk > 0 && nVk < 256) {
            DWORD now = MfxRunMs();
            if (nModPhase == 0 && now >= (DWORD)nStart) {
                nModPhase = 1;
                g_mfxKeyState[nVk] |= 0x80;
            }
            if (nModPhase == 1 && now >= (DWORD)(nStart + nDur)) {
                nModPhase = 2;
                g_mfxKeyState[nVk] &= (BYTE)~0x80;
            }
        }
    }

    // debug oracle: YODA_AUTOKEY=<startms>:<vk>:<durms> holds a virtual key over the
    // real WM_KEYDOWN/WM_KEYUP dispatch path — the input half of the walk oracle.
    if (const char *pszKey = getenv("YODA_AUTOKEY")) {
        static int nKeyPhase = 0; // 0=waiting 1=held 2=done
        int nStart = 0, nVk = 0, nDur = 0;
        if (sscanf(pszKey, "%d:%d:%d", &nStart, &nVk, &nDur) == 3 && nVk > 0 && nVk < 256) {
            DWORD now = MfxRunMs();
            if (nKeyPhase == 0 && now >= (DWORD)nStart) {
                nKeyPhase = 1;
                g_mfxKeyState[nVk] |= 0x80;
            }
            if (nKeyPhase == 1) {
                if (now < (DWORD)(nStart + nDur))
                    MfxSendMsg(hView, WM_KEYDOWN, (WPARAM)nVk, 1); // auto-repeat, Win32-like
                else {
                    nKeyPhase = 2;
                    g_mfxKeyState[nVk] &= (BYTE)~0x80;
                    MfxSendMsg(hView, WM_KEYUP, (WPARAM)nVk, 1);
                }
            }
        }
    }

    // debug oracle: YODA_AUTOCMD=<startms>:<cmdhex> posts one WM_COMMAND to the frame at a
    // set time (deterministic menu-command trigger — opens dialogs without a keystroke).
    if (const char *pszCmd = getenv("YODA_AUTOCMD")) {
        static int bCmdSent = 0;
        int nStart = 0;
        unsigned nCmd = 0;
        if (!bCmdSent && sscanf(pszCmd, "%d:%x", &nStart, &nCmd) == 2 &&
            MfxRunMs() >= (DWORD)nStart) {
            bCmdSent = 1;
            PostMessageA(hFrameNow, WM_COMMAND, MAKELONG((WORD)nCmd, 0), 0);
        }
    }

    // debug oracle: YODA_AUTOMOVE=<ms>:<x>:<y>[:d|:u][,...] (up to 32) moves the pointer to a
    // WINDOW coordinate; an optional :d presses or :u releases the left button there, so
    // scripted recordings can hover and drag (a press/release pair is AUTOCLICK's click).
    if (const char *pszMove = getenv("YODA_AUTOMOVE")) {
        static int nPhase = 0, nCount = -1;
        static int nStarts[32], nXs[32], nYs[32];
        static char cButtons[32];
        if (nCount < 0) {
            nCount = 0;
            const char *p = pszMove;
            while (*p && nCount < 32) {
                int nAdv = 0;
                if (sscanf(p, "%d:%d:%d%n", &nStarts[nCount], &nXs[nCount], &nYs[nCount], &nAdv) !=
                    3)
                    break;
                p += nAdv;
                cButtons[nCount] = 0;
                if (p[0] == ':' && (p[1] == 'd' || p[1] == 'u')) {
                    cButtons[nCount] = p[1];
                    p += 2;
                }
                nCount++;
                if (*p == ',') p++;
            }
        }
        if (nPhase < nCount && MfxRunMs() >= (DWORD)nStarts[nPhase]) {
            POINT pt = {nXs[nPhase], nYs[nPhase] - MFX_MENUBAR_H};
            if (pt.y >= 0) {
                g_mfxCursorPos = pt;
                if (!g_mfxCapture && g_mfxModalDepth == 0 && !MfxMenuActive())
                    MfxSendMsg(hView, WM_SETCURSOR, (WPARAM)hView,
                               MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
                HWND hTarget = g_mfxCapture ? g_mfxCapture : MfxWndFromPoint(pt);
                if (!hTarget) hTarget = hView;
                MfxQueueInput(hTarget, WM_MOUSEMOVE, MfxMouseFlags(), MAKELPARAM(pt.x, pt.y));
                if (cButtons[nPhase] == 'd') {
                    g_nMouseBtns |= MK_LBUTTON;
                    MfxQueueInput(hTarget, WM_LBUTTONDOWN, MfxMouseFlags(), MAKELPARAM(pt.x, pt.y));
                } else if (cButtons[nPhase] == 'u') {
                    g_nMouseBtns &= ~(UINT)MK_LBUTTON;
                    MfxQueueInput(hTarget, WM_LBUTTONUP, MfxMouseFlags(), MAKELPARAM(pt.x, pt.y));
                }
            }
            nPhase++;
        }
    }

    // debug oracle: YODA_AUTOCLICK=<ms>:<x>:<y>[,<ms>:<x>:<y>...] (up to 16) synthesizes a
    // click at a WINDOW coordinate — the mouse half of the menu-bar oracle (headless
    // click-testing without a live pointer). y < MFX_MENUBAR_H hits the bar itself;
    // y >= MFX_MENUBAR_H rides the normal capture-aware routing (popup rows, game controls).
    if (const char *pszClick = getenv("YODA_AUTOCLICK")) {
        static int nPhase = 0, nCount = -1;
        static int nStarts[16], nXs[16], nYs[16];
        if (nCount < 0) {
            nCount = 0;
            const char *p = pszClick;
            while (*p && nCount < 16) {
                int nAdv = 0;
                if (sscanf(p, "%d:%d:%d%n", &nStarts[nCount], &nXs[nCount], &nYs[nCount], &nAdv) !=
                    3)
                    break;
                nCount++;
                p += nAdv;
                if (*p == ',') p++;
            }
        }
        if (nPhase < nCount && MfxRunMs() >= (DWORD)nStarts[nPhase]) {
            int nX = nXs[nPhase], nY = nYs[nPhase];
            if (nY < MFX_MENUBAR_H) {
                MfxMenuHandleMouse(WM_MOUSEMOVE, nX, nY);
                MfxMenuHandleMouse(WM_LBUTTONDOWN, nX, nY);
            } else {
                POINT pt = {nX, nY - MFX_MENUBAR_H};
                g_mfxCursorPos = pt;
                HWND hTarget = g_mfxCapture ? g_mfxCapture : MfxWndFromPoint(pt);
                MfxQueueInput(hTarget ? hTarget : hView, WM_MOUSEMOVE, MfxMouseFlags(),
                              MAKELPARAM(pt.x, pt.y));
                MfxQueueInput(hTarget ? hTarget : hView, WM_LBUTTONDOWN,
                              MfxMouseFlags() | MK_LBUTTON, MAKELPARAM(pt.x, pt.y));
                // full press: dialog-kit buttons commit on the UP (mfxdlg.cpp
                // MfxCtlProc), so a DOWN-only synthetic click could push but
                // never fire them (v86)
                MfxQueueInput(hTarget ? hTarget : hView, WM_LBUTTONUP, MfxMouseFlags(),
                              MAKELPARAM(pt.x, pt.y));
            }
            nPhase++;
        }
    }

    // debug oracle: YODA_SHOT=<prefix>[:count] dumps the screen DIB as <prefix>NN.bmp
    // every 2s (default 8 shots) — lets a headless-ish driver verify boot/render/
    // animation without eyes.
    static int nShots = 0;
    static DWORD nNextShot = 0;
    if (const char *pszShot = getenv("YODA_SHOT")) {
        char szPfx[256];
        int nMaxShots = 8;
        if (sscanf(pszShot, "%255[^:]:%d", szPfx, &nMaxShots) < 2) nMaxShots = 8;
        DWORD now = MfxRunMs();
        if (nShots < nMaxShots && now >= nNextShot) {
            char szPath[512];
            snprintf(szPath, sizeof szPath, "%s%02d.bmp", szPfx, nShots++);
            MFXDIB dibComposed;
            if (MfxComposeWindowDib(&dibComposed))
                MfxWriteMFXDIBToBMP(&dibComposed, szPath);
            else
                MfxWriteDibBMP(MfxScreenDC(), szPath);
            nNextShot = now + 2000;
        }
    }
}
