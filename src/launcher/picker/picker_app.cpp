// The game picker: a small microfx application dressed as the games' own window (menu bar,
// play area, inventory, locator, weapon and health widgets). Everything it draws or plays comes
// from the user's original files; the engines themselves are untouched.
#include "picker_app.h"

#include "artwork.h"

#include "game_data.h"
#include "installations.h"
#include "picker_resources.h"
#include "game_layout.h"
#ifdef __PSP__
#include "../../platform/psp_dev_server.h"
#include <pspiofilemgr.h>
#else
#include <sys/stat.h>
#endif

#include <afxwin.h>
#include <microfx.h>
#include <mfxpad.h>
#include <mfxplat.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include <mfxwave.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mmsystem.h>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

// The engines' own palettes, used to show their tiles in their original colors.
extern RGBQUAD gamePalette[256];
namespace oda::yoda
{
extern RGBQUAD gamePalette[256];
}

namespace oda::picker
{
namespace
{

// The active UI layout (desktop or console), shared with both games so the window never resizes
// when the picker hands it over.
#define client_width (layout::current().client_width)
#define client_height (layout::current().client_height)
#define play_rect (layout::current().play)
#define items_box (layout::current().inventory)
#define scroll_rect (layout::current().scrollbar)
#define weapon_rect (layout::current().yoda_weapon)
#define charge_rect (layout::current().yoda_charge)
#define status_rect (layout::current().yoda_status)
#define map_box (layout::current().yoda_locator)

constexpr int view_size = startup_size;
constexpr int seam_center = view_size / 2;
constexpr int seam_lean = 12;
constexpr int hero_row = 4;
constexpr int item_rows = ODA_UI_INVENTORY_ROWS;

// Scene windows: a 9x9 cell view into one zone of each game's data.
struct ZoneWindow {
    int zone, x, y;
};
constexpr ZoneWindow indy_window{29, 4, 1};  // Jock's hut, the airstrip and the biplane
constexpr ZoneWindow yoda_window{548, 6, 0}; // a Dagobah clearing with Yoda's hut

// Character frame slots shared by both engines (three banks of eight).
enum : int {
    face_up = 0,
    face_down = 1,
    face_left = 3,
    face_right = 6,
    item_icon = 7,
    bank_a = 8,
    bank_b = 16,
};

// Yoda resource ids (DRAWSTAT.CPP).
constexpr UINT icon_map_down_absent = 196;
constexpr UINT icon_map_left_absent = 198;
constexpr UINT icon_map_left_present = 199;
constexpr UINT icon_map_right_absent = 200;
constexpr UINT icon_map_right_present = 201;
constexpr UINT icon_map_up_absent = 202;
constexpr UINT cursor_move_west = 0x6A;
constexpr UINT cursor_move_east = 0x6B;
constexpr int yoda_charge_color = 145; // Yoda palette entry drawn for a weapon charge

constexpr UINT timer_id = 1;
constexpr UINT tick_ms = 40;
constexpr DWORD intro_fade_ms = 600;
constexpr DWORD handoff_fade_ms = 700;

enum Side { side_none = -1, side_indy = 0, side_yoda = 1 };

// Choice timeline (milliseconds after the click).
constexpr DWORD strike_a_ms = 0;
constexpr DWORD strike_b_ms = 140;
constexpr DWORD strike_end_ms = 480;
constexpr DWORD sweep_start_ms = 520;
constexpr DWORD sweep_end_ms = 1300;
constexpr DWORD fade_start_ms = 1650;
constexpr DWORD fade_out_ms = 800;
constexpr DWORD refusal_ms = 1600;
constexpr DWORD head_shake_ms = 720;

// Soundscape: a hero's flourish after the pointer rests on him, and life in both worlds.
constexpr DWORD flourish_delay_ms = 450;
constexpr DWORD first_ambient_ms = 2200;
constexpr DWORD ambient_min_gap_ms = 3800;
constexpr DWORD ambient_extra_gap_ms = 4600;
constexpr DWORD companion_act_ms = 1000;
constexpr int music_channel = 15; // highest WaveMix channel; LRU effects use free channels first
constexpr const char *indy_flourish_alias = "PickerFlourish";

RECT item_rect(int row)
{
    return {items_box.left, items_box.top + row * tile_size, items_box.right,
            items_box.top + (row + 1) * tile_size};
}

struct SideArt {
    const GameData *data = nullptr;
    const Character *hero = nullptr;
    const Character *weapon = nullptr;
    const Remap *remap = nullptr;
    Bitmap world;
    int column = 0;
    int face_center = 0;
    int face_away = 0;
    int piece_slot = 0; // weapon frame drawn in the cell between the heroes
    const char *title[2] = {};
    const char *refusal[2] = {}; // said when handed the other game's weapon
    const char *item = nullptr;
    std::filesystem::path strike_sound;
    std::filesystem::path ready_sound;
    std::filesystem::path refuse_sound;
    std::filesystem::path flourish; // Yoda's WAV; Indy's MIDI is opened relative to its folder
    std::filesystem::path rift_sound;
    // Someone else living in this world, who reacts when making a noise.
    const Character *companion = nullptr;
    int companion_column = 0;
    int companion_row = 0;
    struct Ambient {
        std::filesystem::path sound;
        int weight = 1;
        bool companion = false; // the companion acts while the sound plays
    };
    std::vector<Ambient> ambient;
};

struct Scene {
    GameData indy;
    GameData yoda;
    PaletteBuilder::Result palette;
    SideArt sides[2];
    Choice choice = Choice::quit;
    Language language = Language::english;
};

Scene *g_scene = nullptr;

void draw_hints(MFXDIB *frame, int yOffset)
{
    if (!console_ui() || !g_scene || MfxPadDialogContext()) return;
    const bool spanish = g_scene->language == Language::spanish;
    const MFXHINT hints[] = {{"+", spanish ? "Juego" : "Game", "Arrows"},
                             {"A", spanish ? "Jugar" : "Play", "Enter"},
                             {"Start", spanish ? "Men\xFA" : "Menu", "Esc"}};
#ifdef __PSP__
    const int top = play_rect.bottom + ODA_UI_PLAY_BEVEL + 2;
    const int height = 18;
#else
    const int top = play_rect.bottom + ODA_UI_PLAY_BEVEL + 3;
    const int height = 20;
#endif
    MfxDrawHintStrip(frame, yOffset, play_rect.left - ODA_UI_PLAY_BEVEL, top,
                     scroll_rect.right + ODA_UI_PANEL_BEVEL, top + height, hints, 3);
}

Palette palette_from(const RGBQUAD *colors)
{
    Palette result;
    for (int i = 0; i < 256; ++i)
        result[i] = {colors[i].rgbRed, colors[i].rgbGreen, colors[i].rgbBlue};
    return result;
}

const Character &find_character(const GameData &data, const char *name)
{
    for (const auto &character : data.characters)
        if (character.name == name) return character;
    throw std::runtime_error(std::string("Game picker character is missing: ") + name);
}

// Case-insensitive lookup inside a directory, caching directory listings to avoid repeated
// per-file filesystem scans (especially costly on flash storage like PSP Memory Stick).
class DirLookup
{
  public:
    struct Entry {
        std::filesystem::path path;
        bool has_stat = false;
        std::uint64_t size = 0;
        std::int64_t mtime = 0;
    };

    const Entry *resolve_entry(const std::filesystem::path &root, const char *relative)
    {
        auto current = root;
        const Entry *found = nullptr;
        for (const auto &component : std::filesystem::u8path(relative)) {
            const auto key = current.u8string();
            auto it = cache_.find(key);
            if (it == cache_.end()) {
                std::unordered_map<std::string, Entry> entries;
#ifdef __PSP__
                const SceUID dir = sceIoDopen(key.c_str());
                if (dir >= 0) {
                    SceIoDirent dent;
                    std::memset(&dent, 0, sizeof(dent));
                    while (sceIoDread(dir, &dent) > 0) {
                        std::string raw(dent.d_name);
                        if (raw == "." || raw == "..") {
                            std::memset(&dent, 0, sizeof(dent));
                            continue;
                        }
                        std::string lower = raw;
                        for (auto &ch : lower)
                            if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
                        Entry e;
                        e.path = current / std::filesystem::u8path(raw);
                        e.has_stat = true;
                        e.size = static_cast<std::uint64_t>(dent.d_stat.st_size);
                        const auto &t = dent.d_stat.sce_st_mtime;
                        e.mtime =
                            (((((static_cast<std::int64_t>(t.year) * 16 + t.month) * 32 + t.day) *
                                   32 +
                               t.hour) *
                                  64 +
                              t.minute) *
                                 64 +
                             t.second);
                        entries.emplace(std::move(lower), std::move(e));
                        std::memset(&dent, 0, sizeof(dent));
                    }
                    sceIoDclose(dir);
                }
#else
                std::error_code ec;
                for (const auto &entry : std::filesystem::directory_iterator(current, ec)) {
                    auto name = entry.path().filename().u8string();
                    for (auto &ch : name)
                        if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
                    Entry e;
                    e.path = entry.path();
                    entries.emplace(std::move(name), std::move(e));
                }
#endif
                it = cache_.emplace(key, std::move(entries)).first;
            }
            auto wanted = component.u8string();
            for (auto &ch : wanted)
                if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
            auto match = it->second.find(wanted);
            if (match == it->second.end()) return nullptr;
            found = &match->second;
            current = found->path;
        }
        return found;
    }

