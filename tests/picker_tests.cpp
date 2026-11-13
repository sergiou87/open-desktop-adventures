// Game picker data and pixel helpers, exercised on synthetic data (no original game files).
#include "artwork.h"
#include "game_data.h"
#include "picker_resources.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
using namespace oda::picker;

void check(bool value, const std::string &message)
{
    if (!value) throw std::runtime_error(message);
}

template <typename F> void expect_throw(F &&f, const std::string &message)
{
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("expected failure: " + message);
}

class Bytes
{
  public:
    void tag(const char *value) { raw(value, 4); }
    void word(int value)
    {
        data.push_back(static_cast<std::uint8_t>(value & 0xff));
        data.push_back(static_cast<std::uint8_t>((value >> 8) & 0xff));
    }
    void dword(std::uint32_t value)
    {
        word(static_cast<int>(value & 0xffff));
        word(static_cast<int>(value >> 16));
    }
    void raw(const void *bytes, std::size_t size)
    {
        const auto *p = static_cast<const std::uint8_t *>(bytes);
        data.insert(data.end(), p, p + size);
    }
    void text(const std::string &value, std::size_t size)
    {
        std::vector<char> buffer(size, 0);
        std::memcpy(buffer.data(), value.data(), std::min(size, value.size()));
        raw(buffer.data(), size);
    }
    void chunk(const char *name, const Bytes &body)
    {
        tag(name);
        dword(static_cast<std::uint32_t>(body.data.size()));
        raw(body.data.data(), body.data.size());
    }
    std::vector<std::uint8_t> data;
};

Bytes zone_record(int size)
{
    Bytes zone;
    zone.tag("IZON");
    zone.dword(0);
    zone.word(size);
    zone.word(size);
    zone.dword(1);
    return zone;
}

void zone_cells(Bytes &zone, int size, int first_tile)
{
    for (int cell = 0; cell < size * size; ++cell) {
        zone.word(first_tile);
        zone.word(cell == 0 ? first_tile + 1 : -1);
        zone.word(-1);
    }
}

std::vector<std::uint8_t> synthetic_data(DataFormat format)
{
    const bool yoda = format == DataFormat::yoda;
    Bytes file;
    file.tag("VERS");
    file.dword(0x200);
    Bytes startup;
    for (int i = 0; i < startup_size * startup_size; ++i)
        startup.data.push_back(static_cast<std::uint8_t>(i % 7));
    file.chunk("STUP", startup);
    Bytes sounds;
    sounds.word(-2);
    sounds.word(14);
    sounds.raw("C:\\A\\WHIP.WAV", 14);
    sounds.word(0);
    file.chunk("SNDS", sounds);
    Bytes tiles;
    for (int tile = 0; tile < 3; ++tile) {
        tiles.dword(tile == 1 ? tile_transparent : 0);
        for (int pixel = 0; pixel < tile_size * tile_size; ++pixel)
            tiles.data.push_back(static_cast<std::uint8_t>(pixel % 2 ? 20 + tile : 0));
    }
    file.chunk("TILE", tiles);
    if (yoda) {
        file.tag("ZONE");
        file.word(1);
        Bytes zone;
        zone.word(0); // zone id
        auto record = zone_record(9);
        zone.raw(record.data.data(), record.data.size());
        zone.word(0);
        zone.word(0);
        zone_cells(zone, 9, 0);
        zone.raw("ignored hotspots", 16);
        file.word(3); // terrain
        file.dword(static_cast<std::uint32_t>(zone.data.size()));
        file.raw(zone.data.data(), zone.data.size());
    } else {
        Bytes zones;
        zones.word(1);
        auto record = zone_record(9);
        zones.raw(record.data.data(), record.data.size());
        zone_cells(zones, 9, 0);
        file.chunk("ZONE", zones);
    }
    Bytes characters;
    for (const char *name : {"Hero", "Weapon"}) {
        characters.word(name[0] == 'H' ? 0 : 1);
        characters.tag("ICHA");
        characters.dword(0);
        characters.text(name, 16);
        characters.word(1);
        characters.word(0);
        if (yoda) {
            characters.word(0);
            characters.dword(0);
        }
        for (int frame = 0; frame < 24; ++frame)
            characters.word(frame % 3 ? 2 : -1);
    }
    characters.word(-1);
    file.chunk("CHAR", characters);
    Bytes names;
    names.word(2);
    names.text("Whip", yoda ? 24 : 16);
    names.word(-1);
    file.chunk("TNAM", names);
    file.chunk("PUZ2", Bytes{});
    file.tag("ENDF");
    file.dword(0);
    return file.data;
}

void test_game_data(DataFormat format)
{
    const auto bytes = synthetic_data(format);
    const auto data = parse_game_data(bytes, format);
    check(data.startup.size() == startup_size * startup_size && data.startup[8] == 1,
          "startup screen");
    check(data.tiles.size() == 3 && data.tiles[1].flags == tile_transparent &&
              data.tiles[2].pixels[1] == 22,
          "tiles");
    check(data.zones.size() == 1 && data.zones[0].width == 9 && data.zones[0].tile(0, 0, 1) == 1 &&
              data.zones[0].tile(1, 0, 1) == -1 && data.zones[0].tile(8, 8, 0) == 0,
          "zones");
    check(data.characters.size() == 2 && data.characters[1].name == "Weapon" &&
              data.characters[0].frames[1] == 2 && data.characters[0].frames[3] == -1,
          "characters");
    check(data.tile_names.at(2) == "Whip", "tile names");
    check(data.sounds.size() == 2 && data.sounds[0] == "WHIP.WAV" && data.sounds[1].empty(),
          "sounds keep only file names");

    for (std::size_t size : {bytes.size() - 6, std::size_t(4000), std::size_t(20)}) {
        std::vector<std::uint8_t> truncated(bytes.begin(),
                                            bytes.begin() + static_cast<std::ptrdiff_t>(size));
        expect_throw([&] { parse_game_data(truncated, format); }, "truncated game data");
    }
    auto bad_tile = bytes;
    // The first zone cell sits right after the zone header; point it past the last tile.
    const std::string marker = "IZON";
    const auto izon = std::search(bad_tile.begin(), bad_tile.end(), marker.begin(), marker.end());
    const auto cell = (izon - bad_tile.begin()) + 16 + (format == DataFormat::yoda ? 4 : 0);
    bad_tile[static_cast<std::size_t>(cell)] = 9;
    expect_throw([&] { parse_game_data(bad_tile, format); }, "zone with a missing tile");
}

