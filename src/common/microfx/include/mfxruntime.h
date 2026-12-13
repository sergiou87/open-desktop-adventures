#pragma once

#include "../../game_language.h"
#include "../../game_ui_mode.h"

#include <filesystem>
#include <functional>
#include <string>

constexpr unsigned MFX_ID_GAME_FOLDERS = 0xBF10;
constexpr unsigned MFX_ID_DISPLAY_OPTIONS = 0xBF11;
// Supplied by the launcher; true means paths were saved and the picker should reload.
void MfxSetGameFoldersHandler(std::function<bool()> handler);
bool MfxGameFoldersAvailable();
bool MfxShowGameFolders();
// Invoked whenever the user changes a display option in the Display options dialog.
void MfxSetDisplayOptionsSavedHandler(std::function<void()> handler);
void MfxNotifyDisplayOptionsChanged();
// Invoked when the user switches Desktop/Console UI layout live from Display options.
void MfxSetUiModeChangedHandler(std::function<void()> handler);
void MfxShowDisplayOptions();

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
