// Game-controller gameplay bindings (mfxpad.cpp). While the game itself has input, a bound
// MFXPAD_* button (mfxplat.h) either holds a virtual key or posts a frame command on press.
// Dialogs and menus always use the standard navigation mapping instead: directions → arrows,
// A → Enter, B → Escape, LB/RB → Shift+Tab/Tab.
#pragma once

void MfxPadResetBindings(); // A Space, B Shift, X Enter; every other button unbound
void MfxPadBindKey(int nButton, int nVk);
void MfxPadBindCommand(int nButton, unsigned nCommand);
