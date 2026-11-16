#include <algorithm>
#include <array>
#include <climits>
#include <iostream>
#include <stdexcept>
#include <vector>

#include <windows.h>
#include <microfx.h>
#include <mfxfonts.h>
#include <mfxresources.h>
#include "executable_resources.h"
#include "resource_fixtures.h"

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
class Canvas
{
  public:
    Canvas(int width = 8, int height = 16)
    {
        struct {
            BITMAPINFOHEADER header;
            RGBQUAD colors[256];
        } info{};
        info.header.biSize = sizeof(BITMAPINFOHEADER);
        info.header.biWidth = width;
        info.header.biHeight = -height;
        info.header.biPlanes = 1;
        info.header.biBitCount = 8;
        info.header.biClrUsed = 256;
        for (int i = 0; i < 256; ++i)
            info.colors[i] = {BYTE(i), BYTE(i), BYTE(i), 0};
        dc = CreateCompatibleDC(nullptr);
        check(dc != nullptr, "memory DC");
        bitmap = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO *>(&info), DIB_RGB_COLORS, &bits,
                                  nullptr, 0);
        if (!bitmap) {
            DeleteDC(dc);
            throw std::runtime_error("memory bitmap");
        }
        SelectObject(dc, bitmap);
        check(MfxGetDCDib(dc, &view), "DIB view");
    }
    ~Canvas()
    {
        DeleteDC(dc);
        if (font) DeleteObject(font);
        DeleteObject(bitmap);
    }
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HFONT font = nullptr;
    void *bits = nullptr;
    MFXDIB view{};
};

void color_mapping_cache()
{
    Canvas canvas, other;
    const COLORREF gray = RGB(60, 60, 59);
    auto expect = [&](HDC dc, BYTE index) {
        for (int i = 0; i < 3; ++i) {
            SetPixel(dc, 0, 0, gray);
            MFXDIB dib{};
            check(MfxGetDCDib(dc, &dib) && dib.pBits[0] == index,
                  "cached mapping must follow the target palette");
        }
    };
    expect(canvas.dc, 60);
    RGBQUAD colors[] = {{0, 0, 0, 0}, {60, 60, 60, 0}};
    SetDIBColorTable(canvas.dc, 60, 2, colors);
    expect(canvas.dc, 61);
    expect(other.dc, 60);
    SetDIBColorTable(canvas.dc, 61, 2, colors);
    expect(canvas.dc, 62);
    HDC window = MfxCreateWindowDC(canvas.dc, 0, 0, 4, 4);
    check(window != nullptr, "shared palette view");
    expect(window, 62);
    SetDIBColorTable(canvas.dc, 62, 2, colors);
    expect(window, 63);
    DeleteDC(window);

    struct {
        WORD version, count;
        PALETTEENTRY entries[256];
    } logical{};
    logical.version = 0x300;
    logical.count = 256;
    logical.entries[5] = {60, 60, 60, 1};
    logical.entries[6] = {60, 60, 60, 0};
    HPALETTE palette = CreatePalette(reinterpret_cast<LOGPALETTE *>(&logical));
    check(palette != nullptr, "logical mapping palette");
    SelectPalette(canvas.dc, palette, FALSE);
    RealizePalette(canvas.dc);
    expect(canvas.dc, 6);
    logical.entries[5].peFlags = 0;
    SetPaletteEntries(palette, 5, 1, &logical.entries[5]);
    expect(canvas.dc, 5);
    logical.entries[5] = {0, 0, 0, 0};
    AnimatePalette(palette, 5, 1, &logical.entries[5]);
    expect(canvas.dc, 6);
    SelectPalette(canvas.dc, nullptr, FALSE);
    SetDIBColorTable(canvas.dc, 6, 2, colors);
    expect(canvas.dc, 7);
    DeleteObject(palette);
}

void speech_tail_outline()
{
    Canvas canvas(16, 16);
    auto white = CreateSolidBrush(RGB(255, 255, 255));
    auto black = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    auto oldBrush = SelectObject(canvas.dc, white);
    auto oldPen = SelectObject(canvas.dc, black);
    std::array<POINT, 3> points{{{2, 2}, {12, 2}, {7, 9}}};
    for (bool reverse : {false, true}) {
        if (reverse) std::reverse(points.begin(), points.end());
        std::fill_n(canvas.view.pBits, 16 * 16, 128);
        check(Polygon(canvas.dc, points.data(), static_cast<int>(points.size())),
              "speech-tail polygon");
        for (int y = 2; y <= 9; ++y) {
            const auto *row = canvas.view.pBits + y * MfxDIBPitch(&canvas.view);
            int left = 0, right = 15;
            while (left < 16 && row[left] == 128)
                ++left;
            while (right >= 0 && row[right] == 128)
                --right;
            check(left <= right && row[left] == 0 && row[right] == 0,
                  "speech-tail fill must stay inside its black outline in either winding");
        }
    }
    SelectObject(canvas.dc, oldBrush);
    SelectObject(canvas.dc, oldPen);
    DeleteObject(white);
    DeleteObject(black);
}

