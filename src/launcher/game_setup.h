#pragma once

#include "installations.h"
#include "options.h"

#include <array>
#include <optional>
#include <string>

namespace oda
{
struct GamePaths {
    std::optional<std::filesystem::path> indydesk, yodesk;
};

struct FixedGameDirectories {
    std::string indydesk;
    std::string yodesk;
};

std::optional<FixedGameDirectories> fixed_console_game_directories();
GamePaths load_game_paths(const std::filesystem::path &file);
void save_game_paths(const std::filesystem::path &file, const GamePaths &paths);
GamePaths resolve_game_paths(const Options &options, const GamePaths &saved);

struct GameSource {
    Game game;
    std::optional<std::filesystem::path> directory;
    std::optional<Installation> installation;
    std::string error;
};

class GameSetup
{
  public:
    explicit GameSetup(const GamePaths &paths,
                       const std::vector<Edition> &editions = known_editions(),
                       std::optional<std::filesystem::path> verify_cache_dir = std::nullopt);
    std::array<GameSource, 2> sources{{{Game::indydesk}, {Game::yodesk}}};
    void choose(std::size_t index, const std::filesystem::path &directory);
    void clear(std::size_t index);
    bool can_start() const;
    bool needs_setup() const;
    GamePaths verified_paths() const;
    std::vector<Installation> installations() const;

  private:
    const std::vector<Edition> &editions_;
    std::optional<std::filesystem::path> verify_cache_dir_;
};
} // namespace oda
