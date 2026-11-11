#include <mfxfonts.h>
#include "mfxfont_bitmap.h"

#include <array>
#include <optional>
#include <stdexcept>
#include <utility>

namespace {
unsigned strike_index(int height, bool bold)
{
    if (height != 13 && height != 16)
        throw std::invalid_argument("Microfx font cell height must be 13 or 16");
    return (bold ? 2 : 0) + (height == 16 ? 1 : 0);
}
} // namespace

MfxFontMetrics MfxGetFontMetrics(int cell_height, bool bold)
{
    return mfx_font_bitmap::metrics[strike_index(cell_height, bold)];
}

const MfxFontGlyph& MfxGetFontGlyph(int cell_height, bool bold, unsigned char character)
{
    static std::array<std::array<std::optional<MfxFontGlyph>, 256>, 4> cache;
    const auto index = strike_index(cell_height, bold);
    auto& cached = cache[index][character];
    if (cached) return *cached;
    const auto& source = mfx_font_bitmap::glyphs[index][character];
    MfxFontGlyph glyph{source.advance, source.left, source.top, source.width, source.height, {}};
    glyph.mask.resize(std::size_t(glyph.width) * glyph.height);
    const auto pitch = (glyph.width + 7) / 8;
    for (int y = 0; y < glyph.height; ++y)
        for (int x = 0; x < glyph.width; ++x)
            glyph.mask[std::size_t(y) * glyph.width + x] =
                (mfx_font_bitmap::bits[source.offset + y * pitch + x / 8] >> (7 - (x & 7))) & 1;
    cached = std::move(glyph);
    return *cached;
}

void MfxInitializeFonts()
{
    for (bool bold : {false, true})
        for (int height : {13, 16})
            for (unsigned character = 0; character < 256; ++character)
                MfxGetFontGlyph(height, bold, static_cast<unsigned char>(character));
}
