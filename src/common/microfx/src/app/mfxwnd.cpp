// microfx app/ — real window layer (H4 M2, docs/phase-h4-sdl.md): HWND objects, the message-map
// dispatch engine, timers, the posted-message queue, and the window half of the MFC doc/view
// bootstrap (LoadFrame → WM_CREATE → OnCreateClient → view creation).
//
// Pure C++, NO SDL dependency — worldgen_smoke/zone_view stay headless-buildable. The SDL side
// (event translation + presentation) lives in mfxpump.cpp and talks to this file through
// mfxwnd.h: it feeds key/mouse state, calls MfxSendMsg/MfxPumpTimers/MfxPaintIfDirty, and
// presents MfxScreenDC()'s DIB.
//
// Screen model (M2): ONE screen DC for the whole window tree — a memory DC whose 8bpp DIB is
// created at the root window's client size. GetDC(anything) returns it; the game view sits at
// (0,0) of the root client area, so view-client coords == root coords == DIB coords. Child
// controls (buttons/edit/scrollbar) keep stub Create()s and never paint — M4 territory.

#include "mfxwnd.h"
#include <mfxpad.h>
#include <mfxplat.h>
#include <mfxruntime.h>
#include <microfx.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <string>
#include <map>
#include <utility>
#include <vector>
#include <algorithm>
#include <stdexcept>

// ── globals ──────────────────────────────────────────────────────────────────────────────────
int g_mfxQuit = 0;
int g_mfxQuitCode = 0;
BYTE g_mfxKeyState[256];
POINT g_mfxCursorPos;
HWND g_mfxCapture = 0;
HWND g_mfxFocus = 0;
HCURSOR g_mfxCursor = 0;
int g_mfxModalDepth = 0;

static HWND g_hRoot = 0;
static HDC g_hScreenDC = 0;
static HBITMAP g_hScreenDib = 0;
static int g_bDirty = 0;

// window registry (M4): mouse hit-testing and child painting need to enumerate windows
static HWND g_aWnds[64];
static int g_nWnds = 0;

int MfxIsWnd(HWND h)
{
    for (int i = 0; i < g_nWnds; ++i)
        if (g_aWnds[i] == h) return TRUE;
    return FALSE;
}
HWND MfxRootWnd() { return g_hRoot; }
int MfxWndVisible(HWND h)
{
    if (!MfxIsWnd(h)) return FALSE;
    for (HWND window = h; window; window = window->hParent)
        if (!MfxIsWnd(window) || !window->bVisible) return FALSE;
    return TRUE;
}
int MfxWndEnabled(HWND h)
{
    if (!MfxIsWnd(h)) return FALSE;
    for (HWND window = h; window; window = window->hParent)
        if (!MfxIsWnd(window) || !window->bEnabled) return FALSE;
    return TRUE;
}

HWND MfxFirstTabStop(HWND parent) { return MfxNextDialogControl(parent, nullptr, false, true); }

HWND MfxNextDialogControl(HWND parent, HWND current, bool backwards, bool tabOnly)
{
    HWND children[64];
    int count = 0, index = -1;
    for (int i = 0; i < g_nWnds; ++i)
        if (g_aWnds[i]->hParent == parent) {
            if (g_aWnds[i] == current) index = count;
            children[count++] = g_aWnds[i];
        }
    if (!count) return nullptr;
    int first = 0, end = count;
    if (!tabOnly && index >= 0) {
        first = index;
        while (first > 0 && !(children[first]->style & WS_GROUP))
            --first;
        end = index + 1;
        while (end < count && !(children[end]->style & WS_GROUP))
            ++end;
    }
    if (index < first || index >= end) index = backwards ? first : end - 1;
    for (int i = 0; i < end - first; ++i) {
        index += backwards ? -1 : 1;
        if (index < first) index = end - 1;
        if (index >= end) index = first;
        HWND child = children[index];
        const auto code = MfxSendMsg(child, WM_GETDLGCODE, 0, 0);
        if (MfxWndVisible(child) && MfxWndEnabled(child) && !(code & DLGC_STATIC) &&
            (!tabOnly || (child->style & WS_TABSTOP)))
            return child;
    }
    return nullptr;
}

CString MfxStripMnemonic(const CString &text)
{
    CString result;
    for (int i = 0; i < text.GetLength(); ++i) {
        if (text[i] == '&' && i + 1 < text.GetLength()) {
            if (text[i + 1] != '&') continue;
            ++i;
        }
        result += text[i];
    }
    return result;
}

int MfxMnemonic(const CString &text)
{
    for (int i = 0; i + 1 < text.GetLength(); ++i)
        if (text[i] == '&') {
            if (text[i + 1] != '&') return toupper(static_cast<unsigned char>(text[i + 1]));
            ++i;
        }
    return 0;
}

void MfxDrawMnemonicText(HDC dc, int x, int y, const CString &text, COLORREF color)
{
    const auto label = MfxStripMnemonic(text);
    ::TextOutA(dc, x, y, label, label.GetLength());
    int index = 0;
    for (int i = 0; i + 1 < text.GetLength(); ++i, ++index)
        if (text[i] == '&') {
            if (text[i + 1] == '&') {
                ++i;
                continue;
            }
            SIZE before{}, letter{};
            TEXTMETRIC metrics{};
            ::GetTextExtentPoint32A(dc, label, index, &before);
            ::GetTextExtentPoint32A(dc, (LPCSTR)label + index, 1, &letter);
            ::GetTextMetricsA(dc, &metrics);
            for (int pixel = 0; pixel < letter.cx; ++pixel)
                ::SetPixel(dc, x + before.cx + pixel, y + metrics.tmAscent + 1, color);
            break;
        }
}

void MfxDrawFocusRect(HDC dc, const RECT &bounds)
{
    if (bounds.right <= bounds.left || bounds.bottom <= bounds.top) return;
    const auto color = ::GetSysColor(COLOR_BTNTEXT);
    for (int x = bounds.left; x < bounds.right; ++x) {
        if (!((x + bounds.top) & 1)) ::SetPixel(dc, x, bounds.top, color);
        if (!((x + bounds.bottom - 1) & 1)) ::SetPixel(dc, x, bounds.bottom - 1, color);
    }
    for (int y = bounds.top + 1; y + 1 < bounds.bottom; ++y) {
        if (!((bounds.left + y) & 1)) ::SetPixel(dc, bounds.left, y, color);
        if (!((bounds.right - 1 + y) & 1)) ::SetPixel(dc, bounds.right - 1, y, color);
    }
}

bool MfxConsoleTheme() { return oda::console_ui(); }

int MfxConsoleFooterHeight() { return MfxConsoleTheme() ? 20 : 0; }

void MfxDrawConsoleFocus(HDC dc, const RECT &control)
{
    const COLORREF colors[2] = {RGB(255, 255, 0), RGB(0, 0, 0)};
    for (int ring = 0; ring < 2; ++ring) {
        const RECT r{control.left + ring, control.top + ring, control.right - ring,
                     control.bottom - ring};
        if (r.right - r.left < 2 || r.bottom - r.top < 2) return;
        CBrush brush(colors[ring]);
        const RECT edges[] = {{r.left, r.top, r.right, r.top + 1},
                              {r.left, r.bottom - 1, r.right, r.bottom},
                              {r.left, r.top + 1, r.left + 1, r.bottom - 1},
                              {r.right - 1, r.top + 1, r.right, r.bottom - 1}};
        for (const auto &edge : edges)
            ::FillRect(dc, &edge, brush);
    }
}

namespace
{
void ConsoleBevel(HDC dc, RECT r, int width, bool sunken)
{
    const COLORREF light = ::GetSysColor(COLOR_BTNHIGHLIGHT), dark = ::GetSysColor(COLOR_BTNSHADOW);
    for (int i = 0; i < width; ++i, ++r.left, ++r.top, --r.right, --r.bottom) {
        const COLORREF topLeft = sunken ? dark : light, bottomRight = sunken ? light : dark;
        for (int x = r.left; x < r.right; ++x) {
            ::SetPixel(dc, x, r.top, topLeft);
            ::SetPixel(dc, x, r.bottom - 1, bottomRight);
        }
        for (int y = r.top; y < r.bottom; ++y) {
            ::SetPixel(dc, r.left, y, topLeft);
            ::SetPixel(dc, r.right - 1, y, bottomRight);
        }
    }
}

// The inked pixels of a label drawn with TextOut at (0,0): font metrics include leading, descent
// and trailing advance, so glyph labels are centered on what is actually drawn.
struct InkScratch {
    static constexpr int size = 64, origin = 16;
    int width = size;
    HDC dc = nullptr;
    HBITMAP dib = nullptr;
    HGDIOBJ oldBitmap = nullptr;
    std::map<std::string, RECT> cache;
    ~InkScratch()
    {
        if (dc) ::SelectObject(dc, oldBitmap);
        if (dib) ::DeleteObject((HGDIOBJ)dib);
        if (dc) ::DeleteDC(dc);
    }
    bool ready(int minimumWidth = size)
    {
        if (dib && width >= minimumWidth) return true;
        if (!dc) dc = ::CreateCompatibleDC(0);
        const int nextWidth = std::max(size, minimumWidth);
        struct {
            BITMAPINFOHEADER h;
            RGBQUAD pal[256];
        } info{};
        info.h.biSize = sizeof(BITMAPINFOHEADER);
        info.h.biWidth = nextWidth;
        info.h.biHeight = -size;
        info.h.biPlanes = 1;
        info.h.biBitCount = 8;
        info.h.biClrUsed = 256;
        for (int i = 0; i < 256; ++i)
            info.pal[i].rgbRed = info.pal[i].rgbGreen = info.pal[i].rgbBlue = (BYTE)i;
        void *bits = nullptr;
        HBITMAP next = dc ? ::CreateDIBSection(dc, (BITMAPINFO *)&info, 0, &bits, 0, 0) : nullptr;
        if (!next) return false;
        const auto previous = ::SelectObject(dc, (HGDIOBJ)next);
        if (dib)
            ::DeleteObject((HGDIOBJ)dib);
        else
            oldBitmap = previous;
        dib = next;
        width = nextWidth;
        return true;
    }
};

// The inked pixels of a label drawn with TextOut at (0,0): font metrics include leading, descent
// and trailing advance, so glyph labels are centered on what is actually drawn. Results are
// cached per font size/weight and label; the scratch surface is reused.
RECT TextInk(HFONT font, const char *label)
{
    static InkScratch scratch;
    RECT ink{0, 0, 0, 0};
    if (!scratch.ready()) throw std::runtime_error("Cannot create input glyph measurement bitmap");
    HDC dc = scratch.dc;
    HGDIOBJ oldFont = ::SelectObject(dc, (HGDIOBJ)font);
    TEXTMETRIC metrics{};
    ::GetTextMetricsA(dc, &metrics);
    char key[96];
    snprintf(key, sizeof key, "%d:%d:%d:%s", (int)metrics.tmHeight, (int)metrics.tmWeight,
             (int)metrics.tmAveCharWidth, label);
    const auto cached = scratch.cache.find(key);
    if (cached != scratch.cache.end()) {
        ::SelectObject(dc, oldFont);
        return cached->second;
    }
    SIZE extent{};
    ::GetTextExtentPoint32A(dc, label, (int)strlen(label), &extent);
    if (!scratch.ready(2 * InkScratch::origin + extent.cx)) {
        ::SelectObject(dc, oldFont);
        throw std::runtime_error("Cannot resize input glyph measurement bitmap");
    }
    const int size = InkScratch::size, origin = InkScratch::origin;
    const RECT all{0, 0, scratch.width, size};
    HBRUSH black = ::CreateSolidBrush(RGB(0, 0, 0));
    ::FillRect(dc, &all, black);
    ::DeleteObject((HGDIOBJ)black);
    ::SetBkMode(dc, TRANSPARENT);
    ::SetTextColor(dc, RGB(255, 255, 255));
    ::TextOutA(dc, origin, origin, label, (int)strlen(label));
    MFXDIB pixels{};
    if (MfxGetDCDib(dc, &pixels)) {
        const int pitch = MfxDIBPitch(&pixels);
        bool any = false;
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < scratch.width; ++x) {
                if (!pixels.pBits[y * pitch + x]) continue;
                if (!any) ink = {x, y, x + 1, y + 1};
                any = true;
                if (x < ink.left) ink.left = x;
                if (y < ink.top) ink.top = y;
                if (x + 1 > ink.right) ink.right = x + 1;
                if (y + 1 > ink.bottom) ink.bottom = y + 1;
            }
        if (any) {
            ink.left -= origin;
            ink.right -= origin;
            ink.top -= origin;
            ink.bottom -= origin;
        }
    }
    ::SelectObject(dc, oldFont);
    scratch.cache[key] = ink;
    return ink;
}

