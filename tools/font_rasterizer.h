#pragma once

#include <microfx/include/mfxfonts.h>
#include <string>

namespace oda_font_build
{

class FontSource
{
  public:
    FontSource(std::vector<std::uint8_t> regular, std::vector<std::uint8_t> bold);
    ~FontSource();
    FontSource(const FontSource &) = delete;
    FontSource &operator=(const FontSource &) = delete;
};

MfxFontMetrics metrics(int cell_height, bool bold);
const MfxFontGlyph &glyph(int cell_height, bool bold, unsigned char character);
std::string version();

} // namespace oda_font_build
