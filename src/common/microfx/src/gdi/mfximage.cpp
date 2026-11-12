#include <microfx.h>
#include <algorithm>
#include <cstdint>

COLORREF MfxCompositeImagePixel(const MFXIMG *image, size_t pixel, COLORREF background)
{
    COLORREF source;
    if (image->bMonochrome) {
        source = image->pIdx[pixel] ? RGB(255, 255, 255) : RGB(0, 0, 0);
    } else {
        const auto &color = image->pPal[image->pIdx[pixel]];
        source = RGB(color.rgbRed, color.rgbGreen, color.rgbBlue);
    }

    if (!image->pMask) return source;
    return ((image->pMask[pixel] ? background : 0) ^ source) & 0x00ffffffu;
}

void MfxCompositeImageArgb(const MFXIMG *image, void *pixels, int width, int height, int pitch,
                           int x, int y)
{
    const auto left = std::max<std::int64_t>(0, x);
    const auto top = std::max<std::int64_t>(0, y);
    const auto right = std::min<std::int64_t>(width, std::int64_t(x) + image->nWidth);
    const auto bottom = std::min<std::int64_t>(height, std::int64_t(y) + image->nHeight);
    for (auto row = top; row < bottom; ++row) {
        auto *destination = reinterpret_cast<DWORD *>(static_cast<unsigned char *>(pixels) +
                                                      std::size_t(row) * pitch);
        for (auto column = left; column < right; ++column) {
            const auto background = destination[column];
            const auto color = MfxCompositeImagePixel(
                image, std::size_t(row - y) * image->nWidth + std::size_t(column - x),
                RGB((background >> 16) & 255, (background >> 8) & 255, background & 255));
            destination[column] = (background & 0xff000000u) | (GetRValue(color) << 16) |
                                  (GetGValue(color) << 8) | GetBValue(color);
        }
    }
}