// Glyphs are as tall as the font's capitals plus a 3px margin above and below, so every label
// fits inside the rim and is exactly centered vertically.
int GlyphHeight(HFONT font)
{
    const RECT capital = TextInk(font, "A");
    const int height = capital.bottom - capital.top + 6;
    return height > 9 ? height : 13;
}

// A single character sits in a circle; longer labels in a pill of the same height, with the
// same margin at the sides as above and below.
int GlyphWidth(HFONT font, const char *label)
{
    const int height = GlyphHeight(font);
    if (strlen(label) <= 1) return height;
    // The rounded ends need room beyond the vertical margin.
    const RECT ink = TextInk(font, label);
    const int margin = (height - (ink.bottom - ink.top)) / 2 + 2;
    const int width = (ink.right - ink.left) + 2 * margin;
    return width > height ? width : height;
}

// A filled controller-button glyph, plotted per pixel so the circle/pill is exactly symmetric:
// colored fill, 1px black rim, and the white label centered on its inked pixels.
int DrawGlyph(HDC dc, HFONT font, int x, int centerY, const char *label, COLORREF fill,
              bool keycap = false, char symbol = 0)
{
    const int height = GlyphHeight(font);
    const int width = symbol ? height : GlyphWidth(font, label);
    const int top = centerY - height / 2;
    const double radius = height / 2.0, cy = top + radius;
    const double leftCenter = x + radius, rightCenter = x + width - radius;
    for (int py = top; py < top + height; ++py)
        for (int px = x; px < x + width; ++px) {
            const double fx = px + 0.5, fy = py + 0.5;
            const double nearest = fx < leftCenter    ? leftCenter
                                   : fx > rightCenter ? rightCenter
                                                      : fx;
            const double distance = sqrt((fx - nearest) * (fx - nearest) + (fy - cy) * (fy - cy));
            if (!keycap && distance > radius) continue;
            const bool edge =
                keycap ? px == x || px == x + width - 1 || py == top || py == top + height - 1
                       : distance > radius - 1.0;
            ::SetPixel(dc, px, py, edge ? RGB(0, 0, 0) : fill);
        }
    if (symbol) {
        const int c = height / 2, r = c - 3;
        const COLORREF color = symbol == 'A'   ? RGB(100, 180, 255)
                               : symbol == 'B' ? RGB(255, 100, 100)
                               : symbol == 'X' ? RGB(255, 140, 220)
                               : symbol == 'Y' ? RGB(80, 240, 180)
                                               : RGB(255, 255, 255);
        if (symbol == '+' || symbol == '-') {
            const bool even = (height & 1) == 0;
            const int lo = -r;
            const int hi = even ? r - 1 : r;
            for (int sy = lo; sy <= hi; ++sy)
                for (int sx = lo; sx <= hi; ++sx) {
                    const bool onH = even ? (sy == -1 || sy == 0) : (sy == 0);
                    const bool onV = even ? (sx == -1 || sx == 0) : (sx == 0);
                    if (onH || (symbol == '+' && onV))
                        ::SetPixel(dc, x + c + sx, top + c + sy, color);
                }
            return width;
        }
        for (int sy = -r; sy <= r; ++sy)
            for (int sx = -r; sx <= r; ++sx) {
                bool ink = false;
                if (symbol == 'A') ink = abs(sx) == abs(sy);
                if (symbol == 'B') {
                    const int d = sx * sx + sy * sy;
                    ink = d <= r * r && d > (r - 1) * (r - 1);
                }
                if (symbol == 'X') ink = abs(sx) == r || abs(sy) == r;
                if (symbol == 'Y') ink = sy == r || abs(2 * abs(sx) - (sy + r)) <= 1;
                if (ink) ::SetPixel(dc, x + c + sx, top + c + sy, color);
            }
        return width;
    }
    const RECT ink = TextInk(font, label);
    int inkW = ink.right - ink.left;
    const int inkH = ink.bottom - ink.top;
    // A letter whose width parity differs from the circle's cannot be centered; drawing it a
    // second time one pixel to the right widens it by one, so it can.
    const bool widen = (width - inkW) & 1;
    if (widen) ++inkW;
    HGDIOBJ oldFont = ::SelectObject(dc, (HGDIOBJ)font);
    const int oldMode = ::SetBkMode(dc, TRANSPARENT);
    const COLORREF old = ::SetTextColor(dc, RGB(255, 255, 255));
    const int tx = x + (width - inkW) / 2 - ink.left, ty = top + (height - inkH) / 2 - ink.top;
    ::TextOutA(dc, tx, ty, label, (int)strlen(label));
    if (widen) ::TextOutA(dc, tx + 1, ty, label, (int)strlen(label));
    ::SetTextColor(dc, old);
    ::SetBkMode(dc, oldMode);
    ::SelectObject(dc, oldFont);
    return width;
}

// The D-pad: a dark cross.
int DrawPad(HDC dc, int x, int centerY)
{
    HBRUSH brush = ::CreateSolidBrush(RGB(48, 48, 48));
    const RECT across{x, centerY - 2, x + 13, centerY + 3};
    const RECT down{x + 4, centerY - 6, x + 9, centerY + 7};
    ::FillRect(dc, &across, brush);
    ::FillRect(dc, &down, brush);
    ::DeleteObject((HGDIOBJ)brush);
    return 13;
}

const char *InputLabel(const char *role, const char *keyboard, int style)
{
    if (style == MFXGLYPH_KEYBOARD) {
        if (keyboard) return keyboard;
        if (!strcmp(role, "A")) return "Enter";
        if (!strcmp(role, "B") || !strcmp(role, "Start")) return "Esc";
        if (!strcmp(role, "X")) return "N";
        if (!strcmp(role, "LB RB")) return "Tab";
        return "Arrows";
    }
    if (style == MFXGLYPH_NINTENDO) {
        if (!strcmp(role, "LB RB")) return "L R";
        if (!strcmp(role, "LB")) return "L";
        if (!strcmp(role, "RB")) return "R";
        if (!strcmp(role, "LT")) return "ZL";
        if (!strcmp(role, "RT")) return "ZR";
        if (!strcmp(role, "Start")) return "+";
        if (!strcmp(role, "Back")) return "-";
    }
    if (style == MFXGLYPH_PLAYSTATION) {
#if defined(__vita__) || defined(__PSP__)
        if (!strcmp(role, "LB RB")) return "L R";
        if (!strcmp(role, "LB")) return "L";
        if (!strcmp(role, "RB")) return "R";
        if (!strcmp(role, "LT")) return "L2";
        if (!strcmp(role, "RT")) return "R2";
        if (!strcmp(role, "Start")) return "Start";
        if (!strcmp(role, "Back")) return "Select";
#else
        if (!strcmp(role, "LB RB")) return "L1 R1";
        if (!strcmp(role, "LB")) return "L1";
        if (!strcmp(role, "RB")) return "R1";
        if (!strcmp(role, "LT")) return "L2";
        if (!strcmp(role, "RT")) return "R2";
        if (!strcmp(role, "Start")) return "Options";
        if (!strcmp(role, "Back")) return "Share";
#endif
    }
    return role;
}

char GlyphSymbol(const char *role, int style)
{
    if (style == MFXGLYPH_PLAYSTATION && strlen(role) == 1 && strchr("ABXY", role[0]))
        return role[0];
    if (style == MFXGLYPH_NINTENDO) {
        if (!strcmp(role, "Start")) return '+';
        if (!strcmp(role, "Back")) return '-';
    }
    return 0;
}

bool MouseGlyph(const char *role)
{
    return !strcmp(role, "MouseLeft") || !strcmp(role, "MouseRight") || !strcmp(role, "Wheel");
}

int InputWidth(HFONT font, const char *role, const char *keyboard = nullptr, int style = -1)
{
    if (style < 0) style = MfxInputGlyphStyle();
    if (MouseGlyph(role)) return GlyphHeight(font) - 4;
    if (!strcmp(role, "+") && style != MFXGLYPH_KEYBOARD) return 13;
    return GlyphSymbol(role, style) ? GlyphHeight(font)
                                    : GlyphWidth(font, InputLabel(role, keyboard, style));
}

int DrawInput(HDC dc, HFONT font, int x, int centerY, const char *role,
              const char *keyboard = nullptr, int style = -1)
{
    if (style < 0) style = MfxInputGlyphStyle();
    if (MouseGlyph(role)) {
        const int height = GlyphHeight(font), width = height - 4, radius = width / 2;
        const int top = centerY - height / 2;
        for (int py = 0; py < height; ++py)
            for (int px = 0; px < width; ++px) {
                const int dx = px - radius;
                const int dy = py - std::clamp(py, radius, height - 1 - radius);
                const int distance = dx * dx + dy * dy;
                if (distance > radius * radius) continue;
                const bool rim = distance > (radius - 1) * (radius - 1) || py == height / 2 ||
                                 (px == radius && py < height / 2);
                const bool marked =
                    (!strcmp(role, "MouseLeft") && px < radius && py < height / 2) ||
                    (!strcmp(role, "MouseRight") && px > radius && py < height / 2) ||
                    (!strcmp(role, "Wheel") && px == radius && py >= 2 && py <= 5);
                ::SetPixel(dc, x + px, top + py,
                           marked && (!rim || !strcmp(role, "Wheel")) ? RGB(0, 90, 200)
                           : rim                                      ? RGB(0, 0, 0)
                                                                      : RGB(220, 220, 220));
            }
        return width;
    }
    if (!strcmp(role, "+") && style != MFXGLYPH_KEYBOARD) return DrawPad(dc, x, centerY);
    const char *label = InputLabel(role, keyboard, style);
    COLORREF fill = RGB(64, 64, 64);
    if (style == MFXGLYPH_XBOX) {
        if (!strcmp(role, "A")) fill = RGB(0, 150, 0);
        if (!strcmp(role, "B")) fill = RGB(200, 0, 0);
        if (!strcmp(role, "X")) fill = RGB(0, 90, 200);
        if (!strcmp(role, "Y")) fill = RGB(190, 150, 0);
    }
    return DrawGlyph(dc, font, x, centerY, label, fill, style == MFXGLYPH_KEYBOARD,
                     GlyphSymbol(role, style));
}