    std::filesystem::path resolve(const std::filesystem::path &root, const char *relative)
    {
        const Entry *e = resolve_entry(root, relative);
        return e ? e->path : std::filesystem::path{};
    }

  private:
    std::unordered_map<std::string, std::unordered_map<std::string, Entry>> cache_;
};

struct FileStamp {
    bool valid = false;
    std::uint64_t size = 0;
    std::int64_t mtime = 0;
};

FileStamp stamp_entry(const DirLookup::Entry *entry, const std::filesystem::path &fallback)
{
    if (entry && entry->has_stat) return {true, entry->size, entry->mtime};
#ifndef __PSP__
    const auto &p = entry ? entry->path : fallback;
    if (p.empty()) return {};
#ifdef _WIN32
    struct _stat64 st;
    if (_wstat64(p.c_str(), &st) == 0)
        return {true, static_cast<std::uint64_t>(st.st_size),
                static_cast<std::int64_t>(st.st_mtime)};
#else
    struct stat st;
    if (::stat(p.u8string().c_str(), &st) == 0)
        return {true, static_cast<std::uint64_t>(st.st_size),
                static_cast<std::int64_t>(st.st_mtime)};
#endif
#else
    (void)fallback;
#endif
    return {};
}

constexpr char scene_cache_magic[8] = {'O', 'D', 'A', 'P', 'I', 'C', 'K', '1'};

std::FILE *open_cache_file(const std::filesystem::path &path, const char *mode)
{
#ifdef _WIN32
    return _wfopen(path.c_str(), mode[0] == 'r' ? L"rb" : L"wb");
#else
    return std::fopen(path.u8string().c_str(), mode);
#endif
}

bool try_load_scene_cache(const std::filesystem::path &cache_path, const FileStamp &indy_stamp,
                          const FileStamp &yoda_stamp, const Palette &statics, Scene &scene)
{
    if (cache_path.empty() || !indy_stamp.valid || !yoda_stamp.valid) return false;
    std::unique_ptr<std::FILE, decltype(&std::fclose)> fp(open_cache_file(cache_path, "rb"),
                                                          &std::fclose);
    if (!fp) return false;
    std::setvbuf(fp.get(), nullptr, _IONBF, 0);
    if (std::fseek(fp.get(), 0, SEEK_END) != 0) return false;
    const long fsize = std::ftell(fp.get());
    if (fsize <= 0 || fsize > 4 * 1024 * 1024 || std::fseek(fp.get(), 0, SEEK_SET) != 0)
        return false;
    std::vector<std::uint8_t> buf(static_cast<std::size_t>(fsize));
    if (std::fread(buf.data(), 1, buf.size(), fp.get()) != buf.size()) return false;

    std::size_t pos = 0;
    auto read_raw = [&](void *dst, std::size_t n) -> bool {
        if (pos + n > buf.size()) return false;
        std::memcpy(dst, buf.data() + pos, n);
        pos += n;
        return true;
    };
    char magic[8];
    std::uint64_t isz = 0, ysz = 0;
    std::int64_t imt = 0, ymt = 0;
    Palette cached_statics;
    if (!read_raw(magic, 8) || std::memcmp(magic, scene_cache_magic, 8) != 0) return false;
    if (!read_raw(&isz, sizeof(isz)) || !read_raw(&imt, sizeof(imt)) ||
        !read_raw(&ysz, sizeof(ysz)) || !read_raw(&ymt, sizeof(ymt)))
        return false;
    if (isz != indy_stamp.size || imt != indy_stamp.mtime || ysz != yoda_stamp.size ||
        ymt != yoda_stamp.mtime)
        return false;
    if (!read_raw(cached_statics.data(), sizeof(cached_statics)) || cached_statics != statics)
        return false;

    scene.palette.remap.resize(2);
    std::int32_t distinct = 0;
    if (!read_raw(scene.palette.colors.data(), sizeof(scene.palette.colors)) ||
        !read_raw(scene.palette.remap[0].data(), sizeof(Remap)) ||
        !read_raw(scene.palette.remap[1].data(), sizeof(Remap)) ||
        !read_raw(&distinct, sizeof(distinct)))
        return false;
    scene.palette.distinct_colors = distinct;

    GameData *datas[2] = {&scene.indy, &scene.yoda};
    for (int s = 0; s < 2; ++s) {
        std::int32_t w = 0, h = 0;
        if (!read_raw(&w, sizeof(w)) || !read_raw(&h, sizeof(h)) || w <= 0 || h <= 0 || w > 1024 ||
            h > 1024)
            return false;
        scene.sides[s].world = Bitmap(w, h);
        if (!read_raw(scene.sides[s].world.pixels.data(), scene.sides[s].world.pixels.size()))
            return false;
        datas[s]->characters.resize(3);
        for (int c = 0; c < 3; ++c) {
            if (!read_raw(datas[s]->characters[static_cast<std::size_t>(c)].frames.data(),
                          sizeof(Character::frames)))
                return false;
        }
        std::uint32_t num_tiles = 0;
        if (!read_raw(&num_tiles, sizeof(num_tiles)) || num_tiles > 512) return false;
        datas[s]->tiles.resize(num_tiles);
        for (std::uint32_t t = 0; t < num_tiles; ++t) {
            auto &tile = datas[s]->tiles[t];
            if (!read_raw(&tile.flags, sizeof(tile.flags)) ||
                !read_raw(tile.pixels.data(), tile.pixels.size()))
                return false;
        }
        for (const auto &ch : datas[s]->characters)
            for (auto id : ch.frames)
                if (id >= static_cast<int>(num_tiles)) return false;
    }
    return pos == buf.size();
}

void save_scene_cache(const std::filesystem::path &cache_path, const FileStamp &indy_stamp,
                      const FileStamp &yoda_stamp, const Palette &statics, const Scene &scene)
{
    if (cache_path.empty() || !indy_stamp.valid || !yoda_stamp.valid) return;
    std::error_code ec;
    std::filesystem::create_directories(cache_path.parent_path(), ec);
    std::vector<std::uint8_t> out;
    out.reserve(280 * 1024);
    auto append = [&](const void *src, std::size_t n) {
        const auto *p = static_cast<const std::uint8_t *>(src);
        out.insert(out.end(), p, p + n);
    };
    append(scene_cache_magic, 8);
    append(&indy_stamp.size, sizeof(indy_stamp.size));
    append(&indy_stamp.mtime, sizeof(indy_stamp.mtime));
    append(&yoda_stamp.size, sizeof(yoda_stamp.size));
    append(&yoda_stamp.mtime, sizeof(yoda_stamp.mtime));
    append(statics.data(), sizeof(statics));
    append(scene.palette.colors.data(), sizeof(scene.palette.colors));
    append(scene.palette.remap[0].data(), sizeof(Remap));
    append(scene.palette.remap[1].data(), sizeof(Remap));
    const std::int32_t distinct = scene.palette.distinct_colors;
    append(&distinct, sizeof(distinct));

    for (int s = 0; s < 2; ++s) {
        const auto &art = scene.sides[s];
        const std::int32_t w = art.world.width;
        const std::int32_t h = art.world.height;
        append(&w, sizeof(w));
        append(&h, sizeof(h));
        append(art.world.pixels.data(), art.world.pixels.size());

        // Pack only the tiles referenced by this side's 3 characters.
        std::unordered_map<int, std::int16_t> remap_id;
        std::vector<int> packed_ids;
        const Character *chars[3] = {art.hero, art.weapon, art.companion};
        for (const Character *ch : chars) {
            std::array<std::int16_t, 24> remapped{};
            for (std::size_t f = 0; f < ch->frames.size(); ++f) {
                const int old_id = ch->frames[f];
                if (old_id < 0) {
                    remapped[f] = -1;
                } else {
                    auto [it, inserted] =
                        remap_id.emplace(old_id, static_cast<std::int16_t>(packed_ids.size()));
                    if (inserted) packed_ids.push_back(old_id);
                    remapped[f] = it->second;
                }
            }
            append(remapped.data(), sizeof(remapped));
        }
        const auto num_tiles = static_cast<std::uint32_t>(packed_ids.size());
        append(&num_tiles, sizeof(num_tiles));
        for (int old_id : packed_ids) {
            const auto &tile = art.data->tiles[static_cast<std::size_t>(old_id)];
            append(&tile.flags, sizeof(tile.flags));
            append(tile.pixels.data(), tile.pixels.size());
        }
    }

    std::unique_ptr<std::FILE, decltype(&std::fclose)> fp(open_cache_file(cache_path, "wb"),
                                                          &std::fclose);
    if (!fp) return;
    std::setvbuf(fp.get(), nullptr, _IONBF, 0);
    std::fwrite(out.data(), 1, out.size(), fp.get());
}

void require_frames(const Character &character, std::initializer_list<int> slots)
{
    for (int slot : slots)
        if (character.frames[static_cast<std::size_t>(slot)] < 0)
            throw std::runtime_error("Game picker character frame is missing: " + character.name);
}

std::unique_ptr<Scene> load_scene(const PickerSetup &setup)
{
#ifdef __PSP__
    oda::psp_dev::log("[picker] load_scene begin\n");
#endif
    auto scene = std::make_unique<Scene>();
    if (setup.indy_language == Language::spanish && setup.yoda_language == Language::spanish)
        scene->language = Language::spanish;
    DirLookup lookup;
    const auto *indy_data_entry = lookup.resolve_entry(setup.indy_directory, "DESKTOP.DAW");
    const auto *yoda_data_entry = lookup.resolve_entry(setup.yoda_directory, "YODESK.DTA");
    const auto indy_data_path = indy_data_entry
                                    ? indy_data_entry->path
                                    : oda::resolve_file(setup.indy_directory, "DESKTOP.DAW");
    const auto yoda_data_path = yoda_data_entry
                                    ? yoda_data_entry->path
                                    : oda::resolve_file(setup.yoda_directory, "YODESK.DTA");

    PALETTEENTRY system[256];
    ::GetSystemPaletteEntries(0, 0, 256, system);
    Palette statics;
    for (int i = 0; i < 256; ++i)
        statics[i] = {system[i].peRed, system[i].peGreen, system[i].peBlue};

    const auto indy_stamp = stamp_entry(indy_data_entry, indy_data_path);
    const auto yoda_stamp = stamp_entry(yoda_data_entry, yoda_data_path);
    const std::filesystem::path cache_path = setup.state_directory.empty()
                                                 ? std::filesystem::path{}
                                                 : setup.state_directory / "picker-scene.bin";

    auto configure_sides = [&](bool from_cache) {
        auto &indy = scene->sides[side_indy];
        indy.data = &scene->indy;
        indy.hero = &scene->indy.characters[0];
        indy.weapon =
            from_cache ? &scene->indy.characters[1] : &find_character(scene->indy, "WhipWeapon");
        indy.companion =
            from_cache ? &scene->indy.characters[2] : &find_character(scene->indy, "Jaguar");
        indy.column = 3;
        indy.face_center = face_right;
        indy.face_away = face_left;
        indy.piece_slot = 7;
        indy.title[0] = "Indiana Jones and his";
        indy.title[1] = "Desktop Adventures";
        indy.item = "Indiana Jones";
        indy.refusal[0] = "Thanks, but I'll stick";
        indy.refusal[1] = "with my whip.";
        indy.strike_sound = lookup.resolve(setup.indy_directory, "WHIP.WAV");
        indy.refuse_sound = lookup.resolve(setup.indy_directory, "NOGO.WAV");
        indy.companion_column = 0;
        indy.companion_row = 5;
        indy.ambient = {{lookup.resolve(setup.indy_directory, "ROAR.WAV"), 4, true}};
        if (setup.indy_language == Language::spanish) {
            indy.title[0] = "Indiana Jones y sus";
            indy.title[1] = "Aventuras de Despacho";
            indy.refusal[0] = "Gracias, pero prefiero";
            indy.refusal[1] = "mi l\xE1tigo.";
        }

        auto &yoda = scene->sides[side_yoda];
        yoda.data = &scene->yoda;
        yoda.hero = &scene->yoda.characters[0];
        yoda.weapon =
            from_cache ? &scene->yoda.characters[1] : &find_character(scene->yoda, "Light Saber");
        yoda.companion =
            from_cache ? &scene->yoda.characters[2] : &find_character(scene->yoda, "R2Unit");
        yoda.column = 5;
        yoda.face_center = face_left;
        yoda.face_away = face_right;
        yoda.piece_slot = 5;
        yoda.title[0] = "Star Wars:";
        yoda.title[1] = "Yoda Stories";
        yoda.item = "Yoda Stories";
        yoda.refusal[0] = "I'd rather keep";
        yoda.refusal[1] = "my lightsaber.";
        yoda.strike_sound = lookup.resolve(setup.yoda_directory, "sfx/saberswg.wav");
        yoda.refuse_sound = lookup.resolve(setup.yoda_directory, "sfx/nogo.wav");
        yoda.ready_sound = lookup.resolve(setup.yoda_directory, "sfx/saberout.wav");
        yoda.flourish = lookup.resolve(setup.yoda_directory, "sfx/flourish.wav");
        yoda.rift_sound = lookup.resolve(setup.yoda_directory, "sfx/force.wav");
        yoda.companion_column = 7;
        yoda.companion_row = 5;
        yoda.ambient = {{lookup.resolve(setup.yoda_directory, "sfx/r2d2-1.wav"), 2, true},
                        {lookup.resolve(setup.yoda_directory, "sfx/r2d2-2.wav"), 2, true}};
        if (setup.yoda_language == Language::spanish) {
            yoda.refusal[0] = "Prefiero quedarme";
            yoda.refusal[1] = "con mi espada de luz.";
        }
    };

    if (try_load_scene_cache(cache_path, indy_stamp, yoda_stamp, statics, *scene)) {
        configure_sides(true);
        scene->sides[side_indy].remap = &scene->palette.remap[0];
        scene->sides[side_yoda].remap = &scene->palette.remap[1];
#ifdef __PSP__
        oda::psp_dev::log("[picker] load_scene done (cached)\n");
#endif
        return scene;
    }

    scene->indy = load_picker_game_data(indy_data_path, DataFormat::indy, indy_window.zone);
#ifdef __PSP__
    oda::psp_dev::log("[picker] indy data loaded\n");
#endif
    scene->yoda = load_picker_game_data(yoda_data_path, DataFormat::yoda, yoda_window.zone);
#ifdef __PSP__
    oda::psp_dev::log("[picker] yoda data loaded\n");
#endif

    configure_sides(false);

    for (const auto &side : scene->sides) {
        require_frames(*side.hero,
                       {face_up, face_down, face_left, face_right, bank_a + face_down,
                        bank_b + face_down, bank_a + side.face_away, bank_b + side.face_away});
        require_frames(*side.weapon,
                       {item_icon, bank_a + side.face_center, bank_b + side.face_center,
                        bank_a + side.piece_slot, bank_b + side.piece_slot});
        require_frames(*side.companion, {face_down, face_left, face_right});
    }

    PaletteBuilder builder(statics);
    const int sources[2] = {builder.add_source(palette_from(::gamePalette)),
                            builder.add_source(palette_from(oda::yoda::gamePalette))};
    const ZoneWindow windows[2] = {indy_window, yoda_window};
    for (int side = 0; side < 2; ++side) {
        const auto &art = scene->sides[side];
        count_zone(builder, sources[side], *art.data, windows[side].zone, windows[side].x,
                   windows[side].y, 9, 9);
        for (const auto *character : {art.hero, art.weapon, art.companion})
            for (auto id : character->frames)
                if (id >= 0)
                    builder.count_tile(sources[side],
                                       art.data->tiles[static_cast<std::size_t>(id)]);
    }
    builder.count(sources[side_yoda], yoda_charge_color, 64);
#ifdef __PSP__
    oda::psp_dev::log("[picker] palette count done, building...\n");
#endif
    scene->palette = builder.build();
#ifdef __PSP__
    oda::psp_dev::log("[picker] palette built\n");
#endif

    for (int side = 0; side < 2; ++side) {
        auto &art = scene->sides[side];
        art.remap = &scene->palette.remap[static_cast<std::size_t>(sources[side])];
        art.world = render_zone(*art.data, windows[side].zone, windows[side].x, windows[side].y, 9,
                                9, *art.remap);
    }
    save_scene_cache(cache_path, indy_stamp, yoda_stamp, statics, *scene);
#ifdef __PSP__
    oda::psp_dev::log("[picker] load_scene done (palette+world)\n");
#endif
    return scene;
}

// ── drawing helpers ─────────────────────────────────────────────────────────────────────────

void draw_bevel(HDC dc, RECT bounds, bool raised, int thickness)
{
    // CDeskcppDoc::drawBevel: style 1 lights the top-left edge, style 0 sinks it.
    HPEN shadow = ::CreatePen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
    HPEN light = ::CreatePen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNHIGHLIGHT));
    HPEN top_left = raised ? light : shadow;
    HPEN bottom_right = raised ? shadow : light;
    HGDIOBJ previous = ::SelectObject(dc, top_left);
    for (int i = 0; i < thickness; ++i) {
        ::MoveToEx(dc, bounds.left, bounds.top + i, nullptr);
        ::LineTo(dc, bounds.right - i, bounds.top + i);
        ::MoveToEx(dc, bounds.left + i, bounds.top, nullptr);
        ::LineTo(dc, bounds.left + i, bounds.bottom - 1 - i);
    }
    ::SelectObject(dc, bottom_right);
    for (int i = 0; i < thickness; ++i) {
        ::MoveToEx(dc, bounds.left + i, bounds.bottom - 1 - i, nullptr);
        ::LineTo(dc, bounds.right, bounds.bottom - 1 - i);
        ::MoveToEx(dc, bounds.right - 1 - i, bounds.bottom - 1, nullptr);
        ::LineTo(dc, bounds.right - 1 - i, bounds.top + i);
    }
    ::SelectObject(dc, previous);
    ::DeleteObject(shadow);
    ::DeleteObject(light);
}

