#pragma once

#include <filesystem>
#include <optional>

#include "../common/game_ui_mode.h"

namespace oda
{

struct Options {
    std::optional<std::filesystem::path> indydesk;
    std::optional<std::filesystem::path> yodesk;
    UiMode ui = UiMode::desktop;
    bool ui_explicit = false;
    bool fullscreen = false;
    bool verify = false;
    bool help = false;
};

Options parse_options(int argc, const char *const *argv);
const char *usage();

} // namespace oda