HFONT HintFont()
{
    struct Font {
        HFONT value = ::CreateFontA(-8, 0, 0, 0, 700, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
        ~Font()
        {
            if (value) ::DeleteObject((HGDIOBJ)value);
        }
    };
    static Font font;
    if (!font.value) throw std::runtime_error("Cannot create input glyph font");
    return font.value;
}
} // namespace

SIZE MfxInputGlyphSize(const char *button, const char *keyboard, int style)
{
    const auto font = HintFont();
    return {InputWidth(font, button, keyboard, style) + 4, GlyphHeight(font) + 4};
}

void MfxDrawInputGlyph(HDC dc, int x, int top, const char *button, const char *keyboard, int style)
{
    MFXDIB frame{};
    if (!MfxGetDCDib(dc, &frame)) throw std::runtime_error("Input glyph target has no bitmap");
    const SIZE size = MfxInputGlyphSize(button, keyboard, style);
    const MFXHINT hint{button, "", keyboard, style};
    MfxDrawHintStrip(&frame, 0, x, top, x + size.cx, top + size.cy, &hint, 1, RGB(255, 255, 255));
}

void MfxDrawConsolePanel(HDC dc, const RECT &bounds, const CString &title, HFONT titleFont,
                         int captionHeight, HFONT hintFont, int hints, const char *selectLabel,
                         const char *backLabel, const char *altLabel)
{
    CBrush face(::GetSysColor(COLOR_3DFACE));
    ::FillRect(dc, &bounds, (HBRUSH)face.m_hObject);
    ConsoleBevel(dc, bounds, 3, false);
    const int oldMode = ::SetBkMode(dc, TRANSPARENT);
    if (captionHeight > 0) {
        HGDIOBJ oldFont = ::SelectObject(dc, (HGDIOBJ)titleFont);
        SIZE size{};
        ::GetTextExtentPoint32A(dc, title, title.GetLength(), &size);
        TEXTMETRIC metrics{};
        ::GetTextMetricsA(dc, &metrics);
        const COLORREF old = ::SetTextColor(dc, ::GetSysColor(COLOR_BTNTEXT));
        ::TextOutA(dc, (bounds.left + bounds.right - size.cx) / 2,
                   bounds.top + 3 + (captionHeight - 2 - metrics.tmHeight) / 2, title,
                   title.GetLength());
        ::SetTextColor(dc, old);
        ::SelectObject(dc, oldFont);
        const int y = bounds.top + 3 + captionHeight - 2;
        ConsoleBevel(dc, RECT{bounds.left + 6, y, bounds.right - 6, y + 2}, 1, true);
    }
    const int footer = MfxConsoleFooterHeight();
    if (hints && footer) {
        const int top = bounds.bottom - 3 - footer;
        ConsoleBevel(dc, RECT{bounds.left + 6, top, bounds.right - 6, top + 2}, 1, true);
        HGDIOBJ oldFont = ::SelectObject(dc, (HGDIOBJ)hintFont);
        const bool spanish = MfxIsSpanish();
        struct Hint {
            int flag;
            const char *glyph;
            COLORREF color;
            const char *english, *spanish;
        } const all[] = {
            {MFX_HINT_MOVE, nullptr, 0, "Move", "Mover"},
            {MFX_HINT_FIELD, "LB RB", RGB(64, 64, 64), "Field", "Campo"},
            {MFX_HINT_SELECT, "A", RGB(0, 150, 0), selectLabel ? selectLabel : "Select",
             selectLabel ? selectLabel : "Elegir"},
            {MFX_HINT_ALT, "X", RGB(0, 90, 200), altLabel ? altLabel : "",
             altLabel ? altLabel : ""},
            {MFX_HINT_BACK, "B", RGB(200, 0, 0), backLabel ? backLabel : "Back",
             backLabel ? backLabel : "Volver"},
        };
        // Measure so the row can be centered; narrow panels drop the LB/RB, then D-pad, hints.
        auto measure = [&](int shown) {
            int width = 0, count = 0;
            for (const auto &hint : all) {
                if (!(shown & hint.flag)) continue;
                SIZE label{};
                const char *text = spanish ? hint.spanish : hint.english;
                ::GetTextExtentPoint32A(dc, text, (int)strlen(text), &label);
                width += InputWidth(hintFont, hint.glyph ? hint.glyph : "+") + 4 + label.cx;
                ++count;
            }
            return width + (count > 1 ? (count - 1) * 12 : 0);
        };
        const int room = bounds.right - bounds.left - 16;
        if (measure(hints) > room) hints &= ~MFX_HINT_FIELD;
        if (measure(hints) > room) hints &= ~MFX_HINT_MOVE;
        const int total = measure(hints);
        int x = (bounds.left + bounds.right - total) / 2;
        const int centerY = top + 2 + (footer - 2) / 2;
        TEXTMETRIC metrics{};
        ::GetTextMetricsA(dc, &metrics);
        for (const auto &hint : all) {
            if (!(hints & hint.flag)) continue;
            x += DrawInput(dc, hintFont, x, centerY, hint.glyph ? hint.glyph : "+");
            x += 4;
            const char *text = spanish ? hint.spanish : hint.english;
            const COLORREF old = ::SetTextColor(dc, ::GetSysColor(COLOR_BTNTEXT));
            ::TextOutA(dc, x, centerY - metrics.tmHeight / 2, text, (int)strlen(text));
            ::SetTextColor(dc, old);
            SIZE label{};
            ::GetTextExtentPoint32A(dc, text, (int)strlen(text), &label);
            x += label.cx + 12;
        }
        ::SelectObject(dc, oldFont);
    }
    ::SetBkMode(dc, oldMode);
}

void MfxDrawHintStrip(MFXDIB *pFrame, int yOffset, int left, int top, int right, int bottom,
                      const MFXHINT *pHints, int nHints, unsigned background)
{
    const int width = right - left, height = bottom - top;
    if (!pFrame || !pFrame->pPal || width <= 0 || height <= 0 || nHints <= 0) return;
    // Keep inline keycaps as well as complete rows; cap cached pixels at 1 MiB.
    // Validate only palette entries actually referenced by the cached strip so
    // Indy's per-tick palette cycling (indices 160..245) does not bust the cache.
    struct UsedColor {
        BYTE index;
        RGBQUAD rgb;
    };
    struct CachedStrip {
        std::string key;
        std::vector<BYTE> pixels;
        std::vector<UsedColor> usedColors;
    };
    static CachedStrip cache[64];
    static unsigned next = 0;
    std::string key = std::to_string(width) + "x" + std::to_string(height);
    if (background == 0xffffffffu) background = ::GetSysColor(COLOR_3DFACE);
    key += ":" + std::to_string(background);
    for (int i = 0; i < nHints; ++i)
        key += std::string("|") + pHints[i].button + ":" + pHints[i].label + ":" +
               (pHints[i].keyboard ? pHints[i].keyboard : "") + ":" +
               std::to_string(pHints[i].style < 0 ? MfxInputGlyphStyle() : pHints[i].style);
    const int framePitch = MfxDIBPitch(pFrame);
    auto blit = [&](const BYTE *source, int sourcePitch) {
        const int first = std::max(0, -left), last = std::min(width, pFrame->nWidth - left);
        if (first >= last) return;
        const int firstRow = std::max(0, -top - yOffset);
        const int lastRow = std::min(height, pFrame->nHeight - top - yOffset);
        for (int row = firstRow; row < lastRow; ++row) {
            const int y = top + row + yOffset;
            memcpy(pFrame->pBits + y * framePitch + left + first,
                   source + row * sourcePitch + first, last - first);
        }
    };
    for (const auto &entry : cache) {
        if (key != entry.key) continue;
        bool paletteMatches = true;
        for (const auto &c : entry.usedColors) {
            const RGBQUAD &cur = pFrame->pPal[c.index];
            if (cur.rgbRed != c.rgb.rgbRed || cur.rgbGreen != c.rgb.rgbGreen ||
                cur.rgbBlue != c.rgb.rgbBlue) {
                paletteMatches = false;
                break;
            }
        }
        if (paletteMatches) {
            blit(entry.pixels.data(), width);
            return;
        }
    }
    HFONT font = HintFont();
    HDC dc = ::CreateCompatibleDC(0);
    struct {
        BITMAPINFOHEADER h;
        RGBQUAD pal[256];
    } info{};
    info.h.biSize = sizeof(BITMAPINFOHEADER);
    info.h.biWidth = width;
    info.h.biHeight = -height;
    info.h.biPlanes = 1;
    info.h.biBitCount = 8;
    info.h.biClrUsed = 256;
    memcpy(info.pal, pFrame->pPal, sizeof info.pal);
    void *bits = nullptr;
    HBITMAP dib = ::CreateDIBSection(dc, (BITMAPINFO *)&info, 0, &bits, 0, 0);
    if (!dc || !dib) {
        if (dib) ::DeleteObject((HGDIOBJ)dib);
        if (dc) ::DeleteDC(dc);
        throw std::runtime_error("Cannot create input glyph bitmap");
    }
    HGDIOBJ oldBitmap = ::SelectObject(dc, (HGDIOBJ)dib);
    ::SetDIBColorTable(dc, 0, 256, pFrame->pPal);
    HGDIOBJ oldFont = ::SelectObject(dc, (HGDIOBJ)font);
    const RECT all{0, 0, width, height};
    CBrush face(background);
    ::FillRect(dc, &all, (HBRUSH)face.m_hObject);
    const int oldMode = ::SetBkMode(dc, TRANSPARENT);
    auto hintWidth = [&](const MFXHINT &hint) {
        SIZE label{};
        ::GetTextExtentPoint32A(dc, hint.label, (int)strlen(hint.label), &label);
        return InputWidth(font, hint.button, hint.keyboard, hint.style) + 4 + (int)label.cx;
    };
    int shown = nHints, total = 0;
    for (;;) {
        total = 0;
        for (int i = 0; i < shown; ++i)
            total += hintWidth(pHints[i]) + (i ? 14 : 0);
        if (total <= width - 8 || shown == 1) break;
        --shown;
    }
    TEXTMETRIC metrics{};
    ::GetTextMetricsA(dc, &metrics);
    int x = (width - total) / 2;
    const int centerY = height / 2;
    for (int i = 0; i < shown; ++i) {
        const char *button = pHints[i].button;
        x += DrawInput(dc, font, x, centerY, button, pHints[i].keyboard, pHints[i].style);
        x += 4;
        const COLORREF old = ::SetTextColor(dc, ::GetSysColor(COLOR_BTNTEXT));
        ::TextOutA(dc, x, centerY - metrics.tmHeight / 2, pHints[i].label,
                   (int)strlen(pHints[i].label));
        ::SetTextColor(dc, old);
        SIZE label{};
        ::GetTextExtentPoint32A(dc, pHints[i].label, (int)strlen(pHints[i].label), &label);
        x += label.cx + 14;
    }
    ::SetBkMode(dc, oldMode);
    MFXDIB strip{};
    const int sourcePitch = MfxGetDCDib(dc, &strip) ? MfxDIBPitch(&strip) : (width + 3) & ~3;
    std::vector<BYTE> pixels((size_t)width * height);
    for (int row = 0; row < height; ++row)
        memcpy(&pixels[(size_t)row * width],
               static_cast<const BYTE *>(bits) + (size_t)row * sourcePitch, width);
    blit(pixels.data(), width);
    if (pixels.size() <= 16 * 1024) {
        bool seen[256]{};
        std::vector<UsedColor> used;
        for (BYTE px : pixels) {
            if (!seen[px]) {
                seen[px] = true;
                used.push_back({px, pFrame->pPal[px]});
            }
        }
        cache[next++ % 64] = {std::move(key), std::move(pixels), std::move(used)};
    }
    ::SelectObject(dc, oldFont);
    ::SelectObject(dc, oldBitmap);
    ::DeleteObject((HGDIOBJ)dib);
    ::DeleteDC(dc);
}

