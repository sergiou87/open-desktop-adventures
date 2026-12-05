#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

// Read-only view of an original game data file (Indy DESKTOP.DAW or Yoda YODESK.DTA), limited to
// what the game picker draws: the startup screen, tiles, zones, characters, tile names and sound
// names. Nothing here is used by the engines, which keep loading data with their original code.
namespace oda::picker
{

enum class DataFormat { indy, yoda };

inline constexpr int tile_size = 32;
inline constexpr int startup_size = 288;
inline constexpr std::uint32_t tile_transparent = 1;

struct Tile {
    std::uint32_t flags = 0;
    std::array<std::uint8_t, tile_size * tile_size> pixels{};
};

struct Zone {
    int width = 0;
    int height = 0;
    std::vector<std::int16_t> cells; // row-major, three layers per cell (floor, object, roof)
    std::int16_t tile(int x, int y, int layer) const
    {
        return cells[(static_cast<std::size_t>(y) * width + x) * 3 + layer];
    }
};

struct Character {
    std::string name;
    std::array<std::int16_t, 24> frames{};
};

struct GameData {
    std::vector<std::uint8_t> startup; // 288x288 indexed pixels in the game palette
    std::vector<Tile> tiles;
    std::vector<Zone> zones;
    std::vector<Character> characters;
    std::map<int, std::string> tile_names;
    std::vector<std::string> sounds; // stored file names without directories
};

GameData parse_game_data(const std::vector<std::uint8_t> &bytes, DataFormat format);
GameData load_game_data(const std::filesystem::path &path, DataFormat format);
GameData load_picker_game_data(const std::filesystem::path &path, DataFormat format, int only_zone);

} // namespace oda::picker
