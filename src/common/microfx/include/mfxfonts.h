#pragma once

#include <cstdint>
#include <vector>

struct MfxFontMetrics {
    int height, ascent, leading, average_width, max_width;
};

struct MfxFontGlyph {
    int advance, left, top, width, height;
    std::vector<std::uint8_t> mask;
};

void MfxInitializeFonts();
MfxFontMetrics MfxGetFontMetrics(int cell_height, bool bold);
const MfxFontGlyph &MfxGetFontGlyph(int cell_height, bool bold, unsigned char character);

// Original 16-pixel regular bitmap strike from the repository's initial microfx.
MfxFontMetrics MfxGetLegacyFontMetrics();
const MfxFontGlyph &MfxGetLegacyFontGlyph(unsigned char character);