bool MfxButtonKey(HWND button, UINT message, WPARAM key)
{
    if (!MfxIsWnd(button)) return false;
    if (message == WM_KILLFOCUS) {
        if (button->keyboardKey) MfxSendMsg(button, BM_SETSTATE, FALSE, 0);
        button->keyboardKey = 0;
        return false;
    }
    if (key != VK_SPACE || (message != WM_KEYDOWN && message != WM_KEYUP)) return false;
    if (!MfxWndEnabled(button) || !MfxWndVisible(button) || g_mfxFocus != button) return true;
    if (message == WM_KEYDOWN) {
        button->keyboardKey = VK_SPACE;
        MfxSendMsg(button, BM_SETSTATE, TRUE, 0);
    } else if (button->keyboardKey == VK_SPACE) {
        button->keyboardKey = 0;
        MfxSendMsg(button, BM_SETSTATE, FALSE, 0);
        ::PostMessageA(button->hParent, WM_COMMAND, MAKELONG(button->nId, BN_CLICKED),
                       (LPARAM)button);
    }
    return true;
}

bool MfxScrollKey(HWND scroll, UINT message, WPARAM key)
{
    if (!MfxIsWnd(scroll) || (message != WM_KEYDOWN && message != WM_KEYUP)) return false;
    UINT code;
    const bool vertical = scroll->style & SBS_VERT;
    switch (key) {
    case VK_LEFT:
        if (vertical) return false;
        code = SB_LINEUP;
        break;
    case VK_RIGHT:
        if (vertical) return false;
        code = SB_LINEDOWN;
        break;
    case VK_UP:
        if (!vertical) return false;
        code = SB_LINEUP;
        break;
    case VK_DOWN:
        if (!vertical) return false;
        code = SB_LINEDOWN;
        break;
    case VK_PRIOR: code = SB_PAGEUP; break;
    case VK_NEXT: code = SB_PAGEDOWN; break;
    case VK_HOME: code = SB_TOP; break;
    case VK_END: code = SB_BOTTOM; break;
    default: return false;
    }
    if (MfxWndEnabled(scroll) && MfxWndVisible(scroll))
        MfxSendMsg(scroll->hParent, vertical ? WM_VSCROLL : WM_HSCROLL,
                   MAKELONG(message == WM_KEYUP ? SB_ENDSCROLL : code, 0), (LPARAM)scroll);
    return true;
}

bool MfxDialogKey(HWND dialog, MSG *message, UINT defaultId, UINT cancelId)
{
    if (!MfxIsWnd(dialog) || (message->message != WM_KEYDOWN && message->message != WM_KEYUP &&
                              message->message != WM_CHAR))
        return false;
    HWND focus = MfxIsWnd(g_mfxFocus) ? g_mfxFocus : nullptr;
    HWND owner = focus;
    while (MfxIsWnd(owner) && owner != dialog)
        owner = owner->hParent;
    if (owner != dialog) focus = nullptr;
    message->hwnd = focus ? focus : dialog;
    const auto code = MfxSendMsg(focus, WM_GETDLGCODE, message->wParam, (LPARAM)message);
    if (code & DLGC_WANTMESSAGE) return false;
    if (message->message == WM_CHAR) {
        if (message->wParam == VK_TAB && (code & DLGC_WANTTAB)) return false;
        return message->wParam == VK_TAB || message->wParam == VK_RETURN ||
               message->wParam == VK_ESCAPE || (g_mfxKeyState[VK_MENU] & 0x80);
    }
    const auto key = message->wParam;
    const bool down = message->message == WM_KEYDOWN;
    if (key == VK_TAB && !(code & DLGC_WANTTAB)) {
        if (down)
            if (auto next =
                    MfxNextDialogControl(dialog, focus, g_mfxKeyState[VK_SHIFT] & 0x80, true))
                ::SetFocus(next);
        return true;
    }
    if ((key == VK_UP || key == VK_DOWN || key == VK_LEFT || key == VK_RIGHT) &&
        !(code & DLGC_WANTARROWS)) {
        if (down)
            if (auto next =
                    MfxNextDialogControl(dialog, focus, key == VK_LEFT || key == VK_UP, false))
                ::SetFocus(next);
        return true;
    }
    HWND button = nullptr;
    UINT command = 0;
    if (key == VK_RETURN) {
        if (code & DLGC_BUTTON)
            button = focus;
        else {
            for (int i = 0; i < g_nWnds; ++i)
                if (g_aWnds[i]->hParent == dialog &&
                    (MfxSendMsg(g_aWnds[i], WM_GETDLGCODE, 0, 0) & DLGC_DEFPUSHBUTTON)) {
                    button = g_aWnds[i];
                    break;
                }
            if (!button)
                if (auto control = dialog->pWnd->GetDlgItem(defaultId)) button = control->m_hWnd;
        }
        command = button ? button->nId : defaultId;
    } else if (key == VK_ESCAPE) {
        command = cancelId;
        if (auto control = dialog->pWnd->GetDlgItem(cancelId)) button = control->m_hWnd;
    } else if (down && (g_mfxKeyState[VK_MENU] & 0x80) && !(g_mfxKeyState[VK_CONTROL] & 0x80)) {
        for (int i = 0; i < g_nWnds; ++i) {
            auto child = g_aWnds[i];
            if (child->hParent != dialog || !MfxWndVisible(child) || !MfxWndEnabled(child) ||
                MfxMnemonic(CString(child->text ? child->text : "")) != (int)key)
                continue;
            const auto childCode = MfxSendMsg(child, WM_GETDLGCODE, 0, 0);
            if (childCode & DLGC_BUTTON) {
                ::SetFocus(child);
                button = child;
                command = child->nId;
            } else if (auto next = MfxNextDialogControl(dialog, child, false, true))
                ::SetFocus(next);
            if (command) ::PostMessageA(dialog, WM_COMMAND, command, (LPARAM)button);
            return true;
        }
        return true;
    } else
        return false;
    if (down && command &&
        (!button || ((MfxWndVisible(button) || button->bConsoleHidden) && MfxWndEnabled(button))))
        ::PostMessageA(dialog, WM_COMMAND, MAKELONG(command, BN_CLICKED), (LPARAM)button);
    return true;
}

HWND MfxWndFromPoint(POINT pt)
{
    // Registry order is back-to-front; parents precede their children.
    HWND hHit = 0;
    for (int i = 0; i < g_nWnds; i++) {
        HWND h = g_aWnds[i];
        if (!MfxWndVisible(h) || !h->hParent) continue;
        if (h == g_hRoot) continue;
        if (h->nId == AFX_IDW_PANE_FIRST) continue; // the view: fallback target
        if (pt.x >= h->rc.left && pt.x < h->rc.right && pt.y >= h->rc.top && pt.y < h->rc.bottom)
            hHit = h;
    }
    return hHit;
}

void MfxPaintChildren()
{
    MfxTouchHold(); // one present for the whole child pass
    for (int i = 0; i < g_nWnds; i++) {
        HWND h = g_aWnds[i];
        if (MfxWndVisible(h) && h->hParent && h->nId != AFX_IDW_PANE_FIRST && h->pWnd)
            MfxDispatchMsg(h->pWnd, WM_PAINT, 0, 0);
    }
#ifdef __PSP__
    MfxPspConsumeTouchDirtyRect(nullptr);
#endif
    MfxTouchRelease(MfxScreenDC());
}

#ifdef __PSP__
static void MfxPaintOverlappedChildren()
{
    RECT dirty{};
    if (!MfxPspConsumeTouchDirtyRect(&dirty)) return;
    MfxTouchHold();
    for (int i = 0; i < g_nWnds; i++) {
        HWND h = g_aWnds[i];
        if (MfxWndVisible(h) && h->hParent && h->nId != AFX_IDW_PANE_FIRST && h->pWnd) {
            if (h->rc.left - 4 < dirty.right && h->rc.right + 4 > dirty.left &&
                h->rc.top - 4 < dirty.bottom && h->rc.bottom + 4 > dirty.top) {
                MfxDispatchMsg(h->pWnd, WM_PAINT, 0, 0);
                if (h->rc.left < dirty.left) dirty.left = h->rc.left;
                if (h->rc.right > dirty.right) dirty.right = h->rc.right;
                if (h->rc.top < dirty.top) dirty.top = h->rc.top;
                if (h->rc.bottom > dirty.bottom) dirty.bottom = h->rc.bottom;
            }
        }
    }
    MfxPspConsumeTouchDirtyRect(nullptr);
    MfxTouchRelease(MfxScreenDC());
}
#endif

HDC MfxScreenDC()
{
    if (!g_hScreenDC)
        g_hScreenDC = ::CreateCompatibleDC(0); // DIB attached when the root window is sized
    return g_hScreenDC;
}

// Attach the screen DIB once the root window's client size is known. Its color table starts as
// an 8bpp display does: the 20 Win95 STATIC colors in slots 0-9/246-255 (gray C0C0C0 among
// them) over an identity-gray middle, so chrome drawn before the game realizes its palette maps
// to real system colors (OnEraseBkgnd's COLOR_BTNFACE fill → static gray, never a slot the
// game's palette later turns into a game color).
static void MfxCreateScreenDib(int cx, int cy)
{
    if (cx <= 0 || cy <= 0) return;
    struct {
        BITMAPINFOHEADER h;
        RGBQUAD pal[256];
    } bmi;
    memset(&bmi, 0, sizeof bmi);
    bmi.h.biSize = sizeof(BITMAPINFOHEADER);
    bmi.h.biWidth = cx;
    bmi.h.biHeight = -cy;
    bmi.h.biPlanes = 1;
    bmi.h.biBitCount = 8;
    bmi.h.biClrUsed = 256;
    PALETTEENTRY aSys[256];
    ::GetSystemPaletteEntries(0, 0, 256, aSys);
    for (int i = 0; i < 256; i++) {
        const bool bStatic = i < 10 || i >= 246;
        bmi.pal[i].rgbRed = bStatic ? aSys[i].peRed : (BYTE)i;
        bmi.pal[i].rgbGreen = bStatic ? aSys[i].peGreen : (BYTE)i;
        bmi.pal[i].rgbBlue = bStatic ? aSys[i].peBlue : (BYTE)i;
    }
    void *pBits = 0;
    HBITMAP hDib = ::CreateDIBSection(MfxScreenDC(), (BITMAPINFO *)&bmi, 0, &pBits, 0, 0);
    if (hDib) {
        ::SelectObject(MfxScreenDC(), hDib);
        // A later application session (launcher → game) sizes a fresh screen for its own root.
        if (g_hScreenDib) ::DeleteObject(g_hScreenDib);
        g_hScreenDib = hDib;
    }
    // children re-composite over every screen write (DrawGameArea would erase them otherwise)
#ifdef __PSP__
    MfxSetScreenOverlayHook(MfxScreenDC(), MfxPaintOverlappedChildren);
#else
    MfxSetScreenOverlayHook(MfxScreenDC(), MfxPaintChildren);
#endif
}

// ── message-map dispatch engine ──────────────────────────────────────────────────────────────

