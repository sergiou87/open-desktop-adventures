#include "executable_resources.h"
#include "resource_fixtures.h"

#include <algorithm>
#include <iostream>
#include <vector>
#include <stdexcept>

#include <afxwin.h>
#include <microfx.h>
#include <mfxresources.h>
#include "mfxwnd.h"

namespace
{
using namespace resource_fixture;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

Bytes dialog_template()
{
    Bytes bytes;
    append_dword(bytes, 0x90000040);
    bytes.push_back(4);
    for (auto value : {0, 0, 100, 50})
        append_word(bytes, value);
    bytes.push_back(0);
    bytes.push_back(0);
    text(bytes, "Typed dialog");
    append_word(bytes, 8);
    text(bytes, "System");
    auto control = [&](int x, int y, int width, int height, int id, DWORD style, BYTE atom,
                       const char *caption) {
        for (auto value : {x, y, width, height, id})
            append_word(bytes, value);
        append_dword(bytes, style);
        bytes.push_back(atom);
        text(bytes, caption);
        bytes.push_back(0);
    };
    control(2, 2, 90, 20, 128, 0x50000804, 0x81, "");
    control(2, 25, 70, 10, 129, 0x50010000, 0x84, "");
    control(76, 25, 16, 14, 130, 0x5001000b, 0x80, "TEST");
    control(2, 36, 40, 14, 132, 0x50010001, 0x80, "A");
    return bytes;
}

Bytes button_bitmap()
{
    Bytes bitmap(40 + 8 + 4 * 6, 1);
    for (int i = 0; i < 48; ++i)
        bitmap[i] = 0;
    dword(bitmap, 0, 40);
    dword(bitmap, 4, 4);
    dword(bitmap, 8, 6);
    word(bitmap, 12, 1);
    word(bitmap, 14, 8);
    dword(bitmap, 32, 2);
    bitmap[44] = bitmap[45] = bitmap[46] = 255;
    return bitmap;
}

class View : public CView
{
  public:
    void OnDraw(CDC *) override {}
};

class Dialog : public CDialog
{
  public:
    UINT scrollCode = 0;
    CScrollBar *sender = nullptr;
    bool relocate = false;
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        if (relocate) SetWindowPos(nullptr, 10, 10, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        return TRUE;
    }
    void OnHScroll(UINT code, UINT, CScrollBar *scroll)
    {
        scrollCode = code;
        sender = scroll;
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Dialog, CDialog)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

class ArrowButton : public CButton
{
  public:
    int arrows = 0;
    UINT OnGetDlgCode() { return DLGC_WANTARROWS; }
    void OnKeyDown(UINT key, UINT, UINT)
    {
        if (key == VK_UP || key == VK_DOWN) ++arrows;
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(ArrowButton, CButton)
    ON_WM_GETDLGCODE()
    ON_WM_KEYDOWN()
END_MESSAGE_MAP()

class KeyOwner : public CWnd
{
  public:
    UINT code = DLGC_WANTTAB | DLGC_WANTARROWS;
    int messages = 0;
    LRESULT MfxCtlProc(UINT message, WPARAM, LPARAM) override
    {
        if (message == WM_GETDLGCODE) return code;
        if (message == WM_KEYDOWN || message == WM_CHAR) ++messages;
        return 0;
    }
};

void button_focus()
{
    CFrameWnd frame;
    const RECT client{0, 0, 240, 100};
    check(frame.Create(nullptr, "Button focus", WS_VISIBLE, client, nullptr, 1),
          "button focus owner");
    const auto dc = MfxScreenDC();
    const auto font = ::CreateFontA(-8, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, 0, 0,
                                    0, 0, "MS Sans Serif");
    const auto oldFont = ::SelectObject(dc, font);
    TEXTMETRIC metrics{};
    ::GetTextMetricsA(dc, &metrics);
    for (const DWORD style : {BS_PUSHBUTTON, BS_DEFPUSHBUTTON})
        for (const RECT bounds : {RECT{10, 20, 130, 52}, RECT{10, 20, 45, 37}}) {
            CButton button;
            check(button.Create("&Yes", WS_VISIBLE | WS_CHILD | style, bounds, &frame, 101),
                  "caption focus button");
            button.SendMessage(WM_SETFONT, (WPARAM)font, FALSE);
            for (const char *caption : {"&Yes", "&Longer label", ""}) {
                button.SetWindowText(caption);
                SIZE size{};
                const auto label = MfxStripMnemonic(CString(caption));
                ::GetTextExtentPoint32A(dc, label, label.GetLength(), &size);
                for (const bool pushed : {false, true}) {
                    ::SetFocus(nullptr);
                    button.SendMessage(BM_SETSTATE, pushed, 0);
                    std::vector<COLORREF> before;
                    for (int y = bounds.top; y < bounds.bottom; ++y)
                        for (int x = bounds.left; x < bounds.right; ++x)
                            before.push_back(::GetPixel(dc, x, y));
                    ::SetFocus(button.m_hWnd);
                    const int inset = style == BS_DEFPUSHBUTTON ? 1 : 0;
                    const RECT face{bounds.left + inset, bounds.top + inset, bounds.right - inset,
                                    bounds.bottom - inset};
                    const int textX = face.left + (face.right - face.left - size.cx) / 2 + pushed;
                    const int textY =
                        face.top + (face.bottom - face.top - metrics.tmHeight) / 2 + pushed;
                    const RECT focus{std::max(face.left + 1, textX - 1),
                                     std::max(face.top + 1, textY - 1),
                                     std::min(face.right - 1, textX + size.cx + 1),
                                     std::min(face.bottom - 1, textY + metrics.tmHeight + 1)};
                    bool changed = false;
                    std::size_t pixel = 0;
                    for (int y = bounds.top; y < bounds.bottom; ++y)
                        for (int x = bounds.left; x < bounds.right; ++x, ++pixel) {
                            const bool edge = !label.IsEmpty() && x >= focus.left &&
                                              x < focus.right && y >= focus.top &&
                                              y < focus.bottom &&
                                              (x == focus.left || x == focus.right - 1 ||
                                               y == focus.top || y == focus.bottom - 1);
                            const auto expected = edge && !((x + y) & 1)
                                                      ? ::GetSysColor(COLOR_BTNTEXT)
                                                      : before[pixel];
                            const auto actual = ::GetPixel(dc, x, y);
                            check(actual == expected,
                                  "button focus must tightly surround caption, not button face");
                            changed |= actual != before[pixel];
                        }
                    check(changed == !label.IsEmpty(),
                          "nonempty caption gets visible focus outline");
                }
            }
            button.DestroyWindow();
        }
    ::SelectObject(dc, oldFont);
    ::DeleteObject(font);
    frame.DestroyWindow();
    MfxResetWindowSession();
}

void keyboard_controls()
{
    CFrameWnd frame;
    View view;
    const RECT client{0, 0, 525, 200};
    check(
        frame.Create(nullptr, "Frame", WS_VISIBLE, client, nullptr, 1) &&
            view.Create(nullptr, "View", WS_VISIBLE | WS_CHILD, client, &frame, AFX_IDW_PANE_FIRST),
        "keyboard control owner");
    frame.SetActiveView(&view, FALSE);
    {
        Dialog dialog;
        check(dialog.CWnd::Create(nullptr, nullptr, WS_CHILD | WS_VISIBLE, client, &view, 100),
              "keyboard dialog");
        CButton first, disabled, hidden, last;
        const RECT buttonBounds{10, 10, 110, 30};
        check(first.Create("&First", WS_VISIBLE | WS_TABSTOP | WS_GROUP, buttonBounds, &dialog,
                           101) &&
                  disabled.Create("Disabled",
                                  WS_VISIBLE | WS_TABSTOP | WS_DISABLED | BS_DEFPUSHBUTTON,
                                  buttonBounds, &dialog, IDOK) &&
                  hidden.Create("Hidden", WS_TABSTOP, buttonBounds, &dialog, 103) &&
                  last.Create("&Last", WS_VISIBLE | WS_TABSTOP, buttonBounds, &dialog, 104),
              "keyboard push buttons");
        auto press = [&](UINT key, UINT message = WM_KEYDOWN) {
            MSG input{};
            input.hwnd = dialog.m_hWnd;
            input.message = message;
            input.wParam = key;
            if (!MfxDialogKey(dialog.m_hWnd, &input)) DispatchMessage(&input);
        };
        ::SetFocus(first.m_hWnd);
        press(VK_TAB);
        check(g_mfxFocus == last.m_hWnd, "Tab skips disabled/hidden controls");
        press(VK_TAB);
        check(g_mfxFocus == first.m_hWnd, "Tab wraps in resource order");
        g_mfxKeyState[VK_SHIFT] = 0x80;
        press(VK_TAB);
        g_mfxKeyState[VK_SHIFT] = 0;
        check(g_mfxFocus == last.m_hWnd, "Shift+Tab traverses backwards");
        press(VK_LEFT);
        check(g_mfxFocus == first.m_hWnd, "button arrows stay in their control group");
        press(VK_SPACE);
        check(first.GetState() & BST_PUSHED, "Space visibly presses focused button");
        press(VK_SPACE);
        press(VK_SPACE, WM_KEYUP);
        MSG clicked{};
        check(MfxGetPostedMsg(&clicked) && clicked.message == WM_COMMAND &&
                  LOWORD(clicked.wParam) == 101 && clicked.hwnd == dialog.m_hWnd &&
                  !MfxGetPostedMsg(&clicked) && !(first.GetState() & BST_PUSHED),
              "Space repeat emits one original BN_CLICKED on release");
        press(VK_SPACE);
        ::SetFocus(last.m_hWnd);
        press(VK_SPACE, WM_KEYUP);
        check(!(first.GetState() & BST_PUSHED) && !MfxGetPostedMsg(&clicked),
              "losing focus cancels held keyboard button without click");
        press(VK_RETURN);
        check(MfxGetPostedMsg(&clicked) && LOWORD(clicked.wParam) == 104,
              "Enter activates focused push button rather than default");
        ::SetFocus(dialog.m_hWnd);
        press(VK_RETURN);
        check(!MfxGetPostedMsg(&clicked), "Enter must not bypass disabled default button");
        disabled.EnableWindow(TRUE);
        press(VK_RETURN);
        check(MfxGetPostedMsg(&clicked) && LOWORD(clicked.wParam) == IDOK,
              "enabled default button receives original command");
        g_mfxKeyState[VK_MENU] = 0x80;
        press('L');
        g_mfxKeyState[VK_MENU] = 0;
        check(g_mfxFocus == last.m_hWnd && MfxGetPostedMsg(&clicked) &&
                  LOWORD(clicked.wParam) == 104,
              "Alt mnemonic focuses and activates matching button");
        check(MfxStripMnemonic("Rock && &Roll") == "Rock & Roll" &&
                  MfxMnemonic("Rock && &Roll") == 'R',
              "escaped ampersands are not mnemonic markers");
        CScrollBar scroll;
        const RECT scrollBounds{10, 40, 200, 56};
        check(scroll.Create(WS_VISIBLE | WS_TABSTOP | WS_GROUP, scrollBounds, &dialog, 105),
              "keyboard scrollbar");
        ::SetFocus(scroll.m_hWnd);
        for (const auto key : {VK_LEFT, VK_RIGHT, VK_PRIOR, VK_NEXT, VK_HOME, VK_END}) {
            press(key);
            check(g_mfxFocus == scroll.m_hWnd && dialog.sender == &scroll,
                  "scrollbar receives keys through original parent handler");
            const UINT expected = key == VK_LEFT    ? SB_LINEUP
                                  : key == VK_RIGHT ? SB_LINEDOWN
                                  : key == VK_PRIOR ? SB_PAGEUP
                                  : key == VK_NEXT  ? SB_PAGEDOWN
                                  : key == VK_HOME  ? SB_TOP
                                                    : SB_BOTTOM;
            check(dialog.scrollCode == expected, "scrollbar keyboard notification code");
            press(key, WM_KEYUP);
            check(dialog.scrollCode == SB_ENDSCROLL, "scrollbar release ends scrolling");
        }
        ArrowButton speech;
        check(speech.Create("Speech", WS_VISIBLE | WS_TABSTOP, buttonBounds, &dialog, 106),
              "original-style speech button");
        ::SetFocus(speech.m_hWnd);
        press(VK_UP);
        press(VK_DOWN);
        check(speech.arrows == 2 && g_mfxFocus == speech.m_hWnd,
              "DLGC_WANTARROWS preserves original speech handlers");
        KeyOwner keyOwner;
        check(keyOwner.Create(nullptr, nullptr, WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_GROUP,
                              buttonBounds, &dialog, 107),
              "control-owned keyboard fixture");
        keyOwner.SetFocus();
        press(VK_TAB);
        press(VK_TAB, WM_CHAR);
        check(keyOwner.messages == 2 && g_mfxFocus == keyOwner.m_hWnd,
              "DLGC_WANTTAB receives both key and character without dialog navigation");
        keyOwner.code = DLGC_WANTALLKEYS;
        press(VK_RETURN);
        press(VK_ESCAPE);
        check(keyOwner.messages == 4 && !MfxGetPostedMsg(&clicked),
              "DLGC_WANTMESSAGE prevents default/cancel interception");
        first.SetFocus();
        press(VK_SPACE);
        first.EnableWindow(FALSE);
        check(!(first.GetState() & BST_PUSHED) && g_mfxFocus != first.m_hWnd,
              "disabling focused keyboard button cancels press and moves focus");
        press(VK_SPACE, WM_KEYUP);
        check(!MfxGetPostedMsg(&clicked), "disabled Space release cannot activate button");
        CButton cancel;
        check(cancel.Create("Cancel", WS_VISIBLE | WS_DISABLED | WS_TABSTOP, buttonBounds, &dialog,
                            IDCANCEL),
              "disabled cancel fixture");
        last.SetFocus();
        press(VK_ESCAPE);
        check(!MfxGetPostedMsg(&clicked), "Escape respects disabled cancel");
        cancel.EnableWindow(TRUE);
        press(VK_ESCAPE);
        check(MfxGetPostedMsg(&clicked) && LOWORD(clicked.wParam) == IDCANCEL,
              "Escape invokes enabled original cancel command");
        dialog.DestroyWindow();
    }
    view.DestroyWindow();
    frame.DestroyWindow();
    MfxResetWindowSession();
}

void typed_controls()
{
    const auto bitmap = button_bitmap();
    const auto face = [&](BYTE gray) {
        auto value = bitmap;
        value[44] = value[45] = value[46] = gray;
        return value;
    };
    MfxResourceScope resources(oda::ExecutableResources::parse(ne({
        {5, 111, {}, dialog_template()},
        {2, 0, "TESTU", bitmap},
        {2, 0, "TESTD", face(120)},
        {2, 0, "TESTF", face(200)},
        {2, 0, "TESTX", face(80)},
    })));
    CFrameWnd frame;
    View view;
    const RECT bounds{0, 0, 525, 200};
    check(frame.Create(nullptr, "Frame", WS_VISIBLE, bounds, nullptr, 1), "frame creation");
    check(view.Create(nullptr, "View", WS_VISIBLE | WS_CHILD, bounds, &frame, AFX_IDW_PANE_FIRST),
          "view creation");
    frame.SetActiveView(&view, FALSE);
    {
        Dialog dialog;
        check(dialog.Create(111, &view), "resource dialog creation");
        auto *edit = dynamic_cast<CEdit *>(dialog.GetDlgItem(128));
        auto *scroll = dynamic_cast<CScrollBar *>(dialog.GetDlgItem(129));
        auto *button = dynamic_cast<CButton *>(dialog.GetDlgItem(130));
        check(edit && scroll && button, "resource controls must have their actual MFC types");
        auto *plainButton = dynamic_cast<CButton *>(dialog.GetDlgItem(132));
        check(plainButton, "ordinary typed button creation");
        CString caption;
        plainButton->GetWindowText(caption);
        check(caption == "A", "ordinary button text retrieval");
        plainButton->MfxCtlPaint();
        RECT buttonBounds{};
        plainButton->GetWindowRect(&buttonBounds);
        bool textVisible = false;
        for (int y = buttonBounds.top + 3; y < buttonBounds.bottom - 3; ++y)
            for (int x = buttonBounds.left + 3; x < buttonBounds.right - 3; ++x)
                textVisible |= ::GetPixel(MfxScreenDC(), x, y) == RGB(0, 0, 0);
        check(textVisible, "button caption must not disappear into its face color");
        CString value("First line\nSecond line\nThird line");
        CDataExchange write(&dialog, FALSE);
        DDX_Text(&write, 128, value);
        check(edit->GetLineCount() >= 3, "typed edit retains wrapping and line counts");
        CString returned;
        CDataExchange read(&dialog, TRUE);
        DDX_Text(&read, 128, returned);
        check(returned == value, "dialog data exchange must round-trip actual control text");
        {
            const auto font = reinterpret_cast<HFONT>(edit->SendMessage(WM_GETFONT));
            const auto dc = ::GetDC(edit->m_hWnd);
            const auto oldFont = ::SelectObject(dc, font);
            SIZE word{};
            check(::GetTextExtentPoint32A(dc, "Road", 4, &word), "edit boundary word extent");
            ::SelectObject(dc, oldFont);
            ::ReleaseDC(edit->m_hWnd, dc);
            CEdit edge;
            const RECT bounds{0, 0, word.cx - 1, 26};
            check(edge.Create(WS_CHILD | ES_MULTILINE | ES_READONLY, bounds, &dialog, 194),
                  "Win3.1 edit right-boundary fixture");
            edge.SendMessage(WM_SETFONT, (WPARAM)font, FALSE);
            edge.SetWindowText("Road next");
            check(edge.GetLineCount() == 2 && edge.m_mfxLineLen[0] == 4,
                  "Win3.1 wrapping must keep a word fitting the inclusive right boundary");
            edge.MoveWindow(0, 0, word.cx - 2, 26, FALSE);
            check(edge.GetLineCount() > 2 && edge.m_mfxLineLen[0] == 3,
                  "Win3.1 wrapping must still break a word extending beyond the right boundary");
        }
        {
            CEdit clipped;
            const RECT tiny{5, 5, 7, 7};
            check(clipped.Create(WS_CHILD | WS_VISIBLE | ES_READONLY, tiny, &view, 190),
                  "tiny read-only text control");
            clipped.SendMessage(WM_SETFONT, (WPARAM)::GetStockObject(DEFAULT_GUI_FONT), FALSE);
            MFXDIB pixels{};
            check(MfxGetDCDib(MfxScreenDC(), &pixels), "text clipping framebuffer");
            const auto pitch = MfxDIBPitch(&pixels);
            const std::vector<BYTE> before(pixels.pBits, pixels.pBits + pitch * pixels.nHeight);
            clipped.SetWindowText("A");
            for (int y = 0; y < 15; ++y)
                for (int x = 0; x < 15; ++x)
                    if (x < tiny.left || x >= tiny.right || y < tiny.top || y >= tiny.bottom)
                        check(pixels.pBits[y * pitch + x] == before[y * pitch + x],
                              "edit glyphs must be clipped to the control client rectangle");
        }
        RECT dialogBounds{};
        dialog.GetWindowRect(&dialogBounds);
        CWnd child;
        const RECT initial{dialogBounds.left + 2, dialogBounds.top + 2, dialogBounds.left + 10,
                           dialogBounds.top + 10};
        check(child.Create(nullptr, nullptr, WS_CHILD, initial, &dialog, 131),
              "window-client drawing fixture");
        child.MoveWindow(4, 6, 8, 8, FALSE);
        RECT childBounds{};
        child.GetWindowRect(&childBounds);
        check(childBounds.left == dialogBounds.left + 4 && childBounds.top == dialogBounds.top + 6,
              "child positioning must translate parent-client coordinates");
        POINT point{0, 0};
        child.ClientToScreen(&point);
        check(point.x == childBounds.left && point.y == childBounds.top,
              "client-to-screen conversion must preserve the window origin");
        child.ScreenToClient(&point);
        check(point.x == 0 && point.y == 0, "window coordinate conversions must round-trip");
        MFXDIB screen{}, client{};
        check(MfxGetDCDib(MfxScreenDC(), &screen) && MfxGetDCDib(::GetDC(child.m_hWnd), &client) &&
                  client.pPal == screen.pPal && MfxDIBPitch(&client) == MfxDIBPitch(&screen),
              "client DCs must alias the original pixels and live palette");
        ::SetPixel(::GetDC(child.m_hWnd), 1, 1, RGB(173, 173, 173));
        check(screen.pBits[(childBounds.top + 1) * MfxDIBPitch(&screen) + childBounds.left + 1] ==
                  173,
              "window-local drawing must land at the correct screen offset");
        const RGBQUAD changed{1, 2, 3, 0};
        ::SetDIBColorTable(MfxScreenDC(), 173, 1, &changed);
        check(::GetPixel(::GetDC(child.m_hWnd), 1, 1) == RGB(3, 2, 1),
              "existing client DCs must see later screen-palette changes");
        const auto clientDC = ::GetDC(child.m_hWnd);
        const auto temporary = ::CreateBitmap(1, 1, 1, 8, nullptr);
        check(temporary, "temporary client-DC selection");
        const auto clientBitmap = ::SelectObject(clientDC, temporary);
        BYTE raw = 0;
        check(clientBitmap && !::GetBitmapBits(static_cast<HBITMAP>(clientBitmap), 1, &raw) &&
                  !::SetBitmapBits(static_cast<HBITMAP>(clientBitmap), 1, &raw),
              "private client views must not expose raw pitch-sized bitmap transfers");
        ::SelectObject(clientDC, clientBitmap);
        ::DeleteObject(temporary);
        check(child.DestroyWindow(), "client DC metadata must follow window lifetime");
        scroll->SetScrollRange(1, 100, FALSE);
        scroll->SetScrollPos(50, FALSE);
        RECT rectangle{};
        scroll->GetWindowRect(&rectangle);
        scroll->SendMessage(WM_LBUTTONDOWN, 0, MAKELONG(rectangle.right - 2, rectangle.top + 2));
        check(dialog.sender == scroll && dialog.scrollCode == SB_LINERIGHT,
              "horizontal resource scrollbar must notify its typed parent handler");
        {
            CBitmapButton replacement;
            const auto handle = button->m_hWnd;
            check(replacement.AutoLoad(130, &dialog), "caption-based bitmap-button loading");
            check(!button->m_hWnd && replacement.m_hWnd == handle &&
                      dialog.GetDlgItem(130) == &replacement,
                  "subclassing must transfer HWND ownership to the user control");
            replacement.GetWindowRect(&rectangle);
            check(rectangle.right - rectangle.left == 4 && rectangle.bottom - rectangle.top == 6,
                  "bitmap-button dimensions must come from the actual resource");
            replacement.SetFocus();
            check(::GetPixel(MfxScreenDC(), rectangle.left, rectangle.top) == RGB(200, 200, 200),
                  "focused bitmap buttons must use their original focus face");
            replacement.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON,
                                    MAKELPARAM(rectangle.left, rectangle.top));
            check(::GetPixel(MfxScreenDC(), rectangle.left, rectangle.top) == RGB(120, 120, 120),
                  "pressed bitmap buttons must use the down face");
            replacement.EnableWindow(FALSE);
            replacement.SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(rectangle.left, rectangle.top));
            MSG pending{};
            check(::GetPixel(MfxScreenDC(), rectangle.left, rectangle.top) == RGB(80, 80, 80) &&
                      !replacement.m_mfxPushed && !g_mfxCapture &&
                      !PeekMessageA(&pending, nullptr, WM_COMMAND, WM_COMMAND, PM_NOREMOVE),
                  "disabling a pressed bitmap button must show its disabled face without clicking");
        }
        check(!dialog.GetDlgItem(130), "user-control destruction must not leave a dangling HWND");
        check(dialog.DestroyWindow(), "typed dialog teardown");
    }
    {
        CWnd discarded;
        CButton first, top;
        const RECT overlap{3, 3, 15, 15};
        check(discarded.Create(nullptr, nullptr, WS_CHILD | WS_VISIBLE, overlap, &view, 191) &&
                  first.Create("A", WS_CHILD | WS_VISIBLE, overlap, &view, 192) &&
                  top.Create("B", WS_CHILD | WS_VISIBLE, overlap, &view, 193),
              "overlapping control paint-order fixture");
        check(discarded.DestroyWindow() && MfxWndFromPoint({5, 5}) == top.m_hWnd,
              "destroying another window must preserve surviving control z-order");
    }
    {
        MFXDIB screen{};
        check(MfxGetDCDib(MfxScreenDC(), &screen), "dialog initialization framebuffer");
        const RECT clear{0, 0, screen.nWidth, screen.nHeight};
        ::FillRect(MfxScreenDC(), &clear, (HBRUSH)::GetStockObject(BLACK_BRUSH));
        const auto size = MfxDIBPitch(&screen) * screen.nHeight;
        const std::vector<BYTE> before(screen.pBits, screen.pBits + size);
        Dialog dialog;
        dialog.relocate = true;
        check(dialog.Create(111, &view), "relocated dialog initialization");
        RECT bounds{};
        dialog.GetWindowRect(&bounds);
        for (int y = 0; y < screen.nHeight; ++y)
            for (int x = 0; x < screen.nWidth; ++x)
                if (x < bounds.left || x >= bounds.right || y < bounds.top || y >= bounds.bottom)
                    check(
                        screen.pBits[y * MfxDIBPitch(&screen) + x] ==
                            before[y * MfxDIBPitch(&screen) + x],
                        "dialog construction must not leave controls painted at temporary positions");
        auto *button = dialog.GetDlgItem(132);
        RECT button_bounds{};
        button->GetWindowRect(&button_bounds);
        dialog.ShowWindow(SW_HIDE);
        const std::vector<BYTE> hidden(screen.pBits, screen.pBits + size);
        button->SetWindowText("Hidden");
        MfxPaintChildren();
        check(!button->IsWindowVisible() &&
                  MfxWndFromPoint({button_bounds.left + 1, button_bounds.top + 1}) !=
                      button->m_hWnd &&
                  std::equal(hidden.begin(), hidden.end(), screen.pBits),
              "hidden dialog descendants must neither paint nor intercept input");
        check(dialog.DestroyWindow(), "relocated dialog cleanup");
    }
    check(view.DestroyWindow() && frame.DestroyWindow(), "frame teardown");
}
} // namespace

int main()
{
    try {
        button_focus();
        keyboard_controls();
        typed_controls();
        std::cout << "Typed resource controls and bitmap-button ownership passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
