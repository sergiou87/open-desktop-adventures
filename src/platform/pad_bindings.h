#pragma once

#include <mfxpad.h>
#include <mfxplat.h>

namespace oda
{
// Controller gameplay buttons shared by both games: A attack (Space), B push/pull (Shift),
// X Enter, Y/Back the game's map key, and Start its original Pause menu command.
inline void bind_pad_controls(int map_key, unsigned pause_command)
{
    MfxPadResetBindings();
    MfxPadBindKey(MFXPAD_Y, map_key);
    MfxPadBindKey(MFXPAD_BACK, map_key);
    MfxPadBindCommand(MFXPAD_START, pause_command);
}
} // namespace oda
