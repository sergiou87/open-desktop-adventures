#pragma once

#include "game_setup.h"

namespace oda
{
// Asset-free first-run/repair window. Saves verified paths before accepting Start.
bool run_game_setup(GameSetup &setup, const std::filesystem::path &configuration,
                    const std::string &notice = {});
void release_setup_window();
} // namespace oda
