#include "executable_resources.h"
#include "resource_fixtures.h"
#include "headless_picker.h"
#include <fstream>
#include <chrono>
#include <thread>
#include <mfxruntime.h>

#include <iostream>
#include <cstring>
#include <stdexcept>

#include <afxwin.h>
#include <mfxresources.h>
#include "mfxwnd.h"

namespace
{
using namespace resource_fixture;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void pointer(int type, int x, int y)
{
    MFXPLATEVENT event{};
    event.nType = type;
    event.x = x;
    event.y = y + MFX_MENUBAR_H;
    oda::test::queue_platform_event(event);
}

void click(CWnd &window, bool move_after = true)
{
    RECT bounds{};
    window.GetWindowRect(&bounds);
    const int x = (bounds.left + bounds.right) / 2, y = (bounds.top + bounds.bottom) / 2;
    pointer(MFXPLAT_EV_MOUSEMOVE, x, y);
    pointer(MFXPLAT_EV_LDOWN, x, y);
    pointer(MFXPLAT_EV_LUP, x, y);
    if (move_after) pointer(MFXPLAT_EV_MOUSEMOVE, 490, 180);
    oda::test::dispatch_platform_events();
}

class Frame : public CFrameWnd
{
  public:
    int commands = 0;
    void OnAction() { ++commands; }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Frame, CFrameWnd)
    ON_COMMAND(0x9001, OnAction)
END_MESSAGE_MAP()

void menu_click()
{
    pointer(MFXPLAT_EV_LDOWN, 10, -11);
    pointer(MFXPLAT_EV_LUP, 10, -11);
    pointer(MFXPLAT_EV_MOUSEMOVE, 20, 12);
    pointer(MFXPLAT_EV_LDOWN, 20, 12);
    pointer(MFXPLAT_EV_LUP, 20, 12);
}

bool modalAccepted = false;
bool refreshedView = false;

class ModalDialog : public CDialog
{
  public:
    explicit ModalDialog(CWnd *parent) : CDialog(111, parent) {}
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        pointer(MFXPLAT_EV_LDOWN, 10, -11);
        pointer(MFXPLAT_EV_LUP, 10, -11);
        auto *button = GetDlgItem(IDOK);
        check(button, "modal resource close button");
        RECT bounds{};
        button->GetWindowRect(&bounds);
        const int x = (bounds.left + bounds.right) / 2, y = (bounds.top + bounds.bottom) / 2;
        pointer(MFXPLAT_EV_LDOWN, x, y);
        pointer(MFXPLAT_EV_LUP, x, y);
        pointer(MFXPLAT_EV_MOUSEMOVE, 490, 180);
        return TRUE;
    }
};

