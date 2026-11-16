#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <mfxplat.h>

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
void check(bool value, const std::string &message)
{
    if (!value) throw std::runtime_error(message + ": " + SDL_GetError());
}

SDL_Window *window()
{
    int count = 0;
    SDL_Window **windows = SDL_GetWindows(&count);
    SDL_Window *result = windows && count == 1 ? windows[0] : nullptr;
    SDL_free(windows);
    return result;
}

void present(int width, int height)
{
    std::vector<unsigned char> bits(width * height, 1);
    RGBQUAD palette[256]{};
    palette[1] = {255, 255, 255, 0};
    MFXDIB frame{};
    frame.nWidth = width;
    frame.nHeight = height;
    frame.pBits = bits.data();
    frame.pPal = palette;
    MfxPlatPresent(&frame, -100, -100);
}

bool white(int x, int y)
{
    Uint8 r{}, g{}, b{}, a{};
    check(SDL_ReadSurfacePixel(SDL_GetWindowSurface(window()), x, y, &r, &g, &b, &a),
          "reading presented pixel");
    return r == 255 && g == 255 && b == 255;
}

POINT pointer_at(float x, float y)
{
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.windowID = SDL_GetWindowID(window());
    event.motion.x = x;
    event.motion.y = y;
    check(SDL_PushEvent(&event), "queue pointer");
    MFXPLATEVENT translated{};
    for (int i = 0; i < 64; ++i)
        if (MfxPlatPollEvent(&translated) && translated.nType == MFXPLAT_EV_MOUSEMOVE)
            return {translated.x, translated.y};
    throw std::runtime_error("pointer event was not translated");
}
} // namespace

int main()
{
    try {
        constexpr int width = 64, height = 36;
        MfxPlatSetFullscreen(1);
        check(MfxPlatInit("Fullscreen letterbox", width, height, 2) == 1, "fullscreen startup");
        check(MfxPlatGetFullscreen() == 1, "fullscreen requested");
        SDL_Surface *surface = SDL_GetWindowSurface(window());
        check(surface && surface->w > width * 2 && surface->h > height * 2,
              "fullscreen window must cover the display");
        present(width, height);
        int scale = surface->w / width;
        if (surface->h / height < scale) scale = surface->h / height;
        const int left = (surface->w - width * scale) / 2, top = (surface->h - height * scale) / 2;
        check(left > 0 || top > 0, "display aspect must leave a letterbox for this fixture");
        check(white(left, top) && white(left + width * scale - 1, top + height * scale - 1),
              "frame must fill its whole-pixel scaled, centered rectangle");
        check(!white(left > 0 ? left - 1 : left, top > 0 ? top - 1 : top),
              "letterbox borders must be black");
        int points = 0, pointsH = 0;
        SDL_GetWindowSize(window(), &points, &pointsH);
        const float ratio = (float)surface->w / points;
        const POINT inside =
            pointer_at((left + 5 * scale + 1) / ratio, (top + 7 * scale + 1) / ratio);
        check(inside.x == 5 && inside.y == 7, "pointer must map through the letterbox transform");

        MfxPlatSetFullscreen(0);
        present(width, height);
        surface = SDL_GetWindowSurface(window());
        check(surface && surface->w == width * 2 * (int)ratio,
              "leaving fullscreen must restore the 2x window");
        const POINT windowed = pointer_at(5 * 2 + 1, 7 * 2 + 1);
        check(windowed.x == 5 && windowed.y == 7, "windowed pointer mapping");
        MfxPlatShutdown();
        std::cout << "Fullscreen letterbox and pointer mapping passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        MfxPlatShutdown();
        return 1;
    }
}
