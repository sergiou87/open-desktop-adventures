#pragma once

#include <mfxpad.h>
#include <mfxplat.h>
#include <mfxruntime.h>

namespace oda
{
// Controller gameplay buttons shared by both games: A attack (Space), B push/pull (Shift),
// X Enter, Y/Back the game's map key, and Start its original Pause menu command (desktop) or
// the console pause menu (console UI).
inline void bind_pad_controls(int map_key, unsigned pause_command, unsigned hide_command)
{
    MfxConsoleMenuReset();
    // The modal menu already pauses gameplay; minimizing has no meaning without a desktop.
    if (console_ui()) {
        MfxConsoleMenuExclude(pause_command);
        MfxConsoleMenuExclude(hide_command);
    }
    MfxPadResetBindings();
    MfxPadBindKey(MFXPAD_Y, map_key);
    MfxPadBindKey(MFXPAD_BACK, map_key);
    // The console UI has no menu bar: Start opens its pause menu.
    if (console_ui())
        MfxPadBindPauseMenu(MFXPAD_START);
    else
        MfxPadBindCommand(MFXPAD_START, pause_command);
}
} // namespace oda
