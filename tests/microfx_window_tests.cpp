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
    UINT key = 0, repeats = 0, flags = 0, timer_id = 0;
    CPoint mouse;
    void OnDraw(CDC *dc)
    {
        ++paints;
        ::SetTextColor(dc->m_hDC, RGB(255, 255, 255));
        ::SetBkMode(dc->m_hDC, TRANSPARENT);
        check(::TextOutA(dc->m_hDC, 0, 0, "A", 1), "view text paint");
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
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(View, CView)
    ON_WM_KEYDOWN()
    ON_WM_MOUSEMOVE()
    ON_WM_TIMER()
END_MESSAGE_MAP()

void window_lifecycle()
{
    using namespace resource_fixture;
    Bytes menu(4);
    append_word(menu, 0x90);
    text(menu, "File");
    append_word(menu, 0x80);
    append_word(menu, 0x9001);
    text(menu, "Action");
    MfxResourceScope resources(oda::ExecutableResources::parse(ne({{4, 2, {}, menu}})));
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

    check(frame.PostMessage(WM_COMMAND, 0x9001, 0), "posting a frame command");
    check(view.PostMessage(WM_KEYDOWN, 'B', MAKELONG(4, 6)), "posting view input");
    MSG message{};
    check(MfxGetPostedMsg(&message) && message.hwnd == frame.m_hWnd, "posted command FIFO");
    DispatchMessageA(&message);
    check(MfxGetPostedMsg(&message) && message.hwnd == view.m_hWnd, "posted input FIFO");
    DispatchMessageA(&message);
    check(frame.commands == 2 && view.key == 'B' && view.repeats == 4 && view.flags == 6,
          "queued message dispatch");
    check(!MfxGetPostedMsg(&message), "posted queue drained");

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
