#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace font_fixture
{
inline std::vector<std::uint8_t> font(bool bold = false)
{
    const std::string width = bold ? "5" : "4";
    std::string data =
        "STARTFONT 2.1\nFONT -oda-synthetic-medium-r-normal--11-80-96-96-c-40-iso10646-1\n"
        "SIZE 8 96 96\nFONTBOUNDINGBOX 3 11 0 -2\nSTARTPROPERTIES 5\n"
        "FONT_ASCENT 9\nFONT_DESCENT 2\nDEFAULT_CHAR 63\n"
        "CHARSET_REGISTRY \"ISO10646\"\nCHARSET_ENCODING \"1\"\nENDPROPERTIES\nCHARS 2\n";
    for (auto code : {63, 65}) {
        data += "STARTCHAR glyph" + std::to_string(code) + "\nENCODING " + std::to_string(code) +
                "\nSWIDTH 400 0\nDWIDTH " + width + " 0\nBBX 3 3 0 6\nBITMAP\n";
        data += bold ? "E0\nA0\nE0\n" : code == 65 ? "40\nA0\nE0\n" : "E0\n40\n40\n";
        data += "ENDCHAR\n";
    }
    data += "ENDFONT\n";
    return {data.begin(), data.end()};
}
} // namespace font_fixture
