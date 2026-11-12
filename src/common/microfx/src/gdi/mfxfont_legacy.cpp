#include <mfxfonts.h>

#include <array>
#include <optional>
#include <stdexcept>
#include <utility>

// Preserve the original repository dataset and its provenance.
#include "mfxfont_data.c"

namespace
{
unsigned word(std::size_t offset)
{
    if (offset > sizeof(g_mfxFnt16) - 2)
        throw std::logic_error("Truncated legacy bitmap font metadata");
    return g_mfxFnt16[offset] | (unsigned(g_mfxFnt16[offset + 1]) << 8);
}
} // namespace

MfxFontMetrics MfxGetLegacyFontMetrics()
{
    if (word(0) != 0x0200) throw std::logic_error("Legacy bitmap font must use FNT version 2");
    return {static_cast<int>(word(0x58)), static_cast<int>(word(0x4a)),
            static_cast<int>(word(0x4c)), static_cast<int>(word(0x5b)),
            static_cast<int>(word(0x5d))};
}

const MfxFontGlyph &MfxGetLegacyFontGlyph(unsigned char character)
{
    const unsigned first = g_mfxFnt16[0x5f], last = g_mfxFnt16[0x60];
    unsigned code = character;
    if (code < first || code > last) code = first + g_mfxFnt16[0x61];
    if (code > last) throw std::logic_error("Invalid legacy bitmap font default character");
    static std::array<std::optional<MfxFontGlyph>, 256> cache;
    auto &cached = cache[code];
    if (cached) return *cached;
    const auto metrics = MfxGetLegacyFontMetrics();
    const auto entry = 0x76 + 4 * (code - first);
    const auto width = word(entry), offset = word(entry + 2);
    const auto columns = (width + 7) / 8;
    if (metrics.height <= 0 || metrics.height > 64 ||
        width > static_cast<unsigned>(metrics.max_width) || offset > sizeof(g_mfxFnt16) ||
        columns * metrics.height > sizeof(g_mfxFnt16) - offset)
        throw std::logic_error("Invalid legacy bitmap font glyph bounds");
    MfxFontGlyph glyph{static_cast<int>(width), 0, metrics.ascent, static_cast<int>(width),
                       metrics.height,          {}};
    glyph.mask.resize(width * metrics.height);
    // FNT v2 stores whole byte-columns, rather than consecutive scanlines.
    for (int y = 0; y < glyph.height; ++y)
        for (int x = 0; x < glyph.width; ++x)
            glyph.mask[std::size_t(y) * glyph.width + x] =
                (g_mfxFnt16[offset + (x / 8) * glyph.height + y] >> (7 - x % 8)) & 1;
    cached = std::move(glyph);
    return *cached;
}