void rounded_corners()
{
    struct Shape {
        int width, height, ellipseWidth, ellipseHeight;
    };
    for (const auto &shape :
         {Shape{64, 32, 16, 16}, Shape{45, 23, 8, 8}, Shape{17, 13, 16, 8}, Shape{5, 3, 16, 16}}) {
        Canvas canvas(shape.width + 6, shape.height + 6);
        for (const auto &style :
             {std::array<int, 2>{BLACK_PEN, WHITE_BRUSH}, std::array<int, 2>{NULL_PEN, WHITE_BRUSH},
              std::array<int, 2>{BLACK_PEN, NULL_BRUSH},
              std::array<int, 2>{WHITE_PEN, WHITE_BRUSH}}) {
            std::fill_n(canvas.view.pBits, MfxDIBPitch(&canvas.view) * canvas.view.nHeight, 128);
            auto oldPen = SelectObject(canvas.dc, GetStockObject(style[0]));
            auto oldBrush = SelectObject(canvas.dc, GetStockObject(style[1]));
            check(RoundRect(canvas.dc, 3, 3, 3 + shape.width, 3 + shape.height, shape.ellipseWidth,
                            shape.ellipseHeight),
                  "rounded speech rectangle");
            if (shape.width >= 17)
                check(GetPixel(canvas.dc, 3, 3) == RGB(128, 128, 128) &&
                          GetPixel(canvas.dc, 3 + shape.width / 2, 3) != RGB(128, 128, 128),
                      "rounded corners must leave the outer corner empty, not become square");
            for (int y = 0; y < shape.height; ++y)
                for (int x = 0; x < shape.width; ++x) {
                    const auto pixel = GetPixel(canvas.dc, 3 + x, 3 + y);
                    check(pixel == GetPixel(canvas.dc, 3 + shape.width - 1 - x, 3 + y),
                          "rounded speech corners must mirror horizontally");
                    check(pixel == GetPixel(canvas.dc, 3 + x, 3 + shape.height - 1 - y),
                          "rounded speech corners must mirror vertically, including their outline");
                }
            for (int y = 0; y < canvas.view.nHeight; ++y)
                for (int x = 0; x < canvas.view.nWidth; ++x)
                    if (x < 3 || y < 3 || x >= 3 + shape.width || y >= 3 + shape.height)
                        check(GetPixel(canvas.dc, x, y) == RGB(128, 128, 128),
                              "rounded speech rendering must keep exclusive right/bottom bounds");
            SelectObject(canvas.dc, oldPen);
            SelectObject(canvas.dc, oldBrush);
        }
    }
}

