#pragma once

#include "executable_resources.h"
#include "../common/game_language.h"

#include <filesystem>
#include <string>
#include <vector>

namespace oda
{

enum class Game { indydesk, yodesk };

struct KnownFile {
    std::string path;
    std::uintmax_t size;
    std::string sha256;
};

struct Edition {
    Game game;
    std::string language;
    std::vector<KnownFile> files;
};

struct Installation {
    Game game;
    std::string language;
    std::filesystem::path directory;
    std::filesystem::path executable;
    std::size_t verified_files;
    ExecutableResources resources;
};

const char *game_title(Game game);
Language installation_language(const Installation &installation);
const char *executable_name(Game game);
const std::vector<Edition> &known_editions();
std::string sha256_file(const std::filesystem::path &path);
std::string sha256_bytes(const std::vector<std::uint8_t> &bytes);
std::filesystem::path resolve_file(const std::filesystem::path &root, const std::string &relative);
Installation verify_installation(Game game, const std::filesystem::path &directory,
                                 const std::vector<Edition> &editions = known_editions(),
                                 const std::filesystem::path *cache_dir = nullptr);

} // namespace oda
