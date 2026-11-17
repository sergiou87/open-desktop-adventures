#pragma once

#include "executable_resources.h"
#include "../../common/game_language.h"

#include <cstdint>

// The game picker borrows the Yoda executable's icons and cursors (user-supplied, never stored
// here) and replaces its menu, accelerators and strings with the picker's own.
namespace oda::picker
{

enum : std::uint16_t {
    command_play_indy = 0x7101,
    command_play_yoda = 0x7102,
    command_exit = 0x7103,
    command_about = 0x7104,
};

inline constexpr const char *picker_title = "Open Desktop Adventures";

oda::ExecutableResources picker_resources(const oda::ExecutableResources &base,
                                          Language language = Language::english);

} // namespace oda::picker
