#include "resource_fixtures.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include <microfx.h>
#include <mfxruntime.h>
#include "BMPLIFE.H"
#include "GAME.H"
#include "PUZZLE.H"
#include "TILE.H"
#include "WINGAPI.H"

namespace
{
using namespace resource_fixture;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void write(const std::filesystem::path &path, const Bytes &bytes)
{
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    check(bool(file), "writing synthetic record");
}

void record_widths(const std::filesystem::path &assets)
{
    Bytes animation(24);
    append_word(animation, static_cast<WORD>(-17));
    append_word(animation, 6);
    for (int i = 0; i < ANIMATION_TILE_COUNT; ++i)
        append_word(animation, static_cast<WORD>(i - 1));
    append_dword(animation, 0xdecafbad);
    write(assets / "animation.bin", animation);
    CFile animationFile((assets / "animation.bin").u8string().c_str(), CFile::modeRead);
    ActorAnimation actor;
    actor.read(&animationFile);
    check(actor.rawWord == -17 && actor.aiStyle == 6 && actor.slots[0] == -1 &&
              actor.slots[23] == 22 && animationFile.GetPosition() == 76,
          "original CHAR reader must consume two-byte words, including signed sentinels");
    DWORD marker = 0;
    animationFile.Read(&marker, sizeof marker);
    check(marker == 0xdecafbad, "animation reader must not consume the next record");

    Bytes puzzle{'I', 'P', 'U', 'Z'};
    append_dword(puzzle, 0);
    append_dword(puzzle, 0x81234567);
    append_dword(puzzle, 0xf1234567);
    append_word(puzzle, static_cast<WORD>(-9));
    for (const std::string value : {"request", "", "objective", "briefing", "extra"}) {
        append_word(puzzle, static_cast<WORD>(value.empty() ? 0 : value.size() + 1));
        if (!value.empty()) text(puzzle, value);
    }
    append_word(puzzle, static_cast<WORD>(-292));
    const auto puzzleEnd = puzzle.size();
    append_dword(puzzle, 0xdecafbad);
    write(assets / "puzzle.bin", puzzle);
    CFile puzzleFile((assets / "puzzle.bin").u8string().c_str(), CFile::modeRead);
    Puzzle record;
    record.read(&puzzleFile);
    check(record.type == 0x81234567 && record.flags == 0xf1234567 && record.value == -9 &&
              record.id == -292 && record.requestText == "request" &&
              record.completionText.IsEmpty() && record.objectiveText == "objective" &&
              record.briefingText == "briefing" && record.extraText == "extra" &&
              puzzleFile.GetPosition() == puzzleEnd,
          "IPUZ reader must retain DWORD fields, signed words, and all five text boundaries");
    puzzleFile.Read(&marker, sizeof marker);
    check(marker == 0xdecafbad, "puzzle reader must preserve the following record");

    Tile first, second;
    CObArray tiles;
    tiles.Add(&first);
    tiles.Add(&second);
    actor.initialize(0, 1);
    actor.slots[1] = 1;
    check(actor.selectDirectionFrame(-1, 0, &tiles, 0) == &second && actor.currentTileId == 1,
          "missing directional frames must keep the original center-frame fallback");
    actor.currentTileId = 87;
    check(actor.selectFrame(1, 0, -1, 0, &tiles) == nullptr && actor.currentTileId == 87,
          "sequence selection must not invent a fallback or change the cached tile");
}

class WinGCanvas
{
  public:
    WinGCanvas(int width, int height)
    {
        struct {
            BITMAPINFOHEADER header;
            RGBQUAD colors[256];
        } format{};
        check(WinGRecommendDIBFormat(reinterpret_cast<BITMAPINFO *>(&format)),
              "portable WinG format");
        format.header.biWidth = width;
        format.header.biHeight = -height;
        for (int i = 0; i < 256; ++i)
            format.colors[i] = {BYTE(i), BYTE(i), BYTE(i), 0};
        dc = WinGCreateDC();
        check(dc != nullptr, "WinG memory DC");
        bitmap = WinGCreateBitmap(dc, reinterpret_cast<BITMAPINFO *>(&format), &bits);
        if (!bitmap) {
            DeleteDC(dc);
            throw std::runtime_error("WinG memory bitmap");
        }
        SelectObject(dc, bitmap);
        check(MfxGetDCDib(dc, &view), "WinG and GDI must share one bitmap");
    }
    ~WinGCanvas()
    {
        DeleteDC(dc);
        DeleteObject(bitmap);
    }
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    void *bits = nullptr;
    MFXDIB view{};
};

void wing_bridge()
{
    WinGCanvas source(5, 2), dest(8, 4);
    check(source.view.nWidth == 5 && MfxDIBPitch(&source.view) == 8 &&
              source.bits == WinGGetDIBPointer(source.bitmap, nullptr),
          "WinG direct pixels must preserve logical width and aligned GDI pitch");
    check(source.view.pPal[87].rgbRed == 87,
          "eight-bit biClrUsed zero must still initialize all 256 palette entries");
    source.view.pBits[0] = 7;
    source.view.pBits[8] = 99;
    check(WinGBitBlt(dest.dc, 2, 1, 1, 2, source.dc, 0, 0) && dest.view.pBits[10] == 7 &&
              dest.view.pBits[18] == 99,
          "WinG blits must use actual DIB row pitch");
    const RGBQUAD color{13, 17, 23, 0};
    check(WinGSetDIBColorTable(source.dc, 42, 1, &color) == 1 &&
              source.view.pPal[42].rgbBlue == 13 && source.view.pPal[42].rgbRed == 23,
          "WinG palette updates must reach the live GDI bitmap");
    BITMAPINFO unsupported{};
    unsupported.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    unsupported.bmiHeader.biWidth = 5;
    unsupported.bmiHeader.biHeight = -2;
    unsupported.bmiHeader.biPlanes = 1;
    unsupported.bmiHeader.biBitCount = 24;
    void *bits = reinterpret_cast<void *>(1);
    check(!WinGCreateBitmap(source.dc, &unsupported, &bits) && !bits,
          "unsupported WinG formats must fail without stale pixel output");
}

void original_bitmap_operations()
{
    static_assert(offsetof(GameBitmapSurface, colors) ==
                  offsetof(GameBitmapSurface, info) + sizeof(BITMAPINFOHEADER));
    GameBitmapSurface bitmap(64, 8);
    check(bitmap.pixels && bitmap.pixels == bitmap.dibPixels(), "original Indy WinG construction");
    unsigned char source[21];
    for (int i = 0; i < 21; ++i)
        source[i] = static_cast<unsigned char>(i + 1);
    bitmap.clear(0xcc);
    bitmap.copyPixels(source, 5, 3, 7, 3, 2);
    for (int row = 0; row < 8; ++row)
        for (int column = 0; column < 64; ++column) {
            const auto expected = row >= 2 && row < 5 && column >= 3 && column < 8
                                      ? source[(row - 2) * 7 + column - 3]
                                      : 0xcc;
            check(bitmap.pixels[row * 64 + column] == expected,
                  "Indy copy must keep requested width and independent source stride");
        }
    bitmap.clear(0xcc);
    bitmap.copyPixels(source, 5, 3, 7, 62, 7);
    check(bitmap.pixels[7 * 64 + 62] == 1 && bitmap.pixels[7 * 64 + 63] == 2 &&
              bitmap.pixels[7 * 64 + 61] == 0xcc,
          "Indy copy must retain right/bottom clipping");
    const unsigned char transparent[]{0, 1, 255, 128};
    bitmap.clear(0xcc);
    bitmap.copyTransparent(transparent, 4, 1, 3, 2, -1);
    check(bitmap.pixels[2 * 64 + 5] == 255, "signed negative keys must not match unsigned pixels");
    bitmap.copyTransparent(transparent, 4, 1, 3, 3, 0);
    check(bitmap.pixels[3 * 64 + 3] == 0xcc && bitmap.pixels[3 * 64 + 4] == 1,
          "zero-key transparency must preserve destination pixels");
    GameBitmapSurface signedOverflow(256, 128);
    check(signedOverflow.pixels && signedOverflow.info.biSizeImage == 0xffff8000,
          "image size must preserve original signed Win16 multiplication overflow");
    GameBitmapSurface large(576, 576);
    large.clear(73);
    check(large.info.biSizeImage == 4096 && large.pixels[576 * 576 - 1] == 73,
          "flat bitmap storage must cover the full surface despite wrapped biSizeImage");
    GameBitmapSurface invalid(0, 8);
    check(!invalid.dc && !invalid.bitmap && !invalid.palette && !invalid.pixels,
          "failed WinG construction must release handles exactly once");
}
} // namespace

int main()
{
    const auto root = std::filesystem::temp_directory_path() /
                      ("oda-indy-platform-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        std::filesystem::create_directories(root / "assets");
        {
            MfxRuntimeScope paths(root / "assets", root / "state", "DESKADV.EXE");
            record_widths(root / "assets");
            wing_bridge();
            original_bitmap_operations();
        }
        std::filesystem::remove_all(root);
        std::cout << "Indy Win16 records, bitmap operations, and portable WinG passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::error_code cleanup;
        std::filesystem::remove_all(root, cleanup);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
