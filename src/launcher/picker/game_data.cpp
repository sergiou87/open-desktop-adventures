#include "game_data.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <stdexcept>

namespace oda::picker
{
namespace
{

[[noreturn]] void invalid(const std::string &message)
{
    throw std::runtime_error("Invalid game data: " + message);
}

class Reader
{
  public:
    Reader(const std::vector<std::uint8_t> &bytes, std::size_t begin, std::size_t end)
        : bytes_(bytes), offset_(begin), end_(end)
    {
    }

    std::size_t offset() const { return offset_; }
    std::size_t remaining() const { return end_ - offset_; }
    bool done() const { return offset_ >= end_; }

    const std::uint8_t *take(std::size_t size)
    {
        if (size > remaining()) invalid("truncated record");
        const auto *data = bytes_.data() + offset_;
        offset_ += size;
        return data;
    }
    Reader sub(std::size_t size)
    {
        if (size > remaining()) invalid("record exceeds file");
        Reader nested(bytes_, offset_, offset_ + size);
        offset_ += size;
        return nested;
    }
    void skip(std::size_t size) { take(size); }
    std::uint16_t word()
    {
        const auto *p = take(2);
        return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
    }
    std::int16_t sword() { return static_cast<std::int16_t>(word()); }
    std::uint32_t dword()
    {
        const auto *p = take(4);
        return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
               (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
    }
    std::string tag() { return std::string(reinterpret_cast<const char *>(take(4)), 4); }
    std::string text(std::size_t size)
    {
        const auto *p = reinterpret_cast<const char *>(take(size));
        std::size_t len = 0;
        while (len < size && p[len] != '\0')
            ++len;
        return std::string(p, len);
    }

  private:
    const std::vector<std::uint8_t> &bytes_;
    std::size_t offset_;
    std::size_t end_;
};

Zone read_zone_tiles(Reader &in)
{
    if (in.tag() != "IZON") invalid("zone without IZON record");
    in.dword();
    Zone zone;
    zone.width = in.sword();
    zone.height = in.sword();
    if (zone.width <= 0 || zone.height <= 0 || zone.width > 18 || zone.height > 18)
        invalid("zone size out of range");
    return zone;
}

void read_cells(Reader &in, Zone &zone)
{
    zone.cells.resize(static_cast<std::size_t>(zone.width) * zone.height * 3);
    for (auto &cell : zone.cells)
        cell = in.sword();
}

void read_yoda_zones(Reader &in, GameData &data)
{
    const int count = in.sword();
    if (count < 0) invalid("negative zone count");
    data.zones.reserve(static_cast<std::size_t>(count));
    for (int index = 0; index < count; ++index) {
        in.word(); // terrain
        Reader zone_in = in.sub(in.dword());
        zone_in.word(); // zone id
        Zone zone = read_zone_tiles(zone_in);
        zone_in.dword(); // zone type
        zone_in.word();
        zone_in.word();
        read_cells(zone_in, zone);
        data.zones.push_back(std::move(zone));
    }
}

void read_indy_zones(Reader &in, GameData &data)
{
    const int count = in.sword();
    if (count < 0) invalid("negative zone count");
    data.zones.reserve(static_cast<std::size_t>(count));
    for (int index = 0; index < count; ++index) {
        Zone zone = read_zone_tiles(in);
        in.dword(); // zone type
        read_cells(in, zone);
        data.zones.push_back(std::move(zone));
    }
}

void read_tiles(Reader &in, GameData &data)
{
    constexpr std::size_t record = 4 + tile_size * tile_size;
    if (in.remaining() % record) invalid("partial tile record");
    data.tiles.resize(in.remaining() / record);
    for (auto &tile : data.tiles) {
        tile.flags = in.dword();
        std::memcpy(tile.pixels.data(), in.take(tile.pixels.size()), tile.pixels.size());
    }
}

void read_characters(Reader &in, GameData &data, DataFormat format)
{
    for (;;) {
        if (in.sword() < 0) return;
        in.skip(8); // ICHA record header
        Character character;
        character.name = in.text(16);
        in.skip(format == DataFormat::yoda ? 10 : 4);
        for (auto &frame : character.frames)
            frame = in.sword();
        data.characters.push_back(std::move(character));
    }
}

void read_tile_names(Reader &in, GameData &data, DataFormat format)
{
    const std::size_t length = format == DataFormat::yoda ? 24 : 16;
    for (;;) {
        const int id = in.sword();
        if (id < 0) return;
        data.tile_names[id] = in.text(length);
    }
}

void read_sounds(Reader &in, GameData &data)
{
    const int count = -in.sword();
    if (count < 0) invalid("unexpected sound count");
    for (int index = 0; index < count; ++index) {
        const int length = in.sword();
        std::string path = length > 0 ? in.text(static_cast<std::size_t>(length)) : std::string();
        const auto slash = path.find_last_of("\\/:");
        data.sounds.push_back(slash == std::string::npos ? path : path.substr(slash + 1));
    }
}

} // namespace

GameData parse_game_data(const std::vector<std::uint8_t> &bytes, DataFormat format)
{
    GameData data;
    Reader in(bytes, 0, bytes.size());
    for (;;) {
        if (in.remaining() < 4) invalid("missing ENDF");
        const auto tag = in.tag();
        if (tag == "ENDF") break;
        if (tag == "ZONE" && format == DataFormat::yoda) {
            read_yoda_zones(in, data);
            continue;
        }
        const auto size = in.dword();
        if (tag == "VERS") {
            if (size != 0x200) invalid("unsupported version");
            continue;
        }
        Reader body = in.sub(size);
        if (tag == "STUP") {
            if (size != startup_size * startup_size) invalid("unexpected startup screen size");
            const auto *pixels = body.take(size);
            data.startup.assign(pixels, pixels + size);
        } else if (tag == "TILE")
            read_tiles(body, data);
        else if (tag == "ZONE")
            read_indy_zones(body, data);
        else if (tag == "CHAR")
            read_characters(body, data, format);
        else if (tag == "TNAM")
            read_tile_names(body, data, format);
        else if (tag == "SNDS")
            read_sounds(body, data);
    }
    if (data.startup.empty() || data.tiles.empty() || data.zones.empty() || data.characters.empty())
        invalid("required chunks are missing");
    for (const auto &zone : data.zones)
        for (auto id : zone.cells)
            if (id >= static_cast<int>(data.tiles.size())) invalid("zone references missing tile");
    for (const auto &character : data.characters)
        for (auto id : character.frames)
            if (id >= static_cast<int>(data.tiles.size()))
                invalid("character references missing tile");
    return data;
}

GameData load_game_data(const std::filesystem::path &path, DataFormat format)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) throw std::runtime_error("Cannot open game data: " + path.u8string());
    const auto size = file.tellg();
    if (size < 0) throw std::runtime_error("Cannot read game data: " + path.u8string());
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    file.seekg(0);
    if (size > 0 && !file.read(reinterpret_cast<char *>(bytes.data()), size))
        throw std::runtime_error("Cannot read game data: " + path.u8string());
    return parse_game_data(bytes, format);
}

