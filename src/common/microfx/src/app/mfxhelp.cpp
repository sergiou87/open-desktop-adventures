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
    bool glyph = false;
    std::string button, keyboard;
    int style = -1;
};

Manual controls_manual()
{
    const bool es = MfxIsSpanish();
    Manual manual;
    manual.title = es ? "Controles" : "Controls";
    manual.fonts.push_back({});
    const auto module = MfxModulePath().stem().u8string();
    const bool indy = module == "DESKADV";
    const bool keyboard = MfxInputGlyphStyle() == MFXGLYPH_KEYBOARD;
    auto add = [&](const char *title, const std::string &text) {
        oda::help::Topic topic;
        topic.title = title;
        Run run;
        run.text = text;
        topic.runs.push_back(std::move(run));
        manual.topics.push_back(std::move(topic));
    };
    add(es ? "Teclado" : "Keyboard",
        es ? "[key:Arrows]: andar.\n[key:Home] / [key:PgUp] / [key:End] / [key:PgDn]: diagonales.\n"
             "[key:Shift] + [key:Arrows]: empujar o tirar.\n"
             "[key:Space] / [key:Insert]: atacar / recoger.\n"
           : "[key:Arrows]: walk.\n[key:Home] / [key:PgUp] / [key:End] / [key:PgDn]: diagonals.\n"
             "[key:Shift] + [key:Arrows]: push or pull.\n"
             "[key:Space] / [key:Insert]: attack / pick up.\n");
    manual.topics.back().runs[0].text +=
        indy ? (es ? "[key:M]: mapa.\n" : "[key:M]: map.\n")
             : (es ? "[key:L]: localizador.\n" : "[key:L]: locator.\n");
    manual.topics.back().runs[0].text +=
        oda::console_ui()
            ? (es ? "[key:Q] / [key:E]: objeto anterior/siguiente.\n[key:I]: usar objeto.\n"
                    "[key:Arrows]: elegir destino al llevar un objeto.\n"
                    "[key:Enter]: soltar o elegir sector.\n"
                    "[key:Esc]: cancelar destino o abrir menu.\n[key:F11]: pantalla completa.\n"
                  : "[key:Q] / [key:E]: previous/next item.\n[key:I]: use item.\n"
                    "[key:Arrows]: select a target while carrying an item.\n"
                    "[key:Enter]: drop or select sector.\n"
                    "[key:Esc]: cancel targeting or open menu.\n[key:F11]: fullscreen.\n")
            : (es ? "[key:P]: pausa.\n[key:F10] / [key:Alt]: barra de menus.\n"
                    "[input:MouseLeft]: inventario.\n"
                    "El inventario por teclado requiere el modo consola.\n"
                  : "[key:P]: pause.\n[key:F10] / [key:Alt]: menu bar.\n"
                    "[input:MouseLeft]: inventory.\n"
                    "Keyboard inventory bindings require console mode.\n");
    add(es ? "Mando" : "Game controller",
        es ? "[pad:+]: andar.\n[pad:A]: atacar.\n"
             "[pad:B] + [pad:+]: empujar / tirar.\n[pad:X]: usar objeto.\n"
           : "[pad:+]: walk.\n[pad:A]: attack.\n"
             "[pad:B] + [pad:+]: push / pull.\n[pad:X]: use item.\n");
    auto &current = manual.topics.back().runs[0].text;
    current += indy ? (es ? "[pad:Y]: mapa.\n" : "[pad:Y]: map.\n")
                    : (es ? "[pad:Y]: localizador.\n" : "[pad:Y]: locator.\n");
    current += es ? "[pad:LB] / [pad:RB]: inventario.\n" : "[pad:LB] / [pad:RB]: inventory.\n";
    current += oda::console_ui() ? (es ? "[pad:Start]: menu.\n" : "[pad:Start]: menu.\n")
                                 : (es ? "[pad:Start]: pausa.\n" : "[pad:Start]: pause.\n");
    current += es ? "[pad:LS]: andar. [pad:RS]: puntero.\n"
                    "[pad:RT]: clic izquierdo. [pad:LT]: clic derecho.\n"
                  : "[pad:LS]: walk. [pad:RS]: pointer.\n"
                    "[pad:RT]: left click. [pad:LT]: right click.\n";
    add(es ? "Inventario" : "Inventory", "");
    auto &inventory = manual.topics.back().runs[0].text;
    if (keyboard && !oda::console_ui()) {
        inventory = es ? "[input:MouseLeft]: elegir / usar objeto y soltar en el destino.\n"
                         "Los controles de destino por teclado requieren el modo consola.\n"
                       : "[input:MouseLeft]: select / use an item and drop at its target.\n"
                         "Keyboard targeting requires console mode.\n";
    } else {
        inventory = keyboard
                        ? (es ? "[key:Q] / [key:E]: objeto anterior / siguiente.\n[key:I]: usar.\n"
                              : "[key:Q] / [key:E]: previous / next item.\n[key:I]: use.\n")
                        : (es ? "[input:LB] / [input:RB]: objeto anterior / siguiente.\n"
                                "[input:X]: usar.\n"
                              : "[input:LB] / [input:RB]: previous / next item.\n"
                                "[input:X]: use.\n");
        inventory += es ? "[input:+|Arrows]: elegir destino al llevar un objeto.\n"
                          "[input:A|Enter]: soltar. [input:B|Esc]: cancelar.\n"
                        : "[input:+|Arrows]: choose a target while carrying an item.\n"
                          "[input:A|Enter]: drop. [input:B|Esc]: cancel.\n";
    }
    inventory += es ? "A la derecha del tablero estan las casillas de arma y salud.\n"
                      "Los objetos recogidos con el raton usan los mismos controles de destino.\n"
                    : "Move past the playfield's right edge to reach weapon and health slots.\n"
                      "Mouse-picked items use the same targeting controls.\n";
    add(es ? "Menus y ayuda" : "Menus and help",
        es ? "El juego se detiene mientras el menu o la ayuda estan abiertos.\n"
             "[input:+|Arrows]: navegar / desplazar.\n[input:A|Enter]: elegir / abrir.\n"
             "[input:B|Esc]: volver / cerrar.\n"
           : "Gameplay pauses while menus or help are open.\n"
             "[input:+|Arrows]: navigate / scroll.\n[input:A|Enter]: select / open.\n"
             "[input:B|Esc]: back / close.\n");
    auto &menus = manual.topics.back().runs[0].text;
    menus += keyboard ? (es ? "[key:Shift] + [key:Tab] / [key:Tab]: enlace anterior / siguiente.\n"
                            : "[key:Shift] + [key:Tab] / [key:Tab]: previous / next link.\n")
                      : (es ? "[input:LB] / [input:RB]: enlace anterior / siguiente.\n"
                            : "[input:LB] / [input:RB]: previous / next link.\n");
    menus +=
        es ? "[key:Backspace]: volver. [key:Home]: indice.\n"
             "[key:PgUp] / [key:PgDn]: desplazar pagina.\n"
             "En esta ayuda, mover en horizontal elige panel; en vertical, temas o texto.\n"
             "[input:MouseLeft]: temas / enlaces. [input:Wheel]: desplazar.\n"
           : "[key:Backspace]: back. [key:Home]: contents.\n"
             "[key:PgUp] / [key:PgDn]: scroll page.\n"
             "In this viewer, horizontal movement selects panes; vertical browses or scrolls.\n"
             "[input:MouseLeft]: topics / links. [input:Wheel]: scroll.\n";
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
    HFONT heading = nullptr, uiFont = nullptr;
    RECT body{}, index{}, viewport{}, page{}, scrollTrack{}, scrollThumb{};
    bool scrollDragging = false;
    int scrollDragOffset = 0;
    RECT backButton{}, homeButton{}, closeButton{};
    std::vector<Piece> pieces;
    std::vector<int> links;
    int contentHeight = 0;
    int controlsStyle = -1;
    int controllerStyle = MFXGLYPH_XBOX;

    HelpViewer(Manual value, bool reference) : manual(std::move(value)), controls(reference)
    {
        topic = int(manual.contents);
        // Reflow at the dialogs' native GUI size, not enlarged or inventory bitmap strikes.
        for (const auto &font : manual.fonts)
            fonts.push_back(::CreateFontA(-8, 0, 0, 0, font.bold ? 700 : 400, font.italic,
                                          font.underline, 0, 0, 0, 0, 0, 0, "MS Sans Serif"));
        heading = ::CreateFontA(-8, 0, 0, 0, 700, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
        uiFont = ::CreateFontA(-8, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
        if (fonts.empty() || !heading || !uiFont ||
            std::find(fonts.begin(), fonts.end(), nullptr) != fonts.end()) {
            for (const auto font : fonts)
                if (font) ::DeleteObject((HGDIOBJ)font);
            if (heading) ::DeleteObject((HGDIOBJ)heading);
            if (uiFont) ::DeleteObject((HGDIOBJ)uiFont);
            throw std::runtime_error("Cannot create help viewer fonts");
        }
    }
    ~HelpViewer()
    {
        if (m_hWnd) DestroyWindow();
        for (const auto font : fonts)
            ::DeleteObject((HGDIOBJ)font);
        if (heading) ::DeleteObject((HGDIOBJ)heading);
        if (uiFont) ::DeleteObject((HGDIOBJ)uiFont);
    }

    void layout(HDC dc)
    {
        pieces.clear();
        links.clear();
        int x = 0, y = 0, line = ODA_UI_HELP_LINE_HEIGHT;
        const int width = page.right - page.left - 2 * ODA_UI_HELP_TEXT_INSET;
        std::size_t lineStart = 0;
        auto alignLine = [&] {
            if (controls)
                for (std::size_t i = lineStart; i < pieces.size(); ++i)
                    ::OffsetRect(
                        &pieces[i].rect, 0,
                        std::max(0, (line - 2 - (pieces[i].rect.bottom - pieces[i].rect.top)) / 2));
            lineStart = pieces.size();
        };
        auto newline = [&] {
            alignLine();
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
                // Only our Controls text has glyph markup; original manuals stay literal.
                if (controls &&
                    (run.text.compare(p, 5, "[key:") == 0 || run.text.compare(p, 5, "[pad:") == 0 ||
                     run.text.compare(p, 7, "[input:") == 0)) {
                    const bool key = run.text.compare(p, 5, "[key:") == 0;
                    const bool pad = run.text.compare(p, 5, "[pad:") == 0;
                    const auto end = run.text.find(']', p);
                    if (end == std::string::npos)
                        throw std::logic_error("Unterminated Controls glyph reference");
                    const auto value =
                        run.text.substr(p + (key || pad ? 5 : 7), end - p - (key || pad ? 5 : 7));
                    const auto separator = value.find('|');
                    Piece piece;
                    piece.font = run.font;
                    piece.run = int(n);
                    piece.glyph = true;
                    piece.style = key ? MFXGLYPH_KEYBOARD : pad ? controllerStyle : -1;
                    piece.button = key ? "" : value.substr(0, separator);
                    piece.keyboard = key                              ? value
                                     : separator == std::string::npos ? ""
                                                                      : value.substr(separator + 1);
                    const SIZE size = MfxInputGlyphSize(
                        piece.button.c_str(),
                        piece.keyboard.empty() ? nullptr : piece.keyboard.c_str(), piece.style);
                    if (x && x + size.cx > width) newline();
                    piece.rect = {x, y, x + size.cx, y + size.cy};
                    pieces.push_back(std::move(piece));
                    x += size.cx;
                    line = std::max(line, int(size.cy) + 2);
                    p = end + 1;
                    continue;
                }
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
                       run.text[end] != '\t' && !(controls && run.text[end] == '['))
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
        alignLine();
        contentHeight = y + line;
    }

    void drag_scroll(int y)
    {
        topicsFocused = false;
        const int travel =
            scrollTrack.bottom - scrollTrack.top - (scrollThumb.bottom - scrollThumb.top);
        const int range = std::max(0, contentHeight - int(page.bottom - page.top));
        if (travel > 0)
            scroll = int(
                std::int64_t(std::clamp(y - scrollDragOffset - int(scrollTrack.top), 0, travel)) *
                range / travel);
        MfxSetDirty();
    }

    void reflow(HDC dc)
    {
        const RECT r = m_hWnd->rc;
        body = {r.left + ODA_UI_HELP_PADDING, r.top + ODA_UI_HELP_BODY_TOP,
                r.right - ODA_UI_HELP_PADDING, r.bottom - ODA_UI_HELP_FOOTER_HEIGHT};
        const int indexWidth = std::min(ODA_UI_HELP_INDEX_WIDTH, (r.right - r.left) / 3);
        index = {body.left, body.top, body.left + indexWidth, body.bottom};
        viewport = {index.right + ODA_UI_HELP_PADDING, body.top, body.right, body.bottom};
        page = {viewport.left + ODA_UI_HELP_CONTENT_BORDER,
                viewport.top + ODA_UI_HELP_CONTENT_BORDER,
                viewport.right - ODA_UI_HELP_CONTENT_BORDER,
                viewport.bottom - ODA_UI_HELP_CONTENT_BORDER};
        layout(dc);
        scrollTrack = scrollThumb = {};
        if (contentHeight > page.bottom - page.top) {
            const int reserved = ODA_UI_HELP_SCROLLBAR_WIDTH + ODA_UI_HELP_SCROLLBAR_GAP;
            viewport.right -= reserved;
            page.right -= reserved;
            layout(dc);
            scrollTrack = {viewport.right + ODA_UI_HELP_SCROLLBAR_GAP, body.top, body.right,
                           body.bottom};
            const int height = scrollTrack.bottom - scrollTrack.top;
            const int visible = page.bottom - page.top;
            const int thumbHeight =
                std::clamp(int(std::int64_t(height) * visible / contentHeight),
                           std::min(ODA_UI_HELP_SCROLLBAR_MIN_THUMB, height - 1), height - 1);
            scroll = std::clamp(scroll, 0, contentHeight - visible);
            const int thumbTop =
                scrollTrack.top +
                int(std::int64_t(scroll) * (height - thumbHeight) / (contentHeight - visible));
            scrollThumb = {scrollTrack.left + 1, thumbTop, scrollTrack.right - 1,
                           thumbTop + thumbHeight};
        } else {
            scroll = 0;
        }
    }

    void open(int value, bool remember = true)
    {
        if (value < 0 || value >= int(manual.topics.size())) return;
        if (scrollDragging) {
            scrollDragging = false;
            if (g_mfxCapture == m_hWnd) ::ReleaseCapture();
        }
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
        reflow(MfxScreenDC());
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
        const int connectedStyle = controls ? MfxPlatControllerGlyphStyle() : MFXGLYPH_XBOX;
        if (controls &&
            (controlsStyle != MfxInputGlyphStyle() || controllerStyle != connectedStyle)) {
            controlsStyle = MfxInputGlyphStyle();
            controllerStyle = connectedStyle;
            manual = controls_manual();
        }
        HDC dc = MfxScreenDC();
        MfxTouchHold();
        const RECT r = m_hWnd->rc;
        MfxDrawConsolePanel(dc, r, CString(manual.title.c_str()), heading,
                            ODA_UI_HELP_CAPTION_HEIGHT, uiFont, 0);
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
        reflow(dc);
        CBrush white(RGB(255, 255, 255));
        const RECT content{index.right + ODA_UI_HELP_PADDING, body.top, body.right, body.bottom};
        ::FillRect(dc, &content, (HBRUSH)white.m_hObject);
        ::SetBkMode(dc, TRANSPARENT);
        const int first =
            std::max(0, topic - (index.bottom - index.top) / ODA_UI_HELP_TOPIC_ROW_HEIGHT + 1);
        const bool focused = g_mfxFocus == m_hWnd;
        const auto old = ::SelectObject(dc, (HGDIOBJ)uiFont);
        for (int i = first; i < int(manual.topics.size()); ++i) {
            const RECT row{index.left, index.top + (i - first) * ODA_UI_HELP_TOPIC_ROW_HEIGHT,
                           index.right, index.top + (i - first + 1) * ODA_UI_HELP_TOPIC_ROW_HEIGHT};
            if (row.bottom > index.bottom) break;
            if (i == topic && (!topicsFocused || !focused)) ::FillRect(dc, &row, white);
            std::string title = manual.topics[i].title;
            SIZE size{};
            while (!title.empty()) {
                ::GetTextExtentPoint32A(dc, title.c_str(), int(title.size()), &size);
                if (size.cx <= row.right - row.left - 6) break;
                title.pop_back();
            }
            ::SetTextColor(dc, RGB(0, 0, 0));
            ::TextOutA(dc, row.left + 3, row.top + 1, title.c_str(), int(title.size()));
            if (i == topic && topicsFocused && focused) MfxDrawConsoleFocus(dc, row);
        }
        ::SelectObject(dc, old);
        for (const auto &piece : pieces) {
            const int x = page.left + ODA_UI_HELP_TEXT_INSET + piece.rect.left;
            const int y = page.top + piece.rect.top - scroll;
            if (y >= page.bottom || y + piece.rect.bottom - piece.rect.top <= page.top) continue;
            const auto &run = manual.topics[topic].runs[piece.run];
            if (piece.glyph) {
                if (y >= page.top && y + piece.rect.bottom - piece.rect.top <= page.bottom)
                    MfxDrawInputGlyph(dc, x, y, piece.button.c_str(),
                                      piece.keyboard.empty() ? nullptr : piece.keyboard.c_str(),
                                      piece.style);
            } else if (piece.image >= 0) {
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
                if (!topicsFocused && focused && piece.run == selectedLink)
                    MfxDrawConsoleFocus(dc, RECT{x, y, x + piece.rect.right - piece.rect.left,
                                                 y + piece.rect.bottom - piece.rect.top});
                ::SelectObject(dc, previous);
            }
        }
        if (!topicsFocused && focused) MfxDrawConsoleFocus(dc, viewport);
        if (scrollTrack.bottom > scrollTrack.top) {
            CBrush track(::GetSysColor(COLOR_3DFACE)), thumb(::GetSysColor(COLOR_BTNSHADOW));
            ::FillRect(dc, &scrollTrack, track);
            ::FillRect(dc, &scrollThumb, thumb);
        }
        const auto previous = ::SelectObject(dc, (HGDIOBJ)uiFont);
        ::SetTextColor(dc, RGB(0, 0, 0));
        const char *hint =
            MfxIsSpanish()
                ? "Esc: volver/cerrar  Izq/Der: panel  Flechas: mover  Tab: enlace  Intro: abrir"
                : "Esc: back/close  Left/Right: pane  Up/Down: move  Tab: link  Enter: open";
        if (!controls && MfxInputGlyphStyle() == MFXGLYPH_KEYBOARD) {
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
        if (message == WM_KILLFOCUS && scrollDragging) {
            scrollDragging = false;
            if (g_mfxCapture == m_hWnd) ::ReleaseCapture();
            return 0;
        }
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
        } else if (message == WM_LBUTTONDOWN) {
            reflow(MfxScreenDC());
            const POINT point{static_cast<short>(LOWORD(lParam)),
                              static_cast<short>(HIWORD(lParam))};
            if (::PtInRect(&scrollTrack, point)) {
                topicsFocused = false;
                if (point.y >= scrollThumb.top && point.y < scrollThumb.bottom) {
                    scrollDragging = true;
                    scrollDragOffset = point.y - scrollThumb.top;
                    ::SetCapture(m_hWnd);
                } else {
                    scroll += (point.y < scrollThumb.top ? -1 : 1) * (page.bottom - page.top);
                }
                MfxSetDirty();
            } else if (::PtInRect(&viewport, point)) {
                topicsFocused = false;
                MfxSetDirty();
            }
        } else if (message == WM_MOUSEMOVE && scrollDragging) {
            if (g_mfxCapture == m_hWnd)
                drag_scroll(static_cast<short>(HIWORD(lParam)));
            else
                scrollDragging = false;
        } else if (message == WM_LBUTTONUP) {
            reflow(MfxScreenDC());
            const POINT point{static_cast<short>(LOWORD(lParam)),
                              static_cast<short>(HIWORD(lParam))};
            if (scrollDragging) {
                drag_scroll(point.y);
                scrollDragging = false;
                if (g_mfxCapture == m_hWnd) ::ReleaseCapture();
                return 0;
            }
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
            } else if (::PtInRect(&viewport, point) || ::PtInRect(&scrollTrack, point)) {
                topicsFocused = false;
                for (const auto &piece : pieces) {
                    if (!::PtInRect(&page, point)) break;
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
