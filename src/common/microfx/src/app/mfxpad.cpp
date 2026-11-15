// microfx app/ — neutral game-controller mapping. Backends report MFXPAD_* button transitions;
// this turns them into the same keyboard events and commands a desktop player would produce,
// so neither game needs controller-specific code. The original games walk from WM_KEYDOWN
// auto-repeat, so a held direction re-sends its (8-way) movement key every game tick.
#include "mfxwnd.h"

#include <mfxpad.h>
#include <mfxplat.h>

#include <string.h>

namespace
{
constexpr DWORD kMoveRepeatMs = 33;
constexpr DWORD kNavigateDelayMs = 400;
constexpr DWORD kNavigateRepeatMs = 120;

struct Binding {
    int vk;
    unsigned command;
};

struct Pressed {
    int vk;
    bool shift; // LB in a dialog: Shift+Tab
};

Binding g_aBindings[MFXPAD_COUNT];
Pressed g_aPressed[MFXPAD_COUNT];
bool g_aHeld[MFXPAD_COUNT];
int g_nMoveVk;     // gameplay: the held 8-way movement key
int g_nNavigateVk; // dialogs/menus: the held arrow key
DWORD g_tRepeat;
MFXPLATEVENT g_aQueue[32];
int g_nHead, g_nTail;

void Push(int type, int vk)
{
    int next = (g_nTail + 1) % 32;
    if (next == g_nHead) return;
    memset(&g_aQueue[g_nTail], 0, sizeof g_aQueue[g_nTail]);
    g_aQueue[g_nTail].nType = type;
    g_aQueue[g_nTail].nVk = vk;
    g_nTail = next;
}

bool DialogContext() { return g_mfxModalDepth > 0 || MfxMenuActive(); }

int MoveVk()
{
    int dx = g_aHeld[MFXPAD_RIGHT] - g_aHeld[MFXPAD_LEFT];
    int dy = g_aHeld[MFXPAD_DOWN] - g_aHeld[MFXPAD_UP];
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
}

void Press(int button)
{
    if (button >= MFXPAD_UP) {
        if (DialogContext()) {
            if (g_nNavigateVk) Push(MFXPLAT_EV_KEYUP, g_nNavigateVk);
            g_nNavigateVk = ArrowVk(button);
            Push(MFXPLAT_EV_KEYDOWN, g_nNavigateVk);
            g_tRepeat = GetTickCount() + kNavigateDelayMs;
        }
        return;
    }
    Pressed pressed{};
    if (DialogContext()) {
        switch (button) {
        case MFXPAD_A: pressed.vk = VK_RETURN; break;
        case MFXPAD_B: pressed.vk = VK_ESCAPE; break;
        case MFXPAD_LB: pressed = {VK_TAB, true}; break;
        case MFXPAD_RB: pressed.vk = VK_TAB; break;
        default: break;
        }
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
    if (button >= MFXPAD_UP) {
        if (g_nNavigateVk == ArrowVk(button)) {
            Push(MFXPLAT_EV_KEYUP, g_nNavigateVk);
            g_nNavigateVk = 0;
        }
        return;
    }
    const Pressed pressed = g_aPressed[button];
    if (pressed.vk) Push(MFXPLAT_EV_KEYUP, pressed.vk);
    if (pressed.shift) Push(MFXPLAT_EV_KEYUP, VK_SHIFT);
    g_aPressed[button] = {};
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

// New application: forget held state without emitting releases to windows that are gone.
void MfxPadReset()
{
    memset(g_aPressed, 0, sizeof g_aPressed);
    memset(g_aHeld, 0, sizeof g_aHeld);
    g_nMoveVk = g_nNavigateVk = 0;
    g_nHead = g_nTail = 0;
}

void MfxPadInput(const MFXPLATEVENT *pEv)
{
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

int MfxPadNext(MFXPLATEVENT *pEv)
{
    Reconcile();
    if (g_nHead == g_nTail) {
        const int vk = g_nMoveVk ? g_nMoveVk : g_nNavigateVk;
        const DWORD now = GetTickCount();
        if (!vk || (LONG)(now - g_tRepeat) < 0) return 0;
        g_tRepeat = now + (g_nMoveVk ? kMoveRepeatMs : kNavigateRepeatMs);
        Push(MFXPLAT_EV_KEYDOWN, vk);
    }
    *pEv = g_aQueue[g_nHead];
    g_nHead = (g_nHead + 1) % 32;
    return 1;
}

namespace
{
struct DefaultBindings {
    DefaultBindings() { MfxPadResetBindings(); }
} g_defaultBindings;
} // namespace
