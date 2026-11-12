#include "executable_resources.h"
#include "resource_fixtures.h"
#include "headless_picker.h"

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
    void OnDraw(CDC *) override {}
    void OnLButtonUp(UINT, CPoint) { ++releases; }
    void OnMouseMove(UINT flags, CPoint point)
    {
        if (modalAccepted)
            refreshedView =
                !(flags & MK_LBUTTON) && point.x == g_mfxCursorPos.x && point.y == g_mfxCursorPos.y;
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(View, CView)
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
} // namespace

int main(int argc, char **argv)
{
    try {
        if (argc == 2 && !std::strcmp(argv[1], "--modal"))
            modal_routing();
        else {
            check(argc == 1, "Usage: microfx_input_tests [--modal]");
            input_routing();
        }
        std::cout << "Platform click routing passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
