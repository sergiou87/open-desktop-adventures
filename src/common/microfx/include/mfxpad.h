// Game-controller input (mfxpad.cpp). While the game itself has input, a bound MFXPAD_* button
// (mfxplat.h) either holds a virtual key or posts a frame command on press. Dialogs and menus
// always use the standard navigation mapping instead: directions → arrows, A → Enter,
// B → Escape, LB/RB → Shift+Tab/Tab. Everywhere, the right stick moves the mouse pointer and
// RT/LT click its left/right button, so any original mouse action stays reachable.
#pragma once

struct MFXDIB;

void MfxPadResetBindings(); // A Space, B Shift, X Enter; every other button unbound
void MfxPadBindKey(int nButton, int nVk);
void MfxPadBindCommand(int nButton, unsigned nCommand);
void MfxPadBindPauseMenu(int nButton); // console UI: open the console pause menu
// Leaves an original command out of the console pause menu (e.g. minimizing, meaningless on a
// TV); cleared with each application session.
void MfxConsoleMenuExclude(unsigned nCommand);

// A game-aware layer gets every gameplay-context press first (bRepeat for a held direction's
// auto-repeat) and returns nonzero to consume it; its release is then delivered to it too.
typedef int (*MFXPADHANDLER)(int nButton, int bDown, int bRepeat);
void MfxPadSetHandler(MFXPADHANDLER pfnHandler);

// Synthesizes pointer input (MFXPLAT_EV_MOUSEMOVE/LDOWN/LUP/RDOWN/RUP) at game-view coordinates,
// exactly as a real mouse would deliver it.
void MfxPadPointer(int nType, int x, int y);

// Draws onto a copy of every presented frame (8bpp, game view starting at row yOffset); the
// game's own screen DC is never touched.
typedef void (*MFXPRESENTOVERLAY)(MFXDIB *pFrame, int yOffset);
void MfxSetPresentOverlay(MFXPRESENTOVERLAY pfnOverlay);
