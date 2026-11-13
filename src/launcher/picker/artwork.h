#pragma once

#include "game_data.h"

#include <array>
#include <cstdint>
#include <vector>

// Pixel work for the game picker: both games' art shares one 8bpp screen, so their colors are
// merged into one palette that keeps the Windows static colors at 0-9 and 246-255.
namespace oda::picker
{

struct Rgb {
    std::uint8_t r = 0, g = 0, b = 0;
    bool operator==(const Rgb &other) const { return r == other.r && g == other.g && b == other.b; }
};

using Palette = std::array<Rgb, 256>;
using Remap = std::array<std::uint8_t, 256>;

inline constexpr int first_free_color = 10;
inline constexpr int free_color_count = 236;

// Collects the colors two (or more) game palettes actually draw, then assigns them to the free
// slots: exactly when they fit, otherwise by merging the closest, least used colors first.
class PaletteBuilder
{
  public:
    explicit PaletteBuilder(const Palette &statics);
    // Returns the source id used for remapping pixels drawn in this palette.
    int add_source(const Palette &palette);
    void count(int source, std::uint8_t index, std::uint32_t weight = 1);
    void count_tile(int source, const Tile &tile);
    void count_pixels(int source, const std::vector<std::uint8_t> &pixels);

    struct Result {
        Palette colors;
        std::vector<Remap> remap; // source index → shared index, for every source entry
        int distinct_colors = 0;  // colors requested before any merging
    };
    Result build() const;

  private:
    Palette statics_;
    std::vector<Palette> sources_;
    std::vector<std::array<std::uint32_t, 256>> counts_;
};

struct Bitmap {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;
    Bitmap() = default;
    Bitmap(int w, int h, std::uint8_t fill = 0)
        : width(w), height(h), pixels(static_cast<std::size_t>(w) * h, fill)
    {
    }
    std::uint8_t &at(int x, int y) { return pixels[static_cast<std::size_t>(y) * width + x]; }
};

struct Clip {
    int left, top, right, bottom;
};

// Draw a tile with the engines' rule: index 0 is see-through only on transparent tiles.
void draw_tile(Bitmap &target, const Tile &tile, int x, int y, const Remap &remap,
               const Clip &clip);
void draw_tile(Bitmap &target, const Tile &tile, int x, int y, const Remap &remap);

// Render columns x rows cells of a zone, starting at cell (x0, y0), all three layers.
Bitmap render_zone(const GameData &data, int zone, int x0, int y0, int columns, int rows,
                   const Remap &remap);

// Count every tile a zone window draws, for palette building.
void count_zone(PaletteBuilder &builder, int source, const GameData &data, int zone, int x0, int y0,
                int columns, int rows);

} // namespace oda::picker
