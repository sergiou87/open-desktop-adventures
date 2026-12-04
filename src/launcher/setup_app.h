#pragma once

#include "game_setup.h"

namespace oda
{
// Asset-free first-run/repair window. Saves verified paths before accepting Play.
bool run_game_setup(GameSetup &setup, const std::filesystem::path &configuration,
                    const std::string &notice = {},
                    std::optional<FixedGameDirectories> fixed = fixed_console_game_directories());
// Edits a copy over the live application. Only Save commits the model and configuration.
bool edit_game_setup(GameSetup &setup, const std::filesystem::path &configuration,
                     std::optional<Game> playing = {});
void release_setup_window();
} // namespace oda
