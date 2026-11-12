#include <iostream>
#include <stdexcept>

#include "executable_resources.h"
#include "resource_fixtures.h"
#include <afxwin.h>
#include <microfx.h>
#include <mfxfonts.h>
#include <mfxresources.h>
#include <mfxwave.h>
#include "mfxwnd.h"

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

class Frame : public CFrameWnd
{
  public:
    int commands = 0;
    void OnTestCommand() { ++commands; }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Frame, CFrameWnd)
    ON_COMMAND(0x9001, OnTestCommand)
END_MESSAGE_MAP()

class View : public CView
{
  public:
    int paints = 0, timers = 0;
    int control_focus = 0;
    bool inputBeforeNextTimer = false;
    UINT key = 0, repeats = 0, flags = 0, timer_id = 0;
    CPoint mouse;
    void OnDraw(CDC *dc)
    {
        ++paints;
        const auto font = ::SelectObject(dc->m_hDC, ::GetStockObject(DEFAULT_GUI_FONT));
        ::SetTextColor(dc->m_hDC, RGB(255, 255, 255));
        ::SetBkMode(dc->m_hDC, TRANSPARENT);
        check(::TextOutA(dc->m_hDC, 0, 0, "A", 1), "view text paint");
        ::SelectObject(dc->m_hDC, font);
    }
    void OnKeyDown(UINT value, UINT count, UINT modifiers)
    {
        key = value;
        repeats = count;
        flags = modifiers;
    }
    void OnMouseMove(UINT, CPoint point) { mouse = point; }
    void OnTimer(UINT id)
    {
        ++timers;
        timer_id = id;
        if (id == 10) {
            KillTimer(id);
            PostMessage(WM_KEYDOWN, VK_UP, 1);
        } else if (id == 11) {
            inputBeforeNextTimer = key == VK_UP;
            KillTimer(id);
        }
    }
    UINT OnGetDlgCode() { return DLGC_WANTARROWS; }
    void OnControlFocus() { ++control_focus; }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(View, CView)
    ON_WM_KEYDOWN()
    ON_WM_MOUSEMOVE()
    ON_WM_TIMER()
    ON_WM_GETDLGCODE()
    ON_EN_SETFOCUS(77, OnControlFocus)
END_MESSAGE_MAP()

class ValidatedDialog : public CDialog
{
  public:
    int value = 20;
    void DoDataExchange(CDataExchange *exchange) override { DDV_MinMaxInt(exchange, value, 1, 10); }
};

void window_lifecycle()
{
    using namespace resource_fixture;
    Bytes menu(4);
    append_word(menu, 0x90);
    text(menu, "File");
    append_word(menu, 0x80);
    append_word(menu, 0x9001);
    text(menu, "Action");
    Bytes dialog;
    append_dword(dialog, 0x40);
    dialog.push_back(1);
    for (auto value : {0, 0, 80, 20})
        append_word(dialog, value);
    dialog.push_back(0);
    dialog.push_back(0);
    text(dialog, "Loading");
    append_word(dialog, 8);
    text(dialog, "System");
    for (auto value : {2, 2, 70, 12, 128})
        append_word(dialog, value);
    append_dword(dialog, 0x50000000);
    dialog.push_back(0x82);
    text(dialog, "Wait");
    dialog.push_back(0);
    MfxResourceScope resources(
        oda::ExecutableResources::parse(ne({{4, 2, {}, menu}, {5, 111, {}, dialog}})));
    CWinApp app("Synthetic microfx window");
    Frame frame;
    View view;
    const RECT rectangle{0, 0, 525, 32};
    check(frame.Create(nullptr, "Frame", WS_VISIBLE, rectangle, nullptr, 1), "frame creation");
    app.m_pMainWnd = &frame;
    check(
        view.Create(nullptr, "View", WS_VISIBLE | WS_CHILD, rectangle, &frame, AFX_IDW_PANE_FIRST),
        "view creation");
    frame.SetActiveView(&view, FALSE);
    check(view.GetParent() == &frame && frame.GetActiveView() == &view,
          "native HWND parent/view wiring");

    view.SendMessage(WM_KEYDOWN, 'A', MAKELONG(2, 3));
    check(view.key == 'A' && view.repeats == 2 && view.flags == 3,
          "message-map key argument decoding");
    view.SendMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELONG(static_cast<WORD>(-3), 5));
    check(view.mouse.x == -3 && view.mouse.y == 5, "signed mouse message coordinates");
    view.SendMessage(WM_COMMAND, 0x9001, 0);
    check(frame.commands == 1, "view-to-frame command routing");
    check(view.SendMessage(WM_GETDLGCODE) == DLGC_WANTARROWS,
          "dialog-key query must return the actual UINT handler result");
    view.SendMessage(WM_COMMAND, MAKELONG(77, EN_SETFOCUS));
    check(view.control_focus == 1, "edit focus notifications preserve command/control IDs");

