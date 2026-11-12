#pragma once

#include <filesystem>

namespace oda::test
{
extern std::filesystem::path pickerPath;
extern bool pickerOpen;
extern int pickerStatus;
extern int pickerCalls;
extern const char *pickerExtension;
} // namespace oda::test
