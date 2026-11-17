#pragma once

#include <filesystem>
#include "../../common/game_language.h"

namespace oda
{
class ExecutableResources;
}

namespace oda::picker
{

enum class Choice { folders_changed = -2, quit = -1, indy = 0, yoda = 1 };

struct PickerSetup {
    std::filesystem::path indy_directory;
    std::filesystem::path yoda_directory;
    const ExecutableResources *yoda_resources = nullptr;
    // Writable picker storage; enables Indy's MIDI flourish when set.
    std::filesystem::path state_directory;
    Language indy_language = Language::english;
    Language yoda_language = Language::english;
};

// Runs the in-window game picker, drawn with both games' own data and UI conventions. When a
// game is chosen the window is handed off (MfxHandOffWindow), so the engine started next takes
// it over and fades in. Throws if the user's data cannot be used for the picker scene.
Choice run_game_picker(const PickerSetup &setup);

// Closes the picker's window when no engine took it over; harmless otherwise.
void release_handed_off_window();

} // namespace oda::picker
