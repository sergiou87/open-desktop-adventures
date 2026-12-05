// microfx app/ — neutral game-controller mapping. Backends report MFXPAD_* button transitions;
// this turns them into the same keyboard and mouse events (and menu commands) a desktop player
// would produce, so neither game needs controller-specific input code. The original games walk
// from WM_KEYDOWN auto-repeat, so a held direction re-sends its (8-way) movement key every tick.
#include "mfxwnd.h"

#include <mfxpad.h>
#include <mfxplat.h>

#include <stdlib.h>
#include <string.h>

namespace
{
constexpr DWORD kMoveRepeatMs = 33;
constexpr DWORD kNavigateDelayMs = 400;
constexpr DWORD kNavigateRepeatMs = 120;
constexpr DWORD kPointerStepMs = 16;
constexpr int kStickDeadZone = 8000;
constexpr int kPointerMaxStep = 6; // game pixels per step at full deflection
// Not a real command id: the pause menu is opened by a private message to the frame.
constexpr unsigned kPauseMenuCommand = 0xFFFFFFFFu;

struct Binding {
    int vk;
    unsigned command;
};

struct Pressed {
    int vk;
    bool shift;   // LB in a dialog: Shift+Tab
    bool handled; // consumed by the game-aware handler
    int pointer;  // RT/LT: the mouse button event to release
};

Binding g_aBindings[MFXPAD_COUNT];
int g_glyphStyle = MFXGLYPH_DEFAULT;
bool g_keyboardHandled[256]{};
Pressed g_aPressed[MFXPAD_COUNT];
bool g_aHeld[MFXPAD_COUNT];
int g_nMoveVk;     // gameplay: the held 8-way movement key
int g_nNavigateVk; // dialogs/menus: the held arrow key
DWORD g_tRepeat;
int g_nHandlerDir = -1; // direction button repeating into the handler
DWORD g_tHandlerRepeat;
int g_aStick[2];
DWORD g_tPointer;
int g_nPointerRemX, g_nPointerRemY; // sub-pixel pointer travel, in 1/32768 pixel
MFXPADHANDLER g_pfnHandler;
MFXPADCONTEXT g_pfnDialogContext;
bool g_engineDialog;
int g_engineDialogMove;
MFXPLATEVENT g_aQueue[64];
int g_nHead, g_nTail;

void PushEvent(int type, int vk, int x = 0, int y = 0)
{
    int next = (g_nTail + 1) % 64;
    if (next == g_nHead) return;
    memset(&g_aQueue[g_nTail], 0, sizeof g_aQueue[g_nTail]);
    g_aQueue[g_nTail].nType = type;
    g_aQueue[g_nTail].nVk = vk;
    g_aQueue[g_nTail].x = x;
    g_aQueue[g_nTail].y = y;
    g_nTail = next;
}

void Push(int type, int vk) { PushEvent(type, vk); }

// Queued pointer events are in whole-window space, like the backend's.
void PushPointer(int type, int x, int y) { PushEvent(type, 0, x, y + MFX_MENUBAR_H); }

bool DialogContext()
{
    return g_mfxModalDepth > 0 || MfxMenuActive() || (g_pfnDialogContext && g_pfnDialogContext());
}

bool IsDirection(int button) { return button >= MFXPAD_UP && button <= MFXPAD_RIGHT; }

int MoveVk()
{
    auto held = [](int button) { return g_aHeld[button] && !g_aPressed[button].handled; };
    int dx = held(MFXPAD_RIGHT) - held(MFXPAD_LEFT);
    int dy = held(MFXPAD_DOWN) - held(MFXPAD_UP);
    if (dx < 0 && dy < 0) return VK_HOME;
    if (dx > 0 && dy < 0) return VK_PRIOR;
    if (dx < 0 && dy > 0) return VK_END;
    if (dx > 0 && dy > 0) return VK_NEXT;
    if (dy) return dy < 0 ? VK_UP : VK_DOWN;
    if (dx) return dx < 0 ? VK_LEFT : VK_RIGHT;
    return 0;
}

int ArrowVk(int button)
{
    switch (button) {
    case MFXPAD_UP: return VK_UP;
    case MFXPAD_DOWN: return VK_DOWN;
    case MFXPAD_LEFT: return VK_LEFT;
    default: return VK_RIGHT;
    }
}

// Keeps the emitted movement/navigation keys consistent with the held directions and with the
// current input context: a dialog opening mid-walk releases the walk key, and vice versa.
void Reconcile()
{
    const DWORD now = GetTickCount();
    const bool dialog = DialogContext();
    const int move = dialog ? 0 : MoveVk();
    const bool engineDialog = g_pfnDialogContext && g_pfnDialogContext();
    if (engineDialog && !g_engineDialog) g_engineDialogMove = g_nMoveVk;
    if (!engineDialog && g_engineDialog) {
        // The engine restores its pre-speech mode after consuming releases in its own loop.
        // Deliver the stopped direction to gameplay too, before another walking heartbeat.
        if (!move && g_engineDialogMove) Push(MFXPLAT_EV_KEYUP, g_engineDialogMove);
        g_engineDialogMove = 0;
    }
    g_engineDialog = engineDialog;
    if (move != g_nMoveVk) {
        if (g_nMoveVk) Push(MFXPLAT_EV_KEYUP, g_nMoveVk);
        if (move) Push(MFXPLAT_EV_KEYDOWN, move);
        g_nMoveVk = move;
        g_tRepeat = now + kMoveRepeatMs;
    }
    if (g_nNavigateVk && !dialog) {
        Push(MFXPLAT_EV_KEYUP, g_nNavigateVk);
        g_nNavigateVk = 0;
    }
    if (g_nHandlerDir >= 0 && dialog) g_nHandlerDir = -1;
}

void Press(int button)
{
    Pressed pressed{};
    if (button == MFXPAD_RT || button == MFXPAD_LT) {
        pressed.pointer = button == MFXPAD_RT ? MFXPLAT_EV_LUP : MFXPLAT_EV_RUP;
        PushPointer(button == MFXPAD_RT ? MFXPLAT_EV_LDOWN : MFXPLAT_EV_RDOWN, g_mfxCursorPos.x,
                    g_mfxCursorPos.y);
        g_aPressed[button] = pressed;
        return;
    }
    const bool dialog = DialogContext();
    const bool engineDialog =
        !g_mfxModalDepth && !MfxMenuActive() && g_pfnDialogContext && g_pfnDialogContext();
    if ((!dialog || engineDialog) && g_pfnHandler && g_pfnHandler(button, 1, 0)) {
        pressed.handled = true;
        g_aPressed[button] = pressed;
        if (IsDirection(button)) {
            g_nHandlerDir = button;
            g_tHandlerRepeat = GetTickCount() + kNavigateDelayMs;
        }
        return;
    }
    if (IsDirection(button)) {
        if (dialog) {
            if (g_nNavigateVk) Push(MFXPLAT_EV_KEYUP, g_nNavigateVk);
            g_nNavigateVk = ArrowVk(button);
            Push(MFXPLAT_EV_KEYDOWN, g_nNavigateVk);
            g_tRepeat = GetTickCount() + kNavigateDelayMs;
        }
        g_aPressed[button] = pressed;
        return;
    }
    if (dialog) {
        switch (button) {
        case MFXPAD_A: pressed.vk = VK_RETURN; break;
        case MFXPAD_B: pressed.vk = VK_ESCAPE; break;
        case MFXPAD_LB:
            pressed.vk = VK_TAB;
            pressed.shift = true;
            break;
        case MFXPAD_RB: pressed.vk = VK_TAB; break;
        case MFXPAD_START: pressed.vk = VK_ESCAPE; break;
        case MFXPAD_X: pressed.vk = 'N'; break; // a message box's "No" (Yes/No/Cancel)
        default: break;
        }
    } else if (g_aBindings[button].command == kPauseMenuCommand) {
        if (HWND root = MfxRootWnd()) ::PostMessageA(root, MFX_WM_CONSOLE_MENU, 0, 0);
    } else if (g_aBindings[button].command) {
        // Like a menu item, a command the game currently disables (CN_UPDATE_COMMAND_UI) is
        // ignored, so e.g. Pause cannot interrupt a script the original menu would not.
        CCmdUI state;
        state.m_nID = g_aBindings[button].command;
        HWND root = MfxRootWnd();
        if (root && MfxQueryCmdUI(&state) && state.m_bEnabled)
            ::PostMessageA(root, WM_COMMAND, MAKELONG(state.m_nID, 0), 0);
    } else {
        pressed.vk = g_aBindings[button].vk;
    }
    if (pressed.shift) Push(MFXPLAT_EV_KEYDOWN, VK_SHIFT);
    if (pressed.vk) Push(MFXPLAT_EV_KEYDOWN, pressed.vk);
    g_aPressed[button] = pressed;
}

void Release(int button)
{
    const Pressed pressed = g_aPressed[button];
    g_aPressed[button] = {};
    if (pressed.pointer) {
        PushPointer(pressed.pointer, g_mfxCursorPos.x, g_mfxCursorPos.y);
        return;
    }
    if (pressed.handled) {
        if (g_nHandlerDir == button) g_nHandlerDir = -1;
        if (g_pfnHandler) g_pfnHandler(button, 0, 0);
        return;
    }
    if (IsDirection(button)) {
        if (g_nNavigateVk == ArrowVk(button)) {
            Push(MFXPLAT_EV_KEYUP, g_nNavigateVk);
            g_nNavigateVk = 0;
        }
        return;
    }
    if (pressed.vk) Push(MFXPLAT_EV_KEYUP, pressed.vk);
    if (pressed.shift) Push(MFXPLAT_EV_KEYUP, VK_SHIFT);
}

// Right stick: a quadratic response gives both pixel precision and quick travel.
void StepPointer()
{
    const DWORD now = GetTickCount();
    if (abs(g_aStick[0]) < kStickDeadZone && abs(g_aStick[1]) < kStickDeadZone) {
        g_nPointerRemX = g_nPointerRemY = 0;
        g_tPointer = now;
        return;
    }
    if ((LONG)(now - g_tPointer) < (LONG)kPointerStepMs) return;
    g_tPointer = now;
    auto travel = [](int value, int &remainder) {
        if (abs(value) < kStickDeadZone) return 0;
        const long long scaled = (long long)value * abs(value) / 32768 * kPointerMaxStep;
        remainder += (int)(scaled % 32768);
        int pixels = (int)(scaled / 32768) + remainder / 32768;
        remainder %= 32768;
        return pixels;
    };
    const int dx = travel(g_aStick[0], g_nPointerRemX);
    const int dy = travel(g_aStick[1], g_nPointerRemY);
    if (!dx && !dy) return;
    HWND root = MfxRootWnd();
    const int width = root ? root->rc.right - root->rc.left : 640;
    const int height = root ? root->rc.bottom - root->rc.top : 480;
    int x = g_mfxCursorPos.x + dx, y = g_mfxCursorPos.y + dy;
    x = x < 0 ? 0 : x >= width ? width - 1 : x;
    y = y < 0 ? 0 : y >= height ? height - 1 : y;
    PushPointer(MFXPLAT_EV_MOUSEMOVE, x, y);
}
} // namespace