static const AFX_MSGMAP_ENTRY *MfxFindEntry(CCmdTarget *pTarget, UINT message, UINT nCode, UINT nID)
{
    const AFX_MSGMAP *pMap = pTarget->GetMessageMap();
    for (; pMap; pMap = pMap->pfnGetBaseMap ? pMap->pfnGetBaseMap() : 0)
        for (const AFX_MSGMAP_ENTRY *pE = pMap->lpEntries; pE->nSig != AfxSig_end; pE++) {
            if (pE->nMessage != message) continue;
            if (message == WM_COMMAND && (pE->nCode != nCode || nID < pE->nID || nID > pE->nLastID))
                continue;
            return pE;
        }
    return 0;
}

// Call one map entry with wParam/lParam cracked per its AfxSig (Win32 packing conventions).
// Member-pointer punning through the union is the same mechanism real MFC uses.
static LRESULT MfxCallEntry(CWnd *pWnd, const AFX_MSGMAP_ENTRY *pE, WPARAM wParam, LPARAM lParam)
{
    union {
        AFX_PMSG pfn;
        void (CWnd::*vv)();
        void (CWnd::*vw)(UINT);
        void (CWnd::*vwl)(UINT, LPARAM);
        void (CWnd::*vwww)(UINT, UINT, UINT);
        void (CWnd::*vwp)(UINT, CPoint);
        void (CWnd::*vwii)(UINT, int, int);
        void (CWnd::*vbw)(BOOL, UINT);
        void (CWnd::*vwwx)(UINT, UINT, CScrollBar *);
        void (CWnd::*vwWb)(UINT, CWnd *, BOOL);
        void (CWnd::*vW)(CWnd *);
        void (CWnd::*vM)(MINMAXINFO *);
        int (CWnd::*is)(LPCREATESTRUCT);
        BOOL (CWnd::*bv)();
        UINT (CWnd::*uv)();
        BOOL (CWnd::*bD)(CDC *);
        BOOL (CWnd::*bWww)(CWnd *, UINT, UINT);
        HBRUSH (CWnd::*hDWw)(CDC *, CWnd *, UINT);
    } m;
    m.pfn = pE->pfn;
    switch (pE->nSig) {
    case AfxSig_vv: (pWnd->*m.vv)(); return 0;
    case AfxSig_uv: return (pWnd->*m.uv)();
    case AfxSig_vw: (pWnd->*m.vw)((UINT)wParam); return 0;           // WM_TIMER / cmd range
    case AfxSig_vwl: (pWnd->*m.vwl)((UINT)wParam, lParam); return 0; // WM_SYSCOMMAND
    case AfxSig_vwww:
        (pWnd->*m.vwww)((UINT)wParam, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam));
        return 0;
    case AfxSig_vwp: {
        CPoint pt((int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
        (pWnd->*m.vwp)((UINT)wParam, pt);
        return 0;
    }
    case AfxSig_vwii:
        (pWnd->*m.vwii)((UINT)wParam, (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam));
        return 0;
    case AfxSig_vbw: (pWnd->*m.vbw)((BOOL)wParam, (UINT)lParam); return 0; // WM_SHOWWINDOW
    case AfxSig_vwwx:
        (pWnd->*m.vwwx)((UINT)LOWORD(wParam), (UINT)HIWORD(wParam),
                        (CScrollBar *)CWnd::FromHandle((HWND)lParam));
        return 0;
    case AfxSig_vwWb:
        (pWnd->*m.vwWb)((UINT)LOWORD(wParam), CWnd::FromHandle((HWND)lParam), (BOOL)HIWORD(wParam));
        return 0;                                                            // WM_ACTIVATE
    case AfxSig_vW: (pWnd->*m.vW)(CWnd::FromHandle((HWND)wParam)); return 0; // WM_PALETTE*
    case AfxSig_vM: (pWnd->*m.vM)((MINMAXINFO *)lParam); return 0;
    case AfxSig_is: return (pWnd->*m.is)((LPCREATESTRUCT)lParam); // WM_CREATE
    case AfxSig_bv: return (pWnd->*m.bv)();
    case AfxSig_bD: return (pWnd->*m.bD)(CDC::FromHandle((HDC)wParam)); // WM_ERASEBKGND
    case AfxSig_bWww:
        return (pWnd->*m.bWww)(CWnd::FromHandle((HWND)wParam), (UINT)LOWORD(lParam),
                               (UINT)HIWORD(lParam)); // WM_SETCURSOR
    case AfxSig_hDWw:
        return (LRESULT)(ULONG_PTR)(pWnd->*m.hDWw)(CDC::FromHandle((HDC)wParam),
                                                   CWnd::FromHandle((HWND)lParam),
                                                   (UINT)HIWORD(lParam)); // WM_CTLCOLOR
    }
    return 0;
}

static std::function<bool()> g_gameFoldersHandler;
static std::function<void()> g_displayOptionsSavedHandler;
static std::function<void()> g_uiModeChangedHandler;

void MfxSetGameFoldersHandler(std::function<bool()> handler)
{
    g_gameFoldersHandler = std::move(handler);
}

bool MfxGameFoldersAvailable() { return bool(g_gameFoldersHandler); }

void MfxSetDisplayOptionsSavedHandler(std::function<void()> handler)
{
    g_displayOptionsSavedHandler = std::move(handler);
}

void MfxSetUiModeChangedHandler(std::function<void()> handler)
{
    g_uiModeChangedHandler = std::move(handler);
}

void MfxApplyUiModeChange()
{
    HWND hRoot = MfxRootWnd();
    if (!hRoot) {
        if (g_uiModeChangedHandler) g_uiModeChangedHandler();
        return;
    }

    const auto &layout = oda::layout::current();
    const int newW = layout.client_width;
    const int newH = layout.client_height;

    RGBQUAD savedPal[256];
    bool hasPal = false;
    MFXDIB oldDib{};
    if (MfxGetDCDib(MfxScreenDC(), &oldDib) && oldDib.pPal) {
        memcpy(savedPal, oldDib.pPal, sizeof savedPal);
        hasPal = true;
    }

    hRoot->rc = RECT{0, 0, newW, newH};
    if (hRoot->clientDC) {
        ::DeleteDC(hRoot->clientDC);
        hRoot->clientDC = 0;
    }
    if (hRoot->pWnd) {
        if (CView *pView = ((CFrameWnd *)hRoot->pWnd)->GetActiveView()) {
            if (pView->m_hWnd && MfxIsWnd(pView->m_hWnd)) {
                pView->m_hWnd->rc = RECT{0, 0, newW, newH};
                if (pView->m_hWnd->clientDC) {
                    ::DeleteDC(pView->m_hWnd->clientDC);
                    pView->m_hWnd->clientDC = 0;
                }
            }
        }
    }

    MfxCreateScreenDib(newW, newH);
    if (hasPal) ::SetDIBColorTable(MfxScreenDC(), 0, 256, savedPal);

    MfxMenuShutdown();
    MfxMenuInit();

    if (g_uiModeChangedHandler) g_uiModeChangedHandler();

    MfxApplyUiModeResize();
    MfxSetDirty();
}

void MfxNotifyDisplayOptionsChanged()
{
    if (!g_displayOptionsSavedHandler) return;
    try {
        g_displayOptionsSavedHandler();
    } catch (const std::exception &error) {
        std::fprintf(stderr, "microfx: display options save failed: %s\n", error.what());
    }
}

bool MfxShowGameFolders()
{
    if (!g_gameFoldersHandler || g_mfxModalDepth) return false;
    try {
        return g_gameFoldersHandler();
    } catch (const std::exception &error) {
        std::fprintf(stderr, "open-desktop-adventures: %s\n", error.what());
        AfxMessageBox(error.what(), MB_ICONSTOP);
        return false;
    }
}

// MFC WM_COMMAND routing order: active view → document → frame → app (CView::OnCmdMsg tries
// GetDocument() before falling through to its parent frame). CDocument is a CCmdTarget but NOT
// a CWnd, so it can't ride the CWnd-typed aTargets/MfxCallEntry path the other targets use below
// — it gets its own small dispatch, same shape as the app fallback already had.
static LRESULT MfxDispatchCommand(CWnd *pWnd, WPARAM wParam, LPARAM lParam)
{
    UINT nID = LOWORD(wParam), nCode = HIWORD(wParam);
    if (dynamic_cast<CDialog *>(pWnd)) {
        const auto entry = MfxFindEntry(pWnd, WM_COMMAND, nCode, nID);
        return entry ? MfxCallEntry(pWnd, entry, wParam, lParam) : 0;
    }
    CWnd *pFrame = MfxRootWnd() ? MfxRootWnd()->pWnd : 0;
    CView *pView = pFrame ? ((CFrameWnd *)pFrame)->GetActiveView() : 0;

    if (pView) {
        const AFX_MSGMAP_ENTRY *pE = MfxFindEntry(pView, WM_COMMAND, nCode, nID);
        if (pE) return MfxCallEntry(pView, pE, wParam, lParam);
    }
    CDocument *pDoc = pView ? pView->GetDocument() : 0;
    if (pDoc) {
        const AFX_MSGMAP_ENTRY *pE = MfxFindEntry(pDoc, WM_COMMAND, nCode, nID);
        if (pE && pE->nSig == AfxSig_vv) {
            union {
                AFX_PMSG pfn;
                void (CCmdTarget::*vv)();
            } m;
            m.pfn = pE->pfn;
            (pDoc->*m.vv)();
            return 0;
        }
    }
    CWnd *aTargets[2] = {pFrame, 0};
    if (pWnd != pView && pWnd != pFrame) aTargets[1] = pWnd; // a directly-addressed control parent
    for (int i = 0; i < 2; i++) {
        if (!aTargets[i]) continue;
        const AFX_MSGMAP_ENTRY *pE = MfxFindEntry(aTargets[i], WM_COMMAND, nCode, nID);
        if (pE) return MfxCallEntry(aTargets[i], pE, wParam, lParam);
    }
    // last stop: the app object (ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew) etc.)
    CWinApp *pApp = AfxGetApp();
    if (pApp) {
        const AFX_MSGMAP_ENTRY *pE = MfxFindEntry(pApp, WM_COMMAND, nCode, nID);
        if (pE) {
            union {
                AFX_PMSG pfn;
                void (CCmdTarget::*vv)();
            } m;
            m.pfn = pE->pfn;
            if (pE->nSig == AfxSig_vv) {
                (pApp->*m.vv)();
                return 0;
            }
        }
    }
    if (nID == MFX_ID_GAME_FOLDERS && nCode == CN_COMMAND) MfxShowGameFolders();
    if (nID == MFX_ID_DISPLAY_OPTIONS && nCode == CN_COMMAND) MfxShowDisplayOptions();
    return 0;
}

// CN_UPDATE_COMMAND_UI query (menu bar, mfxmenu.cpp): the same view→document→frame→app chain as
// MfxDispatchCommand, but calling an ON_UPDATE_COMMAND_UI handler (AfxSig_cmdui) synchronously —
// real MFC's CFrameWnd::OnInitMenuPopup shape, minus the popup-tracking part (that's mfxmenu.cpp).
// Every target here is addressed as CCmdTarget* (not CWnd*) specifically so CDocument — a
// CCmdTarget but not a CWnd — rides the exact same lookup as the others.
BOOL MfxQueryCmdUI(CCmdUI *pCmdUI)
{
    CWnd *pFrame = MfxRootWnd() ? MfxRootWnd()->pWnd : 0;
    CView *pView = pFrame ? ((CFrameWnd *)pFrame)->GetActiveView() : 0;
    CDocument *pDoc = pView ? pView->GetDocument() : 0;
    CCmdTarget *aTargets[4] = {(CCmdTarget *)pView, (CCmdTarget *)pDoc, (CCmdTarget *)pFrame,
                               (CCmdTarget *)AfxGetApp()};
    UINT nID = pCmdUI->m_nID;
    if (nID == MFX_ID_GAME_FOLDERS) {
        pCmdUI->Enable(MfxGameFoldersAvailable());
        return TRUE;
    }
    if (nID == MFX_ID_DISPLAY_OPTIONS) {
        pCmdUI->Enable(TRUE);
        return TRUE;
    }
    int bHaveCommand = 0;
    for (int i = 0; i < 4; i++) {
        if (!aTargets[i]) continue;
        if (!bHaveCommand && MfxFindEntry(aTargets[i], WM_COMMAND, CN_COMMAND, nID))
            bHaveCommand = 1;
        const AFX_MSGMAP_ENTRY *pE =
            MfxFindEntry(aTargets[i], WM_COMMAND, CN_UPDATE_COMMAND_UI, nID);
        if (pE) {
            union {
                AFX_PMSG pfn;
                void (CCmdTarget::*cmdui)(CCmdUI *);
            } m;
            m.pfn = pE->pfn;
            (aTargets[i]->*m.cmdui)(pCmdUI);
            return TRUE;
        }
    }
    // no ON_UPDATE_COMMAND_UI anywhere: real MFC leaves CCmdUI's default (enabled) if a plain
    // ON_COMMAND handler exists; a totally unhandled id is dead — gray it out.
    if (!bHaveCommand) pCmdUI->m_bEnabled = FALSE;
    return bHaveCommand;
}

LRESULT MfxDispatchMsg(CWnd *pWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!pWnd) return 0;
    // Console UI: Start (posted), or Escape/F10 reaching the game view, open the pause menu.
    // Game loops that own Escape themselves (Yoda's speech) consume it before dispatching.
    if (message == MFX_WM_CONSOLE_MENU ||
        (message == WM_KEYDOWN && (wParam == VK_ESCAPE || wParam == VK_F10) && MfxConsoleTheme() &&
         !g_mfxModalDepth && MfxRootWnd() &&
         pWnd == ((CFrameWnd *)MfxRootWnd()->pWnd)->GetActiveView())) {
        MfxRunConsoleMenu();
        return 0;
    }
    if (message == WM_COMMAND) return MfxDispatchCommand(pWnd, wParam, lParam);
    const AFX_MSGMAP_ENTRY *pE = MfxFindEntry(pWnd, message, 0, 0);
    if (!pE)                                              // unhandled → DefWindowProc-equivalent:
        return pWnd->MfxCtlProc(message, wParam, lParam); // controls do EM_*/BM_*/paint here
    return MfxCallEntry(pWnd, pE, wParam, lParam);
}