    check(frame.PostMessage(WM_COMMAND, 0x9001, 0), "posting a frame command");
    check(view.PostMessage(WM_KEYDOWN, 'B', MAKELONG(4, 6)), "posting view input");
    MSG message{};
    check(PeekMessageA(&message, frame.m_hWnd, WM_KEYDOWN, WM_KEYDOWN, PM_NOREMOVE) &&
              message.hwnd == view.m_hWnd && message.wParam == 'B',
          "non-removing message peek must filter descendants without draining the queue");
    check(MfxGetPostedMsg(&message) && message.hwnd == frame.m_hWnd, "posted command FIFO");
    DispatchMessageA(&message);
    check(MfxGetPostedMsg(&message) && message.hwnd == view.m_hWnd, "posted input FIFO");
    DispatchMessageA(&message);
    check(frame.commands == 2 && view.key == 'B' && view.repeats == 4 && view.flags == 6,
          "queued message dispatch");
    check(!MfxGetPostedMsg(&message), "posted queue drained");
    view.PostMessage(WM_KEYDOWN, 'C', 0);
    frame.PostMessage(WM_COMMAND, 0x9001, 0);
    check(PeekMessageA(&message, frame.m_hWnd, WM_COMMAND, WM_COMMAND, PM_REMOVE) &&
              message.hwnd == frame.m_hWnd,
          "filtered message removal must retrieve the matching command");
    check(MfxGetPostedMsg(&message) && message.wParam == 'C' && !MfxGetPostedMsg(&message),
          "filtered removal must preserve unmatched FIFO messages");

    view.Invalidate();
    view.UpdateWindow();
    view.UpdateWindow();
    MFXDIB screen{};
    check(view.paints == 1 && MfxGetDCDib(::GetDC(view.m_hWnd), &screen),
          "dirty view paints once into screen DIB");
    check(screen.pBits[2 * MfxDIBPitch(&screen) + 1] == 255,
          "window paint uses actual bitmap glyphs");
    MfxMenuInit();
    MFXDIB chrome{};
    check(MfxMenuGetChromeDib(&chrome) && chrome.nWidth == screen.nWidth &&
              MfxDIBPitch(&chrome) == 528,
          "menu chrome must retain logical width so composition cannot silently omit it");
    MfxMenuHandleMouse(WM_LBUTTONDOWN, 10, 8);
    g_mfxCursorPos = {20, 10};
    const auto popup = MfxWndFromPoint(g_mfxCursorPos);
    check(popup && MfxMenuActive(), "menu popup creation");
    PostMessageA(popup, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(20, 10));
    PostMessageA(popup, WM_LBUTTONUP, 0, MAKELPARAM(20, 10));
    check(MfxGetPostedMsg(&message) && message.hwnd == popup, "menu click delivery");
    DispatchMessageA(&message);
    check(MfxIsWnd(popup) && MfxMenuActive(), "menu must keep capture until selection release");
    check(MfxGetPostedMsg(&message) && message.hwnd == popup && message.message == WM_LBUTTONUP,
          "menu selection release delivery");
    DispatchMessageA(&message);
    check(!MfxIsWnd(popup) && !MfxMenuActive(), "menu click destroys its popup");
    check(DispatchMessageA(&message) == 0, "dispatch must reject already destroyed windows");
    check(MfxGetPostedMsg(&message) && message.hwnd == frame.m_hWnd &&
              message.message == WM_COMMAND && message.wParam == 0x9001,
          "popup release must post the selected command after closing");
    DispatchMessageA(&message);
    check(frame.commands == 3 && !MfxGetPostedMsg(&message),
          "menu command dispatch and queue drain");
    MfxPaintIfDirty();
    {
        const auto paints = view.paints;
        CDialog progress(111, &view);
        check(progress.Create(111, &view) && progress.GetDlgItem(128),
              "modeless dialogs must construct real resource controls");
        progress.GetDlgItem(128)->SetWindowText("Loaded");
        MfxPaintIfDirty();
        check(view.paints == paints, "modeless creation must not re-enter game drawing");
        check(progress.DestroyWindow() && !progress.m_hWnd && !progress.m_mfxDialogState,
              "modeless destruction must release child objects and fonts");
        MfxPaintIfDirty();
        check(view.paints == paints, "modeless teardown must not force an unrelated view paint");
        check(progress.Create(111, &view), "destroyed modeless dialog can be recreated");
    }
    {
        CDialog modal(111, &view);
        check(modal.DoModal() == IDCANCEL && !modal.m_hWnd && !modal.m_mfxDialogState,
              "headless modal cancellation must release the same dialog resources");
    }
    {
        ValidatedDialog input;
        input.m_nModalResult = -1;
        input.OnOK();
        check(input.m_nModalResult == -1, "invalid dialog input must not close with IDOK");
        input.value = 5;
        input.OnOK();
        check(input.m_nModalResult == IDOK, "valid dialog input must complete normally");
    }

