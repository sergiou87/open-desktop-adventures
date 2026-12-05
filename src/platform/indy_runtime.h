#pragma once

#include <filesystem>

namespace oda
{
struct Installation;
int run_indy(Installation installation, const std::filesystem::path &state,
             bool hand_off_on_exit = false);
} // namespace oda
