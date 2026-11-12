#include "font_rasterizer.h"
#include "windows_text.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace oda_font_build
{
namespace
{

void require(FT_Error error, const char *operation)
{
    if (error)
        throw std::runtime_error(std::string("FreeType ") + operation + " failed (error " +
                                 std::to_string(error) + ")");
}

struct Fonts {
    FT_Library library = nullptr;
    std::array<FT_Face, 2> faces{};
    std::array<std::vector<std::uint8_t>, 2> files;
    std::array<std::array<std::array<std::optional<MfxFontGlyph>, 256>, 2>, 2> glyphs;
    ~Fonts()
    {
        for (auto face : faces)
            if (face) FT_Done_Face(face);
        if (library) FT_Done_FreeType(library);
    }
};

std::unique_ptr<Fonts> &fonts()
{
    static std::unique_ptr<Fonts> value;
    return value;
}

unsigned size_index(int cell_height)
{
    if (cell_height != 13 && cell_height != 16)
        throw std::invalid_argument("Microfx font cell height must be 13 or 16");
    return cell_height == 13 ? 0 : 1;
}

FT_Face select_face(int cell_height, bool bold)
{
    size_index(cell_height);
    if (!fonts()) throw std::logic_error("No build-time font source open");
    auto face = fonts()->faces[bold ? 1 : 0];
    require(FT_Set_Pixel_Sizes(face, 0, cell_height == 13 ? 11 : 13), "pixel size");
    return face;
}

void load_glyph(FT_Face face, unsigned char character, int cell_height, bool bold)
{
    auto index = FT_Get_Char_Index(face, oda::decode_windows_1252(character));
    if (!index) index = FT_Get_Char_Index(face, '?');
    if (!index) throw std::runtime_error("Source font has no requested or default glyph");
    auto flags = FT_LOAD_NO_BITMAP | FT_LOAD_TARGET_MONO;
    // Grid-fit the scaled inventory face; retain the existing GUI and bold strikes.
    if (cell_height != 16 || bold) flags |= FT_LOAD_NO_HINTING;
    require(FT_Load_Glyph(face, index, flags), "glyph load");
}

int pixels(FT_Pos value) { return static_cast<int>((value + 32) / 64); }

} // namespace

FontSource::FontSource(std::vector<std::uint8_t> regular, std::vector<std::uint8_t> bold)
{
    if (fonts()) throw std::logic_error("A build-time font source is already open");
    if (regular.empty() || bold.empty() || regular.size() > 4 * 1024 * 1024 ||
        bold.size() > 4 * 1024 * 1024)
        throw std::invalid_argument("Source fonts must each contain 1 byte to 4 MiB");
    auto result = std::make_unique<Fonts>();
    result->files = {std::move(regular), std::move(bold)};
    require(FT_Init_FreeType(&result->library), "initialization");
    for (unsigned i = 0; i < 2; ++i) {
        require(FT_New_Memory_Face(result->library, result->files[i].data(),
                                   static_cast<FT_Long>(result->files[i].size()), 0,
                                   &result->faces[i]),
                "face load");
        require(FT_Select_Charmap(result->faces[i], FT_ENCODING_UNICODE),
                "Unicode charmap selection");
    }
    fonts() = std::move(result);
}

FontSource::~FontSource() { fonts().reset(); }

MfxFontMetrics metrics(int cell_height, bool bold)
{
    auto face = select_face(cell_height, bold);
    load_glyph(face, 'x', cell_height, bold);
    const int leading = cell_height == 13 ? 2 : 3;
    return {cell_height, leading + static_cast<int>((face->size->metrics.ascender + 63) / 64),
            leading, pixels(face->glyph->advance.x), pixels(face->size->metrics.max_advance)};
}

const MfxFontGlyph &glyph(int cell_height, bool bold, unsigned char character)
{
    const auto size = size_index(cell_height);
    if (!fonts()) throw std::logic_error("No build-time font source open");
    auto &cached = fonts()->glyphs[bold ? 1 : 0][size][character];
    if (cached) return *cached;
    auto face = select_face(cell_height, bold);
    load_glyph(face, character, cell_height, bold);
    require(FT_Render_Glyph(face->glyph, FT_RENDER_MODE_MONO), "glyph rasterization");
    const auto &bitmap = face->glyph->bitmap;
    if (bitmap.pixel_mode != FT_PIXEL_MODE_MONO || bitmap.width > 512 || bitmap.rows > 512)
        throw std::runtime_error("Source font produced an unsupported glyph bitmap");
    MfxFontGlyph glyph{pixels(face->glyph->advance.x), face->glyph->bitmap_left,
                       face->glyph->bitmap_top,        static_cast<int>(bitmap.width),
                       static_cast<int>(bitmap.rows),  {}};
    glyph.mask.resize(std::size_t(glyph.width) * glyph.height);
    for (int y = 0; y < glyph.height; ++y) {
        const auto row = bitmap.buffer + std::ptrdiff_t(y) * bitmap.pitch;
        for (int x = 0; x < glyph.width; ++x)
            glyph.mask[std::size_t(y) * glyph.width + x] = (row[x / 8] >> (7 - (x & 7))) & 1;
    }
    cached = std::move(glyph);
    return *cached;
}

std::string version()
{
    if (!fonts()) throw std::logic_error("No build-time font source open");
    FT_Int major, minor, patch;
    FT_Library_Version(fonts()->library, &major, &minor, &patch);
    return std::to_string(major) + "." + std::to_string(minor) + "." + std::to_string(patch);
}

} // namespace oda_font_build
