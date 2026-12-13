// Game-controller input (mfxpad.cpp). While the game itself has input, a bound MFXPAD_* button
// (mfxplat.h) either holds a virtual key or posts a frame command on press. Dialogs and menus
// always use the standard navigation mapping instead: directions → arrows, A → Enter,
// B → Escape, LB/RB → Shift+Tab/Tab. The right stick folds to cardinal MFXPAD_RS_* directions
// (N/S/W/E, no diagonals) for directional attacks; RT/LT click the mouse left/right button.
#pragma once

struct MFXDIB;

void MfxPadResetBindings(); // A Space, B Shift, X Enter; every other button unbound
void MfxPadBindKey(int nButton, int nVk);
void MfxPadBindCommand(int nButton, unsigned nCommand);
void MfxPadBindPauseMenu(int nButton); // console UI: open the console pause menu
// Leaves an original command out of the console pause menu (e.g. minimizing, meaningless on a
// TV); cleared with each application session.
void MfxConsoleMenuExclude(unsigned nCommand);
void MfxConsoleMenuReset();

// A game-aware layer gets gameplay and its own engine-dialog presses first (bRepeat for a
// held gameplay direction's auto-repeat) and returns nonzero to consume them; releases follow.
// Ordinary microfx modals/menus bypass the handler and use standard dialog bindings.
typedef int (*MFXPADHANDLER)(int nButton, int bDown, int bRepeat);
// Engines or launcher screens can run their own navigation loop instead of a CDialog.
typedef int (*MFXPADCONTEXT)(void);
void MfxPadSetHandler(MFXPADHANDLER pfnHandler, MFXPADCONTEXT pfnDialogContext = nullptr);

// Synthesizes pointer input (MFXPLAT_EV_MOUSEMOVE/LDOWN/LUP/RDOWN/RUP) at game-view coordinates,
// exactly as a real mouse would deliver it.
void MfxPadPointer(int nType, int x, int y);

// True while a dialog, message box or menu owns input (controller buttons navigate it).
int MfxPadDialogContext(void);
// Last physical input family (MFXGLYPHSTYLE in mfxplat.h), retained across application handoffs.
int MfxInputGlyphStyle();
void MfxSetInputGlyphStyle(int style);
// Console-only keyboard equivalents for the game-aware inventory/target handler.
bool MfxPadKeyboard(int key, bool down);

// A row of controller hints drawn into an overlay frame (8bpp, rows offset by yOffset): each is a
// button glyph ("A", "B", "X", "Y", "LB RB", "Start", "+" for the D-pad) and its label. Hints
// that do not fit are dropped from the end; the row is centered on the area's face color.
// background is a COLORREF; the default uses the system face color.
typedef struct MFXHINT {
    const char *button;
    const char *label;
    const char *keyboard = nullptr; // override for gameplay; otherwise Enter/Esc/N/Tab/arrows
    int style = -1;                 // negative: active input; otherwise a fixed MFXGLYPHSTYLE
} MFXHINT;
void MfxDrawHintStrip(MFXDIB *pFrame, int yOffset, int left, int top, int right, int bottom,
                      const MFXHINT *pHints, int nHints, unsigned background = 0xffffffffu);

// Draws onto a copy of every presented frame (8bpp, game view starting at row yOffset); the
// game's own screen DC is never touched.
typedef void (*MFXPRESENTOVERLAY)(MFXDIB *pFrame, int yOffset);
void MfxSetPresentOverlay(MFXPRESENTOVERLAY pfnOverlay);
