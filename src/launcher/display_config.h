#pragma once

#include <filesystem>
#include <optional>

#include "../common/game_ui_mode.h"

namespace oda
{

struct DisplayConfig {
    int window_mode = 0; // 0=Windowed, 1=Borderless, 2=Fullscreen
    int resolution_width = 0;
    int resolution_height = 0;
    int scaling_mode = 1; // 0=Integer, 1=Normal, 2=4:3, 3=Zoom, 4=Fullscreen
    bool show_fps = false;
    std::optional<UiMode> ui_mode;
};

DisplayConfig load_display_config(const std::filesystem::path &path, int default_window_mode);
void save_display_config(const std::filesystem::path &path, const DisplayConfig &config);

} // namespace oda