Palette ramp(int offset)
{
    Palette palette{};
    for (int i = 0; i < 256; ++i)
        palette[i] = {static_cast<std::uint8_t>((i + offset) & 255), static_cast<std::uint8_t>(i),
                      static_cast<std::uint8_t>(255 - i)};
    return palette;
}

void test_palette()
{
    Palette statics{};
    statics[7] = {192, 192, 192};
    statics[255] = {255, 255, 255};

    PaletteBuilder exact(statics);
    const int a = exact.add_source(ramp(0));
    const int b = exact.add_source(ramp(3));
    for (int i = 10; i < 20; ++i) {
        exact.count(a, static_cast<std::uint8_t>(i));
        exact.count(b, static_cast<std::uint8_t>(i));
    }
    const auto fitted = exact.build();
    check(fitted.distinct_colors == 20, "two palettes contribute their own colors");
    check(fitted.colors[7] == statics[7] && fitted.colors[255] == statics[255],
          "static colors stay in their slots");
    for (int i = 10; i < 20; ++i) {
        check(fitted.colors[fitted.remap[a][i]] == ramp(0)[i], "exact remap, first source");
        check(fitted.colors[fitted.remap[b][i]] == ramp(3)[i], "exact remap, second source");
        const int slot = fitted.remap[a][i];
        check(slot >= first_free_color && slot < first_free_color + free_color_count,
              "remaps avoid the static slots");
    }

    PaletteBuilder crowded(statics);
    const int c = crowded.add_source(ramp(0));
    const int d = crowded.add_source(ramp(128));
    for (int i = 0; i < 256; ++i) {
        crowded.count(c, static_cast<std::uint8_t>(i), 1 + i);
        crowded.count(d, static_cast<std::uint8_t>(i));
    }
    const auto merged = crowded.build();
    check(merged.distinct_colors > free_color_count, "the crowded case needs merging");
    int used = 0;
    for (int i = first_free_color; i < first_free_color + free_color_count; ++i)
        if (!(merged.colors[i] == Rgb{})) ++used;
    check(used > 200, "merging keeps most of the free slots in use");
}

void test_drawing()
{
    Tile opaque, see_through;
    see_through.flags = tile_transparent;
    for (int i = 0; i < tile_size * tile_size; ++i) {
        opaque.pixels[i] = see_through.pixels[i] = static_cast<std::uint8_t>(i % 2 ? 5 : 0);
    }
    Remap remap{};
    for (int i = 0; i < 256; ++i)
        remap[i] = static_cast<std::uint8_t>(i + 100);
    Bitmap bitmap(64, 32, 9);
    draw_tile(bitmap, opaque, 0, 0, remap);
    draw_tile(bitmap, see_through, 32, 0, remap);
    check(bitmap.at(0, 0) == 100 && bitmap.at(1, 0) == 105, "opaque tiles draw index 0");
    check(bitmap.at(32, 0) == 9 && bitmap.at(33, 0) == 105, "transparent tiles skip index 0");
    Bitmap clipped(64, 32, 9);
    draw_tile(clipped, opaque, 16, 0, remap, {0, 0, 20, 32});
    check(clipped.at(19, 0) == 105 && clipped.at(20, 0) == 9 && clipped.at(15, 0) == 9,
          "drawing honors the clip rectangle");
}

void test_resources()
{
    std::vector<oda::Resource> entries(3);
    entries[0].type.id = 4; // the game's own menu
    entries[0].name.id = 2;
    entries[1].type.id = 9; // its accelerators
    entries[1].name.id = 2;
    entries[2].type.id = 12; // a cursor group stays
    entries[2].name.id = 0x6A;
    for (auto &entry : entries) {
        entry.language = 0x0409;
        entry.data = {1, 2, 3, 4};
    }
    const auto base = oda::ExecutableResources::from_entries(oda::ExecutableResources::Format::pe,
                                                             std::move(entries));
    const auto picker = picker_resources(base);
    check(picker.find(12, 0x6A) != nullptr, "game cursors are kept");
    check(picker.find(9, 2) == nullptr, "game accelerators are dropped");
    const auto *menu = picker.find(4, 2);
    check(menu && menu->data.size() > 40 && menu->data[4] == 0x10, "the picker menu replaces it");
    std::u16string title;
    for (char c : std::string(picker_title))
        title += static_cast<char16_t>(c);
    check(picker.string(0xE000) == title, "window title string");
}

} // namespace

int main()
{
    try {
        test_game_data(DataFormat::indy);
        test_game_data(DataFormat::yoda);
        test_palette();
        test_drawing();
        test_resources();
        std::cout << "game picker core passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