// default "DefWindowProc": most messages ignored; base CWnd controls have no extra behavior
LRESULT CWnd::MfxCtlProc(UINT message, WPARAM, LPARAM)
{
    if (message == WM_PAINT) {
        MfxCtlPaint();
        return 0;
    }
    return 0;
}
void CWnd::MfxCtlPaint() {}

LRESULT MfxSendMsg(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!MfxIsWnd(hWnd)) return 0;
    return MfxDispatchMsg(hWnd->pWnd, message, wParam, lParam);
}

// ── posted-message queue (PostMessage semantics for the pump) ────────────────────────────────

static MSG g_aPosted[64];
static int g_nPostedHead = 0, g_nPostedCount = 0;

static void MfxRemovePostedMsg(int index)
{
    for (int j = index; j + 1 < g_nPostedCount; ++j)
        g_aPosted[(g_nPostedHead + j) % 64] = g_aPosted[(g_nPostedHead + j + 1) % 64];
    --g_nPostedCount;
}

BOOL PeekMessageA(LPMSG message, HWND window, UINT minimum, UINT maximum, UINT flags)
{
    if (!message) {
        fprintf(stderr, "microfx: PeekMessage requires an output message\n");
        return FALSE;
    }
    for (int i = 0; i < g_nPostedCount; ++i) {
        const auto &candidate = g_aPosted[(g_nPostedHead + i) % 64];
        if (candidate.message != WM_QUIT) {
            bool matchesWindow = !window;
            if (window == reinterpret_cast<HWND>(-1)) {
                matchesWindow = !candidate.hwnd;
            } else {
                for (HWND owner = candidate.hwnd; MfxIsWnd(owner) && !matchesWindow;
                     owner = owner->hParent)
                    matchesWindow = owner == window;
            }
            if (!matchesWindow || ((minimum || maximum) &&
                                   (candidate.message < minimum || candidate.message > maximum)))
                continue;
        }
        *message = candidate;
        if (flags & PM_REMOVE) MfxRemovePostedMsg(i);
        return TRUE;
    }
    return FALSE;
}

int MfxGetPostedMsg(MSG *pMsg)
{
    if (g_nPostedCount == 0) return 0;
    *pMsg = g_aPosted[g_nPostedHead];
    g_nPostedHead = (g_nPostedHead + 1) % 64;
    g_nPostedCount--;
    return 1;
}

// ── timers ───────────────────────────────────────────────────────────────────────────────────

struct MfxTimer {
    HWND hWnd;
    UINT nId;
    UINT nElapse;
    DWORD nNext;
    int bUsed;
};
static MfxTimer g_aTimers[16];

// one due timer → a WM_TIMER MSG (modal GetMessage loops retrieve timers as messages,
// exactly like Win32 — TextDialog::Run's auto-repeat is a WM_TIMER wParam 1 in the queue)
int MfxNextDueTimer(MSG *pMsg)
{
    DWORD now = GetTickCount();
    for (int i = 0; i < 16; i++) {
        if (!g_aTimers[i].bUsed || (LONG)(now - g_aTimers[i].nNext) < 0) continue;
        // Freeze the game-loop heartbeat (0x1d1d → CDeskcppView::OnTimer) while a microfx modal is
        // up: Win32 modals deactivate+pause the frame, so its OnTimer no-ops. Without this the tick
        // runs behind the dialog and can spawn a speech-bubble (TextDialog::Run) NESTED inside the
        // modal loop — that game loop then becomes the active message drainer and mis-dispatches
        // the dialog's own button WM_COMMAND to the window proc (a no-op) → the dialog can't be
        // closed. Left un-advanced (no nNext bump) so the game resumes on the very next tick after
        // the modal.
        if (g_mfxModalDepth > 0 && g_aTimers[i].nId == 0x1d1d) continue;
        g_aTimers[i].nNext = now + g_aTimers[i].nElapse; // coalesce missed ticks (Win32-like)
        pMsg->hwnd = g_aTimers[i].hWnd;
        pMsg->message = WM_TIMER;
        pMsg->wParam = g_aTimers[i].nId;
        pMsg->lParam = 0;
        pMsg->time = now;
        pMsg->pt = g_mfxCursorPos;
        return 1;
    }
    return 0;
}

void MfxResetWindowSession()
{
    // Destroy whatever the application left behind (top-level windows take their children).
    while (g_nWnds > 0) {
        HWND window = g_aWnds[0];
        while (MfxIsWnd(window->hParent))
            window = window->hParent;
        ::DestroyWindow(window);
    }
    g_hRoot = 0;
    g_bDirty = 0;
    g_uiModeChangedHandler = nullptr;
    g_nPostedHead = g_nPostedCount = 0;
    memset(g_aTimers, 0, sizeof g_aTimers);
    g_mfxQuit = 0;
    g_mfxQuitCode = 0;
    memset(g_mfxKeyState, 0, sizeof g_mfxKeyState);
    g_mfxCapture = 0;
    g_mfxFocus = 0;
    g_mfxCursor = 0;
    g_mfxCursorEverSet = 0;
    g_mfxModalDepth = 0;
    // The palette belongs to the finished application; never leave the screen DC aliasing it.
    if (g_hScreenDC) ::SelectPalette(g_hScreenDC, 0, FALSE);
}

void MfxPumpTimers()
{
    MSG msg;
    // A handler may run a long modal loop. Its queued input must run before
    // another now-overdue heartbeat, rather than starving behind repeated ticks.
    if (MfxNextDueTimer(&msg)) MfxSendMsg(msg.hwnd, msg.message, msg.wParam, msg.lParam);
}

void MfxRearmTimers()
{
    const DWORD now = GetTickCount();
    for (auto &timer : g_aTimers) {
        if (!timer.bUsed) continue;
        timer.nNext = now + timer.nElapse;
        // WaitMessage during initial painting may already have queued an overdue timer.
        for (int i = g_nPostedCount - 1; i >= 0; --i) {
            const auto &message = g_aPosted[(g_nPostedHead + i) % 64];
            if (message.message == WM_TIMER && message.hwnd == timer.hWnd &&
                message.wParam == timer.nId)
                MfxRemovePostedMsg(i);
        }
    }
}

// ── paint ────────────────────────────────────────────────────────────────────────────────────

void MfxSetDirty() { g_bDirty = 1; }

void MfxPaintIfDirty()
{
    if (!g_bDirty || !g_hRoot) return;
    CFrameWnd *pFrame = (CFrameWnd *)g_hRoot->pWnd;
    CView *pView = pFrame ? pFrame->GetActiveView() : 0;
    if (!pView || !MfxIsWnd(pView->m_hWnd) || !pView->m_hWnd->bVisible) return;
    g_bDirty = 0;
    HDC screen = MfxScreenDC();
    // The view and its children share one surface. Don't present the erased view
    // before its content and surviving controls have been restored.
    MfxTouchHold();
    // Win32 BeginPaint erases first: CDeskcppView::OnEraseBkgnd PatBlts the clip box with
    // COLOR_3DFACE — DrawGameArea's GetPixel probe at (0x138,0x11c) DEPENDS on that gray
    // (a non-gray probe pixel triggers a full RedrawWindow every blit — a redraw storm).
    MfxDispatchMsg(pView, WM_ERASEBKGND, (WPARAM)screen, 0);
    MfxDispatchMsg(pView, WM_PAINT, 0, 0); // → CView::OnPaint → OnDraw(screen DC)
    MfxPaintChildren();                    // controls paint OVER the view (z-order)
    MfxTouchRelease(screen);
}

// ── USER API (real implementations; the M0 stubs for these are gone) ─────────────────────────

HDC GetDC(HWND window)
{
    HDC screen = MfxScreenDC();
    if (!MfxIsWnd(window)) return screen;
    RECT client = {window->rc.left + window->clientInsets.left,
                   window->rc.top + window->clientInsets.top,
                   window->rc.right - window->clientInsets.right,
                   window->rc.bottom - window->clientInsets.bottom};
    MFXDIB dib{};
    if (client.left == 0 && client.top == 0 && MfxGetDCDib(screen, &dib) &&
        client.right == dib.nWidth && client.bottom == dib.nHeight)
        return screen;
    if (!window->clientDC || memcmp(&client, &window->clientDCRect, sizeof client)) {
        if (window->clientDC) DeleteDC(window->clientDC);
        window->clientDC =
            MfxCreateWindowDC(screen, client.left, client.top, client.right - client.left,
                              client.bottom - client.top);
        window->clientDCRect = client;
    }
    return window->clientDC;
}
int ReleaseDC(HWND, HDC) { return 1; } // cached — never freed

