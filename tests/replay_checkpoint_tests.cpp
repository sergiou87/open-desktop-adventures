#include "replay_checkpoints.h"

#include <array>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>

#include <afxwin.h>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
} // namespace

int main()
{
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    try {
        dc = CreateCompatibleDC(nullptr);
        struct {
            BITMAPINFOHEADER header;
            RGBQUAD colors[256];
        } info{};
        info.header.biSize = sizeof(BITMAPINFOHEADER);
        info.header.biWidth = 2;
        info.header.biHeight = -2;
        info.header.biPlanes = 1;
        info.header.biBitCount = 8;
        void *storage = nullptr;
        bitmap = CreateDIBSection(dc, reinterpret_cast<const BITMAPINFO *>(&info), DIB_RGB_COLORS,
                                  &storage, nullptr, 0);
        check(dc && bitmap && storage, "synthetic checkpoint framebuffer");
        SelectObject(dc, bitmap);
        auto *pixels = static_cast<unsigned char *>(storage);
        const std::array<unsigned char, 8> original{1, 2, 0, 0, 3, 4, 0, 0};
        std::memcpy(pixels, original.data(), original.size());
        std::array<RGBQUAD, 256> palette{};
        palette[1].rgbRed = 23;
        check(SetDIBColorTable(dc, 0, 256, palette.data()) == 256, "synthetic checkpoint palette");
        std::vector<std::uint8_t> save{1, 2, 3, 4, 5, 6, 7, 8};
        const auto capture = [&] {
            std::ostringstream text;
            oda::test::ReplayCheckpoints recorder(text);
            recorder.checkpoint("synthetic", dc, &save, 2);
            return text.str();
        };
        mfx_srand(0x87654321u);
        const auto reference = capture();
        check(MfxGetRandomState() == 0x87654321u, "checkpoint must not advance the RNG");
        const std::vector<std::uint8_t> canonical_frame{2, 0, 0, 0, 2, 0, 0, 0, 1, 2, 3, 4};
        check(reference.find("frame-indexed-sha256 " + oda::sha256_bytes(canonical_frame)) !=
                  std::string::npos,
              "frame hash must encode dimensions and logical pixels without row padding");
        pixels[2] = pixels[3] = pixels[6] = pixels[7] = 0xff;
        palette[1].rgbReserved = 0xff;
        SetDIBColorTable(dc, 0, 256, palette.data());
        save[2] = save[3] = save[4] = save[5] = 0xff;
        check(capture() == reference,
              "padding, reserved palette bytes and elapsed time must not affect checkpoints");
        save[6] ^= 1;
        check(capture() != reference, "non-elapsed save changes must affect checkpoints");
        save[6] ^= 1;
        pixels[0] ^= 1;
        check(capture() != reference, "visible pixel changes must affect checkpoints");
        pixels[0] ^= 1;
        palette[1].rgbBlue = 17;
        SetDIBColorTable(dc, 0, 256, palette.data());
        check(capture() != reference, "visible palette changes must affect checkpoints");
        bool rejected = false;
        try {
            std::ostringstream text;
            oda::test::ReplayCheckpoints recorder(text);
            recorder.checkpoint("invalid-elapsed", dc, &save, save.size() - 3);
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected, "invalid elapsed offsets must fail instead of hiding other save fields");
        DeleteDC(dc);
        DeleteObject(bitmap);
        std::cout << "Canonical replay checkpoint checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        if (dc) DeleteDC(dc);
        if (bitmap) DeleteObject(bitmap);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
