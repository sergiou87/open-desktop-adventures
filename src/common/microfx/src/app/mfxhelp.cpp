#include "mfxwnd.h"
#include <mfxpad.h>
#include <mfxplat.h>
#include <mfxruntime.h>
#include <microfx.h>
#include "winhelp.h"

#include <algorithm>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

namespace
{
using oda::help::Manual;
using oda::help::Run;

void MfxDrawHintStripFrame(HDC dc, int left, int top, int right, int bottom, const MFXHINT *hints,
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

struct Piece {
    RECT rect{};
    std::string text;
    int font = 0, image = -1, run = -1;
};

Manual controls_manual()
{
    const bool es = MfxIsSpanish();
    Manual manual;
    manual.title = es ? "Controles" : "Controls";
    manual.fonts.push_back({});
    const auto module = MfxModulePath().stem().u8string();
    const bool indy = module == "DESKADV";
    auto add = [&](const char *title, const std::string &text) {
        oda::help::Topic topic;
        topic.title = title;
        Run run;
        run.text = text;
        topic.runs.push_back(std::move(run));
        manual.topics.push_back(std::move(topic));
    };
    add(es ? "Teclado" : "Keyboard",
        es ? "Flechas: andar.\nInicio/Re Pag/Fin/Av Pag: diagonales.\n"
             "Mayus + flechas: empujar o tirar.\nEspacio o Insert: atacar / recoger.\n"
           : "Arrow keys: walk.\nHome/Page Up/End/Page Down: diagonals.\n"
             "Shift + arrows: push or pull.\nSpace or Insert: attack / pick up.\n");
    manual.topics.back().runs[0].text +=
        indy ? (es ? "M: mapa.\n" : "M: map.\n") : (es ? "L: localizador.\n" : "L: locator.\n");
    manual.topics.back().runs[0].text +=
        oda::console_ui()
            ? (es ? "Q/E: objeto anterior/siguiente.\nI: usar objeto.\n"
                    "Flechas: elegir destino al llevar un objeto.\nIntro: soltar o elegir sector.\n"
                    "Esc: cancelar destino o abrir menu.\nF11: pantalla completa.\n"
                  : "Q/E: previous/next item.\nI: use item.\n"
                    "Arrows: select a target while carrying an item.\nEnter: drop or select sector.\n"
                    "Esc: cancel targeting or open menu.\nF11: fullscreen.\n")
            : (es ? "P: pausa.\nF10 o Alt: barra de menus.\n"
                    "El inventario usa el raton; los controles Q/E/I son del modo consola.\n"
                  : "P: pause.\nF10 or Alt: menu bar.\n"
                    "Inventory uses the mouse; Q/E/I bindings are console-mode only.\n");
    add(es ? "Dispositivo actual" : "Current input",
        es ? "Los simbolos siguen el ultimo dispositivo utilizado.\n"
             "Cruceta o stick izquierdo: andar.\nStick derecho: puntero del raton.\n"
             "RT/ZR/R2: clic izquierdo. LT/ZL/L2: clic derecho.\n"
             "Los botones se asignan por posicion, no por letra.\n"
           : "Glyphs follow the last device used.\nD-pad or left stick: walk.\n"
             "Right stick: mouse pointer.\nRT/ZR/R2: left click. LT/ZL/L2: right click.\n"
             "Buttons are assigned by position, not letter.\n");
    add(es ? "Inventario" : "Inventory",
        es ? "Elige un objeto con los botones superiores o Q/E en modo consola.\n"
             "Usar equivale al clic original del inventario.\n"
             "Si levantas un objeto, elige destino con la cruceta o las flechas.\n"
             "A la derecha del tablero estan las casillas de arma y salud.\n"
             "Confirmar suelta el objeto; cancelar permite volver a andar.\n"
             "Los objetos recogidos con el raton usan los mismos controles de destino.\n"
           : "Choose an item with the shoulder buttons, or Q/E in console mode.\n"
             "Use performs the original inventory click.\n"
             "If it lifts an item, choose a target with the D-pad or console arrow keys.\n"
             "Move past the playfield's right edge to reach the weapon and health slots.\n"
             "Confirm drops the item; cancel lets you walk again.\n"
             "Mouse-picked items use the same targeting controls.\n");
    add(es ? "Menus y ayuda" : "Menus and help",
        es ? "El juego se detiene mientras el menu o la ayuda estan abiertos.\n"
             "Flechas o cruceta: navegar o desplazar.\nIntro o confirmar: elegir.\n"
             "Tab o botones superiores: siguiente enlace o control.\n"
             "Retroceso: volver. Inicio: indice. Esc: volver o cerrar.\n"
             "En esta ayuda, izquierda selecciona temas; derecha selecciona la pagina.\n"
             "Tambien puedes pulsar temas y enlaces con el raton y usar la rueda.\n"
           : "Gameplay pauses while menus or help are open.\n"
             "Arrows or D-pad: navigate or scroll.\nEnter or confirm: select.\n"
             "Tab or shoulder buttons: next link or control.\n"
             "Backspace: back. Home: contents. Esc: back or close.\n"
             "In this viewer, Left selects topics; Right selects the page.\n"
             "You can also click topics and links, and scroll with the mouse wheel.\n");
    return manual;
}

class HelpViewer : public CWnd
{
  public:
    Manual manual;
    bool controls = false, done = false;
    int topic = 0, scroll = 0, selectedLink = -1, wheelRemainder = 0;
    bool topicsFocused = true;
    std::vector<std::pair<int, int>> history;
    std::vector<HFONT> fonts;
    HFONT heading = nullptr;
    RECT body{}, index{}, page{};
    RECT backButton{}, homeButton{}, closeButton{};
    std::vector<Piece> pieces;
    std::vector<int> links;
    int contentHeight = 0;

    HelpViewer(Manual value, bool reference) : manual(std::move(value)), controls(reference)
    {
        topic = int(manual.contents);
        for (const auto &font : manual.fonts)
            fonts.push_back(::CreateFontA(-std::clamp(font.half_points * 2 / 3, 11, 20), 0, 0, 0,
                                          font.bold ? 700 : 400, font.italic, font.underline, 0, 0,
                                          0, 0, 0, 0, "MS Sans Serif"));
        heading = ::CreateFontA(-11, 0, 0, 0, 700, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
        if (fonts.empty() || !heading ||
            std::find(fonts.begin(), fonts.end(), nullptr) != fonts.end()) {
            for (const auto font : fonts)
                if (font) ::DeleteObject((HGDIOBJ)font);
            if (heading) ::DeleteObject((HGDIOBJ)heading);
            throw std::runtime_error("Cannot create help viewer fonts");
        }
    }
    ~HelpViewer()
    {
        if (m_hWnd) DestroyWindow();
        for (const auto font : fonts)
            ::DeleteObject((HGDIOBJ)font);
        if (heading) ::DeleteObject((HGDIOBJ)heading);
    }

    void layout(HDC dc)
    {
        pieces.clear();
        links.clear();
        int x = 0, y = 0, line = ODA_UI_HELP_LINE_HEIGHT;
        const int width = page.right - page.left - 2 * ODA_UI_HELP_TEXT_INSET;
        auto newline = [&] {
            x = 0;
            y += line;
            line = ODA_UI_HELP_LINE_HEIGHT;
        };
        const auto &runs = manual.topics[topic].runs;
        for (std::size_t n = 0; n < runs.size(); ++n) {
            const auto &run = runs[n];
            if (run.clickable) links.push_back(int(n));
            const auto old = ::SelectObject(dc, (HGDIOBJ)fonts[run.font]);
            TEXTMETRIC metrics{};
            ::GetTextMetricsA(dc, &metrics);
            auto place = [&](const std::string &text) {
                SIZE size{};
                ::GetTextExtentPoint32A(dc, text.c_str(), int(text.size()), &size);
                if (x && x + size.cx > width) newline();
                if (size.cx > width && text.size() > 1) {
                    for (const char ch : text) {
                        const std::string letter(1, ch);
                        SIZE glyph{};
                        ::GetTextExtentPoint32A(dc, letter.c_str(), 1, &glyph);
                        if (x && x + glyph.cx > width) newline();
                        pieces.push_back({{x, y, x + glyph.cx, y + metrics.tmHeight},
                                          letter,
                                          run.font,
                                          -1,
                                          int(n)});
                        x += glyph.cx;
                        line = std::max(line, int(metrics.tmHeight));
                    }
                } else {
                    pieces.push_back(
                        {{x, y, x + size.cx, y + metrics.tmHeight}, text, run.font, -1, int(n)});
                    x += size.cx;
                    line = std::max(line, int(metrics.tmHeight));
                }
            };
            for (std::size_t p = 0; p < run.text.size();) {
                if (run.text[p] == '\n') {
                    newline();
                    ++p;
                    continue;
                }
                if (run.text[p] == '\t') {
                    place("    ");
                    ++p;
                    continue;
                }
                std::size_t end = p + 1;
                while (end < run.text.size() && run.text[end] != ' ' && run.text[end] != '\n' &&
                       run.text[end] != '\t')
                    ++end;
                place(run.text.substr(p, end - p));
                p = end;
            }
            if (run.image >= 0) {
                const auto &image = manual.images[run.image];
                if (x && x + image.width > width) newline();
                pieces.push_back(
                    {{x, y, x + image.width, y + image.height}, "", run.font, run.image, int(n)});
                x += image.width + 4;
                line = std::max(line, image.height);
            }
            ::SelectObject(dc, old);
            if (y > 1024 * 1024) throw std::runtime_error("Help topic layout is too large");
        }
        contentHeight = y + line;
        scroll = std::clamp(scroll, 0, std::max(0, contentHeight - (page.bottom - page.top)));
    }

    void open(int value, bool remember = true)
    {
        if (value < 0 || value >= int(manual.topics.size())) return;
        if (remember && value != topic) {
            if (history.size() >= 256) history.erase(history.begin());
            history.emplace_back(topic, scroll);
        }
        topic = value;
        scroll = 0;
        selectedLink = -1;
        if (m_hWnd) SetWindowText((manual.title + " - " + manual.topics[topic].title).c_str());
        MfxSetDirty();
    }
    void back()
    {
        if (history.empty()) {
            done = true;
            return;
        }
        const auto previous = history.back();
        history.pop_back();
        open(previous.first, false);
        scroll = previous.second;
    }
    void follow(int run)
    {
        const auto &link = manual.topics[topic].runs[run];
        if (!link.unavailable.empty()) {
            AfxMessageBox(link.unavailable.c_str(), MB_ICONINFORMATION);
            return;
        }
        if (link.link >= 0) open(link.link);
    }
    void select_link(bool backwards)
    {
        topicsFocused = false;
        if (links.empty()) return;
        const auto it = std::find(links.begin(), links.end(), selectedLink);
        const int current = it == links.end() ? (backwards ? 0 : -1) : int(it - links.begin());
        selectedLink = links[(current + int(links.size()) + (backwards ? -1 : 1)) % links.size()];
        for (const auto &piece : pieces)
            if (piece.run == selectedLink) {
                scroll = piece.rect.top;
                break;
            }
    }

    void MfxCtlPaint() override
    {
        if (!IsWindowVisible()) return;
        HDC dc = MfxScreenDC();
        MfxTouchHold();
        const RECT r = m_hWnd->rc;
        MfxDrawConsolePanel(dc, r, CString(manual.title.c_str()), heading,
                            ODA_UI_HELP_CAPTION_HEIGHT, fonts[0], 0);
        if (!oda::console_ui()) {
            backButton = {r.left + 5, r.top + 4, r.left + 21, r.top + 20};
            homeButton = {r.left + 23, r.top + 4, r.left + 39, r.top + 20};
            closeButton = {r.right - 21, r.top + 4, r.right - 5, r.top + 20};
            const RECT buttons[] = {backButton, homeButton, closeButton};
            for (int i = 0; i < 3; ++i) {
                const int cx = (buttons[i].left + buttons[i].right) / 2;
                const int cy = (buttons[i].top + buttons[i].bottom) / 2;
                for (int p = -4; p <= 4; ++p) {
                    if (i == 0) ::SetPixel(dc, cx + std::abs(p) - 2, cy + p, RGB(0, 0, 0));
                    if (i == 1) {
                        ::SetPixel(dc, cx + p, cy - 4 + std::abs(p), RGB(0, 0, 0));
                        if (p >= 0) {
                            ::SetPixel(dc, cx - 3, cy + p, RGB(0, 0, 0));
                            ::SetPixel(dc, cx + 3, cy + p, RGB(0, 0, 0));
                        }
                        if (std::abs(p) <= 3) ::SetPixel(dc, cx + p, cy + 4, RGB(0, 0, 0));
                    }
                    if (i == 2) {
                        ::SetPixel(dc, cx + p, cy + p, RGB(0, 0, 0));
                        ::SetPixel(dc, cx + p, cy - p, RGB(0, 0, 0));
                    }
                }
            }
        }
        body = {r.left + ODA_UI_HELP_PADDING, r.top + ODA_UI_HELP_BODY_TOP,
                r.right - ODA_UI_HELP_PADDING, r.bottom - ODA_UI_HELP_FOOTER_HEIGHT};
        const int indexWidth = std::min(ODA_UI_HELP_INDEX_WIDTH, (r.right - r.left) / 3);
        index = {body.left, body.top, body.left + indexWidth, body.bottom};
        page = {index.right + ODA_UI_HELP_PADDING, body.top, body.right, body.bottom};
        CBrush white(RGB(255, 255, 255));
        ::FillRect(dc, &page, (HBRUSH)white.m_hObject);
        ::SetBkMode(dc, TRANSPARENT);
        layout(dc);
        const int first =
            std::max(0, topic - (index.bottom - index.top) / ODA_UI_HELP_TOPIC_ROW_HEIGHT + 1);
        const auto old = ::SelectObject(dc, (HGDIOBJ)fonts[0]);
        for (int i = first; i < int(manual.topics.size()); ++i) {
            const RECT row{index.left, index.top + (i - first) * ODA_UI_HELP_TOPIC_ROW_HEIGHT,
                           index.right, index.top + (i - first + 1) * ODA_UI_HELP_TOPIC_ROW_HEIGHT};
            if (row.bottom > index.bottom) break;
            std::string title = manual.topics[i].title;
            SIZE size{};
            while (!title.empty()) {
                ::GetTextExtentPoint32A(dc, title.c_str(), int(title.size()), &size);
                if (size.cx <= row.right - row.left - 6) break;
                title.pop_back();
            }
            ::SetTextColor(dc, RGB(0, 0, 0));
            ::TextOutA(dc, row.left + 3, row.top + 1, title.c_str(), int(title.size()));
            if (i == topic) MfxDrawConsoleFocus(dc, row);
        }
        ::SelectObject(dc, old);
        for (const auto &piece : pieces) {
            if (controls && topic == 1) break;
            const int x = page.left + ODA_UI_HELP_TEXT_INSET + piece.rect.left;
            const int y = page.top + piece.rect.top - scroll;
            if (y >= page.bottom || y + piece.rect.bottom - piece.rect.top <= page.top) continue;
            const auto &run = manual.topics[topic].runs[piece.run];
            if (piece.image >= 0) {
                const auto &image = manual.images[piece.image];
                for (int py = std::max(0, page.top - y); py < image.height && y + py < page.bottom;
                     ++py)
                    for (int px = 0; px < image.width && x + px < page.right; ++px) {
                        const auto color = image.rgb.empty()
                                               ? image.colors[image.pixels[py * image.width + px]]
                                               : image.rgb[py * image.width + px];
                        ::SetPixel(dc, x + px, y + py,
                                   RGB((color >> 16) & 255, (color >> 8) & 255, color & 255));
                    }
            } else if (y >= page.top && y + piece.rect.bottom - piece.rect.top <= page.bottom) {
                const auto previous = ::SelectObject(dc, (HGDIOBJ)fonts[piece.font]);
                ::SetTextColor(dc, run.clickable ? RGB(0, 80, 180) : RGB(0, 0, 0));
                ::TextOutA(dc, x, y, piece.text.c_str(), int(piece.text.size()));
                if (run.clickable)
                    for (int px = x; px < x + piece.rect.right - piece.rect.left; ++px)
                        ::SetPixel(dc, px, y + piece.rect.bottom - piece.rect.top - 1,
                                   RGB(0, 80, 180));
                if (!topicsFocused && piece.run == selectedLink)
                    MfxDrawConsoleFocus(dc, RECT{x, y, x + piece.rect.right - piece.rect.left,
                                                 y + piece.rect.bottom - piece.rect.top});
                ::SelectObject(dc, previous);
            }
        }
        if (controls && topic == 1) {
            const bool es = MfxIsSpanish();
            const auto module = MfxModulePath().stem().u8string();
            const MFXHINT actions[] = {
                {"+", es ? "Andar" : "Walk", "Arrows"},
                {"A", es ? "Atacar" : "Attack", "Space"},
                {"B", es ? "Empujar" : "Push", "Shift"},
                {"X", es ? "Usar objeto" : "Use item", oda::console_ui() ? "I" : "Mouse"},
                {"Y",
                 module == "DESKADV" ? (es ? "Mapa" : "Map") : (es ? "Localizador" : "Locator"),
                 module == "DESKADV" ? "M" : "L"},
                {"LB RB", es ? "Inventario" : "Inventory", oda::console_ui() ? "Q E" : "Mouse"},
                {"Start", oda::console_ui() ? (es ? "Menu" : "Menu") : (es ? "Pausa" : "Pause"),
                 oda::console_ui() ? "Esc" : "P"}};
            const int top = page.top + 6;
            for (int i = 0; i < 7; ++i)
                MfxDrawHintStripFrame(dc, page.left, top + i * 22, page.right, top + i * 22 + 20,
                                      &actions[i], 1);
            const auto previous = ::SelectObject(dc, (HGDIOBJ)fonts[0]);
            ::SetTextColor(dc, RGB(0, 0, 0));
            const char *notes[] = {es ? "Stick izq.: andar. Stick der.: raton."
                                      : "Left stick: walk. Right stick: mouse.",
                                   es ? "RT/R2/ZR: clic. LT/L2/ZL: clic derecho."
                                      : "RT/R2/ZR: click. LT/L2/ZL: right click.",
                                   es ? "Simbolos del ultimo dispositivo."
                                      : "Glyphs follow the last device used.",
                                   es ? "Botones por posicion, no por letra."
                                      : "Buttons follow position, not letter."};
            for (int i = 0; i < 4; ++i)
                ::TextOutA(dc, page.left + ODA_UI_HELP_TEXT_INSET, top + 162 + i * 16, notes[i],
                           int(std::char_traits<char>::length(notes[i])));
            ::SelectObject(dc, previous);
        }
        const auto previous = ::SelectObject(dc, (HGDIOBJ)fonts[0]);
        ::SetTextColor(dc, RGB(0, 0, 0));
        const char *hint =
            MfxIsSpanish()
                ? "Esc: volver/cerrar  Izq/Der: panel  Flechas: mover  Tab: enlace  Intro: abrir"
                : "Esc: back/close  Left/Right: pane  Up/Down: move  Tab: link  Enter: open";
        if (MfxInputGlyphStyle() == MFXGLYPH_KEYBOARD) {
            std::string text = hint;
            SIZE size{};
            do {
                ::GetTextExtentPoint32A(dc, text.c_str(), int(text.size()), &size);
                if (size.cx <= r.right - r.left - 16) break;
                text.pop_back();
            } while (!text.empty());
            ::TextOutA(dc, r.left + 8, r.bottom - 19, text.c_str(), int(text.size()));
        } else {
            const MFXHINT hints[] = {{"+", MfxIsSpanish() ? "Mover" : "Move"},
                                     {"A", MfxIsSpanish() ? "Abrir" : "Open"},
                                     {"B", MfxIsSpanish() ? "Volver" : "Back"},
                                     {"LB RB", MfxIsSpanish() ? "Enlace" : "Link"}};
            MfxDrawHintStripFrame(dc, r.left + 5, r.bottom - 23, r.right - 5, r.bottom - 3, hints,
                                  4);
        }
        ::SelectObject(dc, previous);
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
            case VK_BACK: back(); break;
            case VK_HOME:
                open(int(manual.contents));
                topicsFocused = true;
                break;
            case VK_LEFT: topicsFocused = true; break;
            case VK_RIGHT: topicsFocused = false; break;
            case VK_TAB: select_link((g_mfxKeyState[VK_SHIFT] & 0x80) != 0); break;
            case VK_UP:
            case VK_DOWN:
                if (topicsFocused)
                    open(std::clamp(topic + (wParam == VK_UP ? -1 : 1), 0,
                                    int(manual.topics.size()) - 1),
                         false);
                else
                    scroll += wParam == VK_UP ? -ODA_UI_HELP_SCROLL_STEP : ODA_UI_HELP_SCROLL_STEP;
                break;
            case VK_PRIOR:
                topicsFocused = false;
                scroll -= page.bottom - page.top;
                break;
            case VK_NEXT:
                topicsFocused = false;
                scroll += page.bottom - page.top;
                break;
            case VK_RETURN:
                if (topicsFocused)
                    topicsFocused = false;
                else if (selectedLink >= 0)
                    follow(selectedLink);
                break;
            }
            MfxSetDirty();
        } else if (message == WM_MOUSEWHEEL) {
            topicsFocused = false;
            wheelRemainder += static_cast<short>(HIWORD(wParam));
            scroll -= wheelRemainder / 120 * (3 * ODA_UI_HELP_LINE_HEIGHT);
            wheelRemainder %= 120;
            MfxSetDirty();
        } else if (message == WM_LBUTTONUP) {
            const POINT point{static_cast<short>(LOWORD(lParam)),
                              static_cast<short>(HIWORD(lParam))};
            if (!oda::console_ui() && ::PtInRect(&closeButton, point)) {
                done = true;
            } else if (!oda::console_ui() && ::PtInRect(&backButton, point)) {
                back();
            } else if (!oda::console_ui() && ::PtInRect(&homeButton, point)) {
                open(int(manual.contents));
                topicsFocused = true;
            } else if (::PtInRect(&index, point)) {
                const int first = std::max(
                    0, topic - (index.bottom - index.top) / ODA_UI_HELP_TOPIC_ROW_HEIGHT + 1);
                open(first + (point.y - index.top) / ODA_UI_HELP_TOPIC_ROW_HEIGHT, false);
                topicsFocused = true;
            } else if (::PtInRect(&page, point)) {
                topicsFocused = false;
                for (const auto &piece : pieces) {
                    RECT rect = piece.rect;
                    ::OffsetRect(&rect, page.left + ODA_UI_HELP_TEXT_INSET, page.top - scroll);
                    if (::PtInRect(&rect, point) &&
                        manual.topics[topic].runs[piece.run].clickable) {
                        follow(piece.run);
                        break;
                    }
                }
            }
            MfxSetDirty();
        }
        return 0;
    }
};

void show(Manual manual, bool controls)
{
    if (!MfxRootWnd()) return;
    RestoreFocus focus;
    ::ReleaseCapture();
    HelpViewer viewer(std::move(manual), controls);
    const RECT root = MfxRootWnd()->rc;
    const RECT rect{root.left + ODA_UI_HELP_MARGIN_X, root.top + ODA_UI_HELP_MARGIN_Y,
                    root.right - ODA_UI_HELP_MARGIN_X, root.bottom - ODA_UI_HELP_MARGIN_Y};
    struct ModalDepth {
        ModalDepth() { ++g_mfxModalDepth; }
        ~ModalDepth() { --g_mfxModalDepth; }
    };
    {
        ModalDepth modal;
        if (!viewer.Create(nullptr, viewer.manual.title.c_str(), WS_VISIBLE, rect, AfxGetMainWnd(),
                           0))
            throw std::runtime_error("Cannot create help viewer window");
        viewer.SetFocus();
        MfxSetDirty();
        MfxPaintIfDirty();
        if (const char *shot = getenv("YODA_DLGSHOT")) MfxWriteDibBMP(MfxScreenDC(), shot);
        while (!viewer.done) {
            MSG message{};
            if (!GetMessageA(&message, nullptr, 0, 0)) break;
            if (message.message == WM_QUIT) break;
            // Only this viewer owns keyboard/pointer input; never dispatch frame commands behind
            // it.
            if (message.hwnd == viewer.m_hWnd || message.message == WM_TIMER)
                DispatchMessageA(&message);
        }
        viewer.DestroyWindow();
    }
    MfxSetDirty();
    MfxPaintIfDirty();
    MfxRefreshPointer();
}
} // namespace

void MfxShowGameManual()
{
    Manual manual;
    try {
        auto path = MfxModulePath();
        path.replace_extension(".HLP");
        manual = Manual::load(MfxResolvePath(path.u8string(), false));
    } catch (const std::exception &error) {
        std::fprintf(stderr, "%s\n", error.what());
        AfxMessageBox(error.what(), MB_ICONSTOP);
        return;
    }
    show(std::move(manual), false);
}

void MfxShowControls() { show(controls_manual(), true); }
