#include "font_rasterizer.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
std::vector<std::uint8_t> read_font(const std::filesystem::path &path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file || file.tellg() <= 0 || file.tellg() > 4 * 1024 * 1024)
        throw std::runtime_error("Cannot read bounded font input: " + path.u8string());
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(file.tellg()));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char *>(bytes.data()), bytes.size()))
        throw std::runtime_error("Cannot read font input: " + path.u8string());
    return bytes;
}

void compile(const std::filesystem::path &regular, const std::filesystem::path &bold,
             const std::filesystem::path &output)
{
    oda_font_build::FontSource source(read_font(regular), read_font(bold));
    std::ostringstream text;
    text << "// Generated MS W98 UI bitmap strikes. Do not edit.\n"
         << "// Generator: tools/font_compiler.cpp\n"
         << "// Regenerate: cmake --build build-font-tools --target regenerate-font-bitmaps\n"
         << "// Rasterizer: FreeType " << oda_font_build::version() << "\n"
         << "// Source: MARTYR-X-LTD/ms-w98-ui @ 1333c17aa54f547025679ea05a37eee5a2a26429\n"
         << "// Input fingerprints: assets/known-fonts.tsv\n"
         << "// clang-format off\n"
         << "#pragma once\n#include <cstddef>\n#include <cstdint>\n"
            "#include <mfxfonts.h>\nnamespace mfx_font_bitmap {\n"
            "struct Glyph { int advance, left, top, width, height; std::size_t offset; };\n"
            "inline constexpr MfxFontMetrics metrics[4] = {\n";
    for (bool weight : {false, true})
        for (int height : {13, 16}) {
            auto metrics = oda_font_build::metrics(height, weight);
            text << '{' << metrics.height << ',' << metrics.ascent << ',' << metrics.leading << ','
                 << metrics.average_width << ',' << metrics.max_width << "},\n";
        }
    text << "};\ninline constexpr Glyph glyphs[4][256] = {\n";
    std::vector<std::uint8_t> bits;
    for (bool weight : {false, true})
        for (int height : {13, 16}) {
            text << "{\n";
            for (unsigned character = 0; character < 256; ++character) {
                const auto &glyph =
                    oda_font_build::glyph(height, weight, static_cast<unsigned char>(character));
                const auto offset = bits.size();
                const auto pitch = (glyph.width + 7) / 8;
                bits.resize(offset + std::size_t(pitch) * glyph.height);
                for (int y = 0; y < glyph.height; ++y)
                    for (int x = 0; x < glyph.width; ++x)
                        if (glyph.mask[std::size_t(y) * glyph.width + x])
                            bits[offset + y * pitch + x / 8] |= 0x80 >> (x & 7);
                text << '{' << glyph.advance << ',' << glyph.left << ',' << glyph.top << ','
                     << glyph.width << ',' << glyph.height << ',' << offset << "},\n";
            }
            text << "},\n";
        }
    text << "};\ninline constexpr std::uint8_t bits[] = {\n";
    for (std::size_t i = 0; i < bits.size(); ++i)
        text << unsigned(bits[i]) << ',' << (i % 24 == 23 ? '\n' : ' ');
    text << "\n};\n} // namespace mfx_font_bitmap\n// clang-format on\n";
    auto temporary = output;
    temporary += ".tmp";
    {
        std::ofstream file(temporary, std::ios::binary);
        file << text.str();
        file.close();
        if (!file)
            throw std::runtime_error("Cannot write compiled font data: " + temporary.u8string());
    }
    std::filesystem::rename(temporary, output);
    std::cout << "Compiled 1024 embedded glyphs (" << bits.size() << " bitmap bytes)\n";
}
} // namespace

int main(int argc, char **argv)
{
    try {
        if (argc != 4) throw std::runtime_error("Usage: oda_font_compiler REGULAR BOLD OUTPUT");
        compile(std::filesystem::u8path(argv[1]), std::filesystem::u8path(argv[2]),
                std::filesystem::u8path(argv[3]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Font compilation failed: " << error.what() << '\n';
        return 1;
    }
}