void MfxPadResetBindings()
{
    memset(g_aBindings, 0, sizeof g_aBindings);
    g_aBindings[MFXPAD_A].vk = VK_SPACE;
    g_aBindings[MFXPAD_B].vk = VK_SHIFT;
    g_aBindings[MFXPAD_X].vk = VK_RETURN;
}

void MfxPadBindKey(int nButton, int nVk)
{
    if (nButton < 0 || nButton >= MFXPAD_UP) return;
    g_aBindings[nButton] = {nVk, 0};
}

void MfxPadBindCommand(int nButton, unsigned nCommand)
{
    if (nButton < 0 || nButton >= MFXPAD_UP) return;
    g_aBindings[nButton] = {0, nCommand};
}

void MfxPadBindPauseMenu(int nButton)
{
    if (nButton < 0 || nButton >= MFXPAD_UP) return;
    g_aBindings[nButton] = {0, kPauseMenuCommand};
}

int MfxPadDialogContext(void) { return DialogContext(); }

int MfxInputGlyphStyle() { return g_glyphStyle; }

void MfxSetInputGlyphStyle(int style)
{
#if MFX_FIXED_CONTROLLER_GLYPHS
    style = MFXGLYPH_DEFAULT;
#else
    if (style < MFXGLYPH_XBOX || style > MFXGLYPH_PLAYSTATION) style = MFXGLYPH_DEFAULT;
#endif
    if (g_glyphStyle == style) return;
    g_glyphStyle = style;
    MfxSetDirty();
}

