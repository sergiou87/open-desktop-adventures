#pragma once

#include <cstdint>

namespace oda {

inline constexpr char16_t windows_1252_high[] = {
    0x20ac, 0x0081, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021,
    0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008d, 0x017d, 0x008f,
    0x0090, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,
    0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0x009d, 0x017e, 0x0178
};

inline constexpr char16_t decode_windows_1252(std::uint8_t ch)
{
    return ch >= 0x80 && ch < 0xa0 ? windows_1252_high[ch - 0x80] : ch;
}

inline constexpr char encode_windows_1252(char16_t ch)
{
    if (ch < 0x80 || (ch >= 0xa0 && ch <= 0xff)) return static_cast<char>(ch);
    for (unsigned i = 0; i < 32; ++i)
        if (windows_1252_high[i] == ch) return static_cast<char>(0x80 + i);
    return '?';
}

} // namespace oda