    auto *dc = view.GetDC();
    CFont font;
    LOGFONT requested{};
    requested.lfHeight = -14;
    requested.lfWeight = 400;
    check(font.CreateFontIndirect(&requested), "native MFC font creation");
    auto *old_font = dc->SelectObject(&font);
    check(old_font && old_font->m_hObject == GetStockObject(SYSTEM_FONT),
          "new DC carries a real stock font");
    const auto original_font = old_font->m_hObject;
    for (int i = 0; i < 40; ++i) {
        CPen pen(PS_SOLID, 1, RGB(i, i, i));
        auto *previous = dc->SelectObject(&pen);
        dc->SelectObject(previous);
    }
    check(old_font->m_hObject == original_font,
          "nested GDI selections must not recycle a saved wrapper");
    dc->SelectObject(old_font);
    view.ReleaseDC(dc);

    check(view.SetTimer(7, 10, nullptr) == 7, "timer registration");
    Sleep(20);
    check(MfxNextDueTimer(&message) && message.hwnd == view.m_hWnd && message.wParam == 7,
          "timer targets correct view");
    DispatchMessageA(&message);
    check(view.timers == 1 && view.timer_id == 7, "timer message-map dispatch");
    check(view.KillTimer(7) && !MfxNextDueTimer(&message), "cancelled timer stops delivery");
    view.key = 0;
    check(view.SetTimer(10, 10, nullptr) == 10 && view.SetTimer(11, 10, nullptr) == 11,
          "overdue timer input-priority fixtures");
    Sleep(20);
    MfxPumpTimers();
    while (PeekMessageA(&message, nullptr, 0, 0, PM_REMOVE))
        DispatchMessageA(&message);
    MfxPumpTimers();
    check(view.inputBeforeNextTimer,
          "input posted by a timer handler must run before another overdue timer");

    check(app.Run() == 0 && !MfxPumpIsUp(),
          "explicit null backend does not pretend a display exists");
    check(WaveMixInit() == 0, "explicit null audio backend reports no device");
    CEdit child;
    check(child.Create(WS_CHILD, rectangle, &view, 99), "owned child control creation");
    view.SetFocus();
    view.SetCapture();
    view.SetTimer(8, 10, nullptr);
    frame.SetActiveView(nullptr, FALSE);
    check(view.DestroyWindow() && view.m_hWnd == nullptr, "view window teardown");
    check(child.m_hWnd == nullptr,
          "parent teardown destroys child HWNDs before member objects disappear");
    check(!g_mfxFocus && !g_mfxCapture, "teardown releases input ownership");
    Sleep(20);
    check(!MfxNextDueTimer(&message), "teardown removes owned timers");
    check(frame.DestroyWindow() && !MfxRootWnd(), "frame window teardown");
    app.m_pMainWnd = nullptr;
}
} // namespace

int main()
{
    try {
        window_lifecycle();
        std::cout << "Microfx window layer passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
