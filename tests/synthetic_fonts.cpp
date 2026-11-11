#include <microfx/include/mfxfonts.h>

#include <array>
#include <optional>
#include <stdexcept>

namespace
{
unsigned strike(int height, bool bold)
{
    if (height != 13 && height != 16) throw std::invalid_argument("Invalid synthetic font cell");
    return (bold ? 2 : 0) + (height == 16 ? 1 : 0);
}
} // namespace

MfxFontMetrics MfxGetFontMetrics(int height, bool bold)
{
    strike(height, bold);
    return {height, height - 2, 2, bold ? 5 : 4, bold ? 5 : 4};
}

const MfxFontGlyph &MfxGetFontGlyph(int height, bool bold, unsigned char character)
{
    static std::array<std::array<std::optional<MfxFontGlyph>, 256>, 4> cache;
    auto &result = cache[strike(height, bold)][character];
    if (!result) {
        result =
            MfxFontGlyph{bold ? 5 : 4,
                         0,
                         9,
                         3,
                         3,
                         bold               ? std::vector<std::uint8_t>{1, 1, 1, 1, 0, 1, 1, 1, 1}
                         : character == 'A' ? std::vector<std::uint8_t>{0, 1, 0, 1, 0, 1, 1, 1, 1}
                                            : std::vector<std::uint8_t>{1, 1, 1, 0, 1, 0, 0, 1, 0}};
    }
    return *result;
}

void MfxInitializeFonts() {}
