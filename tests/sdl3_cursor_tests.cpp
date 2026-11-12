#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <mfxplat.h>

#include <array>
#include <cstring>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(std::string(message) + ": " + SDL_GetError());
}

using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;

void check_frame(SDL_Window *window, SDL_Renderer *renderer,
                 const std::array<COLORREF, 15> &expected)
{
    Surface capture(renderer ? SDL_RenderReadPixels(renderer, nullptr) : nullptr,
                    SDL_DestroySurface);
    auto *surface = renderer ? capture.get() : SDL_GetWindowSurface(window);
    check(surface && surface->w == 10 && surface->h == 6, "scaled synthetic framebuffer");
    for (int y = 0; y < 6; ++y)
        for (int x = 0; x < 10; ++x) {
            Uint8 r{}, g{}, b{}, a{};
            check(SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a),
                  "reading presented cursor pixel");
            check(RGB(r, g, b) == expected[(y / 2) * 5 + x / 2],
                  "presented cursor must match exact AND/XOR pixels and scale");
        }
}

int run_tests(int argc, char **)
{
    SDL_Texture *target = nullptr;
    try {
        check(SDL_Init(SDL_INIT_VIDEO), "host video initialization");
        const auto hostVisibility = SDL_CursorVisible();
        const auto hostCursor = SDL_GetCursor();
        check(MfxPlatInit("Synthetic cursor composition", 5, 3, 2) == 1, "cursor video startup");
        int count{};
        std::unique_ptr<SDL_Window *, decltype(&SDL_free)> windows(SDL_GetWindows(&count),
                                                                   SDL_free);
        check(windows && count == 1, "one synthetic game window");
        auto *window = windows.get()[0];
        auto *renderer = SDL_GetRenderer(window);
        check(bool(renderer) == (argc > 1), "requested presentation path");
        if (renderer) {
            target = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
                                       10, 6);
            check(target && SDL_SetRenderTarget(renderer, target),
                  "persistent renderer target for pre-swap pixel inspection");
        }
        std::array<unsigned char, 24> bits{};
        bits.fill(1);
        for (int row = 0; row < 3; ++row)
            for (int padding = 5; padding < 8; ++padding)
                bits[row * 8 + padding] = 255;
        const auto originalBits = bits;
        std::array<RGBQUAD, 256> palette{};
        palette[1] = {0x56, 0x34, 0x12, 0};
        const auto originalPalette = palette;
        MFXDIB frame{5, 3, bits.data(), palette.data(), 8};
        constexpr auto background = RGB(0x12, 0x34, 0x56);
        std::array<COLORREF, 15> expected{};
        expected.fill(background);

        const unsigned char xorPlane[]{0, 1, 0, 1, 1, 0, 1, 0};
        const unsigned char andPlane[]{0, 0, 1, 1, 1, 1, 0, 0};
        const RGBQUAD reversedPalette[]{{255, 255, 255, 0}, {0, 0, 0, 0}};
        MFXIMG cursor{4, 2, 1, 1, 0, xorPlane, andPlane, reversedPalette, 1};
        MfxPlatSetCursor(MFXPLAT_CURSOR_IMAGE, &cursor, &cursor, 1, 1);
        MfxPlatPresent(&frame, 2, 2);
        expected[6] = RGB(0, 0, 0);
        expected[7] = RGB(255, 255, 255);
        expected[9] = RGB(0xed, 0xcb, 0xa9);
        expected[11] = RGB(0xed, 0xcb, 0xa9);
        expected[13] = RGB(255, 255, 255);
        expected[14] = RGB(0, 0, 0);
        check_frame(window, renderer, expected);

        MfxPlatPresent(&frame, 0, 0);
        expected.fill(background);
        expected[1] = RGB(255, 255, 255);
        expected[2] = RGB(0, 0, 0);
        check_frame(window, renderer, expected);

        const unsigned char colorIndices[]{0, 0};
        const unsigned char colorMask[]{1, 0};
        const RGBQUAD colorPalette[]{{0xf0, 0x0f, 0xa5, 0}};
        MFXIMG color{2, 1, 0, 0, 0, colorIndices, colorMask, colorPalette, 0};
        MfxPlatSetCursor(MFXPLAT_CURSOR_IMAGE, &color, &color, 0, 0);
        MfxPlatPresent(&frame, 4, 2);
        expected.fill(background);
        expected[14] = RGB(0xb7, 0x3b, 0xa6);
        check_frame(window, renderer, expected);

        const unsigned char solidIndex[]{1};
        const unsigned char solidMask[]{0};
        MFXIMG solid{1, 1, 0, 0, 0, solidIndex, solidMask, reversedPalette, 1};
        MfxPlatSetCursor(MFXPLAT_CURSOR_IMAGE, &solid, &solid, 0, 0);
        MfxPlatPresent(&frame, 0, 0);
        expected.fill(background);
        if (SDL_CursorVisible()) {
            check(SDL_GetCursor() && SDL_GetCursor() != SDL_GetDefaultCursor(),
                  "hardware image selection must not silently become the system arrow");
        } else {
            expected[0] = RGB(255, 255, 255);
        }
        check_frame(window, renderer, expected);

        for (const auto mode : {MFXPLAT_CURSOR_HIDDEN, MFXPLAT_CURSOR_SYSTEM}) {
            MfxPlatSetCursor(mode, nullptr, nullptr, 0, 0);
            MfxPlatPresent(&frame, 2, 2);
            expected.fill(background);
            check_frame(window, renderer, expected);
        }
        check(SDL_GetCursor() == SDL_GetDefaultCursor(),
              "system cursor mode must restore the default arrow after hardware images");
        check(bits == originalBits &&
                  !std::memcmp(palette.data(), originalPalette.data(), sizeof palette),
              "cursor presentation must not mutate game pixels, pitch padding, or palette");
        if (renderer) SDL_SetRenderTarget(renderer, nullptr);
        if (target) SDL_DestroyTexture(target);
        target = nullptr;
        MfxPlatShutdown();
        check(SDL_WasInit(SDL_INIT_VIDEO) == SDL_INIT_VIDEO,
              "host SDL must survive cursor teardown");
        check(SDL_GetCursor() == hostCursor && SDL_CursorVisible() == hostVisibility,
              "engine teardown must restore host cursor and visibility");
        SDL_Quit();
        std::cout << "Exact SDL cursor presentation passed\n";
        return 0;
    } catch (const std::exception &error) {
        if (target) SDL_DestroyTexture(target);
        MfxPlatShutdown();
        SDL_Quit();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return SDL_RunApp(argc, argv, run_tests, nullptr); }
