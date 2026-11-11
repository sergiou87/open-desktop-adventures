#include <algorithm>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

#include <afxwin.h>
#include <mfxruntime.h>
#include "BITMAP.H"
#include "DESKCPP.H"
#include "DESKDOC.H"
#include "TILE.H"
#include "ZENTITY.H"

namespace
{
using oda::yoda::CDeskcppApp;
using oda::yoda::CDeskcppDoc;
using oda::yoda::GameBitmapSurface;
using oda::yoda::Tile;
using oda::yoda::ZoneEntityPair;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void tile_rows()
{
    GameBitmapSurface bitmap(64, 8);
    check(bitmap.pixels != nullptr, "portable game bitmap");
    std::vector<unsigned char> source(40 * 3);
    for (unsigned i = 0; i < source.size(); ++i)
        source[i] = static_cast<unsigned char>(i + 1);
    bitmap.clear(0xcc);
    bitmap.copyPixels(source.data(), 28, 3, 40, 3, 2);
    for (int row = 0; row < 8; ++row)
        for (int col = 0; col < 64; ++col) {
            auto expected = row >= 2 && row < 5 && col >= 3 && col < 35
                                ? source[(row - 2) * 40 + col - 3]
                                : 0xcc;
            check(bitmap.pixels[row * 64 + col] == expected,
                  "scalar x86 copies exactly 32 bytes, not requested width");
        }
    bitmap.clear(0xcc);
    bitmap.copyPixels(source.data(), 32, 3, 40, 0, 7);
    check(std::equal(source.begin(), source.begin() + 32, bitmap.pixels + 7 * 64),
          "original bottom clipping");
    source[2] = 0;
    bitmap.clear(0xcc);
    bitmap.copyTransparent(source.data(), 40, 1, 5, 1, 0);
    for (int col = 0; col < 32; ++col)
        check(bitmap.pixels[64 + 5 + col] == (source[col] ? source[col] : 0xcc),
              "scalar transparency matches original key test");
}

void selected_application_lifetime()
{
    check(AfxGetApp() == nullptr, "linking the Yoda engine must not activate its application");
    {
        CDeskcppApp app;
        check(AfxGetApp() == &app && !app.m_pMainWnd && !app.m_pDocTemplate,
              "selected application activates without starting the game");
    }
    check(AfxGetApp() == nullptr, "scoped application destruction clears MFC state");
}

void original_tile_record(const std::filesystem::path &root)
{
    std::filesystem::create_directory(root / "assets");
    MfxRuntimeScope runtime(root / "assets", root / "state", "YODESK.EXE");
    std::vector<unsigned char> bytes(4 + 1024 + 4);
    const DWORD flags = 0x81234567, marker = 0xdecafbad;
    std::memcpy(bytes.data(), &flags, 4);
    for (int i = 0; i < 1024; ++i)
        bytes[4 + i] = static_cast<unsigned char>(i);
    std::memcpy(bytes.data() + 1028, &marker, 4);
    const auto path = root / "assets" / "tile.bin";
    {
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    }
    std::unique_ptr<CDeskcppDoc> document(
        static_cast<CDeskcppDoc *>(RUNTIME_CLASS(CDeskcppDoc)->CreateObject()));
    CFile file(path.u8string().c_str(), CFile::modeRead);
    check(document->readTiles(&file, 1028) == 1 && document->resources.GetSize() == 1,
          "Win32 TILE record remains 1028 bytes on LP64");
    const auto *tile = static_cast<Tile *>(document->resources[0]);
    check(tile->flags == flags && std::equal(bytes.begin() + 4, bytes.begin() + 1028, tile->pixels),
          "real engine reads original flag/pixel widths");
    DWORD next = 0;
    check(file.Read(&next, 4) == 4 && next == marker,
          "tile reader preserves following chunk boundary");
    static_assert(sizeof(ZoneEntityPair) == 8, "Serialized entity pairs retain two Win32 LONGs");
}
} // namespace

int main()
{
    const auto root = std::filesystem::temp_directory_path() /
                      ("oda-yoda-platform-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        std::filesystem::create_directory(root);
        selected_application_lifetime();
        tile_rows();
        original_tile_record(root);
        std::filesystem::remove_all(root);
        std::cout << "Yoda platform ABI and tile assembly replacement passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::error_code cleanup;
        std::filesystem::remove_all(root, cleanup);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