BOOL GetClientRect(HWND hWnd, LPRECT r)
{
    if (!r) return FALSE;
    if (MfxIsWnd(hWnd))
        SetRect(r, 0, 0,
                hWnd->rc.right - hWnd->rc.left - hWnd->clientInsets.left - hWnd->clientInsets.right,
                hWnd->rc.bottom - hWnd->rc.top - hWnd->clientInsets.top -
                    hWnd->clientInsets.bottom);
    else
        SetRect(r, 0, 0, 0, 0);
    return TRUE;
}
BOOL GetWindowRect(HWND window, LPRECT rectangle)
{
    if (!MfxIsWnd(window) || !rectangle) return FALSE;
    *rectangle = window->rc;
    return TRUE;
}

BOOL ScreenToClient(HWND window, LPPOINT point)
{
    if (!MfxIsWnd(window) || !point) return FALSE;
    point->x -= window->rc.left + window->clientInsets.left;
    point->y -= window->rc.top + window->clientInsets.top;
    return TRUE;
}

BOOL ClientToScreen(HWND window, LPPOINT point)
{
    if (!MfxIsWnd(window) || !point) return FALSE;
    point->x += window->rc.left + window->clientInsets.left;
    point->y += window->rc.top + window->clientInsets.top;
    return TRUE;
}

UINT SetTimer(HWND hWnd, UINT nId, UINT nElapse, void *)
{
    if (nElapse < 10) nElapse = 10;
    int nFree = -1;
    for (int i = 0; i < 16; i++) {
        if (g_aTimers[i].bUsed && g_aTimers[i].hWnd == hWnd && g_aTimers[i].nId == nId) {
            nFree = i;
            break;
        }
        if (!g_aTimers[i].bUsed && nFree < 0) nFree = i;
    }
    if (nFree < 0) return 0;
    g_aTimers[nFree].hWnd = hWnd;
    g_aTimers[nFree].nId = nId;
    g_aTimers[nFree].nElapse = nElapse;
    g_aTimers[nFree].nNext = GetTickCount() + nElapse;
    g_aTimers[nFree].bUsed = 1;
    return nId;
}

BOOL KillTimer(HWND hWnd, UINT nId)
{
    for (int i = 0; i < 16; i++)
        if (g_aTimers[i].bUsed && g_aTimers[i].hWnd == hWnd && g_aTimers[i].nId == nId) {
            g_aTimers[i].bUsed = 0;
            return TRUE;
        }
    return FALSE;
}

LRESULT SendMessageA(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    return MfxSendMsg(hWnd, message, wParam, lParam);
}

BOOL PostMessageA(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (g_nPostedCount >= 64) return FALSE;
    MSG *p = &g_aPosted[(g_nPostedHead + g_nPostedCount) % 64];
    p->hwnd = hWnd;
    p->message = message;
    p->wParam = wParam;
    p->lParam = lParam;
    p->time = GetTickCount();
    p->pt = g_mfxCursorPos;
    g_nPostedCount++;
    return TRUE;
}

void PostQuitMessage(int nExitCode)
{
    g_mfxQuit = 1;
    g_mfxQuitCode = nExitCode;
}

SHORT GetAsyncKeyState(int vKey)
{
    return (vKey >= 0 && vKey < 256 && (g_mfxKeyState[vKey] & 0x80)) ? (SHORT)0x8000 : 0;
}

BOOL GetCursorPos(LPPOINT p)
{
    if (p) *p = g_mfxCursorPos;
    return TRUE;
}

int g_mfxCursorEverSet = 0; // before the game's first SetCursor, Win32 shows the class arrow
HCURSOR SetCursor(HCURSOR h)
{
    HCURSOR hOld = g_mfxCursor;
    g_mfxCursor = h;
    g_mfxCursorEverSet = 1;
    return hOld;
}

HWND GetParent(HWND h) { return MfxIsWnd(h) ? h->hParent : 0; }

HWND SetCapture(HWND h)
{
    HWND hOld = g_mfxCapture;
    g_mfxCapture = h;
    return hOld;
}
BOOL ReleaseCapture(void)
{
    g_mfxCapture = 0;
    return TRUE;
}
HWND SetFocus(HWND h)
{
    HWND hOld = g_mfxFocus;
    if (h && (!MfxWndEnabled(h) || !MfxWndVisible(h))) return hOld;
    if (hOld == h) return hOld;
    g_mfxFocus = h;
    MfxSendMsg(hOld, WM_KILLFOCUS, (WPARAM)h, 0);
    MfxSendMsg(h, WM_SETFOCUS, (WPARAM)hOld, 0);
    if (MfxWndVisible(hOld)) hOld->pWnd->MfxCtlPaint();
    if (MfxWndVisible(h)) h->pWnd->MfxCtlPaint();
    return hOld;
}
HWND GetActiveWindow(void) { return g_hRoot; }

BOOL ShowWindow(HWND hWnd, int nCmdShow)
{
    if (!MfxIsWnd(hWnd)) return FALSE;
    int bWas = hWnd->bVisible;
    hWnd->bVisible = (nCmdShow != SW_HIDE);
    if (!hWnd->bVisible && g_mfxFocus == hWnd)
        ::SetFocus(MfxNextDialogControl(hWnd->hParent, hWnd, false, true));
    if (hWnd->bVisible) {
        if (hWnd->hParent && hWnd->nId != AFX_IDW_PANE_FIRST) {
            (void)bWas;     // even a redundant show repaints (the game
            if (hWnd->pWnd) // re-shows AFTER blitting over the controls)
                hWnd->pWnd->MfxCtlPaint();
        } else
            MfxSetDirty(); // frame/view: every show marks a paint
    }
    return TRUE;
}

BOOL EnableWindow(HWND hWnd, BOOL bEnable)
{
    if (!MfxIsWnd(hWnd)) return FALSE;
    int bWas = hWnd->bEnabled;
    hWnd->bEnabled = bEnable ? 1 : 0;
    if (!hWnd->bEnabled && g_mfxFocus == hWnd)
        ::SetFocus(MfxNextDialogControl(hWnd->hParent, hWnd, false, true));
    // NOT gated on m_mfxRedraw (unlike ShowWindow just above, same reasoning: an explicit
    // state-changing call always repaints). TextDialog::ScrollTextLine's keyboard-scroll path
    // calls btnDialogClose.EnableWindow(1) with no accompanying ShowWindow — the WM_SETREDRAW(0)
    // batched at dialog setup (src/DeskcppView.cpp TextDialog::Run) is never explicitly turned
    // back on for the button, only for wndDialogText; gating here left the Close button visually
    // stuck grayed after reaching bottom-of-text via keyboard until some other repaint happened.
    if (bWas != hWnd->bEnabled && hWnd->bVisible && hWnd->pWnd)
        hWnd->pWnd->MfxCtlPaint(); // bitmap buttons swap to the X/U face
    return !bWas;
}

BOOL MoveWindow(HWND hWnd, int x, int y, int cx, int cy, BOOL bRepaint)
{
    if (!MfxIsWnd(hWnd)) return FALSE;
    if (!SetWindowPos(hWnd, nullptr, x, y, cx, cy, SWP_NOZORDER)) return FALSE;
    if (bRepaint && hWnd->bVisible && hWnd->pWnd && hWnd->pWnd->m_mfxRedraw)
        hWnd->pWnd->MfxCtlPaint();
    return TRUE;
}

BOOL SetWindowPos(HWND hWnd, HWND, int x, int y, int cx, int cy, UINT nFlags)
{
    if (!MfxIsWnd(hWnd)) return FALSE;
    int w = (nFlags & SWP_NOSIZE) ? hWnd->rc.right - hWnd->rc.left : cx;
    int h = (nFlags & SWP_NOSIZE) ? hWnd->rc.bottom - hWnd->rc.top : cy;
    int nx = (nFlags & SWP_NOMOVE) ? hWnd->rc.left : x;
    int ny = (nFlags & SWP_NOMOVE) ? hWnd->rc.top : y;
    if (!(nFlags & SWP_NOMOVE) && (hWnd->style & WS_CHILD) && MfxIsWnd(hWnd->hParent)) {
        nx += hWnd->hParent->rc.left + hWnd->hParent->clientInsets.left;
        ny += hWnd->hParent->rc.top + hWnd->hParent->clientInsets.top;
    }
    const int dx = nx - hWnd->rc.left, dy = ny - hWnd->rc.top;
    for (int i = 0; i < g_nWnds; ++i) {
        HWND child = g_aWnds[i];
        if (child == hWnd) continue;
        for (HWND parent = child->hParent; parent; parent = parent->hParent) {
            if (parent == hWnd) {
                child->rc.left += dx;
                child->rc.right += dx;
                child->rc.top += dy;
                child->rc.bottom += dy;
                break;
            }
        }
    }
    SetRect(&hWnd->rc, nx, ny, nx + w, ny + h);
    return TRUE;
}

BOOL SetWindowTextA(HWND hWnd, LPCSTR psz)
{
    if (!MfxIsWnd(hWnd)) return FALSE;
    const auto length = psz ? strlen(psz) : 0;
    auto *text = static_cast<char *>(malloc(length + 1));
    if (!text) {
        fprintf(stderr, "microfx: cannot allocate window text\n");
        return FALSE;
    }
    if (length) memcpy(text, psz, length);
    text[length] = 0;
    free(hWnd->text);
    hWnd->text = text;
    MfxSendMsg(hWnd, WM_SETTEXT, 0, (LPARAM)text);
    return TRUE;
}

int GetWindowTextA(HWND window, LPSTR text, int capacity)
{
    if (!text || capacity <= 0) return 0;
    text[0] = 0;
    if (!MfxIsWnd(window) || !window->text) return 0;
    const auto length = strlen(window->text);
    const auto copied = length < static_cast<size_t>(capacity - 1) ? length : capacity - 1;
    memcpy(text, window->text, copied);
    text[copied] = 0;
    return static_cast<int>(copied);
}

int GetWindowTextLengthA(HWND window)
{
    return MfxIsWnd(window) && window->text ? static_cast<int>(strlen(window->text)) : 0;
}

// SB_CTL scroll state (M4e — the inventory scrollbar; nBar is always SB_CTL in this app)
int SetScrollPos(HWND hWnd, int, int nPos, BOOL bRedraw)
{
    if (!MfxIsWnd(hWnd)) return 0;
    int nOld = hWnd->nScrollPos;
    hWnd->nScrollPos = nPos;
    if (bRedraw && hWnd->bVisible && hWnd->pWnd) hWnd->pWnd->MfxCtlPaint();
    return nOld;
}

int GetScrollPos(HWND hWnd, int) { return MfxIsWnd(hWnd) ? hWnd->nScrollPos : 0; }

BOOL SetScrollRange(HWND hWnd, int, int nMin, int nMax, BOOL bRedraw)
{
    if (!MfxIsWnd(hWnd)) return FALSE;
    hWnd->nScrollMin = nMin;
    hWnd->nScrollMax = nMax;
    if (hWnd->nScrollPos < nMin) hWnd->nScrollPos = nMin;
    if (hWnd->nScrollPos > nMax) hWnd->nScrollPos = nMax;
    if (bRedraw && hWnd->bVisible && hWnd->pWnd) hWnd->pWnd->MfxCtlPaint();
    return TRUE;
}

BOOL GetScrollRange(HWND hWnd, int, LPINT lpMin, LPINT lpMax)
{
    if (lpMin) *lpMin = MfxIsWnd(hWnd) ? hWnd->nScrollMin : 0;
    if (lpMax) *lpMax = MfxIsWnd(hWnd) ? hWnd->nScrollMax : 0;
    return TRUE;
}

BOOL ShowScrollBar(HWND hWnd, int, BOOL bShow)
{
    return ShowWindow(hWnd, bShow ? SW_SHOW : SW_HIDE);
}