void legacy_font_selection()
{
    Canvas canvas;
    canvas.font = CreateFontA(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
    check(canvas.font, "legacy inventory font request");
    SelectObject(canvas.dc, canvas.font);
    SetBkMode(canvas.dc, TRANSPARENT);
    SetTextColor(canvas.dc, RGB(255, 255, 255));
    for (auto format :
         {oda::ExecutableResources::Format::ne, oda::ExecutableResources::Format::pe}) {
        MfxResourceScope resources(oda::ExecutableResources::parse(
            format == oda::ExecutableResources::Format::ne ? resource_fixture::ne(10, {0})
                                                           : resource_fixture::pe()));
        TEXTMETRIC metrics{};
        SIZE extent{};
        check(GetTextMetricsA(canvas.dc, &metrics) && metrics.tmHeight == 16 &&
                  metrics.tmAscent == 13 && metrics.tmInternalLeading == 3 &&
                  GetTextExtentPoint32A(canvas.dc, "Map", 3, &extent) && extent.cx == 27,
              "both inventory formats must use original bitmap font metrics and spacing");
        std::fill_n(canvas.view.pBits, 128, 0);
        check(TextOutA(canvas.dc, 0, 0, "M", 1), "legacy inventory glyph rendering");
        const auto &glyph = MfxGetLegacyFontGlyph('M');
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 8; ++x)
                check(canvas.view.pBits[y * 8 + x] == (glyph.mask[y * glyph.width + x] ? 255 : 0),
                      "inventory bitmap glyphs must render at their native baseline with clipping");
    }
    {
        const auto guiFont =
            CreateFontA(-8, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
        check(guiFont, "ordinary GUI font request");
        const auto oldFont = SelectObject(canvas.dc, guiFont);
        SIZE extent{};
        int expected = 0;
        for (unsigned char character : {'M', 'a', 'p'})
            expected += MfxGetFontGlyph(13, false, character).advance;
        check(GetTextExtentPoint32A(canvas.dc, "Map", 3, &extent) && extent.cx == expected,
              "non-inventory GUI text must retain the existing generated font");
        SelectObject(canvas.dc, oldFont);
        DeleteObject(guiFont);
    }
}

void image_composition()
{
    Canvas canvas;
    std::fill_n(canvas.view.pBits, 128, 96);
    const unsigned char indices[] = {0, 1, 0, 1};
    const unsigned char mask[] = {0, 0, 1, 1};
    RGBQUAD palette[256]{};
    MFXIMG mono{4, 1, 0, 0, 0, indices, mask, palette, 1};
    MfxDrawImage(canvas.dc, 1, 1, &mono);
    const unsigned char expected[] = {96, 0, 255, 96, 159, 96, 96, 96};
    check(std::equal(std::begin(expected), std::end(expected), canvas.view.pBits + 8),
          "AND/XOR truth table must blacken, whiten, preserve, and invert");
    MfxDrawImage(canvas.dc, -1, 2, &mono);
    const unsigned char clipped[] = {255, 96, 159, 96, 96, 96, 96, 96};
    check(std::equal(std::begin(clipped), std::end(clipped), canvas.view.pBits + 16),
          "clipped icon composition");

    RGBQUAD duplicate{0, 0, 0, 0};
    SetDIBColorTable(canvas.dc, 5, 1, &duplicate);
    canvas.view.pBits[0] = 5;
    MFXIMG transparent{1, 1, 0, 0, 0, indices, mask + 2, palette, 1};
    MfxDrawImage(canvas.dc, 0, 0, &transparent);
    check(canvas.view.pBits[0] == 5,
          "transparent pixels must preserve palette index, not just RGB");

    const unsigned char color_index[] = {1};
    const unsigned char color_mask[] = {1};
    palette[1] = {0x30, 0x20, 0x10, 0};
    MFXIMG colored{1, 1, 0, 0, 0, color_index, color_mask, palette, 0};
    check(MfxCompositeImagePixel(&colored, 0, RGB(0x55, 0xaa, 0x0f)) == RGB(0x45, 0x8a, 0x3f),
          "colored masked images must XOR their actual source colors");
    colored.pMask = nullptr;
    check(MfxCompositeImagePixel(&colored, 0, RGB(0x55, 0xaa, 0x0f)) == RGB(0x10, 0x20, 0x30),
          "unmasked bitmaps overwrite destination colors");

    std::array<DWORD, 12> argb{};
    argb.fill(0x7f123456);
    MfxCompositeImageArgb(&mono, argb.data(), 4, 2, 6 * sizeof(DWORD), 0, 0);
    const std::array<DWORD, 12> expectedArgb{0x7f000000, 0x7fffffff, 0x7f123456, 0x7fedcba9,
                                             0x7f123456, 0x7f123456, 0x7f123456, 0x7f123456,
                                             0x7f123456, 0x7f123456, 0x7f123456, 0x7f123456};
    check(argb == expectedArgb, "ARGB composition must preserve alpha, row pitch, and padding");
    const auto untouched = argb;
    MfxCompositeImageArgb(&mono, argb.data(), 4, 2, 6 * sizeof(DWORD), INT_MAX, INT_MIN);
    check(argb == untouched, "fully off-screen cursor coordinates must clip without overflow");
}

void unaligned_dib_rows()
{
    struct {
        BITMAPINFOHEADER header;
        RGBQUAD colors[256];
    } info{};
    info.header.biSize = sizeof(BITMAPINFOHEADER);
    info.header.biWidth = 525;
    info.header.biHeight = -2;
    info.header.biPlanes = 1;
    info.header.biBitCount = 8;
    info.header.biClrUsed = 256;
    for (int i = 0; i < 256; ++i)
        info.colors[i] = {BYTE(i), BYTE(i), BYTE(i), 0};
    auto dc = CreateCompatibleDC(nullptr);
    void *bits = nullptr;
    auto bitmap = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO *>(&info), DIB_RGB_COLORS, &bits,
                                   nullptr, 0);
    check(bitmap != nullptr, "unaligned logical bitmap width");
    SelectObject(dc, bitmap);
    MFXDIB view{};
    check(MfxGetDCDib(dc, &view) && view.nWidth == 525 && MfxDIBPitch(&view) == 528,
          "logical width must not include alignment padding");
    SetPixel(dc, 524, 0, RGB(41, 41, 41));
    SetPixel(dc, 0, 1, RGB(83, 83, 83));
    check(view.pBits[524] == 41 && view.pBits[528] == 83 && view.pBits[525] == 0,
          "row addressing must use DWORD-aligned pitch");
    BitBlt(dc, 1, 1, 524, 1, dc, 0, 0, SRCCOPY);
    check(view.pBits[528] == 83 && view.pBits[528 + 524] == 0,
          "unaligned-row blits preserve clipping and pitch");
    DeleteDC(dc);
    DeleteObject(bitmap);
}

