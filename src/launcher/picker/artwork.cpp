#include "artwork.h"

#include <algorithm>
#include <limits>
#include <map>
#include <stdexcept>

namespace oda::picker
{
namespace
{

struct WeightedColor {
    float r, g, b;
    float weight;
};

float distance(const WeightedColor &a, const WeightedColor &b)
{
    const float dr = a.r - b.r, dg = a.g - b.g, db = a.b - b.b;
    return dr * dr + dg * dg + db * db;
}

std::uint8_t channel(float value)
{
    return static_cast<std::uint8_t>(std::clamp(value + 0.5f, 0.0f, 255.0f));
}

} // namespace

PaletteBuilder::PaletteBuilder(const Palette &statics) : statics_(statics) {}

int PaletteBuilder::add_source(const Palette &palette)
{
    sources_.push_back(palette);
    counts_.push_back({});
    return static_cast<int>(sources_.size()) - 1;
}

void PaletteBuilder::count(int source, std::uint8_t index, std::uint32_t weight)
{
    counts_.at(static_cast<std::size_t>(source))[index] += weight;
}

void PaletteBuilder::count_tile(int source, const Tile &tile)
{
    for (auto pixel : tile.pixels)
        if (pixel || !(tile.flags & tile_transparent)) count(source, pixel);
}

void PaletteBuilder::count_pixels(int source, const std::vector<std::uint8_t> &pixels)
{
    for (auto pixel : pixels)
        count(source, pixel);
}

PaletteBuilder::Result PaletteBuilder::build() const
{
    std::map<std::uint32_t, float> weights;
    for (std::size_t source = 0; source < sources_.size(); ++source)
        for (int index = 0; index < 256; ++index)
            if (counts_[source][index]) {
                const auto &rgb = sources_[source][index];
                weights[(rgb.r << 16) | (rgb.g << 8) | rgb.b] +=
                    static_cast<float>(counts_[source][index]);
            }

    std::vector<WeightedColor> colors;
    colors.reserve(weights.size());
    for (const auto &[key, weight] : weights)
        colors.push_back(
            {float((key >> 16) & 255), float((key >> 8) & 255), float(key & 255), weight});
    Result result;
    result.distinct_colors = static_cast<int>(colors.size());

    // Merge the pair whose fusion costs the least (Ward's criterion) until everything fits.
    // Cache each cluster's nearest neighbor so each merge is O(N) instead of O(N^2).
    const auto ward_cost = [&](std::size_t a, std::size_t b) {
        return colors[a].weight * colors[b].weight / (colors[a].weight + colors[b].weight) *
               distance(colors[a], colors[b]);
    };
    if (colors.size() > static_cast<std::size_t>(free_color_count)) {
        std::vector<std::size_t> partner(colors.size(), 0);
        std::vector<float> partner_cost(colors.size(), std::numeric_limits<float>::max());
        const auto recompute = [&](std::size_t i) {
            float best = std::numeric_limits<float>::max();
            std::size_t best_j = 0;
            for (std::size_t j = 0; j < colors.size(); ++j) {
                if (j == i) continue;
                const float cost = ward_cost(i, j);
                if (cost < best) {
                    best = cost;
                    best_j = j;
                }
            }
            partner[i] = best_j;
            partner_cost[i] = best;
        };
        for (std::size_t i = 0; i < colors.size(); ++i)
            recompute(i);

        while (colors.size() > static_cast<std::size_t>(free_color_count)) {
            std::size_t best_a = 0;
            float best = partner_cost[0];
            for (std::size_t i = 1; i < colors.size(); ++i) {
                if (partner_cost[i] < best) {
                    best = partner_cost[i];
                    best_a = i;
                }
            }
            std::size_t best_b = partner[best_a];
            if (best_a > best_b) std::swap(best_a, best_b);

            auto &a = colors[best_a];
            const auto &b = colors[best_b];
            const float total = a.weight + b.weight;
            const float inv_total = 1.0f / total;
            a = {(a.r * a.weight + b.r * b.weight) * inv_total,
                 (a.g * a.weight + b.g * b.weight) * inv_total,
                 (a.b * a.weight + b.b * b.weight) * inv_total, total};
            colors.erase(colors.begin() + static_cast<std::ptrdiff_t>(best_b));
            partner.erase(partner.begin() + static_cast<std::ptrdiff_t>(best_b));
            partner_cost.erase(partner_cost.begin() + static_cast<std::ptrdiff_t>(best_b));

            recompute(best_a);
            for (std::size_t k = 0; k < colors.size(); ++k) {
                if (k == best_a) continue;
                if (partner[k] == best_a || partner[k] == best_b) {
                    recompute(k);
                } else {
                    if (partner[k] > best_b) --partner[k];
                    const float cost = ward_cost(k, best_a);
                    if (cost < partner_cost[k]) {
                        partner[k] = best_a;
                        partner_cost[k] = cost;
                    }
                }
            }
        }
    }

    result.colors = statics_;
    for (int index = first_free_color; index < first_free_color + free_color_count; ++index)
        result.colors[index] = {};
    for (std::size_t i = 0; i < colors.size(); ++i)
        result.colors[first_free_color + i] = {channel(colors[i].r), channel(colors[i].g),
                                               channel(colors[i].b)};

    for (const auto &source : sources_) {
        Remap remap{};
        for (int index = 0; index < 256; ++index) {
            const WeightedColor wanted{float(source[index].r), float(source[index].g),
                                       float(source[index].b), 1.0f};
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 0; i < colors.size(); ++i) {
                const float d = distance(wanted, colors[i]);
                if (d < best) {
                    best = d;
                    remap[index] = static_cast<std::uint8_t>(first_free_color + i);
                }
            }
        }
        result.remap.push_back(remap);
    }
    return result;
}