GameData load_picker_game_data(const std::filesystem::path &path, DataFormat format, int only_zone)
{
    auto open_binary = [&]() -> std::FILE * {
#ifdef _WIN32
        return _wfopen(path.c_str(), L"rb");
#else
        return std::fopen(path.u8string().c_str(), "rb");
#endif
    };
    std::unique_ptr<std::FILE, decltype(&std::fclose)> fp(open_binary(), &std::fclose);
    if (!fp) throw std::runtime_error("Cannot open game data: " + path.u8string());
    // Disable small stdio buffering so a single fread streams directly from the OS/Memory Stick.
    std::setvbuf(fp.get(), nullptr, _IONBF, 0);
    if (std::fseek(fp.get(), 0, SEEK_END) != 0)
        throw std::runtime_error("Cannot read game data: " + path.u8string());
    const long file_size = std::ftell(fp.get());
    if (file_size < 0 || std::fseek(fp.get(), 0, SEEK_SET) != 0)
        throw std::runtime_error("Cannot read game data: " + path.u8string());
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(file_size));
    if (file_size > 0 && std::fread(bytes.data(), 1, bytes.size(), fp.get()) != bytes.size())
        throw std::runtime_error("Cannot read game data: " + path.u8string());
    fp.reset();

    Reader in(bytes, 0, bytes.size());
    GameData data;
    bool got_zone = false;
    const std::uint8_t *tile_data = nullptr;
    std::size_t tile_count = 0;
    constexpr std::size_t tile_record = 4 + tile_size * tile_size;

    while (in.remaining() >= 4) {
        const auto tag = in.tag();
        if (tag == "ENDF") break;
        if (tag == "ZONE" && format == DataFormat::yoda) {
            const int count = in.sword();
            if (count < 0) invalid("negative zone count");
            data.zones.resize(static_cast<std::size_t>(count));
            for (int index = 0; index < count; ++index) {
                in.word(); // terrain
                const auto zone_size = in.dword();
                auto zone_in = in.sub(zone_size);
                if (index != only_zone) continue;
                zone_in.word(); // zone id
                Zone zone = read_zone_tiles(zone_in);
                zone_in.dword(); // zone type
                zone_in.word();
                zone_in.word();
                read_cells(zone_in, zone);
                data.zones[static_cast<std::size_t>(index)] = std::move(zone);
                got_zone = true;
            }
            continue;
        }
        const auto size = in.dword();
        if (tag == "VERS") {
            if (size != 0x200) invalid("unsupported version");
            continue;
        }
        auto body = in.sub(size);
        if (tag == "TILE") {
            if (body.remaining() % tile_record) invalid("partial tile record");
            tile_count = body.remaining() / tile_record;
            tile_data = body.take(body.remaining());
        } else if (tag == "ZONE") {
            const int count = body.sword();
            if (count < 0) invalid("negative zone count");
            data.zones.resize(static_cast<std::size_t>(count));
            for (int index = 0; index < count; ++index) {
                Zone zone = read_zone_tiles(body);
                body.dword(); // zone type
                if (index != only_zone) {
                    body.skip(static_cast<std::size_t>(zone.width) * zone.height * 3 * 2);
                    continue;
                }
                read_cells(body, zone);
                data.zones[static_cast<std::size_t>(index)] = std::move(zone);
                got_zone = true;
            }
        } else if (tag == "CHAR") {
            read_characters(body, data, format);
        }
    }
    if (!got_zone || !tile_data || tile_count == 0 || data.characters.empty())
        invalid("required chunks are missing");

    data.tiles.resize(tile_count);
    auto load_tile = [&](int id) {
        if (id >= static_cast<int>(tile_count))
            invalid("zone or character references missing tile");
        if (id < 0) return;
        const auto *p = tile_data + static_cast<std::size_t>(id) * tile_record;
        auto &tile = data.tiles[static_cast<std::size_t>(id)];
        tile.flags = static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
                     (static_cast<std::uint32_t>(p[2]) << 16) |
                     (static_cast<std::uint32_t>(p[3]) << 24);
        std::memcpy(tile.pixels.data(), p + 4, tile.pixels.size());
    };
    for (auto id : data.zones[static_cast<std::size_t>(only_zone)].cells)
        load_tile(id);
    for (const auto &character : data.characters)
        for (auto id : character.frames)
            load_tile(id);
    return data;
}

} // namespace oda::picker
