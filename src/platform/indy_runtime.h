#pragma once

#include <filesystem>

namespace oda
{
struct Installation;
int run_indy(Installation installation, const std::filesystem::path &state);
} // namespace oda
