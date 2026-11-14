#include <mfxfonts.h>
#ifdef ODA_TEST_FONT_REGENERATION
#include "font_rasterizer.h"
#endif

#include <algorithm>
#ifdef ODA_TEST_FONT_REGENERATION
#include <filesystem>
#include <fstream>
#include <iterator>
#include <tuple>
#endif
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
#ifdef ODA_TEST_FONT_REGENERATION
std::vector<std::uint8_t> read(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot read font comparison input");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
auto values(const MfxFontMetrics &metrics)
{
    return std::make_tuple(metrics.height, metrics.ascent, metrics.leading, metrics.average_width,
                           metrics.max_width);
}
auto values(const MfxFontGlyph &glyph)
{
    return std::make_tuple(glyph.advance, glyph.left, glyph.top, glyph.width, glyph.height);
}
#endif

void reproduce(int argc, char **argv)
{
    if (argc == 1) return;
#ifdef ODA_TEST_FONT_REGENERATION
    if (argc != 3) throw std::runtime_error("Expected two font compilation reference inputs");
    oda_font_build::FontSource source(read(std::filesystem::u8path(argv[1])),
                                      read(std::filesystem::u8path(argv[2])));
    for (bool bold : {false, true})
        for (int height : {13, 16}) {
            if (values(MfxGetFontMetrics(height, bold)) !=
                values(oda_font_build::metrics(height, bold)))
                throw std::runtime_error("Checked-in font metrics differ from rasterization");
            for (unsigned character = 0; character < 256; ++character) {
                const auto &actual =
                    MfxGetFontGlyph(height, bold, static_cast<unsigned char>(character));
                const auto &expected =
                    oda_font_build::glyph(height, bold, static_cast<unsigned char>(character));
                if (values(actual) != values(expected) || actual.mask != expected.mask)
                    throw std::runtime_error("Checked-in bitmap differs for glyph " +
                                             std::to_string(character));
            }
        }
    std::cout << "All 1024 checked-in glyphs match build-time rasterization\n";
#else
    (void)argv;
    throw std::runtime_error("Font reproduction requires ODA_BUILD_FONT_TOOLS=ON");
#endif
}

void legacy_bitmap()
{
    const auto &glyph = MfxGetLegacyFontGlyph('M');
    const std::string rows = "..........."
                             "..........."
                             "..........."
                             ".#.......#."
                             ".#.......#."
                             ".##.....##."
                             ".##.....##."
                             ".#.#...#.#."
                             ".#.#...#.#."
                             ".#..#.#..#."
                             ".#..#.#..#."
                             ".#...#...#."
                             ".#...#...#."
                             "..........."
                             "..........."
                             "...........";
    if (glyph.advance != 11 || glyph.width != 11 || glyph.height != 16 ||
        glyph.mask.size() != rows.size())
        throw std::runtime_error("Legacy bitmap glyph dimensions changed");
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (glyph.mask[i] != (rows[i] == '#'))
            throw std::runtime_error("Legacy bitmap font byte-column decoding changed");
    const auto &descender = MfxGetLegacyFontGlyph('p');
    for (int y = 13; y < 16; ++y)
        if (!descender.mask.at(y * descender.width + 1))
            throw std::runtime_error("Legacy bitmap font must preserve the three-row descender");
    for (unsigned character = 0; character < 256; ++character)
        MfxGetLegacyFontGlyph(static_cast<unsigned char>(character));
}
} // namespace

int main(int argc, char **argv)
{
    try {
        MfxInitializeFonts();
        MfxInitializeFonts();
        legacy_bitmap();
        for (unsigned char character : {0xe1, 0xe9, 0xed, 0xf3, 0xfa, 0xf1, 0xa1, 0xbf}) {
            if (MfxGetLegacyFontGlyph(character).mask == MfxGetLegacyFontGlyph('?').mask)
                throw std::runtime_error("Spanish inventory glyph fell back to a question mark");
            for (bool bold : {false, true})
                for (int height : {13, 16})
                    if (MfxGetFontGlyph(height, bold, character).mask ==
                        MfxGetFontGlyph(height, bold, '?').mask)
                        throw std::runtime_error("Spanish GUI glyph fell back to a question mark");
        }
        for (unsigned char character : {'R', 'O'}) {
            const auto &glyph = MfxGetFontGlyph(16, false, character);
            if (glyph.height < 2 || std::equal(glyph.mask.begin(), glyph.mask.begin() + glyph.width,
                                               glyph.mask.begin() + glyph.width))
                throw std::runtime_error(
                    "Scaled regular font must not duplicate its top horizontal stroke");
        }
        reproduce(argc, argv);
        std::cout << "Checked-in font bitmaps passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
