#pragma once

namespace oda
{

bool match_handheld_dmi(const char *vendor, const char *product, const char *board);
bool is_handheld();

} // namespace oda
