#include "font_rasterizer.h"
#include "font_fixture.h"

#include <iostream>
#include <stdexcept>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
template <class F> void rejects(F operation)
{
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected font source failure");
}
} // namespace

int main()
{
    try {
        using namespace oda_font_build;
        rejects([] { FontSource missing({}, {}); });
        rejects([] { FontSource invalid({1, 2, 3}, {4, 5, 6}); });
        {
            FontSource source(font_fixture::font(), font_fixture::font(true));
            rejects([] { FontSource nested(font_fixture::font(), font_fixture::font(true)); });
            const auto &normal = glyph(13, false, 'A');
            check(normal.advance == 4 && normal.width == 3 && normal.height == 3 &&
                      normal.mask == std::vector<std::uint8_t>({0, 1, 0, 1, 0, 1, 1, 1, 1}),
                  "build-time rasterization must retain exact monochrome glyph pixels");
            auto snapshot = normal.mask;
            glyph(13, false, '?');
            check(normal.mask == snapshot, "rasterizer owns its glyph data");
            check(glyph(13, true, 'A').advance == 5 && glyph(13, true, 'A').mask != normal.mask,
                  "build-time rasterizer uses actual bold face");
            check(glyph(13, false, 0x80).mask == glyph(13, false, '?').mask,
                  "missing source glyph uses default");
        }
        rejects([] { glyph(13, false, 'A'); });
        std::cout << "Build-time font rasterizer passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
