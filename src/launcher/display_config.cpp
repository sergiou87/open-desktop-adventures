#include "display_config.h"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <string>

namespace oda
{
namespace
{

std::string trim(const std::string &input)
{
    std::size_t start = 0;
    while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start])))
        ++start;
    std::size_t end = input.size();
    while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1])))
        --end;
    return input.substr(start, end - start);
}

std::string to_lower(std::string value)
{
    for (char &ch : value)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return value;
}

const char *window_mode_to_key(int mode)
{
    switch (mode) {
    case 0: return "windowed";
    case 1: return "borderless";
    case 2: return "fullscreen";
    default: return "windowed";
    }
}

int parse_window_mode(const std::string &value, int fallback)
{
    const auto lower = to_lower(value);
    if (lower == "windowed" || lower == "0") return 0;
    if (lower == "borderless" || lower == "1") return 1;
    if (lower == "fullscreen" || lower == "2") return 2;
    return fallback;
}

const char *scaling_mode_to_key(int mode)
{
    switch (mode) {
    case 0: return "integer";
    case 1: return "normal";
    case 2: return "4:3";
    case 3: return "zoom";
    case 4: return "fullscreen";
    default: return "normal";
    }
}

int parse_scaling_mode(const std::string &value, int fallback)
{
    const auto lower = to_lower(value);
    if (lower == "integer" || lower == "0") return 0;
    if (lower == "normal" || lower == "aspect_fit" || lower == "1") return 1;
    if (lower == "4:3" || lower == "aspect_correct" || lower == "2") return 2;
    if (lower == "zoom" || lower == "aspect_fill" || lower == "3") return 3;
    if (lower == "fullscreen" || lower == "4") return 4;
    return fallback;
}

int parse_non_negative_int(const std::string &value, int fallback)
{
    if (value.empty()) return fallback;
    char *end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (!end || *end != '\0' || parsed < 0 || parsed > 100000) return fallback;
    return static_cast<int>(parsed);
}

const char *ui_mode_to_key(UiMode mode)
{
    return mode == UiMode::console ? "console" : "desktop";
}

std::optional<UiMode> parse_ui_mode(const std::string &value, std::optional<UiMode> fallback)
{
    const auto lower = to_lower(value);
    if (lower == "desktop") return UiMode::desktop;
    if (lower == "console") return UiMode::console;
    return fallback;
}

} // namespace

DisplayConfig load_display_config(const std::filesystem::path &path, int default_window_mode)
{
    DisplayConfig config;
    config.window_mode = default_window_mode;
    std::ifstream input(path);
    if (!input) return config;

    std::string line;
    while (std::getline(input, line)) {
        const auto cleaned = trim(line);
        if (cleaned.empty() || cleaned[0] == '#') continue;
        const auto eq = cleaned.find('=');
        if (eq == std::string::npos) continue;
        const auto key = to_lower(trim(cleaned.substr(0, eq)));
        const auto val = trim(cleaned.substr(eq + 1));
        if (key == "window_mode")
            config.window_mode = parse_window_mode(val, config.window_mode);
        else if (key == "resolution_width")
            config.resolution_width = parse_non_negative_int(val, config.resolution_width);
        else if (key == "resolution_height")
            config.resolution_height = parse_non_negative_int(val, config.resolution_height);
        else if (key == "scaling_mode")
            config.scaling_mode = parse_scaling_mode(val, config.scaling_mode);
        else if (key == "show_fps") {
            const auto lower = to_lower(val);
            config.show_fps = (lower == "1" || lower == "true" || lower == "on" || lower == "yes");
        } else if (key == "ui_mode")
            config.ui_mode = parse_ui_mode(val, config.ui_mode);
    }
    return config;
}

void save_display_config(const std::filesystem::path &path, const DisplayConfig &config)
{
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path());
    auto temp = path;
    temp += ".tmp";
    {
        std::ofstream output(temp, std::ios::trunc);
        if (!output)
            throw std::runtime_error("Cannot open display configuration for writing: " +
                                     path.u8string());
        output << "window_mode=" << window_mode_to_key(config.window_mode) << '\n';
        output << "resolution_width=" << config.resolution_width << '\n';
        output << "resolution_height=" << config.resolution_height << '\n';
        output << "scaling_mode=" << scaling_mode_to_key(config.scaling_mode) << '\n';
        output << "show_fps=" << (config.show_fps ? 1 : 0) << '\n';
        if (config.ui_mode) output << "ui_mode=" << ui_mode_to_key(*config.ui_mode) << '\n';
        if (!output.good())
            throw std::runtime_error("Cannot write display configuration: " + path.u8string());
    }
    std::error_code error;
    std::filesystem::rename(temp, path, error);
    if (error) {
        std::filesystem::remove(path, error);
        error.clear();
        std::filesystem::rename(temp, path, error);
        if (error)
            throw std::runtime_error("Cannot replace display configuration: " + error.message());
    }
}

} // namespace oda
