#pragma once

namespace oda
{
// Desktop keeps the original mouse-and-menu presentation; console is the mouseless TV layout.
enum class UiMode { desktop, console };

UiMode ui_mode();
void set_ui_mode(UiMode mode);
inline bool console_ui() { return ui_mode() == UiMode::console; }
} // namespace oda
