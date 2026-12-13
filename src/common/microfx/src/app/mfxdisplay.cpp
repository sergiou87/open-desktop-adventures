#include "mfxwnd.h"
#include <mfxpad.h>
#include <mfxplat.h>
#include <mfxruntime.h>
#include <microfx.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace
{

void draw_bevel(HDC dc, const RECT &r, bool sunken)
{
    const COLORREF hi = RGB(255, 255, 255);
    const COLORREF sh = RGB(128, 128, 128);
    const COLORREF topLeft = sunken ? sh : hi;
    const COLORREF botRight = sunken ? hi : sh;
    CBrush bTopLeft(topLeft);
    CBrush bBotRight(botRight);
    RECT top{r.left, r.top, r.right, r.top + 1};
    RECT left{r.left, r.top, r.left + 1, r.bottom};
    RECT bottom{r.left, r.bottom - 1, r.right, r.bottom};
    RECT right{r.right - 1, r.top, r.right, r.bottom};
    ::FillRect(dc, &top, bTopLeft);
    ::FillRect(dc, &left, bTopLeft);
    ::FillRect(dc, &bottom, bBotRight);
    ::FillRect(dc, &right, bBotRight);
}

void draw_centered_text(HDC dc, const RECT &r, const std::string &text, int align)
{
    SIZE sz{};
    ::GetTextExtentPoint32A(dc, text.c_str(), static_cast<int>(text.size()), &sz);
    int x = r.left;
    if (align == 0)
        x = r.left + std::max(0, static_cast<int>((r.right - r.left) - sz.cx) / 2);
    else if (align > 0)
        x = r.right - sz.cx;
    const int y = r.top + std::max(0, static_cast<int>((r.bottom - r.top) - sz.cy) / 2);
    ::TextOutA(dc, x, y, text.c_str(), static_cast<int>(text.size()));
}

void draw_hint_strip(HDC dc, int left, int top, int right, int bottom, const MFXHINT *hints,
                     int count)
{
    MFXDIB frame{};
    if (MfxGetDCDib(dc, &frame))
        MfxDrawHintStrip(&frame, 0, left, top, right, bottom, hints, count);
}

struct RestoreFocus {
    HWND previous = g_mfxFocus;
    ~RestoreFocus()
    {
        if (MfxIsWnd(previous)) ::SetFocus(previous);
    }
};

enum class OptionId { layout, window_mode, resolution, scaling, show_fps, close };

class DisplayOptionsDialog : public CWnd
{
  public:
    bool done = false;
    int selected = 0;
    std::vector<OptionId> rows;
    std::vector<RECT> rowRects;
    RECT closeRect{};
    CFont uiFontObj;
    CFont boldFontObj;
    HFONT uiFont = nullptr;
    HFONT boldFont = nullptr;

    DisplayOptionsDialog()
    {
        if (MfxPlatSupportsWindowMode()) {
            rows.push_back(OptionId::layout);
            rows.push_back(OptionId::window_mode);
            rows.push_back(OptionId::resolution);
        }
        rows.push_back(OptionId::scaling);
        rows.push_back(OptionId::show_fps);
        rows.push_back(OptionId::close);

        LOGFONT lf{};
        lf.lfHeight = -12;
        lf.lfWeight = FW_NORMAL;
        std::snprintf(lf.lfFaceName, sizeof(lf.lfFaceName), "MS Sans Serif");
        if (uiFontObj.CreateFontIndirect(&lf)) uiFont = static_cast<HFONT>(uiFontObj.m_hObject);
        lf.lfWeight = FW_BOLD;
        if (boldFontObj.CreateFontIndirect(&lf))
            boldFont = static_cast<HFONT>(boldFontObj.m_hObject);
    }

    ~DisplayOptionsDialog() override = default;

    RECT centered_rect() const
    {
        const RECT root = MfxRootWnd()->rc;
        const int rootW = root.right - root.left;
        const int rootH = root.bottom - root.top;
        const int dlgW = std::min(300, std::max(220, rootW - 32));
        const int rowCount = static_cast<int>(rows.size()) - 1; // excluding close button
        const int dlgH =
            std::min(rootH - 24, 32 + rowCount * 30 + 38 + (oda::console_ui() ? 22 : 0));
        const int left = root.left + (rootW - dlgW) / 2;
        const int top = root.top + (rootH - dlgH) / 2;
        return RECT{left, top, left + dlgW, top + dlgH};
    }

    void reposition_to_root()
    {
        if (!m_hWnd || !MfxRootWnd()) return;
        const RECT rect = centered_rect();
        ::MoveWindow(m_hWnd, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
                     FALSE);
        compute_layout(m_hWnd->rc);
        MfxSetDirty();
        MfxPaintIfDirty();
    }

    bool row_enabled(OptionId id) const
    {
        if (id == OptionId::resolution)
            return MfxPlatGetWindowMode() == MFXPLAT_WINDOW_FULLSCREEN &&
                   MfxPlatGetResolutionCount() > 0;
        return true;
    }

    std::string row_label(OptionId id) const
    {
        const bool es = MfxIsSpanish();
        switch (id) {
        case OptionId::layout: return es ? "Diseno" : "Layout";
        case OptionId::window_mode: return es ? "Modo de ventana" : "Window Mode";
        case OptionId::resolution: return es ? "Resolucion" : "Resolution";
        case OptionId::scaling: return es ? "Escalado" : "Scaling";
        case OptionId::show_fps: return es ? "Mostrar FPS" : "Show FPS";
        case OptionId::close: return es ? "Cerrar" : "Close";
        }
        return {};
    }

    std::string row_value(OptionId id) const
    {
        const bool es = MfxIsSpanish();
        switch (id) {
        case OptionId::layout:
            return oda::console_ui() ? (es ? "Consola" : "Console")
                                     : (es ? "Escritorio" : "Desktop");
        case OptionId::window_mode: {
            const int mode = MfxPlatGetWindowMode();
            if (es) {
                switch (mode) {
                case MFXPLAT_WINDOW_WINDOWED: return "Ventana";
                case MFXPLAT_WINDOW_BORDERLESS: return "Sin bordes";
                case MFXPLAT_WINDOW_FULLSCREEN: return "Pantalla completa";
                default: return "Sin bordes";
                }
            }
            return MfxPlatWindowModeName(mode);
        }
        case OptionId::resolution: {
            const int mode = MfxPlatGetWindowMode();
            if (mode == MFXPLAT_WINDOW_WINDOWED) return es ? "Ventana" : "Window";
            if (mode == MFXPLAT_WINDOW_BORDERLESS) return es ? "Nativa" : "Native";
            int w = 0, h = 0;
            MfxPlatGetResolution(&w, &h);
            if (w <= 0 || h <= 0) return es ? "Nativa" : "Native";
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%dx%d", w, h);
            return buf;
        }
        case OptionId::scaling: {
            const int mode = MfxPlatGetScalingMode();
            if (es) {
                switch (mode) {
                case MFXPLAT_SCALING_INTEGER: return "Entero";
                case MFXPLAT_SCALING_ASPECT_FIT: return "Normal";
                case MFXPLAT_SCALING_ASPECT_CORRECT: return "4:3";
                case MFXPLAT_SCALING_ASPECT_FILL: return "Zoom";
                case MFXPLAT_SCALING_FULLSCREEN: return "Pantalla completa";
                default: return "Normal";
                }
            }
            return MfxPlatScalingModeName(mode);
        }
        case OptionId::show_fps:
            return MfxPlatGetShowFps() ? (es ? "Si" : "On") : (es ? "No" : "Off");
        case OptionId::close: return {};
        }
        return {};
    }

    void step_row(int index, int delta)
    {
        if (index < 0 || index >= static_cast<int>(rows.size())) return;
        const OptionId id = rows[index];
        if (id == OptionId::close) {
            done = true;
            return;
        }
        if (!row_enabled(id)) return;
        bool changed = false;
        switch (id) {
        case OptionId::layout: {
            const oda::UiMode next =
                oda::console_ui() ? oda::UiMode::desktop : oda::UiMode::console;
            oda::set_ui_mode(next);
            MfxApplyUiModeChange();
            reposition_to_root();
            changed = true;
            break;
        }
        case OptionId::window_mode: {
            const int cur = MfxPlatGetWindowMode();
            const int next = (cur + delta + MFXPLAT_WINDOW_MODE_COUNT) % MFXPLAT_WINDOW_MODE_COUNT;
            if (next != cur) {
                MfxPlatSetWindowMode(next);
                changed = true;
            }
            break;
        }
        case OptionId::resolution: {
            const int count = MfxPlatGetResolutionCount();
            if (count > 1) {
                const int cur = MfxPlatGetResolutionIndex();
                const int next = (cur + delta + count) % count;
                if (next != cur) {
                    MfxPlatSetResolutionIndex(next);
                    changed = true;
                }
            }
            break;
        }
        case OptionId::scaling: {
            const int cur = MfxPlatGetScalingMode();
            const int next = (cur + delta + MFXPLAT_SCALING_COUNT) % MFXPLAT_SCALING_COUNT;
            if (next != cur) {
                MfxPlatSetScalingMode(next);
                changed = true;
            }
            break;
        }
        case OptionId::show_fps: {
            MfxPlatSetShowFps(!MfxPlatGetShowFps());
            changed = true;
            break;
        }
        case OptionId::close: break;
        }
        if (changed) MfxNotifyDisplayOptionsChanged();
    }

    void move_selection(int delta)
    {
        const int n = static_cast<int>(rows.size());
        if (n == 0) return;
        for (int tries = 0; tries < n; ++tries) {
            selected = (selected + delta + n) % n;
            if (row_enabled(rows[selected])) break;
        }
    }

    void compute_layout(const RECT &r)
    {
        rowRects.assign(rows.size(), RECT{});
        const int padX = 12;
        int y = r.top + 32;
        const int rowH = 26;
        const int gap = 4;
        for (size_t i = 0; i < rows.size(); ++i) {
            if (rows[i] == OptionId::close) {
                const int btnW = 88;
                const int btnH = 24;
                const int bottomPad = oda::console_ui() ? 30 : 12;
                const int btnY = std::max(y + 6, int(r.bottom) - bottomPad - btnH);
                const int btnX = (r.left + r.right - btnW) / 2;
                closeRect = RECT{btnX, btnY, btnX + btnW, btnY + btnH};
                rowRects[i] = closeRect;
            } else {
                rowRects[i] = RECT{r.left + padX, y, r.right - padX, y + rowH};
                y += rowH + gap;
            }
        }
    }

    void MfxCtlPaint() override
    {
        HDC dc = MfxScreenDC();
        MfxTouchHold();
        const auto oldFont = ::SelectObject(dc, uiFont ? uiFont : ::GetStockObject(SYSTEM_FONT));
        const COLORREF oldText = ::SetTextColor(dc, ::GetSysColor(COLOR_WINDOWTEXT));
        const int oldBk = ::SetBkMode(dc, TRANSPARENT);

        const RECT r = m_hWnd->rc;
        compute_layout(r);

        const char *title = MfxIsSpanish() ? "Opciones de pantalla" : "Display options";
        MfxDrawConsolePanel(dc, r, CString(title), boldFont ? boldFont : uiFont, 22, uiFont, 0);

        if (uiFont) ::SelectObject(dc, uiFont);
        CBrush face(::GetSysColor(COLOR_3DFACE));
        CBrush white(RGB(255, 255, 255));
        CBrush hiBrush(::GetSysColor(COLOR_HIGHLIGHT));
        CBrush disabledBg(::GetSysColor(COLOR_3DFACE));

        for (size_t i = 0; i < rows.size(); ++i) {
            const OptionId id = rows[i];
            const RECT &rr = rowRects[i];
            const bool isSel = static_cast<int>(i) == selected;
            const bool enabled = row_enabled(id);

            if (id == OptionId::close) {
                ::FillRect(dc, &rr, face);
                draw_bevel(dc, rr, false);
                ::SetTextColor(dc, ::GetSysColor(COLOR_BTNTEXT));
                draw_centered_text(dc, rr, row_label(id), 0);
                if (isSel) {
                    if (oda::console_ui()) {
                        MfxDrawConsoleFocus(dc, rr);
                    } else {
                        RECT focusR{rr.left + 3, rr.top + 3, rr.right - 3, rr.bottom - 3};
                        MfxDrawFocusRect(dc, focusR);
                    }
                }
                continue;
            }

            if (isSel && !oda::console_ui()) {
                ::FillRect(dc, &rr, hiBrush);
            } else {
                ::FillRect(dc, &rr, enabled ? white : disabledBg);
                draw_bevel(dc, rr, true);
            }

            const COLORREF fg =
                !enabled ? ::GetSysColor(COLOR_GRAYTEXT)
                         : ((isSel && !oda::console_ui()) ? ::GetSysColor(COLOR_HIGHLIGHTTEXT)
                                                          : ::GetSysColor(COLOR_WINDOWTEXT));
            ::SetTextColor(dc, fg);

            const std::string label = row_label(id);
            const std::string value = row_value(id);
            const std::string displayVal = enabled ? ("< " + value + " >") : value;

            RECT leftR{rr.left + 8, rr.top, (rr.left + rr.right) / 2 + 12, rr.bottom};
            RECT rightR{(rr.left + rr.right) / 2 - 8, rr.top, rr.right - 8, rr.bottom};
            draw_centered_text(dc, leftR, label, -1);
            draw_centered_text(dc, rightR, displayVal, 1);

            if (isSel && oda::console_ui()) MfxDrawConsoleFocus(dc, rr);
        }

        if (oda::console_ui()) {
            const MFXHINT hints[] = {{"+", MfxIsSpanish() ? "Mover" : "Move"},
                                     {"A", MfxIsSpanish() ? "Cambiar" : "Change"},
                                     {"B", MfxIsSpanish() ? "Volver" : "Back"}};
            draw_hint_strip(dc, r.left + 6, r.bottom - 24, r.right - 6, r.bottom - 4, hints, 3);
        }

        ::SetBkMode(dc, oldBk);
        ::SetTextColor(dc, oldText);
        ::SelectObject(dc, oldFont);
        MfxTouchRelease(dc);
    }

    LRESULT MfxCtlProc(UINT message, WPARAM wParam, LPARAM lParam) override
    {
        if (message == WM_PAINT) {
            MfxCtlPaint();
            return 0;
        }
        if (message == WM_GETDLGCODE) return DLGC_WANTMESSAGE;
        if (message == WM_KEYDOWN) {
            switch (wParam) {
            case VK_ESCAPE:
            case VK_BACK: done = true; break;
            case VK_UP: move_selection(-1); break;
            case VK_DOWN: move_selection(1); break;
            case VK_TAB: move_selection((g_mfxKeyState[VK_SHIFT] & 0x80) ? -1 : 1); break;
            case VK_LEFT: step_row(selected, -1); break;
            case VK_RIGHT:
            case VK_RETURN:
            case VK_SPACE: step_row(selected, 1); break;
            }
            MfxSetDirty();
            return 0;
        }
        if (message == WM_LBUTTONUP || message == WM_RBUTTONUP) {
            compute_layout(m_hWnd->rc);
            const POINT pt{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))};
            for (size_t i = 0; i < rowRects.size(); ++i) {
                if (::PtInRect(&rowRects[i], pt)) {
                    selected = static_cast<int>(i);
                    const int delta = (message == WM_RBUTTONUP) ? -1 : 1;
                    step_row(selected, delta);
                    MfxSetDirty();
                    return 0;
                }
            }
            return 0;
        }
        return 0;
    }
};

} // namespace

void MfxShowDisplayOptions()
{
    if (!MfxRootWnd() || g_mfxModalDepth) return;
    RestoreFocus focus;
    ::ReleaseCapture();

    DisplayOptionsDialog dialog;
    const RECT rect = dialog.centered_rect();

    struct ModalDepth {
        ModalDepth() { ++g_mfxModalDepth; }
        ~ModalDepth() { --g_mfxModalDepth; }
    };
    {
        ModalDepth modal;
        const char *title = MfxIsSpanish() ? "Opciones de pantalla" : "Display options";
        if (!dialog.Create(nullptr, title, WS_VISIBLE, rect, AfxGetMainWnd(), 0)) return;
        dialog.SetFocus();
        MfxSetDirty();
        MfxPaintIfDirty();
        while (!dialog.done) {
            MSG message{};
            if (!GetMessageA(&message, nullptr, 0, 0)) break;
            if (message.message == WM_QUIT) break;
            if (message.hwnd == dialog.m_hWnd || message.message == WM_TIMER)
                DispatchMessageA(&message);
        }
        dialog.DestroyWindow();
    }
    MfxSetDirty();
    MfxPaintIfDirty();
    MfxRefreshPointer();
}