class ModalFrame : public CFrameWnd
{
  public:
    void OnAction()
    {
        ::SetCapture(GetActiveView()->m_hWnd);
        ModalDialog dialog(GetActiveView());
        modalAccepted = dialog.DoModal() == IDOK;
        check(modalAccepted && !MfxMenuActive() && !g_mfxCapture,
              "modal entry must release owner capture and deliver close-button clicks");
        check(PostMessage(WM_COMMAND, 0x9002), "post-modal pointer checkpoint");
    }
    void OnComplete()
    {
        check(refreshedView, "closing a modal must refresh the exposed view before further work");
        PostQuitMessage(0);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(ModalFrame, CFrameWnd)
    ON_COMMAND(0x9001, OnAction)
    ON_COMMAND(0x9002, OnComplete)
END_MESSAGE_MAP()

class View : public CView
{
  public:
    int releases = 0;
    int cursorUpdates = 0, capturedMoves = 0;
    int downKeys = 0;
    void OnKeyDown(UINT key, UINT, UINT)
    {
        if (key == VK_DOWN) ++downKeys;
    }
    BOOL OnSetCursor(CWnd *, UINT, UINT)
    {
        ++cursorUpdates;
        return TRUE;
    }
    void OnDraw(CDC *) override {}
    void OnLButtonUp(UINT, CPoint) { ++releases; }
    void OnMouseMove(UINT flags, CPoint point)
    {
        if (g_mfxCapture == m_hWnd) ++capturedMoves;
        if (modalAccepted)
            refreshedView =
                !(flags & MK_LBUTTON) && point.x == g_mfxCursorPos.x && point.y == g_mfxCursorPos.y;
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(View, CView)
    ON_WM_KEYDOWN()
    ON_WM_SETCURSOR()
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
END_MESSAGE_MAP()

class Dialog : public CWnd
{
  public:
    int clicks = 0;
    void OnButton() { ++clicks; }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Dialog, CWnd)
    ON_BN_CLICKED(71, OnButton)
END_MESSAGE_MAP()

void input_routing()
{
    Bytes menu(4);
    append_word(menu, 0x90);
    text(menu, "File");
    append_word(menu, 0x80);
    append_word(menu, 0x9001);
    text(menu, "Action");
    MfxResourceScope resources(oda::ExecutableResources::parse(ne({{4, 2, {}, menu}})));
    CWinApp app("Synthetic input routing");
    Frame frame;
    View view;
    const RECT client{0, 0, 525, 200};
    check(
        frame.Create(nullptr, "Frame", WS_VISIBLE, client, nullptr, 1) &&
            view.Create(nullptr, "View", WS_VISIBLE | WS_CHILD, client, &frame, AFX_IDW_PANE_FIRST),
        "input window graph");
    app.m_pMainWnd = &frame;
    frame.SetActiveView(&view, FALSE);
    Dialog dialog;
    const RECT bubble{100, 50, 250, 150};
    check(dialog.Create(nullptr, "Bubble", WS_VISIBLE, bubble, &view, 70), "dialog parent");
    CButton button;
    const RECT button_bounds{190, 80, 220, 110};
    check(button.Create("Close", WS_VISIBLE | WS_CHILD, button_bounds, &dialog, 71),
          "dialog close button");
    click(button);
    check(dialog.clicks == 1 && !g_mfxCapture && !button.m_mfxPushed,
          "queued click must use its own pointer position and complete button capture");
    pointer(MFXPLAT_EV_LDOWN, 200, 90);
    pointer(MFXPLAT_EV_MOUSEMOVE, 490, 180);
    pointer(MFXPLAT_EV_LUP, 490, 180);
    oda::test::dispatch_platform_events();
    check(dialog.clicks == 1 && !g_mfxCapture && !button.m_mfxPushed && !view.releases,
          "captured release outside a button must cancel its click without reaching the view");
    pointer(MFXPLAT_EV_LDOWN, 200, 90);
    pointer(MFXPLAT_EV_MOUSEMOVE, 200, -8);
    pointer(MFXPLAT_EV_LUP, 200, -8);
    oda::test::dispatch_platform_events();
    check(dialog.clicks == 1 && !g_mfxCapture && !button.m_mfxPushed,
          "captured release over menu chrome must not strand button capture");
    check(dialog.DestroyWindow(), "dialog parent teardown");
    pointer(MFXPLAT_EV_MOUSEMOVE, 300, 160);
    oda::test::dispatch_platform_events();
    const int cursorUpdates = view.cursorUpdates;
    check(cursorUpdates > 0, "uncaptured mouse motion updates the game cursor");
    ::SetCapture(view.m_hWnd);
    pointer(MFXPLAT_EV_MOUSEMOVE, 310, 170);
    oda::test::dispatch_platform_events();
    check(view.capturedMoves == 1 && view.cursorUpdates == cursorUpdates,
          "captured motion reaches the owner without WM_SETCURSOR, as on Windows");
    ::ReleaseCapture();
    pointer(MFXPLAT_EV_MOUSEMOVE, 320, 180);
    oda::test::dispatch_platform_events();
    check(view.cursorUpdates == cursorUpdates + 1, "cursor updates resume after release");
    MfxMenuInit();
    pointer(MFXPLAT_EV_LDOWN, 10, -11);
    pointer(MFXPLAT_EV_LUP, 10, -11);
    oda::test::dispatch_platform_events();
    check(MfxMenuActive(), "menu bar must open its popup through backend events");
    const auto releases = view.releases;
    pointer(MFXPLAT_EV_MOUSEMOVE, 20, 12);
    pointer(MFXPLAT_EV_LDOWN, 20, 12);
    pointer(MFXPLAT_EV_LUP, 20, 12);
    pointer(MFXPLAT_EV_MOUSEMOVE, 490, 180);
    oda::test::dispatch_platform_events();
    check(frame.commands == 1 && !MfxMenuActive() && !g_mfxCapture,
          "submenu click must dispatch the selected command, not use a later mouse position");
    check(view.releases == releases, "menu selection release must not leak into game input");
    view.SetFocus();
    for (const bool modal : {true, false}) {
        g_mfxModalDepth = modal ? 1 : 0;
        const auto before = view.downKeys;
        MFXPLATEVENT event{};
        event.nType = MFXPLAT_EV_PADDOWN;
        event.nVk = MFXPAD_DOWN;
        oda::test::queue_platform_event(event);
        oda::test::dispatch_platform_events();
        check(view.downKeys == before + 1, "controller direction press arrives once");
        event.nType = MFXPLAT_EV_PADUP;
        oda::test::queue_platform_event(event);
        std::this_thread::sleep_for(std::chrono::milliseconds(modal ? 450 : 60));
        oda::test::dispatch_platform_events();
        check(view.downKeys == before + 1,
              "pending controller release must prevent repeats after a slow redraw");
    }
    g_mfxModalDepth = 1;
    MFXPLATEVENT held{};
    held.nType = MFXPLAT_EV_PADDOWN;
    held.nVk = MFXPAD_DOWN;
    oda::test::queue_platform_event(held);
    oda::test::dispatch_platform_events();
    const auto beforeRepeat = view.downKeys;
    std::this_thread::sleep_for(std::chrono::milliseconds(450));
    oda::test::dispatch_platform_events();
    check(view.downKeys > beforeRepeat, "held controller navigation still repeats");
    held.nType = MFXPLAT_EV_PADUP;
    oda::test::queue_platform_event(held);
    oda::test::dispatch_platform_events();
    g_mfxModalDepth = 0;
    check(view.DestroyWindow() && frame.DestroyWindow(), "input window teardown");
    app.m_pMainWnd = nullptr;
}

void modal_routing()
{
    Bytes menu(4);
    append_word(menu, 0x90);
    text(menu, "File");
    append_word(menu, 0x80);
    append_word(menu, 0x9001);
    text(menu, "Dialog");
    Bytes dialog;
    append_dword(dialog, 0x90c80040);
    dialog.push_back(1);
    for (auto value : {0, 0, 80, 40})
        append_word(dialog, value);
    dialog.push_back(0);
    dialog.push_back(0);
    text(dialog, "Modal clicks");
    append_word(dialog, 8);
    text(dialog, "System");
    for (auto value : {20, 15, 40, 14, IDOK})
        append_word(dialog, value);
    append_dword(dialog, WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON);
    dialog.push_back(0x80);
    text(dialog, "OK");
    dialog.push_back(0);
    MfxResourceScope resources(
        oda::ExecutableResources::parse(ne({{4, 2, {}, menu}, {5, 111, {}, dialog}})));
    CWinApp app("Synthetic modal input");
    auto *frame = new ModalFrame;
    auto *view = new View;
    const RECT client{0, 0, 525, 200};
    check(
        frame->Create(nullptr, "Frame", WS_VISIBLE, client, nullptr, 1) &&
            view->Create(nullptr, "View", WS_VISIBLE | WS_CHILD, client, frame, AFX_IDW_PANE_FIRST),
        "modal input window graph");
    frame->SetActiveView(view, FALSE);
    app.m_pMainWnd = frame;
    oda::test::interactivePlatform = true;
    menu_click();
    check(app.Run() == 0 && modalAccepted && !MfxRootWnd(),
          "main Run and nested GetMessage must both deliver clicks and clean up normally");
}

void keyboard(UINT key, bool down = true)
{
    MFXPLATEVENT event{};
    event.nType = down ? MFXPLAT_EV_KEYDOWN : MFXPLAT_EV_KEYUP;
    event.nVk = key;
    oda::test::queue_platform_event(event);
}

void tap(UINT key)
{
    keyboard(key);
    keyboard(key, false);
}

Bytes keyboard_template()
{
    Bytes bytes;
    append_dword(bytes, 0x90000040);
    bytes.push_back(4);
    for (auto value : {0, 0, 150, 70})
        append_word(bytes, value);
    bytes.push_back(0);
    bytes.push_back(0);
    text(bytes, "Keyboard dialog");
    append_word(bytes, 8);
    text(bytes, "System");
    const auto item = [&](int id, DWORD style, BYTE atom, const char *caption, int y) {
        for (auto value : {10, y, 100, 12, id})
            append_word(bytes, value);
        append_dword(bytes, style | WS_VISIBLE | WS_CHILD | WS_TABSTOP);
        bytes.push_back(atom);
        text(bytes, caption);
        bytes.push_back(0);
    };
    item(128, WS_GROUP, 0x81, "text", 3);
    item(129, WS_GROUP, 0x84, "", 18);
    item(IDOK, WS_GROUP | BS_DEFPUSHBUTTON | WS_DISABLED, 0x80, "&OK", 34);
    item(130, BS_PUSHBUTTON, 0x80, "&Apply", 50);
    return bytes;
}

class KeyboardDialog : public CDialog
{
  public:
    int applies = 0;
    explicit KeyboardDialog(CWnd *owner) : CDialog(112, owner) {}
    void OnApply() { ++applies; }
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        GetDlgItem(129)->SetScrollRange(SB_CTL, 0, 10);
        return TRUE;
    }
    void OnHScroll(UINT code, UINT, CScrollBar *scroll)
    {
        if (code == SB_LINEDOWN) scroll->SetScrollPos(scroll->GetScrollPos() + 1);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(KeyboardDialog, CDialog)
    ON_COMMAND(130, OnApply)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

KeyboardDialog *keyboardDialog = nullptr;
int keyboardStep = 0;
void modal_keyboard_probe()
{
    auto &dialog = *keyboardDialog;
    switch (keyboardStep++) {
    case 0:
        check(g_mfxFocus == dialog.GetDlgItem(128)->m_hWnd, "resource first-tab-stop focus");
        tap(VK_TAB);
        break;
    case 1:
        check(g_mfxFocus == dialog.GetDlgItem(129)->m_hWnd, "modal Tab focuses scrollbar");
        tap(VK_RIGHT);
        tap(VK_RIGHT);
        break;
    case 2:
        check(dialog.GetDlgItem(129)->GetScrollPos(SB_CTL) == 2,
              "modal slider uses original notifications");
        tap(VK_TAB);
        break;
    case 3:
        check(g_mfxFocus == dialog.GetDlgItem(130)->m_hWnd, "modal skips disabled default");
        keyboard(VK_SPACE);
        break;
    case 4:
        check(dialog.GetDlgItem(130)->SendMessage(BM_GETSTATE) & BST_PUSHED,
              "modal Space down presents pressed button");
        keyboard(VK_SPACE, false);
        break;
    case 5:
        check(dialog.applies == 1, "modal Space release dispatches button notification");
        {
            keyboard(VK_RETURN);
            keyboard(VK_RETURN, false);
            check(AfxMessageBox("Nested modal focus", MB_OK) == IDOK,
                  "nested message box accepts Enter");
            check(g_mfxFocus == dialog.GetDlgItem(130)->m_hWnd,
                  "nested modal restores focused outer control");
        }
        dialog.GetDlgItem(128)->SetFocus();
        tap(VK_RETURN);
        break;
    case 6:
        check(dialog.m_nModalResult == -1, "disabled default must not close dialog");
        dialog.GetDlgItem(IDOK)->EnableWindow(TRUE);
        tap(VK_RETURN);
        oda::test::platformIdleProbe = nullptr;
        break;
    default: throw std::runtime_error("modal keyboard probe stalled");
    }
}

int menuActions = 0;
class KeyboardView : public View
{
  public:
    int gameKeys = 0;
    void OnKeyDown(UINT, UINT, UINT) { ++gameKeys; }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(KeyboardView, View)
    ON_WM_KEYDOWN()
END_MESSAGE_MAP()

class KeyboardFrame : public CFrameWnd
{
  public:
    void OnAction() { ++menuActions; }
    void OnCheck()
    {
        auto *view = static_cast<KeyboardView *>(GetActiveView());
        view->SetFocus();
        const auto previous = g_mfxFocus;
        {
            KeyboardDialog dialog(view);
            keyboardDialog = &dialog;
            oda::test::platformIdleProbe = modal_keyboard_probe;
            check(dialog.DoModal() == IDOK && keyboardStep == 7 && dialog.applies == 1,
                  "complete modal dialog with keyboard alone");
            check(g_mfxFocus == previous, "modal restores original keyboard focus");
            keyboardDialog = nullptr;
        }
        keyboardStep = 0;
        oda::test::platformIdleProbe = [] {
            if (keyboardStep++ == 0) {
                const auto button = g_mfxFocus;
                const auto bounds = button->rc;
                std::vector<COLORREF> focused;
                for (int y = bounds.top; y < bounds.bottom; ++y)
                    for (int x = bounds.left; x < bounds.right; ++x)
                        focused.push_back(::GetPixel(MfxScreenDC(), x, y));
                ::SetFocus(nullptr);
                std::size_t pixel = 0;
                bool changed = false;
                for (int y = bounds.top; y < bounds.bottom; ++y)
                    for (int x = bounds.left; x < bounds.right; ++x, ++pixel)
                        if (focused[pixel] != ::GetPixel(MfxScreenDC(), x, y)) {
                            check(x > bounds.left + 12 && x < bounds.right - 12,
                                  "message-box focus surrounds Yes text, not full button");
                            changed = true;
                        }
                check(changed, "focused message-box caption has dashed outline");
                ::SetFocus(button);
                tap(VK_RIGHT);
                tap(VK_RETURN);
                oda::test::platformIdleProbe = nullptr;
            }
        };
        check(AfxMessageBox("Choose No with arrow and Enter", MB_YESNO) == IDNO,
              "message-box arrows change focused answer");
        check(g_mfxFocus == previous, "message box restores focus");
        keyboardStep = 0;
        oda::test::platformIdleProbe = [] {
            if (keyboardStep++ == 0)
                tap(VK_ESCAPE);
            else {
                tap('N');
                oda::test::platformIdleProbe = nullptr;
            }
        };
        check(AfxMessageBox("Escape must not choose Yes or No", MB_YESNO) == IDNO &&
                  keyboardStep == 2,
              "Yes/No message box ignores Escape");
        keyboardStep = 0;
        oda::test::platformIdleProbe = [] {
            if (keyboardStep++ == 0) {
                tap(VK_RETURN);
                oda::test::platformIdleProbe = nullptr;
            }
        };
        check(AfxMessageBox("Default No", MB_YESNO | 0x100) == IDNO,
              "message box honors configured default button");
        const auto directory = MfxStateDirectory();
        std::ofstream(directory / "key&board.wld") << "world";
        oda::test::pickerPath = directory / "key&board.wld";
        oda::test::pickerOpen = true;
        oda::test::pickerExtension = "wld";
        oda::test::pickerStatus = MFXPLAT_FILE_DIALOG_UNAVAILABLE;
        keyboardStep = 0;
        oda::test::platformIdleProbe = [] {
            if (keyboardStep++ == 0) {
                CString caption;
                CWnd::FromHandle(g_mfxFocus)->GetWindowText(caption);
                check(MfxStripMnemonic(caption) == "key&board.wld",
                      "filename ampersand stays literal rather than becoming mnemonic");
                tap(VK_RETURN);
                oda::test::platformIdleProbe = nullptr;
            }
        };
        CFileDialog picker(TRUE, "wld", "key&board.wld", 0, nullptr, view);
        check(picker.DoModal() == IDOK &&
                  std::filesystem::u8path((LPCSTR)picker.GetPathName()) == oda::test::pickerPath,
              "fallback file picker selects focused save using Enter");
        check(g_mfxFocus == previous, "fallback picker restores focus");
        const auto keysBefore = view->gameKeys;
        tap(VK_F10);
        tap(VK_DOWN);
        tap(VK_END);
        tap(VK_HOME);
        tap(VK_DOWN);
        tap(VK_RETURN);
        oda::test::dispatch_platform_events();
        check(menuActions == 1 && !MfxMenuActive() && view->gameKeys == keysBefore,
              "menu navigation skips separators/disabled rows and never reaches game keys");
        keyboard(VK_MENU);
        tap('F');
        keyboard(VK_MENU, false);
        tap('O');
        oda::test::dispatch_platform_events();
        check(menuActions == 2 && !MfxMenuActive(), "resource menu mnemonics execute commands");
        keyboard(VK_MENU);
        tap('F');
        keyboard(VK_MENU, false);
        tap('D');
        oda::test::dispatch_platform_events();
        check(MfxMenuActive() && menuActions == 2,
              "duplicate menu mnemonic selects without executing");
        tap('D');
        tap(VK_RETURN);
        oda::test::dispatch_platform_events();
        check(menuActions == 3 && !MfxMenuActive(), "duplicate menu mnemonics cycle before Enter");
        tap(VK_F10);
        tap(VK_RIGHT);
        tap(VK_DOWN);
        tap(VK_DOWN);
        tap(VK_RETURN);
        oda::test::dispatch_platform_events();
        check(menuActions == 4 && !MfxMenuActive(), "Right switches to next top-level menu");
        tap(VK_MENU);
        tap(VK_RIGHT);
        tap(VK_ESCAPE);
        oda::test::dispatch_platform_events();
        check(!MfxMenuActive(), "Alt menu-bar navigation and Escape");
        tap(VK_F10);
        tap(VK_DOWN);
        tap(VK_ESCAPE);
        tap(VK_ESCAPE);
        oda::test::dispatch_platform_events();
        check(!MfxMenuActive() && !g_mfxCapture && g_mfxFocus == previous,
              "escaping popup then bar preserves game focus and releases capture");
        tap(VK_F10);
        pointer(MFXPLAT_EV_LDOWN, 490, 180);
        pointer(MFXPLAT_EV_LUP, 490, 180);
        oda::test::dispatch_platform_events();
        check(!MfxMenuActive(), "mouse click outside keyboard-focused bar dismisses menu mode");
        keyboard(VK_MENU);
        tap('F');
        MFXPLATEVENT unfocus{};
        unfocus.nType = MFXPLAT_EV_UNFOCUS;
        oda::test::queue_platform_event(unfocus);
        oda::test::dispatch_platform_events();
        check(!MfxMenuActive() && !g_mfxCapture && !g_mfxKeyState[VK_MENU],
              "losing native focus cancels menu and held Alt state");
        PostQuitMessage(0);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(KeyboardFrame, CFrameWnd)
    ON_COMMAND(0x9001, OnAction)
    ON_COMMAND(0x9002, OnCheck)
END_MESSAGE_MAP()

void keyboard_routing()
{
    Bytes menu(4);
    append_word(menu, 0x10);
    text(menu, "&File");
    append_word(menu, 0);
    append_word(menu, 0x9003);
    text(menu, "&Disabled");
    append_word(menu, 0);
    append_word(menu, 0x9001);
    text(menu, "&Open");
    append_word(menu, 0);
    append_word(menu, 0x9001);
    text(menu, "&Duplicate one");
    append_word(menu, 0);
    append_word(menu, 0x9001);
    text(menu, "&Duplicate two");
    append_word(menu, 0x80);
    append_word(menu, 0);
    text(menu, "");
    append_word(menu, 0x90);
    text(menu, "&Options");
    append_word(menu, 0x80);
    append_word(menu, 0x9001);
    text(menu, "&Other");
    MfxResourceScope resources(
        oda::ExecutableResources::parse(ne({{4, 2, {}, menu}, {5, 112, {}, keyboard_template()}})));
    const auto root = std::filesystem::temp_directory_path() /
                      ("mfx-keyboard-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(root / "assets");
    MfxRuntimeScope files(root / "assets", root / "state", "TEST.EXE");
    CWinApp app("Synthetic keyboard routing");
    auto *frame = new KeyboardFrame;
    auto *view = new KeyboardView;
    const RECT client{0, 0, 525, 240};
    check(
        frame->Create(nullptr, "Frame", WS_VISIBLE, client, nullptr, 1) &&
            view->Create(nullptr, "View", WS_VISIBLE | WS_CHILD, client, frame, AFX_IDW_PANE_FIRST),
        "keyboard input window graph");
    frame->SetActiveView(view, FALSE);
    app.m_pMainWnd = frame;
    oda::test::interactivePlatform = true;
    frame->PostMessage(WM_COMMAND, 0x9002);
    check(app.Run() == 0 && menuActions == 4 && !MfxRootWnd(),
          "keyboard-only compatibility sequence completes");
    std::filesystem::remove(root / "state" / "key&board.wld");
    std::filesystem::remove(root / "state");
    std::filesystem::remove(root / "assets");
    std::filesystem::remove(root);
}
} // namespace

// Spanish editions get the captions and S/N keys a Spanish Windows message box would have.
bool spanishCaption = false;
class SpanishFrame : public CFrameWnd
{
  public:
    void OnCheck()
    {
        oda::test::platformIdleProbe = [] {
            spanishCaption =
                MfxIsWnd(g_mfxFocus) && g_mfxFocus->text && !std::strcmp(g_mfxFocus->text, "S\xED");
            tap('S');
            oda::test::platformIdleProbe = nullptr;
        };
        check(AfxMessageBox("\xBFSalir?", MB_YESNO) == IDYES && spanishCaption,
              "Spanish message box shows S\xED and accepts S");
        PostQuitMessage(0);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(SpanishFrame, CFrameWnd)
    ON_COMMAND(0x9003, OnCheck)
END_MESSAGE_MAP()

void spanish_message_box()
{
    const auto root = std::filesystem::temp_directory_path() /
                      ("mfx-spanish-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(root / "assets");
    {
        MfxRuntimeScope files(root / "assets", root / "state", "TEST.EXE", oda::Language::spanish);
        CWinApp app("Synthetic Spanish message box");
        auto *frame = new SpanishFrame;
        const RECT client{0, 0, 525, 240};
        check(frame->Create(nullptr, "Frame", WS_VISIBLE, client, nullptr, 1),
              "Spanish message box frame");
        app.m_pMainWnd = frame;
        oda::test::interactivePlatform = true;
        frame->PostMessage(WM_COMMAND, 0x9003);
        check(app.Run() == 0 && spanishCaption, "Spanish message box sequence completes");
    }
    std::filesystem::remove_all(root);
}

int main(int argc, char **argv)
{
    try {
        if (argc == 2 && !std::strcmp(argv[1], "--keyboard"))
            keyboard_routing();
        else if (argc == 2 && !std::strcmp(argv[1], "--modal"))
            modal_routing();
        else if (argc == 2 && !std::strcmp(argv[1], "--spanish"))
            spanish_message_box();
        else {
            check(argc == 1, "Usage: microfx_input_tests [--modal|--keyboard|--spanish]");
            input_routing();
        }
        std::cout << "Platform click routing passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
