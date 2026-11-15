#pragma once

#include "../../game_language.h"
#include "../../game_ui_mode.h"

#include <filesystem>
#include <string>

class MfxRuntimeScope
{
  public:
    MfxRuntimeScope(const std::filesystem::path &assets, const std::filesystem::path &state,
                    const std::string &module_name,
                    oda::Language language = oda::Language::english);
    ~MfxRuntimeScope();
    MfxRuntimeScope(const MfxRuntimeScope &) = delete;
    MfxRuntimeScope &operator=(const MfxRuntimeScope &) = delete;
};

std::filesystem::path MfxResolvePath(const std::string &path, bool write);
std::filesystem::path MfxModulePath();
std::filesystem::path MfxProfilePath();
std::filesystem::path MfxStateDirectory();
oda::Language MfxLanguage();
inline bool MfxIsSpanish() { return MfxLanguage() == oda::Language::spanish; }
