#include "font_rasterizer.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <tuple>

namespace
{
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
        if (argc != 3) throw std::runtime_error("Expected two font compilation reference inputs");
        oda_font_build::FontSource source(read(std::filesystem::u8path(argv[1])),
                                          read(std::filesystem::u8path(argv[2])));
        MfxInitializeFonts();
        MfxInitializeFonts();
        legacy_bitmap();
        for (unsigned char character : {'R', 'O'}) {
            const auto &glyph = MfxGetFontGlyph(16, false, character);
            if (glyph.height < 2 || std::equal(glyph.mask.begin(), glyph.mask.begin() + glyph.width,
                                               glyph.mask.begin() + glyph.width))
                throw std::runtime_error(
                    "Scaled regular font must not duplicate its top horizontal stroke");
        }
        for (bool bold : {false, true})
            for (int height : {13, 16}) {
                if (values(MfxGetFontMetrics(height, bold)) !=
                    values(oda_font_build::metrics(height, bold)))
                    throw std::runtime_error(
                        "Embedded font metrics differ from build-time rasterization");
                for (unsigned character = 0; character < 256; ++character) {
                    const auto &actual =
                        MfxGetFontGlyph(height, bold, static_cast<unsigned char>(character));
                    const auto &expected =
                        oda_font_build::glyph(height, bold, static_cast<unsigned char>(character));
                    if (values(actual) != values(expected) || actual.mask != expected.mask)
                        throw std::runtime_error("Embedded bitmap packing changed glyph " +
                                                 std::to_string(character));
                }
            }
        std::cout << "All 1024 embedded glyphs match build-time rasterization\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
