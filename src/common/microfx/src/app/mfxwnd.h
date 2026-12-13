// microfx app/ — private window-layer interface (H4 M2). Shared between mfxwnd.cpp (the pure
// C++ HWND model / message dispatch / timers) and mfxpump.cpp (the SDL event pump). NOT part
// of the public shim surface — game TUs never see this.
#ifndef MFXWND_H
#define MFXWND_H
#include <afxwin.h>
#include <microfx.h>

#define MFX_TAG_WND 0x444e5758 // 'XWND'

// Visible menu bar (H4 M5 tail, mfxmenu.cpp): a fixed-height chrome strip presented ABOVE the
// game's screen DC — never part of it, so no game coordinate math moves (docs/phase-h4-sdl.md).
#include "game_layout.h"

// The console UI (--ui console) has no menu bar: the strip is zero rows tall and never drawn.
int MfxMenuBarHeight();

// Game-controller mapping (mfxpad.cpp), driven by the pump.
struct MFXPLATEVENT;
void MfxPadReset();
void MfxPadInput(const MFXPLATEVENT *pEv);
int MfxPadNext(MFXPLATEVENT *pEv, bool advance = true); // false: queued edges only, no timed input
#define MFX_MENUBAR_H MfxMenuBarHeight()

struct HWND__ { // a window: an MFC object + a rect in root-client coords
    unsigned nTag;
    CWnd *pWnd;   // owning MFC object (never null while the HWND lives)
    HWND hParent; // 0 = the root (main frame) window
    UINT nId;     // child id (AFX_IDW_PANE_FIRST for the view)
    RECT rc;      // client rect; root: {0,0,cx,cy}
    int bVisible;
    int bEnabled;   // EnableWindow state (M4 controls)
    int nScrollMin; // SB_CTL scroll state (the inventory scrollbar)
    int nScrollMax;
    int nScrollPos;
    DWORD style;
    char *text;
    RECT clientInsets;
    HDC clientDC;
    RECT clientDCRect;
    UINT keyboardKey;
    int bConsoleHidden; // console UI: a dialog button replaced by its A/B/X controller action
};

int MfxIsWnd(HWND h);
HWND MfxFirstTabStop(HWND parent);
HWND MfxNextDialogControl(HWND parent, HWND current, bool backwards, bool tabOnly);
bool MfxDialogKey(HWND dialog, MSG *message, UINT defaultId = IDOK, UINT cancelId = IDCANCEL);
bool MfxButtonKey(HWND button, UINT message, WPARAM key);
bool MfxScrollKey(HWND scroll, UINT message, WPARAM key);
CString MfxStripMnemonic(const CString &text);
int MfxMnemonic(const CString &text);
void MfxDrawMnemonicText(HDC dc, int x, int y, const CString &text, COLORREF color);
void MfxDrawFocusRect(HDC dc, const RECT &bounds);

// Console UI theme (--ui console): dialogs get a HUD-style panel, a controller-hint footer and a
// yellow focus frame around the whole focused control.
enum {
    MFX_HINT_SELECT = 1, // A: Enter
    MFX_HINT_BACK = 2,   // B: Escape
    MFX_HINT_MOVE = 4,   // D-pad
    MFX_HINT_FIELD = 8,  // LB/RB: Shift+Tab/Tab
    MFX_HINT_ALT = 16    // X: a message box's middle answer (No in Yes/No/Cancel)
};
bool MfxConsoleTheme();
int MfxConsoleFooterHeight();
void MfxDrawConsoleFocus(HDC dc, const RECT &control);
void MfxDrawConsolePanel(HDC dc, const RECT &bounds, const CString &title, HFONT titleFont,
                         int captionHeight, HFONT hintFont, int hints,
                         const char *selectLabel = nullptr, const char *backLabel = nullptr,
                         const char *altLabel = nullptr);