void fonts_and_text()
{
    Canvas canvas;
    TEXTMETRIC metrics{};
    check(GetTextMetricsA(canvas.dc, &metrics) && metrics.tmHeight == 16 &&
              GetStockObject(SYSTEM_FONT) != GetStockObject(DEFAULT_GUI_FONT),
          "memory/window DCs must start with the 16-pixel system font, not the dialog font");
    SelectObject(canvas.dc, GetStockObject(DEFAULT_GUI_FONT));
    {
        const auto &glyph = MfxGetFontGlyph(13, false, 'A');
        check(glyph.advance == 4 && glyph.width == 3 && glyph.height == 3 &&
                  glyph.mask == std::vector<std::uint8_t>({0, 1, 0, 1, 0, 1, 1, 1, 1}),
              "FreeType output must become expected monochrome glyph pixels");
        const auto saved = glyph.mask;
        MfxGetFontGlyph(13, false, '?');
        check(glyph.mask == saved && &glyph == &MfxGetFontGlyph(13, false, 'A'),
              "glyph cache owns stable bitmap data");
        check(MfxGetFontGlyph(13, false, 0x80).mask == MfxGetFontGlyph(13, false, '?').mask,
              "missing glyph uses font default");
        check(GetTextMetricsA(canvas.dc, &metrics) && metrics.tmHeight == 13 &&
                  metrics.tmAscent == 11,
              "legacy cell and baseline mapping");
        SIZE extent{};
        check(GetTextExtentPoint32A(canvas.dc, "AA", 2, &extent) && extent.cx == 8 &&
                  extent.cy == 13,
              "text extent must use glyph advances");
        std::fill_n(canvas.view.pBits, 128, 7);
        SetTextColor(canvas.dc, RGB(255, 255, 255));
        SetBkColor(canvas.dc, RGB(0, 0, 0));
        check(TextOutA(canvas.dc, 0, 0, "AA", 2), "opaque text draw");
        std::vector<unsigned char> expected(128, 7);
        std::fill_n(expected.begin(), 8 * 13, 0);
        for (int x : {0, 4}) {
            expected[2 * 8 + x + 1] = 255;
            expected[3 * 8 + x] = expected[3 * 8 + x + 2] = 255;
            expected[4 * 8 + x] = expected[4 * 8 + x + 1] = expected[4 * 8 + x + 2] = 255;
        }
        check(std::equal(expected.begin(), expected.end(), canvas.view.pBits),
              "exact text raster, background, and baseline");
        std::fill_n(canvas.view.pBits, 128, 0);
        SetBkMode(canvas.dc, TRANSPARENT);
        check(TextOutA(canvas.dc, -1, -2, "A", 1), "clipped transparent text draw");
        expected.assign(128, 0);
        expected[0] = expected[9] = expected[16] = expected[17] = 255;
        check(std::equal(expected.begin(), expected.end(), canvas.view.pBits),
              "glyph clipping and transparent background");

        canvas.font = CreateFontA(-8, 0, 0, 0, 700, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
        SelectObject(canvas.dc, canvas.font);
        check(GetTextMetricsA(canvas.dc, &metrics) && metrics.tmAveCharWidth == 5,
              "bold metrics must select bold face");
        check(GetTextExtentPoint32A(canvas.dc, "AA", 2, &extent) && extent.cx == 10,
              "bold uses selected font, not synthetic smear");
        check(MfxGetFontGlyph(13, true, 'A').mask != glyph.mask,
              "bold face supplies its own bitmap");
    }
}
} // namespace

int main()
{
    try {
        legacy_font_selection();
        color_mapping_cache();
        image_composition();
        unaligned_dib_rows();
        speech_tail_outline();
        rounded_corners();
        fonts_and_text();
        std::cout << "Microfx GDI rendering passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
