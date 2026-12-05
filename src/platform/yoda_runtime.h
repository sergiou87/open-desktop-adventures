#pragma once

#include <filesystem>

namespace oda
{
struct Installation;

// Takes the already verified EXE snapshot; only the selected engine constructs an application.
int run_yoda(Installation installation, const std::filesystem::path &state,
             bool hand_off_on_exit = false);
} // namespace oda