bool MfxPadKeyboard(int key, bool down)
{
    if (!oda::console_ui() || key < 0 || key >= 256) return false;
    if (!down && g_keyboardHandled[key]) {
        g_keyboardHandled[key] = false;
        return true;
    }
    if (!down || DialogContext() || !g_pfnHandler || (g_mfxKeyState[VK_CONTROL] & 0x80) ||
        (g_mfxKeyState[VK_MENU] & 0x80))
        return false;
    int button = -1;
    switch (key) {
    case VK_UP: button = MFXPAD_UP; break;
    case VK_DOWN: button = MFXPAD_DOWN; break;
    case VK_LEFT: button = MFXPAD_LEFT; break;
    case VK_RIGHT: button = MFXPAD_RIGHT; break;
    case VK_RETURN: button = MFXPAD_A; break;
    case VK_ESCAPE: button = MFXPAD_B; break;
    case 'Q': button = MFXPAD_LB; break;
    case 'E': button = MFXPAD_RB; break;
    case 'I': button = MFXPAD_X; break;
    }
    if (button < 0 || !g_pfnHandler(button, 1, g_keyboardHandled[key])) return false;
    g_keyboardHandled[key] = true;
    return true;
}

void MfxPadSetHandler(MFXPADHANDLER pfnHandler, MFXPADCONTEXT pfnDialogContext)
{
    g_pfnHandler = pfnHandler;
    g_pfnDialogContext = pfnDialogContext;
    g_engineDialog = false;
    g_engineDialogMove = 0;
}