RECT inflate(RECT rect, int amount)
{
    return {rect.left - amount, rect.top - amount, rect.right + amount, rect.bottom + amount};
}

bool inside(const RECT &rect, CPoint point)
{
    return point.x >= rect.left && point.x < rect.right && point.y >= rect.top &&
           point.y < rect.bottom;
}

void fill(HDC dc, const RECT &rect, COLORREF color)
{
    HBRUSH brush = ::CreateSolidBrush(color);
    ::FillRect(dc, &rect, brush);
    ::DeleteObject(brush);
}

// An 8bpp DIB section in the shared palette, used to blit composed pixels to the screen.
class Surface
{
  public:
    Surface(int width, int height, const Palette &palette) : width_(width), height_(height)
    {
        struct {
            BITMAPINFOHEADER header;
            RGBQUAD colors[256];
        } info{};
        info.header.biSize = sizeof(BITMAPINFOHEADER);
        info.header.biWidth = width;
        info.header.biHeight = -height;
        info.header.biPlanes = 1;
        info.header.biBitCount = 8;
        info.header.biClrUsed = 256;
        for (int i = 0; i < 256; ++i)
            info.colors[i] = {palette[i].b, palette[i].g, palette[i].r, 0};
        dc_ = ::CreateCompatibleDC(nullptr);
        void *bits = nullptr;
        dib_ = ::CreateDIBSection(dc_, reinterpret_cast<BITMAPINFO *>(&info), DIB_RGB_COLORS, &bits,
                                  nullptr, 0);
        if (!dc_ || !dib_) throw std::runtime_error("Cannot create game picker surface");
        ::SelectObject(dc_, dib_);
        MFXDIB view{};
        MfxGetDCDib(dc_, &view);
        bits_ = view.pBits;
        pitch_ = MfxDIBPitch(&view);
    }
    ~Surface()
    {
        if (dc_) ::DeleteDC(dc_);
        if (dib_) ::DeleteObject(dib_);
    }
    Surface(const Surface &) = delete;
    Surface &operator=(const Surface &) = delete;

