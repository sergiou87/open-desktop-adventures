#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace oda::help
{
struct Font {
    bool bold = false, italic = false, underline = false;
    int half_points = 20;
};
struct Image {
    int width = 0, height = 0;
    std::array<std::uint32_t, 256> colors{}; // 0x00RRGGBB
    std::vector<std::uint8_t> pixels;        // top-down color indices
    std::vector<std::uint32_t> rgb;          // top-down pixels for 24-bit pictures
};
struct Run {
    std::string text; // Windows-1252; newlines and tabs are explicit
    int font = 0, image = -1, link = -1;
    std::uint32_t reference = 0;
    bool context = false, clickable = false;
    std::string unavailable;
};
struct Topic {
    std::string title;
    std::uint32_t offset = 0;
    std::vector<Run> runs;
};
struct Manual {
    std::string title;
    std::vector<Font> fonts;
    std::vector<Image> images;
    std::vector<Topic> topics;
    std::size_t contents = 0;
    static Manual load(const std::filesystem::path &path);
    static Manual parse(const std::vector<std::uint8_t> &bytes);
};
} // namespace oda::help