// The console pause menu (Start / Escape / F10): the game's own menu as columns of commands.
#define MFX_WM_CONSOLE_MENU 0xBF00
void MfxRunConsoleMenu();
void MfxShowGameManual();
void MfxShowControls();
// Cached inline glyphs for white reference pages; fixed styles do not change active input.
SIZE MfxInputGlyphSize(const char *button, const char *keyboard, int style);
void MfxDrawInputGlyph(HDC dc, int x, int top, const char *button, const char *keyboard, int style);
void MfxConsoleMenuReset(); // forget MfxConsoleMenuExclude entries (session end)
// Menu resource access for the console menu (mfxmenu.cpp).
int MfxMenuTopCount();
CString MfxMenuTopText(int top);
int MfxMenuItemCount(int top);
UINT MfxMenuItemCommand(int top, int item); // 0 = separator
CString MfxMenuItemText(int top, int item); // mnemonic markers kept
HWND MfxRootWnd();              // the first parentless window created (the main frame), or 0
HDC MfxScreenDC();              // the shared screen DC (8bpp DIB attached when the root exists)
HWND MfxWndFromPoint(POINT pt); // deepest visible child under pt (mouse routing), else 0
void MfxPaintChildren();        // MfxCtlPaint every visible child control (after a view paint)

// Message delivery: walk pWnd's message-map chain, decode the AfxSig, call the handler.
// Returns the handler's result; 0 if no map entry matched (Win32 "default" behavior).
LRESULT MfxDispatchMsg(CWnd *pWnd, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT MfxSendMsg(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

int MfxGetPostedMsg(MSG *pMsg); // pop one PostMessage'd MSG; 1 = got one
int MfxPumpPlatformEvent();     // backend input; dispatch queued messages before polling again
void MfxRefreshPointer();       // queue a move for the window exposed after a modal closes
int MfxNextDueTimer(MSG *pMsg); // one due timer as a WM_TIMER MSG; 1 = got one
void MfxPumpTimers();           // fire one due timer, then yield to queued input
void MfxRearmTimers();          // start original intervals after startup presentation is ready
void MfxSetDirty();             // request a WM_PAINT on the next MfxPaintIfDirty
void MfxPaintIfDirty();         // deliver WM_PAINT to the active view if invalidated
void MfxApplyUiModeChange();    // resize root/view/DIB/menu/window after oda::set_ui_mode()
void MfxApplyUiModeResize();    // pump-side platform window/cursor resize for live UI mode switch
// End of an application session (CWinThread::Run returned): destroy leftover windows and
// clear per-application USER state so another application can run in the same process.
void MfxResetWindowSession();

// CN_UPDATE_COMMAND_UI query (mfxwnd.cpp): walk the same view→frame→app chain MfxDispatchCommand
// uses for WM_COMMAND, but call the ON_UPDATE_COMMAND_UI handler for nID (real MFC's
// CFrameWnd::OnInitMenuPopup shape). pCmdUI->m_nID must be preset by the caller. Returns TRUE if
// a handler ran (pCmdUI->m_bEnabled/m_nCheck reflect it); FALSE if nID has no UI handler AND no
// ON_COMMAND handler either (a truly dead id — caller should gray it out).
BOOL MfxQueryCmdUI(CCmdUI *pCmdUI);

// Visible menu bar (mfxmenu.cpp), called from mfxpump.cpp only.
void MfxMenuInit();                    // parse RT_MENU id 2, create the chrome DC, draw once
int MfxMenuGetChromeDib(MFXDIB *pOut); // sync palette + fill *pOut; 0 if not initialized
void MfxMenuHandleMouse(UINT message, int x,
                        int y); // message: WM_MOUSEMOVE/WM_LBUTTONDOWN; bar-local
int MfxMenuActive();            // 1 while the menu bar or a popup owns keyboard input
void MfxMenuEscape();           // dismiss any open popup, no command fired
bool MfxMenuKey(UINT message, UINT key);
void MfxMenuShutdown(); // free the chrome and forget the parsed menu (session end)

// pump → USER state feeds (GetAsyncKeyState / GetCursorPos / capture read these)
extern int g_mfxQuit; // set by PostQuitMessage / pump hard-quit
extern int g_mfxQuitCode;
extern BYTE g_mfxKeyState[256]; // 0x80 = down, indexed by VK
extern POINT g_mfxCursorPos;    // last mouse position, client coords
extern HWND g_mfxCapture;
extern HWND g_mfxFocus;
extern HCURSOR g_mfxCursor;        // last SetCursor() — the pump applies it (SDL cursor)
extern int g_mfxModalDepth;        // >0 while a microfx modal (CDialog/msgbox/CFileDialog) runs —
                                   // the pump shows the OS arrow (Win32 DefWindowProc default for a
                                   // dialog/disabled-parent) instead of the game's image cursor
extern "C" int g_mfxCursorEverSet; // 0 until the game's first SetCursor (leave the OS arrow)

#endif
