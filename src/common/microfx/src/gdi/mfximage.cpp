#include <microfx.h>

COLORREF MfxCompositeImagePixel(const MFXIMG* image, size_t pixel, COLORREF background)
{
    COLORREF source;
    if (image->bMonochrome) {
        source = image->pIdx[pixel] ? RGB(255, 255, 255) : RGB(0, 0, 0);
    } else {
        const auto& color = image->pPal[image->pIdx[pixel]];
        source = RGB(color.rgbRed, color.rgbGreen, color.rgbBlue);
    }
    if (!image->pMask) return source;
    return ((image->pMask[pixel] ? background : 0) ^ source) & 0x00ffffffu;
}
