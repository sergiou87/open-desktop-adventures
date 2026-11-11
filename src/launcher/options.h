#pragma once

#include <filesystem>
#include <optional>

namespace oda {

struct Options {
    std::optional<std::filesystem::path> indydesk;
    std::optional<std::filesystem::path> yodesk;
    bool verify = false;
    bool help = false;
};

Options parse_options(int argc, const char* const* argv);
const char* usage();

} // namespace oda