void MfxPadPointer(int nType, int x, int y) { PushPointer(nType, x, y); }

// New application: forget held state without emitting releases to windows that are gone.
void MfxPadReset()
{
    memset(g_keyboardHandled, 0, sizeof g_keyboardHandled);
    memset(g_aPressed, 0, sizeof g_aPressed);
    memset(g_aHeld, 0, sizeof g_aHeld);
    memset(g_aStick, 0, sizeof g_aStick);
    g_nMoveVk = g_nNavigateVk = 0;
    g_nHandlerDir = -1;
    g_engineDialog = false;
    g_engineDialogMove = 0;
    g_nHead = g_nTail = 0;
}

void MfxPadInput(const MFXPLATEVENT *pEv)
{
    if (pEv->nType == MFXPLAT_EV_PADDOWN ||
        (pEv->nType == MFXPLAT_EV_PADAXIS && abs(pEv->x) > kStickDeadZone))
        MfxSetInputGlyphStyle(pEv->nChar);
    if (pEv->nType == MFXPLAT_EV_PADAXIS) {
        if (pEv->nVk == 0 || pEv->nVk == 1) g_aStick[pEv->nVk] = pEv->x;
        return;
    }
    const int button = pEv->nVk;
    if (button < 0 || button >= MFXPAD_COUNT) return;
    const bool down = pEv->nType == MFXPLAT_EV_PADDOWN;
    if (g_aHeld[button] == down) return;
    g_aHeld[button] = down;
    if (down)
        Press(button);
    else
        Release(button);
    Reconcile();
}

int MfxPadNext(MFXPLATEVENT *pEv, bool advance)
{
    Reconcile();
    if (!advance && g_nHead == g_nTail) return 0;
    if (g_nHead == g_nTail) {
        const DWORD now = GetTickCount();
        if (g_nHandlerDir >= 0 && g_pfnHandler && (LONG)(now - g_tHandlerRepeat) >= 0) {
            g_tHandlerRepeat = now + kNavigateRepeatMs;
            g_pfnHandler(g_nHandlerDir, 1, 1);
        }
        if (g_nHead == g_nTail) StepPointer();
    }
    if (g_nHead == g_nTail) {
        const int vk = g_nMoveVk ? g_nMoveVk : g_nNavigateVk;
        const DWORD now = GetTickCount();
        if (!vk || (LONG)(now - g_tRepeat) < 0) return 0;
        g_tRepeat = now + (g_nMoveVk ? kMoveRepeatMs : kNavigateRepeatMs);
        Push(MFXPLAT_EV_KEYDOWN, vk);
    }
    *pEv = g_aQueue[g_nHead];
    g_nHead = (g_nHead + 1) % 64;
    return 1;
}

namespace
{
struct DefaultBindings {
    DefaultBindings() { MfxPadResetBindings(); }
} g_defaultBindings;
} // namespace
