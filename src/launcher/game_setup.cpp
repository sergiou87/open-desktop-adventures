#include "game_setup.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace oda
{
GamePaths load_game_paths(const std::filesystem::path &file)
{
    if (!std::filesystem::exists(file)) return {};
    if (std::filesystem::file_size(file) > 65536)
        throw std::runtime_error("Launcher configuration is too large: " + file.u8string());
    std::ifstream input(file, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot read launcher configuration: " + file.u8string());
    std::string header;
    std::getline(input, header);
    if (!header.empty() && header.back() == '\r') header.pop_back();
    if (header != "Open Desktop Adventures paths 1")
        throw std::runtime_error("Invalid launcher configuration: " + file.u8string());
    GamePaths paths;
    std::string key, value;
    while (input >> key) {
        auto *path = key == "indydesk" ? &paths.indydesk
                     : key == "yodesk" ? &paths.yodesk
                                       : nullptr;
        input >> std::ws;
        if (!path || *path || input.peek() != '"' || !(input >> std::quoted(value)) ||
            value.empty() || value.find('\0') != std::string::npos)
            throw std::runtime_error("Invalid game path in launcher configuration: " +
                                     file.u8string());
        *path = std::filesystem::u8path(value);
        if (!(*path)->is_absolute())
            throw std::runtime_error("Saved game paths must be absolute: " + file.u8string());
    }
    if (!input.eof())
        throw std::runtime_error("Cannot read launcher configuration: " + file.u8string());
    return paths;
}

void save_game_paths(const std::filesystem::path &file, const GamePaths &paths)
{
    std::ostringstream data;
    data << "Open Desktop Adventures paths 1\n";
    for (const auto &entry : {std::pair{"indydesk", &paths.indydesk}, {"yodesk", &paths.yodesk}})
        if (*entry.second)
            data << entry.first << ' '
                 << std::quoted(
                        std::filesystem::absolute(**entry.second).lexically_normal().u8string())
                 << '\n';
    if (data.str().size() > 65536)
        throw std::runtime_error("Launcher configuration is too large: " + file.u8string());
    std::filesystem::create_directories(file.parent_path());
    // Atomically claim a staging directory so concurrent launcher instances never share a file.
    std::filesystem::path staging;
    for (unsigned index = 0;; ++index) {
        staging = file;
        staging += ".tmp-" + std::to_string(index);
        if (std::filesystem::create_directory(staging)) break;
        if (index == 4095)
            throw std::runtime_error("Too many pending launcher configuration writes: " +
                                     file.u8string());
    }
    const auto temporary = staging / "paths";
    auto cleanup = [&] {
        for (const auto &path : {temporary, staging}) {
            std::error_code error;
            std::filesystem::remove(path, error);
            if (error)
                std::fprintf(stderr, "Cannot remove temporary launcher configuration: %s\n",
                             error.message().c_str());
        }
    };
    try {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        output << data.str();
        output.close();
        if (!output)
            throw std::runtime_error("Cannot write launcher configuration: " + file.u8string());
#ifdef _WIN32
        if (!MoveFileExW(temporary.c_str(), file.c_str(),
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Cannot replace launcher configuration: " + file.u8string() +
                                     " (Windows error " + std::to_string(GetLastError()) + ")");
#else
        std::filesystem::rename(temporary, file);
#endif
    } catch (...) {
        cleanup();
        throw;
    }
    cleanup();
}

std::optional<FixedGameDirectories> fixed_console_game_directories()
{
#if defined(__SWITCH__)
    return FixedGameDirectories{"sdmc:/indydesk", "sdmc:/yodesk"};
#elif defined(__vita__)
    return FixedGameDirectories{"ux0:/data/indydesk", "ux0:/data/yodesk"};
#elif defined(__PSP__)
    return FixedGameDirectories{"ms0:/indydesk", "ms0:/yodesk"};
#else
    return std::nullopt;
#endif
}

GamePaths resolve_game_paths(const Options &options, const GamePaths &saved)
{
    return {options.indydesk ? options.indydesk : saved.indydesk,
            options.yodesk ? options.yodesk : saved.yodesk};
}

GameSetup::GameSetup(const GamePaths &paths, const std::vector<Edition> &editions,
                     std::optional<std::filesystem::path> verify_cache_dir)
    : editions_(editions), verify_cache_dir_(std::move(verify_cache_dir))
{
    if (paths.indydesk) choose(0, *paths.indydesk);
    if (paths.yodesk) choose(1, *paths.yodesk);
}

void GameSetup::clear(std::size_t index)
{
    auto &source = sources.at(index);
    source.directory.reset();
    source.installation.reset();
    source.error.clear();
}

void GameSetup::choose(std::size_t index, const std::filesystem::path &directory)
{
    clear(index);
    auto &source = sources.at(index);
    source.directory = directory;
    try {
        source.installation = verify_installation(
            source.game, directory, editions_, verify_cache_dir_ ? &*verify_cache_dir_ : nullptr);
        source.directory = source.installation->directory;
    } catch (const std::exception &error) {
        source.error = error.what();
    }
}

bool GameSetup::can_start() const
{
    return std::any_of(sources.begin(), sources.end(),
                       [](const GameSource &source) { return source.installation.has_value(); });
}

bool GameSetup::needs_setup() const
{
    return !can_start() ||
           std::any_of(sources.begin(), sources.end(),
                       [](const GameSource &source) { return !source.error.empty(); });
}

GamePaths GameSetup::verified_paths() const
{
    return {sources[0].installation ? sources[0].directory : std::nullopt,
            sources[1].installation ? sources[1].directory : std::nullopt};
}

std::vector<Installation> GameSetup::installations() const
{
    std::vector<Installation> result;
    for (const auto &source : sources)
        if (source.installation) result.push_back(*source.installation);
    return result;
}
} // namespace oda