void draw_tile(Bitmap &target, const Tile &tile, int x, int y, const Remap &remap, const Clip &clip)
{
    const int left = std::max({x, clip.left, 0});
    const int top = std::max({y, clip.top, 0});
    const int right = std::min({x + tile_size, clip.right, target.width});
    const int bottom = std::min({y + tile_size, clip.bottom, target.height});
    const bool transparent = tile.flags & tile_transparent;
    for (int py = top; py < bottom; ++py)
        for (int px = left; px < right; ++px) {
            const auto pixel = tile.pixels[static_cast<std::size_t>(py - y) * tile_size + (px - x)];
            if (pixel || !transparent) target.at(px, py) = remap[pixel];
        }
}

void draw_tile(Bitmap &target, const Tile &tile, int x, int y, const Remap &remap)
{
    draw_tile(target, tile, x, y, remap, {0, 0, target.width, target.height});
}

namespace
{
const Zone &zone_at(const GameData &data, int zone, int x0, int y0, int columns, int rows)
{
    if (zone < 0 || zone >= static_cast<int>(data.zones.size()))
        throw std::runtime_error("Game picker zone is missing");
    const auto &result = data.zones[static_cast<std::size_t>(zone)];
    if (x0 < 0 || y0 < 0 || x0 + columns > result.width || y0 + rows > result.height)
        throw std::runtime_error("Game picker zone window is out of range");
    return result;
}
} // namespace

Bitmap render_zone(const GameData &data, int zone, int x0, int y0, int columns, int rows,
                   const Remap &remap)
{
    const auto &source = zone_at(data, zone, x0, y0, columns, rows);
    Bitmap bitmap(columns * tile_size, rows * tile_size);
    for (int layer = 0; layer < 3; ++layer)
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < columns; ++x) {
                const int id = source.tile(x0 + x, y0 + y, layer);
                if (id >= 0)
                    draw_tile(bitmap, data.tiles[static_cast<std::size_t>(id)], x * tile_size,
                              y * tile_size, remap);
            }
    return bitmap;
}

void count_zone(PaletteBuilder &builder, int source, const GameData &data, int zone, int x0, int y0,
                int columns, int rows)
{
    const auto &window = zone_at(data, zone, x0, y0, columns, rows);
    for (int layer = 0; layer < 3; ++layer)
        for (int y = 0; y < rows; ++y)
            for (int x = 0; x < columns; ++x) {
                const int id = window.tile(x0 + x, y0 + y, layer);
                if (id >= 0) builder.count_tile(source, data.tiles[static_cast<std::size_t>(id)]);
            }
}

} // namespace oda::picker