    void upload(const Bitmap &bitmap)
    {
        for (int y = 0; y < std::min(height_, bitmap.height); ++y)
            std::memcpy(bits_ + static_cast<std::size_t>(y) * pitch_,
                        bitmap.pixels.data() + static_cast<std::size_t>(y) * bitmap.width,
                        static_cast<std::size_t>(std::min(width_, bitmap.width)));
    }
    void blit(HDC target, int x, int y, int width, int height, int source_x = 0,
              int source_y = 0) const
    {
        ::BitBlt(target, x, y, width, height, dc_, source_x, source_y, SRCCOPY);
    }
    HDC dc() const { return dc_; }

  private:
    int width_, height_;
    HDC dc_ = nullptr;
    HBITMAP dib_ = nullptr;
    unsigned char *bits_ = nullptr;
    int pitch_ = 0;
};

struct Pose {
    int hero_tile = -1;
    int piece_tile = -1;
};

double ease(double t)
{
    t = std::clamp(t, 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

// ── MFC classes ──────────────────────────────────────────────────────────────────────────────

class PickerDoc : public CDocument
{
    DECLARE_DYNCREATE(PickerDoc)
};
IMPLEMENT_DYNCREATE(PickerDoc, CDocument)

class PickerFrame : public CFrameWnd
{
    DECLARE_DYNCREATE(PickerFrame)

  protected:
    BOOL PreCreateWindow(CREATESTRUCT &cs) override
    {
        BOOL result = CFrameWnd::PreCreateWindow(cs);
        cs.cx = client_width;
        cs.cy = client_height;
        cs.style = WS_VISIBLE | WS_SYSMENU | WS_MINIMIZEBOX;
        return result;
    }
    // CFrameWnd's own map has no WM_CREATE entry; frames route it to create their view.
    DECLARE_MESSAGE_MAP()
};
IMPLEMENT_DYNCREATE(PickerFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(PickerFrame, CFrameWnd)
    ON_WM_CREATE()
END_MESSAGE_MAP()

class PickerView : public CView
{
    DECLARE_DYNCREATE(PickerView)

  public:
    PickerView() = default;
    ~PickerView() override;
    void OnDraw(CDC *dc) override;
    void OnInitialUpdate() override;
    void refresh_layout()
    {
        chrome_drawn_ = false;
        if (scroll_.m_hWnd) {
            const RECT &rc = scroll_rect;
            ::MoveWindow(scroll_.m_hWnd, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
                         FALSE);
        }
    }

  protected:
    afx_msg void OnTimer(UINT id);
    afx_msg void OnLButtonDown(UINT flags, CPoint point);
    afx_msg void OnLButtonUp(UINT flags, CPoint point);
    afx_msg void OnMouseMove(UINT flags, CPoint point);
    afx_msg void OnKeyDown(UINT key, UINT repeat, UINT flags);
    afx_msg BOOL OnSetCursor(CWnd *window, UINT hit, UINT message);
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    afx_msg void OnPlayIndy() { choose(side_indy); }
    afx_msg void OnPlayYoda() { choose(side_yoda); }
    afx_msg void OnExit() { quit(); }
    afx_msg void OnGameFolders();
    afx_msg void OnAbout();
    DECLARE_MESSAGE_MAP()

  private:
    DWORD now() const { return ::GetTickCount() - start_; }
    DWORD since_choice() const { return ::GetTickCount() - chosen_at_; }
    int hit(CPoint point, bool clicking = false) const;
    void choose(int side);
    void drop(int item, CPoint point);
    void quit();
    void play(LPMIXWAVE wave);
    LPMIXWAVE open_wave(const std::filesystem::path &path);
    void load_next_deferred_wave();
    void ensure_waves_loaded();
    void update_sound();
    void play_flourish(int side);
    void stop_flourish();
    void play_ambient();
    Pose pose(int side) const;
    void compose(Bitmap &frame) const;
    void draw(HDC dc, bool full = true);
    void draw_view(HDC dc, bool redraw_label = true);
    void draw_label(HDC dc);
    void draw_items(HDC dc);
    void draw_status(HDC dc);
    void draw_icon(HDC dc, int side, int x, int y);

    std::unique_ptr<Surface> view_surface_;
    std::unique_ptr<Surface> icon_surface_;
    Bitmap view_frame_{view_size, view_size};
    Bitmap icon_frame_{tile_size, tile_size, 7};
    bool chrome_drawn_ = false;
    int drawn_hover_ = side_none;
    int drawn_chosen_ = side_none;
    int drawn_drag_item_ = side_none;
    bool drawn_drag_moved_ = false;
    int drawn_label_hover_ = -99;
    int drawn_label_chosen_ = -99;
    int drawn_label_refusing_ = -99;
    CPalette palette_;
    CScrollBar scroll_;
    HFONT item_font_ = nullptr;
    HFONT label_font_ = nullptr;
    HCURSOR west_cursor_ = nullptr;
    HCURSOR east_cursor_ = nullptr;
    HCURSOR arrow_cursor_ = nullptr;
    HANDLE mixer_ = nullptr;
    std::vector<LPMIXWAVE> waves_;
    LPMIXWAVE strike_[2] = {};
    LPMIXWAVE ready_[2] = {};
    LPMIXWAVE refuse_[2] = {};
    LPMIXWAVE flourish_wave_ = nullptr;
    LPMIXWAVE rift_wave_ = nullptr;
    int deferred_wave_step_ = 0;
    bool indy_flourish_tried_ = false;
    bool indy_flourish_open_ = false;
    struct AmbientWave {
        LPMIXWAVE wave;
        int weight;
        bool companion;
    };
    std::vector<AmbientWave> ambient_[2];
    std::minstd_rand random_{::GetTickCount()};
    int sound_hover_ = side_none; // hover state the soundscape last saw
    DWORD hover_since_ = 0;
    bool flourish_pending_ = false;
    int flourish_side_ = side_none;
    DWORD flourish_until_ = 0;
    DWORD next_ambient_ = first_ambient_ms;
    int acting_companion_ = side_none;
    DWORD companion_since_ = 0;
    DWORD start_ = 0;
    DWORD chosen_at_ = 0;
    int hover_ = side_none;
    int chosen_ = side_none;
    double seam_ = seam_center;
    double sweep_from_ = seam_center;
    bool fading_ = false;
    bool finished_ = false;
    // Inventory drag (CDeskcppView's drag-to-use): the item follows the pointer over the view.
    int drag_item_ = side_none;
    bool drag_moved_ = false;
    CPoint pointer_;
    // A hero handed the other game's weapon refuses it for a moment.
    int refusing_ = side_none;
    DWORD refused_at_ = 0;
};
IMPLEMENT_DYNCREATE(PickerView, CView)

BEGIN_MESSAGE_MAP(PickerView, CView)
    ON_WM_TIMER()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_WM_KEYDOWN()
    ON_WM_SETCURSOR()
    ON_WM_ERASEBKGND()
    ON_COMMAND(command_play_indy, OnPlayIndy)
    ON_COMMAND(command_play_yoda, OnPlayYoda)
    ON_COMMAND(command_exit, OnExit)
    ON_COMMAND(MFX_ID_GAME_FOLDERS, OnGameFolders)
    ON_COMMAND(command_about, OnAbout)
END_MESSAGE_MAP()

PickerView::~PickerView()
{
    if (indy_flourish_open_) {
        std::string command = std::string("close ") + indy_flourish_alias;
        mciSendStringA(command.c_str(), nullptr, 0, nullptr);
    }
    if (mixer_) {
        WaveMixCloseChannel(mixer_, 8, WMIX_ALL);
        for (auto wave : waves_)
            WaveMixFreeWave(mixer_, wave);
        WaveMixCloseSession(mixer_);
    }
    if (item_font_) ::DeleteObject(item_font_);
    if (label_font_) ::DeleteObject(label_font_);
}

LPMIXWAVE PickerView::open_wave(const std::filesystem::path &path)
{
    if (!mixer_ || path.empty()) return nullptr;
    auto wave = WaveMixOpenWave(mixer_, path.u8string().c_str(), nullptr, WMIX_FILE);
    if (wave) waves_.push_back(wave);
    return wave;
}

void PickerView::play(LPMIXWAVE wave)
{
    if (!mixer_ || !wave) return;
    MIXPLAYPARAMS params{};
    params.wSize = sizeof params;
    params.hMixSession = mixer_;
    params.iChannel = 0;
    params.lpMixWave = wave;
    params.dwFlags = WMIX_USELRUCHANNEL;
    WaveMixPlay(&params);
}

void PickerView::load_next_deferred_wave()
{
    if (!mixer_ || deferred_wave_step_ < 0) return;
    switch (deferred_wave_step_++) {
    case 0: strike_[0] = open_wave(g_scene->sides[0].strike_sound); break;
    case 1: strike_[1] = open_wave(g_scene->sides[1].strike_sound); break;
    case 2: ready_[0] = open_wave(g_scene->sides[0].ready_sound); break;
    case 3: ready_[1] = open_wave(g_scene->sides[1].ready_sound); break;
    case 4: refuse_[0] = open_wave(g_scene->sides[0].refuse_sound); break;
    case 5: refuse_[1] = open_wave(g_scene->sides[1].refuse_sound); break;
    case 6: flourish_wave_ = open_wave(g_scene->sides[side_yoda].flourish); break;
    case 7:
        for (int side = 0; side < 2; ++side)
            for (const auto &ambient : g_scene->sides[side].ambient)
                if (auto wave = open_wave(ambient.sound))
                    ambient_[side].push_back({wave, ambient.weight, ambient.companion});
        deferred_wave_step_ = -1;
        break;
    default: deferred_wave_step_ = -1; break;
    }
}

void PickerView::ensure_waves_loaded()
{
    while (mixer_ && deferred_wave_step_ >= 0)
        load_next_deferred_wave();
}

void PickerView::OnInitialUpdate()
{
    CView::OnInitialUpdate();
    const auto &palette = g_scene->palette.colors;
    std::vector<unsigned char> storage(sizeof(LOGPALETTE) + 255 * sizeof(PALETTEENTRY));
    auto *logical = reinterpret_cast<LOGPALETTE *>(storage.data());
    logical->palVersion = 0x300;
    logical->palNumEntries = 256;
    for (int i = 0; i < 256; ++i)
        logical->palPalEntry[i] = {palette[i].r, palette[i].g, palette[i].b, 0};
    palette_.CreatePalette(logical);
    view_surface_ = std::make_unique<Surface>(view_size, view_size, palette);
    icon_surface_ = std::make_unique<Surface>(tile_size, tile_size, palette);

    item_font_ = ::CreateFontA(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, ANSI_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                               DEFAULT_PITCH, "MS Sans Serif");
    label_font_ = ::CreateFontA(-11, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
    west_cursor_ = AfxGetApp()->LoadCursor(cursor_move_west);
    east_cursor_ = AfxGetApp()->LoadCursor(cursor_move_east);
    arrow_cursor_ = AfxGetApp()->LoadStandardCursor(IDC_ARROW);

    scroll_.Create(WS_CHILD | WS_VISIBLE | SBS_VERT, scroll_rect, this, 1);
    ::SetScrollRange(scroll_.m_hWnd, SB_CTL, 0, 0, FALSE);
#ifdef __PSP__
    oda::psp_dev::log("[picker] OnInitialUpdate before WaveMixInit\n");
#endif

    mixer_ = WaveMixInit();
#ifdef __PSP__
    oda::psp_dev::log("[picker] WaveMixInit done\n");
#endif
    if (mixer_) {
        rift_wave_ = open_wave(g_scene->sides[side_yoda].rift_sound);
        if (WaveMixOpenChannel(mixer_, 8, WMIX_OPENALL) != 0 ||
            WaveMixActivate(mixer_, TRUE) != 0) {
            for (auto wave : waves_)
                WaveMixFreeWave(mixer_, wave);
            waves_.clear();
            WaveMixCloseSession(mixer_);
            mixer_ = nullptr;
        }
    }
#ifdef __PSP__
    oda::psp_dev::log("[picker] OnInitialUpdate done (mixer+rift)\n");
#endif
    start_ = ::GetTickCount();
    play(rift_wave_);
    MfxBeginPresentFade(0, 100, intro_fade_ms);
    SetTimer(timer_id, tick_ms, nullptr);
}

int PickerView::hit(CPoint point, bool clicking) const
{
    if (inside(play_rect, point))
        return layout::play_to_logical_x(play_rect, point.x) < seam_ ? side_indy : side_yoda;
    for (int row = 0; row < 2; ++row)
        if (inside(item_rect(row), point)) return row;
    if (!clicking) return side_none;
    const RECT left{map_box.left + ODA_UI_LOCATOR_WEST_X, map_box.top + ODA_UI_LOCATOR_MIDDLE_Y,
                    map_box.left + 13, map_box.top + 30};
    const RECT right{map_box.left + ODA_UI_LOCATOR_EAST_X, map_box.top + ODA_UI_LOCATOR_MIDDLE_Y,
                     map_box.left + 42, map_box.top + 30};
    if (inside(left, point)) return side_indy;
    if (inside(right, point)) return side_yoda;
    return side_none;
}

void PickerView::choose(int side)
{
    if (chosen_ != side_none || side == side_none) return;
    ensure_waves_loaded();
    chosen_ = side;
    hover_ = side;
    chosen_at_ = ::GetTickCount();
    sweep_from_ = seam_;
    stop_flourish();
    play(ready_[side]);
    play(strike_[side]);
}

void PickerView::quit()
{
    g_scene->choice = Choice::quit;
    KillTimer(timer_id);
    ::PostQuitMessage(0);
}

void PickerView::OnGameFolders()
{
    if (!MfxShowGameFolders()) return;
    g_scene->choice = Choice::folders_changed;
    KillTimer(timer_id);
    MfxHandOffWindow(0);
    ::PostQuitMessage(0);
}

void PickerView::OnAbout()
{
    if (g_scene->language == Language::spanish) {
        AfxMessageBox("Open Desktop Adventures\n\n"
                      "Elige un juego pulsando sobre su personaje o su objeto, con las flechas "
                      "del localizador, o con las teclas Izquierda/Derecha e Intro.\n\n"
                      "Los recursos proceden de tus copias de los juegos originales.",
                      MB_OK | MB_ICONINFORMATION);
        return;
    }
    AfxMessageBox("Open Desktop Adventures\n\n"
                  "Pick a hero to start their adventure: click a hero or an inventory item, "
                  "use the locator arrows, or press Left/Right and Enter.\n\n"
                  "Everything you see comes from your own copies of the original games.",
                  MB_OK | MB_ICONINFORMATION);
}

void PickerView::OnTimer(UINT id)
{
    if (id != timer_id || finished_) return;
    double target = seam_center;
    if (chosen_ == side_none) {
        if (deferred_wave_step_ >= 0 && now() >= intro_fade_ms) load_next_deferred_wave();
        if (hover_ == side_indy) target += seam_lean;
        if (hover_ == side_yoda) target -= seam_lean;
        seam_ += (target - seam_) * 0.3;
        update_sound();
    } else {
        const double t = double(since_choice() - sweep_start_ms) / (sweep_end_ms - sweep_start_ms);
        const double edge = chosen_ == side_indy ? view_size : 0;
        if (since_choice() >= sweep_start_ms) seam_ = sweep_from_ + (edge - sweep_from_) * ease(t);
        if (!fading_ && since_choice() >= fade_start_ms) {
            fading_ = true;
            MfxBeginPresentFade(100, 0, fade_out_ms);
        }
        if (fading_ && MfxPresentFadeDone()) {
            finished_ = true;
            KillTimer(timer_id);
            g_scene->choice = chosen_ == side_indy ? Choice::indy : Choice::yoda;
            MfxHandOffWindow(handoff_fade_ms);
            ::PostQuitMessage(0);
            return;
        }
    }
    HDC dc = ::GetDC(m_hWnd);
    draw(dc, false);
    ::ReleaseDC(m_hWnd, dc);
}

void PickerView::play_flourish(int side)
{
    if (!mixer_) return;
    if (side == side_yoda && !flourish_wave_ && deferred_wave_step_ >= 0) ensure_waves_loaded();
    if (side == side_indy && !indy_flourish_tried_) {
        indy_flourish_tried_ = true;
        if (!MfxStateDirectory().empty()) {
            // The picker's file scope is Indy's folder; MCI's command parser cannot quote paths.
            std::string command =
                std::string("open sequencer!FLOURISH.MID alias ") + indy_flourish_alias;
            indy_flourish_open_ = mciSendStringA(command.c_str(), nullptr, 0, nullptr) == 0;
        }
    }
    if ((side == side_indy && !indy_flourish_open_) || (side == side_yoda && !flourish_wave_))
        return;
    stop_flourish();
    if (side == side_indy && indy_flourish_open_) {
        std::string command = std::string("play ") + indy_flourish_alias + " from 1";
        if (mciSendStringA(command.c_str(), nullptr, 0, nullptr) != 0) return;
        flourish_until_ = now() + 2500;
    } else if (side == side_yoda && flourish_wave_) {
        MIXPLAYPARAMS params{};
        params.wSize = sizeof params;
        params.hMixSession = mixer_;
        params.iChannel = music_channel;
        params.lpMixWave = flourish_wave_;
        params.dwFlags = WMIX_CLEARQUEUE;
        if (WaveMixPlay(&params) != 0) return;
        flourish_until_ = now() + 5800;
    } else {
        return;
    }
    flourish_side_ = side;
}

void PickerView::stop_flourish()
{
    flourish_pending_ = false;
    // Estimated flourish duration only gates ambience; native MIDI can outlive it.
    // Stop both possible sources even after that estimate clears flourish_side_.
    if (indy_flourish_open_) {
        std::string command = std::string("stop ") + indy_flourish_alias;
        mciSendStringA(command.c_str(), nullptr, 0, nullptr);
    }
    if (mixer_) {
        WaveMixFlushChannel(mixer_, music_channel, 0);
    }
    flourish_side_ = side_none;
    flourish_until_ = 0;
}

void PickerView::play_ambient()
{
    std::vector<std::pair<int, const AmbientWave *>> choices;
    int total = 0;
    for (int side = 0; side < 2; ++side)
        for (const auto &ambient : ambient_[side]) {
            choices.push_back({side, &ambient});
            total += ambient.weight;
        }
    if (!total) return;
    int pick = static_cast<int>(random_() % static_cast<unsigned>(total));
    for (const auto &[side, ambient] : choices) {
        pick -= ambient->weight;
        if (pick >= 0) continue;
        play(ambient->wave);
        if (ambient->companion) {
            acting_companion_ = side;
            companion_since_ = now();
        }
        return;
    }
}

// Resting the pointer on a hero plays his game's flourish; the worlds make small noises while
// nothing else is playing. Replace a flourish only once the next hero passes the hover delay,
// not on a brief pointer crossing that might never start another fanfare.
void PickerView::update_sound()
{
    const DWORD time = now();
    if (hover_ != sound_hover_) {
        sound_hover_ = hover_;
        hover_since_ = time;
        flourish_pending_ = hover_ != side_none;
    }
    if (flourish_side_ != side_none && time >= flourish_until_) flourish_side_ = side_none;
    if (flourish_pending_ && time - hover_since_ >= flourish_delay_ms) {
        flourish_pending_ = false;
        if (flourish_side_ != hover_) play_flourish(hover_);
    }
    if (acting_companion_ != side_none && time - companion_since_ >= companion_act_ms)
        acting_companion_ = side_none;
    if (time >= next_ambient_) {
        if (flourish_side_ == side_none && drag_item_ == side_none) play_ambient();
        next_ambient_ =
            time + ambient_min_gap_ms + static_cast<DWORD>(random_() % (ambient_extra_gap_ms + 1));
    }
}

void PickerView::OnLButtonDown(UINT, CPoint point)
{
    pointer_ = point;
    if (chosen_ != side_none) return;
    for (int row = 0; row < 2; ++row)
        if (inside(item_rect(row), point)) {
            drag_item_ = row;
            drag_moved_ = false;
            SetCapture();
            return;
        }
    choose(hit(point, true));
}

void PickerView::OnLButtonUp(UINT, CPoint point)
{
    pointer_ = point;
    if (drag_item_ == side_none) return;
    const int item = drag_item_;
    drag_item_ = side_none;
    ::ReleaseCapture();
    if (!drag_moved_ || inside(item_rect(item), point))
        choose(item); // a plain click on the item
    else
        drop(item, point);
}

void PickerView::drop(int item, CPoint point)
{
    hover_ = hit(point);
    if (!inside(play_rect, point)) return;
    const int side = point.x - play_rect.left < seam_ ? side_indy : side_yoda;
    if (side == item) {
        choose(item);
        return;
    }
    refusing_ = side;
    refused_at_ = ::GetTickCount();
    if (!refuse_[side] && deferred_wave_step_ >= 0) ensure_waves_loaded();
    play(refuse_[side]);
}

void PickerView::OnMouseMove(UINT, CPoint point)
{
    pointer_ = point;
    if (chosen_ != side_none) return;
    if (drag_item_ == side_none) {
        hover_ = hit(point);
        return;
    }
    if (!inside(item_rect(drag_item_), point)) drag_moved_ = true;
    hover_ = inside(play_rect, point) ? hit(point) : drag_item_;
}

void PickerView::OnKeyDown(UINT key, UINT, UINT)
{
    if (chosen_ != side_none) return;
    switch (key) {
    case VK_UP:
    case VK_LEFT: hover_ = side_indy; break;
    case VK_DOWN:
    case VK_RIGHT: hover_ = side_yoda; break;
    case VK_RETURN:
    case VK_SPACE: choose(hover_); break;
    case VK_ESCAPE: quit(); break;
    }
}

BOOL PickerView::OnSetCursor(CWnd *, UINT, UINT)
{
    CPoint point;
    ::GetCursorPos(&point);
    if (drag_item_ != side_none && drag_moved_ && inside(play_rect, point))
        ::SetCursor(nullptr); // the dragged item is drawn in its place
    else if (chosen_ == side_none && drag_item_ == side_none && inside(play_rect, point))
        ::SetCursor(point.x - play_rect.left < seam_ ? west_cursor_ : east_cursor_);
    else
        ::SetCursor(arrow_cursor_);
    return TRUE;
}

BOOL PickerView::OnEraseBkgnd(CDC *dc)
{
    RECT client;
    ::GetClientRect(m_hWnd, &client);
    fill(dc->m_hDC, client, ::GetSysColor(COLOR_BTNFACE));
    return TRUE;
}

void PickerView::OnDraw(CDC *dc) { draw(dc->m_hDC); }

Pose PickerView::pose(int side) const
{
    const auto &art = g_scene->sides[side];
    const auto frame = [&](const Character &character, int slot) {
        return static_cast<int>(character.frames[static_cast<std::size_t>(slot)]);
    };
    const DWORD time = now() + static_cast<DWORD>(side) * 1700;
    Pose result;
    if (chosen_ == side_none && refusing_ == side &&
        ::GetTickCount() - refused_at_ < head_shake_ms) {
        const DWORD shake = (::GetTickCount() - refused_at_) / 120;
        result.hero_tile = frame(*art.hero, shake % 2 ? face_left : face_right);
        return result;
    }
    if (chosen_ == side_none) {
        if (hover_ == side) {
            static constexpr int walk[4] = {0, bank_a, 0, bank_b};
            result.hero_tile = frame(*art.hero, walk[(time / 180) % 4] + face_down);
        } else {
            result.hero_tile = frame(*art.hero, time % 3400 < 700 ? face_down : art.face_center);
        }
        return result;
    }
    const DWORD t = since_choice();
    if (side == chosen_) {
        if (t >= strike_a_ms && t < strike_end_ms) {
            const int bank = t >= strike_b_ms && t < strike_b_ms + 200 ? bank_b : bank_a;
            result.hero_tile = frame(*art.weapon, bank + art.face_center);
            result.piece_tile = frame(*art.weapon, bank + art.piece_slot);
        } else {
            result.hero_tile = frame(*art.hero, t < sweep_end_ms ? art.face_center : face_down);
        }
        return result;
    }
    if (t < strike_end_ms) {
        result.hero_tile = frame(*art.hero, art.face_center);
    } else {
        static constexpr int walk[4] = {0, bank_a, 0, bank_b};
        result.hero_tile = frame(*art.hero, walk[(t / 150) % 4] + art.face_away);
    }
    return result;
}

void PickerView::compose(Bitmap &frame) const
{
    const int seam = std::clamp(static_cast<int>(seam_ + 0.5), 0, view_size);
    const auto &indy = g_scene->sides[side_indy];
    const auto &yoda = g_scene->sides[side_yoda];
    for (int y = 0; y < view_size; ++y) {
        auto *row = frame.pixels.data() + static_cast<std::size_t>(y) * view_size;
        std::memcpy(row, indy.world.pixels.data() + static_cast<std::size_t>(y) * view_size,
                    static_cast<std::size_t>(seam));
        std::memcpy(row + seam,
                    yoda.world.pixels.data() + static_cast<std::size_t>(y) * view_size + seam,
                    static_cast<std::size_t>(view_size - seam));
    }

    const Clip clips[2] = {{0, 0, seam, view_size}, {seam, 0, view_size, view_size}};
    for (int side = 0; side < 2; ++side) {
        const auto &art = g_scene->sides[side];
        const bool acting = acting_companion_ == side;
        const DWORD acted = now() - companion_since_;
        const int x = art.companion_column * tile_size;
        const int y = art.companion_row * tile_size;
        int slot = face_down, dx = 0, dy = 0;
        if (side == side_indy) {
            // The jaguar only peeks out of the jungle edge while it roars.
            if (!acting) continue;
            const int travel =
                static_cast<int>(acted < 220   ? acted * tile_size / 220
                                 : acted < 780 ? tile_size
                                               : (companion_act_ms - acted) * tile_size / 220);
            dx = std::clamp(travel, 0, tile_size) - tile_size;
            slot = face_right;
        } else if (acting) {
            // R2-D2 swivels and bobs while he beeps.
            slot = (acted / 140) % 2 ? face_left : face_right;
            dy = (acted / 70) % 2 ? -1 : 0;
        }
        const int id = art.companion->frames[static_cast<std::size_t>(slot)];
        draw_tile(frame, art.data->tiles[static_cast<std::size_t>(id)], x + dx, y + dy, *art.remap,
                  clips[side]);
    }
    for (int side = 0; side < 2; ++side) {
        const auto &art = g_scene->sides[side];
        const Pose current = pose(side);
        const int x = art.column * tile_size;
        const int y = hero_row * tile_size;
        if (current.hero_tile >= 0)
            draw_tile(frame, art.data->tiles[static_cast<std::size_t>(current.hero_tile)], x, y,
                      *art.remap, clips[side]);
        if (current.piece_tile >= 0)
            draw_tile(frame, art.data->tiles[static_cast<std::size_t>(current.piece_tile)],
                      4 * tile_size, y, *art.remap);
    }

    // Hovering one adventure veils the other behind a 50% black stipple.
    if (chosen_ == side_none && hover_ != side_none) {
        const Clip veil = clips[1 - hover_];
        for (int y = veil.top; y < veil.bottom; ++y) {
            auto *row = frame.pixels.data() + static_cast<std::size_t>(y) * view_size;
            int x = veil.left + (((veil.left + y) & 1) ? 0 : 1);
            for (; x < veil.right; x += 2)
                row[x] = 0;
        }
    }

    // The dragged inventory item follows the pointer over the view (CDeskcppView drag image).
    if (drag_item_ != side_none && drag_moved_ && inside(play_rect, pointer_)) {
        const auto &art = g_scene->sides[drag_item_];
        const int id = art.weapon->frames[item_icon];
        draw_tile(frame, art.data->tiles[static_cast<std::size_t>(id)],
                  pointer_.x - play_rect.left - tile_size / 2,
                  pointer_.y - play_rect.top - tile_size / 2, *art.remap);
    }

    // The rift between the two worlds shimmers with the static white and yellow colors.
    if (seam > 0 && seam < view_size) {
        const int phase = static_cast<int>(now() / 60);
        for (int y = 0; y < view_size; ++y)
            for (int x = std::max(0, seam - 1); x <= std::min(view_size - 1, seam); ++x)
                frame.at(x, y) = ((y + phase + x) / 3) % 3 == 0 ? 251 : 255;
    }
}

void PickerView::draw_icon(HDC dc, int side, int x, int y)
{
    const auto &art = g_scene->sides[side];
    std::fill(icon_frame_.pixels.begin(), icon_frame_.pixels.end(), 7); // COLOR_BTNFACE static gray
    const int id = art.weapon->frames[item_icon];
    draw_tile(icon_frame_, art.data->tiles[static_cast<std::size_t>(id)], 0, 0, *art.remap);
    icon_surface_->upload(icon_frame_);
    icon_surface_->blit(dc, x, y, tile_size - 2, tile_size - 2, 1, 1);
}

void PickerView::draw_view(HDC dc, bool redraw_label)
{
    compose(view_frame_);
    view_surface_->upload(view_frame_);
#ifdef __PSP__
    if (!redraw_label && MfxPspPlayLayerActive()) {
        MfxPspBlitPlayfieldKeepOpaque(view_surface_->dc(), 0, 0, view_size, view_size, 0, 0);
        return;
    }
#endif
    view_surface_->blit(dc, play_rect.left, play_rect.top, view_size, view_size);
    draw_label(dc);
}

void PickerView::draw_label(HDC dc)
{
    if (chosen_ != side_none) return;
    const char *lines[2] = {g_scene->language == Language::spanish ? "\xA1"
                                                                     "Elige tu aventura!"
                                                                   : "Choose your adventure!",
                            nullptr};
    int anchor = seam_center;
    int speaker = hover_;
    const char *const *text = nullptr;
    if (refusing_ != side_none && ::GetTickCount() - refused_at_ < refusal_ms) {
        speaker = refusing_;
        text = g_scene->sides[speaker].refusal;
    } else if (hover_ != side_none) {
        text = g_scene->sides[speaker].title;
    }
    if (text) {
        lines[0] = text[0];
        lines[1] = text[1];
        anchor = g_scene->sides[speaker].column * tile_size + tile_size / 2;
    }
    HGDIOBJ old_font = ::SelectObject(dc, label_font_);
    TEXTMETRIC metrics{};
    ::GetTextMetricsA(dc, &metrics);
    int width = 0, count = 0;
    for (const char *line : lines) {
        if (!line) continue;
        SIZE size{};
        ::GetTextExtentPoint32A(dc, line, static_cast<int>(std::strlen(line)), &size);
        width = std::max(width, static_cast<int>(size.cx));
        ++count;
    }
    const int line_height = metrics.tmHeight;
    const int box_width = width + 12;
    const int box_height = count * line_height + 8;
    const int screen_anchor = layout::logical_to_play_x(play_rect, anchor);
    const int screen_bottom = text ? layout::logical_to_play_y(play_rect, hero_row * tile_size - 10)
                                   : play_rect.top + 8 + box_height;
    const int play_w = play_rect.right - play_rect.left;
    int left = std::clamp(screen_anchor - box_width / 2, play_rect.left + 4,
                          play_rect.left + play_w - 4 - box_width);
    RECT box{left, screen_bottom - box_height, left + box_width, screen_bottom};

    HBRUSH white = ::CreateSolidBrush(RGB(255, 255, 255));
    HPEN black = ::CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HGDIOBJ old_brush = ::SelectObject(dc, white);
    HGDIOBJ old_pen = ::SelectObject(dc, black);
    ::RoundRect(dc, box.left, box.top, box.right, box.bottom, 8, 8);
    if (text) {
        const int tip = std::clamp(screen_anchor, box.left + 8, box.right - 8);
        POINT tail[3] = {
            {tip - 5, box.bottom - 1}, {tip + 5, box.bottom - 1}, {tip, box.bottom + 6}};
        ::Polygon(dc, tail, 3);
        HPEN cover = ::CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
        ::SelectObject(dc, cover);
        ::MoveToEx(dc, tip - 4, box.bottom - 1, nullptr);
        ::LineTo(dc, tip + 5, box.bottom - 1);
        ::SelectObject(dc, black);
        ::DeleteObject(cover);
    }
    ::SetBkMode(dc, TRANSPARENT);
    ::SetTextColor(dc, RGB(0, 0, 0));
    int y = box.top + 4;
    for (const char *line : lines) {
        if (!line) continue;
        SIZE size{};
        ::GetTextExtentPoint32A(dc, line, static_cast<int>(std::strlen(line)), &size);
        ::TextOutA(dc, box.left + (box_width - size.cx) / 2, y, line,
                   static_cast<int>(std::strlen(line)));
        y += line_height;
    }
    ::SelectObject(dc, old_pen);
    ::SelectObject(dc, old_brush);
    ::SelectObject(dc, old_font);
    ::DeleteObject(white);
    ::DeleteObject(black);
}

void PickerView::draw_items(HDC dc)
{
    // CDeskcppView::drawInformation: icon cell plus name cell per row, raised one-pixel bevels.
    HGDIOBJ old_font = ::SelectObject(dc, item_font_);
    ::SetBkMode(dc, TRANSPARENT);
    ::SetTextColor(dc, ::GetSysColor(COLOR_BTNTEXT));
    for (int row = 0; row < item_rows; ++row) {
        const bool used = row < 2;
        const bool active = used && hover_ == row;
        RECT icon{items_box.left, items_box.top + row * tile_size, items_box.left + tile_size,
                  items_box.top + (row + 1) * tile_size};
        fill(dc, icon, ::GetSysColor(COLOR_BTNFACE));
        draw_bevel(dc, icon, !active, ODA_UI_CELL_BEVEL);
        if (used && !(drag_item_ == row && drag_moved_))
            draw_icon(dc, row, icon.left + 1, icon.top + 1);
        RECT text{icon.right + 1, icon.top, items_box.right, icon.bottom};
        fill(dc, text, ::GetSysColor(COLOR_BTNFACE));
        draw_bevel(dc, text, !active, ODA_UI_CELL_BEVEL);
        if (used) {
            const char *name = g_scene->sides[row].item;
            ::TextOutA(dc, text.left + ODA_UI_ITEM_TEXT_LEFT, text.top + ODA_UI_ITEM_TEXT_TOP, name,
                       static_cast<int>(std::strlen(name)));
        }
    }
    ::SelectObject(dc, old_font);
}

void PickerView::draw_status(HDC dc)
{
    const int lit = chosen_ != side_none ? chosen_ : hover_;

    // Locator: the two worlds lie west and east; nothing above or below.
    RECT locator = map_box;
    locator.left -= ODA_UI_LOCATOR_ERASE_MARGIN;
    locator.bottom += ODA_UI_LOCATOR_ERASE_MARGIN;
    fill(dc, locator, ::GetSysColor(COLOR_BTNFACE));
    CWinApp *app = AfxGetApp();
    const bool west = lit == side_none || lit == side_indy;
    const bool east = lit == side_none || lit == side_yoda;
    ::DrawIcon(dc, map_box.left + ODA_UI_LOCATOR_CENTER_X, map_box.top,
               app->LoadIcon(icon_map_up_absent));
    ::DrawIcon(dc, map_box.left + ODA_UI_LOCATOR_WEST_X, map_box.top + ODA_UI_LOCATOR_MIDDLE_Y,
               app->LoadIcon(west ? icon_map_left_present : icon_map_left_absent));
    ::DrawIcon(dc, map_box.left + ODA_UI_LOCATOR_CENTER_X, map_box.top + ODA_UI_LOCATOR_SOUTH_Y,
               app->LoadIcon(icon_map_down_absent));
    ::DrawIcon(dc, map_box.left + ODA_UI_LOCATOR_EAST_X, map_box.top + ODA_UI_LOCATOR_MIDDLE_Y,
               app->LoadIcon(east ? icon_map_right_present : icon_map_right_absent));

    // Weapon slot and charge: the highlighted hero's weapon, fully charged.
    RECT slot = inflate(weapon_rect, ODA_UI_PANEL_BEVEL);
    draw_bevel(dc, slot, false, ODA_UI_PANEL_BEVEL);
    if (lit != side_none)
        draw_icon(dc, lit, slot.left + 3, slot.top + 3);
    else
        fill(dc, {slot.left + 3, slot.top + 3, slot.left + 33, slot.top + 33},
             ::GetSysColor(COLOR_BTNFACE));
    draw_bevel(dc, weapon_rect, true, ODA_UI_CELL_BEVEL);
    RECT charge = inflate(charge_rect, ODA_UI_PANEL_BEVEL);
    draw_bevel(dc, charge, false, ODA_UI_PANEL_BEVEL);
    const RECT bar{charge.left + 3, charge.top + 3, charge.left + 10, charge.top + 33};
    if (lit != side_none) {
        const auto &palette = g_scene->palette;
        const auto shared = palette.remap[side_yoda][yoda_charge_color];
        fill(dc, bar,
             RGB(palette.colors[shared].r, palette.colors[shared].g, palette.colors[shared].b));
    } else {
        fill(dc, bar, ::GetSysColor(COLOR_BTNFACE));
    }
    draw_bevel(dc, charge_rect, true, ODA_UI_CELL_BEVEL);

    // Health: CDeskcppView::drawStatusBorder's chords around a full green meter.
    RECT border = inflate(status_rect, ODA_UI_PANEL_BEVEL);
    HPEN shadow_pen = ::CreatePen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
    HPEN light_pen = ::CreatePen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNHIGHLIGHT));
    HBRUSH shadow_brush = ::CreateSolidBrush(::GetSysColor(COLOR_BTNSHADOW));
    HBRUSH light_brush = ::CreateSolidBrush(::GetSysColor(COLOR_BTNHIGHLIGHT));
    HGDIOBJ old_pen = ::SelectObject(dc, light_pen);
    HGDIOBJ old_brush = ::SelectObject(dc, light_brush);
    ::Chord(dc, border.left, border.top, border.right, border.bottom, border.left, border.bottom,
            border.right, border.top);
    ::SelectObject(dc, shadow_pen);
    ::SelectObject(dc, shadow_brush);
    ::Chord(dc, border.left, border.top, border.right, border.bottom, border.right, border.top,
            border.left, border.bottom);
    HPEN green_pen = ::CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
    HBRUSH green_brush = ::CreateSolidBrush(RGB(0, 255, 0));
    ::SelectObject(dc, green_pen);
    ::SelectObject(dc, green_brush);
    const int start_x = status_rect.left + 16, start_y = status_rect.top - 1;
    ::Pie(dc, status_rect.left, status_rect.top, status_rect.right, status_rect.bottom, start_x,
          start_y, start_x, start_y);
    ::SelectObject(dc, old_pen);
    ::SelectObject(dc, old_brush);
    for (HGDIOBJ object : {(HGDIOBJ)shadow_pen, (HGDIOBJ)light_pen, (HGDIOBJ)shadow_brush,
                           (HGDIOBJ)light_brush, (HGDIOBJ)green_pen, (HGDIOBJ)green_brush})
        ::DeleteObject(object);
}

void PickerView::draw(HDC dc, bool full)
{
    HPALETTE old_palette = ::SelectPalette(dc, (HPALETTE)palette_.m_hObject, FALSE);
    ::RealizePalette(dc);
    const bool paint_chrome = full || !chrome_drawn_;
    const bool paint_panels = paint_chrome || hover_ != drawn_hover_ || chosen_ != drawn_chosen_ ||
                              drag_item_ != drawn_drag_item_ || drag_moved_ != drawn_drag_moved_;
    const int active_refusing =
        (refusing_ != side_none && ::GetTickCount() - refused_at_ < refusal_ms) ? refusing_
                                                                                : side_none;
    const bool redraw_label = full || !chrome_drawn_ || hover_ != drawn_label_hover_ ||
                              chosen_ != drawn_label_chosen_ ||
                              active_refusing != drawn_label_refusing_;
    const bool touch_ui = paint_chrome || paint_panels || redraw_label;
    if (touch_ui) MfxTouchHold();
    if (paint_chrome) {
        draw_bevel(dc, layout::current().client, true, ODA_UI_OUTER_BEVEL);
        draw_bevel(dc, inflate(play_rect, ODA_UI_PLAY_BEVEL), false, ODA_UI_PLAY_BEVEL);
        draw_bevel(dc, inflate(items_box, ODA_UI_PANEL_BEVEL), false, ODA_UI_PANEL_BEVEL);
        draw_bevel(dc, inflate(scroll_rect, ODA_UI_PANEL_BEVEL), false, ODA_UI_PANEL_BEVEL);
        chrome_drawn_ = true;
    }
    draw_view(dc, redraw_label);
    if (redraw_label) {
        drawn_label_hover_ = hover_;
        drawn_label_chosen_ = chosen_;
        drawn_label_refusing_ = active_refusing;
    }
    if (paint_panels) {
        draw_items(dc);
        draw_status(dc);
        drawn_hover_ = hover_;
        drawn_chosen_ = chosen_;
        drawn_drag_item_ = drag_item_;
        drawn_drag_moved_ = drag_moved_;
    }
    if (touch_ui) MfxTouchRelease(dc);
    ::SelectPalette(dc, old_palette, FALSE);
#ifdef __PSP__
    static bool s_first_draw_logged = false;
    if (!s_first_draw_logged) {
        s_first_draw_logged = true;
        oda::psp_dev::log("[picker] FIRST FRAME DRAWN!\n");
    }
#endif
}

class PickerApp : public CWinApp
{
  public:
    PickerApp() : CWinApp(picker_title) {}
    BOOL InitInstance() override
    {
        AddDocTemplate(new CSingleDocTemplate(
            2, RUNTIME_CLASS(PickerDoc), RUNTIME_CLASS(PickerFrame), RUNTIME_CLASS(PickerView)));
        OnFileNew();
        return m_pMainWnd != nullptr;
    }
};

} // namespace

Choice run_game_picker(const PickerSetup &setup)
{
    if (!setup.yoda_resources) throw std::invalid_argument("Game picker needs Yoda resources");
    if (AfxGetApp()) throw std::runtime_error("Cannot start the game picker inside another app");
    auto scene = load_scene(setup);
    g_scene = scene.get();
    struct SceneBinding {
        ~SceneBinding()
        {
#ifdef __PSP__
            MfxPspDisablePlayLayer();
#endif
            g_scene = nullptr;
        }
    } binding;
#ifdef __PSP__
    MfxPspEnablePlayLayer(play_rect, ODA_UI_PLAY_SIZE, ODA_UI_PLAY_SIZE);
#endif
    MfxResourceScope resources(picker_resources(*setup.yoda_resources, scene->language),
                               resource_language(setup.yoda_language));
    // Indy's folder is the picker's file root so MCI can open its MIDI by a space-free name.
    std::optional<MfxRuntimeScope> files;
    if (!setup.state_directory.empty())
        files.emplace(setup.indy_directory, setup.state_directory, "PICKER.EXE",
                      setup.indy_language);
    // Controller: the D-pad picks a side (arrow keys) and A chooses (Space); on the console UI,
    // Start opens the pause menu built from the picker's own menu (Game ▸ Exit).
    MfxPadResetBindings();
    if (console_ui()) MfxPadBindPauseMenu(MFXPAD_START);
    PickerApp app;
    struct Lifetime {
        CWinApp &app;
        ~Lifetime() { app.ExitInstance(); }
    } lifetime{app};
    if (!app.InitInstance()) throw std::runtime_error("Game picker initialization failed");
    MfxSetUiModeChangedHandler([&app]() {
        if (auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd)) {
            if (auto *view = static_cast<PickerView *>(frame->GetActiveView()))
                view->refresh_layout();
        }
        MfxPadResetBindings();
        if (console_ui()) MfxPadBindPauseMenu(MFXPAD_START);
    });
    MfxSetPresentOverlay(draw_hints);
    app.Run();
    return scene->choice;
}

void release_handed_off_window() { MfxReleaseHandedOffWindow(); }

} // namespace oda::picker