BOOL InvalidateRect(HWND, const RECT *, BOOL)
{
    MfxSetDirty();
    return TRUE;
}
BOOL UpdateWindow(HWND)
{
    MfxPaintIfDirty();
    return TRUE;
}
BOOL RedrawWindow(HWND, const RECT *, HRGN, UINT)
{
    MfxSetDirty();
    MfxPaintIfDirty();
    return TRUE;
}

BOOL DestroyWindow(HWND hWnd)
{
    if (!MfxIsWnd(hWnd)) return FALSE;
    MfxSendMsg(hWnd, WM_DESTROY, 0, 0);
    for (;;) {
        HWND child = 0;
        for (int i = 0; i < g_nWnds; ++i)
            if (g_aWnds[i]->hParent == hWnd) {
                child = g_aWnds[i];
                break;
            }
        if (!child) break;
        DestroyWindow(child);
    }
    for (int i = 0; i < 16; i++)
        if (g_aTimers[i].bUsed && g_aTimers[i].hWnd == hWnd) g_aTimers[i].bUsed = 0;
    if (g_mfxCapture == hWnd) g_mfxCapture = 0;
    if (g_mfxFocus == hWnd) g_mfxFocus = 0;
    if (hWnd->pWnd) hWnd->pWnd->m_hWnd = 0;
    if (g_hRoot == hWnd) {
        g_hRoot = 0;
        g_mfxQuit = 1;
    } // main window gone → leave the pump
    for (int i = g_nPostedCount - 1; i >= 0; --i)
        if (g_aPosted[(g_nPostedHead + i) % 64].hwnd == hWnd) MfxRemovePostedMsg(i);
    for (int i = 0; i < g_nWnds; i++)
        if (g_aWnds[i] == hWnd) {
            memmove(g_aWnds + i, g_aWnds + i + 1, (g_nWnds - i - 1) * sizeof(HWND));
            --g_nWnds;
            break;
        }
    hWnd->nTag = 0;
    if (hWnd->clientDC) DeleteDC(hWnd->clientDC);
    free(hWnd->text);
    free(hWnd);
    return TRUE;
}

// ── CWnd window half ─────────────────────────────────────────────────────────────────────────

CWnd *CWnd::FromHandle(HWND hWnd)
{
    if (!hWnd) return 0;
    if (MfxIsWnd(hWnd)) return hWnd->pWnd;
    static CWnd wrap; // foreign/fake handle: temporary wrapper
    wrap.m_hWnd = hWnd;
    return &wrap;
}

BOOL CWnd::Create(LPCSTR, LPCSTR caption, DWORD dwStyle, const RECT &rect, CWnd *pParentWnd,
                  UINT nID, CCreateContext *pContext)
{
    if (g_nWnds == 64) {
        fprintf(stderr, "microfx: window registry is full\n");
        return FALSE;
    }
    HWND h = (HWND)calloc(1, sizeof(HWND__));
    if (!h) return FALSE;
    h->nTag = MFX_TAG_WND;
    h->pWnd = this;
    h->hParent = pParentWnd ? pParentWnd->m_hWnd : 0;
    h->nId = nID;
    h->style = dwStyle;
    h->rc = rect;
    h->bVisible = (dwStyle & WS_VISIBLE) ? 1 : 0;
    h->bEnabled = !(dwStyle & WS_DISABLED);
    m_hWnd = h;
    g_aWnds[g_nWnds++] = h;
    if (caption && !::SetWindowTextA(h, caption)) {
        --g_nWnds;
        free(h);
        m_hWnd = nullptr;
        return FALSE;
    }
    if (!h->hParent && !g_hRoot) {
        g_hRoot = h;
        MfxCreateScreenDib(rect.right - rect.left, rect.bottom - rect.top);
    }
    CREATESTRUCT cs;
    memset(&cs, 0, sizeof cs);
    cs.lpCreateParams = pContext;
    cs.hwndParent = h->hParent;
    cs.x = rect.left;
    cs.y = rect.top;
    cs.cx = rect.right - rect.left;
    cs.cy = rect.bottom - rect.top;
    cs.style = (LONG)dwStyle;
    if (MfxDispatchMsg(this, WM_CREATE, 0, (LPARAM)&cs) == -1) {
        ::DestroyWindow(h);
        return FALSE;
    }
    return TRUE;
}

BOOL CWnd::DestroyWindow()
{
    if (!MfxIsWnd(m_hWnd)) return FALSE;
    return ::DestroyWindow(m_hWnd);
}

CWnd *CWnd::GetParent() const
{
    if (MfxIsWnd(m_hWnd) && MfxIsWnd(m_hWnd->hParent)) return m_hWnd->hParent->pWnd;
    return 0;
}

CFrameWnd *CWnd::GetParentFrame() const
{
    for (HWND h = MfxIsWnd(m_hWnd) ? m_hWnd->hParent : 0; MfxIsWnd(h); h = h->hParent)
        if (h->pWnd && h->pWnd->GetRuntimeClass()->IsDerivedFrom(RUNTIME_CLASS(CFrameWnd)))
            return (CFrameWnd *)h->pWnd;
    return g_hRoot && g_hRoot->pWnd != this ? (CFrameWnd *)g_hRoot->pWnd : 0;
}

// GetDlgItem: a direct child of this window with the given control id (M5 dialogs — the
// slider dialogs call GetDlgItem(0x67) then ::SetScrollRange on its m_hWnd).
CWnd *CWnd::GetDlgItem(int nID) const
{
    if (!MfxIsWnd(m_hWnd)) return 0;
    for (int i = 0; i < g_nWnds; i++) {
        HWND h = g_aWnds[i];
        if (MfxIsWnd(h) && h->hParent == m_hWnd && h->nId == (UINT)nID) return h->pWnd;
    }
    return 0;
}

BOOL CWnd::SubclassDlgItem(UINT id, CWnd *parent)
{
    CWnd *old = parent ? parent->GetDlgItem(id) : nullptr;
    if (m_hWnd || !old || old == this || !MfxIsWnd(old->m_hWnd)) {
        fprintf(stderr, "microfx: cannot subclass dialog item %u\n", id);
        return FALSE;
    }
    const auto font = old->SendMessage(WM_GETFONT);
    m_hWnd = old->m_hWnd;
    old->m_hWnd = nullptr;
    m_hWnd->pWnd = this;
    SendMessage(WM_SETFONT, font, FALSE);
    return TRUE;
}

// CenterWindow (M5): center this window in the root client area, shifting every direct child
// (dialog controls carry absolute root-client rects, so they move with the frame).
void CWnd::CenterWindow(CWnd *)
{
    if (!MfxIsWnd(m_hWnd) || !g_hRoot) return;
    int rootW = g_hRoot->rc.right - g_hRoot->rc.left;
    int rootH = g_hRoot->rc.bottom - g_hRoot->rc.top;
    int w = m_hWnd->rc.right - m_hWnd->rc.left;
    int h = m_hWnd->rc.bottom - m_hWnd->rc.top;
    int newX = (rootW - w) / 2, newY = (rootH - h) / 2;
    if (newX < 0) newX = 0;
    if (newY < 0) newY = 0;
    int dx = newX - m_hWnd->rc.left, dy = newY - m_hWnd->rc.top;
    if (!dx && !dy) return;
    for (int i = 0; i < g_nWnds; i++) {
        HWND h2 = g_aWnds[i];
        if (!MfxIsWnd(h2)) continue;
        if (h2 == m_hWnd || h2->hParent == m_hWnd) {
            h2->rc.left += dx;
            h2->rc.right += dx;
            h2->rc.top += dy;
            h2->rc.bottom += dy;
        }
    }
    MfxSetDirty();
}

// ── frame creation (real MFC shape: LoadFrame → WM_CREATE → OnCreate → OnCreateClient) ──────

BOOL CFrameWnd::LoadFrame(UINT /*nIDResource*/, DWORD dwDefaultStyle, CWnd *pParentWnd,
                          CCreateContext *pContext)
{
    CREATESTRUCT cs;
    memset(&cs, 0, sizeof cs);
    cs.style = (LONG)dwDefaultStyle;
    cs.cx = 640;
    cs.cy = 480;
    if (!PreCreateWindow(cs)) // virtual — CMainFrame pins the game size
        return FALSE;
    RECT rc = {0, 0, cs.cx, cs.cy};
    return Create(cs.lpszClass, cs.lpszName, (DWORD)cs.style, rc, pParentWnd, 0, pContext);
}

int CFrameWnd::OnCreate(LPCREATESTRUCT lpcs)
{
    if (CWnd::OnCreate(lpcs) == -1) return -1;
    CCreateContext *pContext = (CCreateContext *)lpcs->lpCreateParams;
    if (!OnCreateClient(lpcs, pContext)) // virtual — the game realizes its palette here
        return -1;
    return 0;
}

BOOL CFrameWnd::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext *pContext)
{
    if (!pContext || !pContext->m_pNewViewClass) return TRUE;
    CView *pView = (CView *)pContext->m_pNewViewClass->CreateObject();
    if (!pView) return FALSE;
    RECT rc = {0, 0, lpcs->cx, lpcs->cy};
    if (!pView->Create(0, 0, WS_CHILD | WS_VISIBLE, rc, this, AFX_IDW_PANE_FIRST, pContext))
        return FALSE;
    if (pContext->m_pCurrentDoc) pContext->m_pCurrentDoc->AddView(pView);
    SetActiveView(pView, FALSE);
    g_mfxFocus = pView->m_hWnd;
    return TRUE;
}

// ── CView paint plumbing (real MFC: WM_PAINT → CPaintDC → OnDraw) ───────────────────────────

void CView::OnPaint()
{
    CPaintDC dc(this);
    OnDraw(&dc);
}

// ── SDI bootstrap (real MFC OpenDocumentFile(NULL) order: doc → frame(+view) → OnNewDocument
//    → initial update → show). No synchronous paint here: the first WM_PAINT comes from the
//    pump (or an explicit UpdateWindow), so headless harnesses see the same flow as before. ──

void CWinApp::OnFileNew()
{
    CDocTemplate *pTemplate = m_pDocTemplate;
    if (!pTemplate || !pTemplate->m_pDocClass) return;
    if (pTemplate->m_pDoc) // SDI: one document, ever
        return;
    CDocument *pDoc = (CDocument *)pTemplate->m_pDocClass->CreateObject();
    pTemplate->m_pDoc = pDoc;
    CFrameWnd *pFrame =
        pTemplate->m_pFrameClass ? (CFrameWnd *)pTemplate->m_pFrameClass->CreateObject() : 0;
    CView *pView = 0;
    if (pFrame) {
        m_pMainWnd = pFrame;
        CCreateContext ctx;
        ctx.m_pCurrentDoc = pDoc;
        ctx.m_pNewViewClass = pTemplate->m_pViewClass;
        ctx.m_pNewDocTemplate = pTemplate;
        ctx.m_pCurrentFrame = pFrame;
        pFrame->LoadFrame(pTemplate->m_nIDResource, 0, 0, &ctx);
        pView = pFrame->GetActiveView();
    }
    if (!pView && pTemplate->m_pViewClass) { // no frame class: bare doc/view graph (M0 shape)
        pView = (CView *)pTemplate->m_pViewClass->CreateObject();
        if (pView) pDoc->AddView(pView);
    }
    pDoc->OnNewDocument();
    if (pView) pView->OnInitialUpdate();
    if (pFrame) pFrame->ShowWindow(m_nCmdShow); // marks visible + dirty; pump paints
}
