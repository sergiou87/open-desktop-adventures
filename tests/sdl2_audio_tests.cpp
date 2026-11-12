#include "sdl_host.h"
#include <SDL_mixer.h>
#include <mfxplat.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
int SDLCALL capture_window(void *data, SDL_Event *event)
{
    if (event->type == SDL_WINDOWEVENT && event->window.event == SDL_WINDOWEVENT_SHOWN)
        static_cast<std::atomic<Uint32> *>(data)->store(event->window.windowID);
    return 1;
}

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(std::string(message) + ": " + SDL_GetError());
}

int run_tests(int argc, char **argv)
{
    const auto root =
        std::filesystem::temp_directory_path() /
        ("oda-midi-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    void *music = nullptr;
    bool missingNativeDevice = false;
    std::atomic<Uint32> windowId{};
    try {
        check(argc == 1 || ((argc == 2 || argc == 3) && !std::strcmp(argv[1], "--play")),
              "Usage: sdl2_audio_tests [--play [MIDI_FILE]]");
        std::filesystem::create_directories(root);
        const unsigned char midi[]{'M',  'T', 'h', 'd', 0,    0,  0, 6, 0,    0,    0,    1, 0,
                                   96,   'M', 'T', 'r', 'k',  0,  0, 0, 15,   0,    0xc0, 0, 0,
                                   0x90, 60,  64,  96,  0x80, 60, 0, 0, 0xff, 0x2f, 0};
        const auto synthetic = root / "synthetic.mid";
        {
            std::ofstream file(synthetic, std::ios::binary);
            file.write(reinterpret_cast<const char *>(midi), sizeof midi);
            check(bool(file), "writing synthetic MIDI");
        }
        check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) == 0, "host SDL initialization");
        SDL_AddEventWatch(capture_window, &windowId);
        for (int attempt = 0; attempt < 2; ++attempt) {
            check(MfxPlatInit("Synthetic SDL2 engine", 32, 32, 1) == 1, "SDL2 video startup");
            check(MfxSndPlatOpen() == 1, "SDL2 mixer startup");
            check(!Mix_HasMusicDecoder("FLUIDSYNTH") && !Mix_HasMusicDecoder("TIMIDITY"),
                  "bank-free build must not select a software-bank decoder");
#ifdef ODA_EXPECT_NATIVE_MIDI
            const bool native = Mix_HasMusicDecoder("NATIVEMIDI") == SDL_TRUE;
#ifdef __APPLE__
            check(native, "OS-native MIDI decoder must be compiled in");
#else
            if (argc > 1) check(native, "no native MIDI device is available for playback");
#endif
            missingNativeDevice |= !native;
            if (native) {
                const auto path = argc > 2 ? std::filesystem::u8path(argv[2]) : synthetic;
                music = MfxSndPlatMusicLoad(path.u8string().c_str());
                check(music, "native MIDI load without a supplied SoundFont");
                if (argc > 1 && !std::strcmp(argv[1], "--play")) {
                    check(MfxSndPlatMusicPlay(music) == 0 && Mix_PlayingMusic(),
                          "native MIDI start");
                    SDL_Delay(argc > 2 ? 2000 : 100);
                    MfxSndPlatMusicHalt();
                    check(!Mix_PlayingMusic(), "native MIDI stop");
                    check(MfxSndPlatMusicPlay(music) == 0, "native MIDI restart");
                    SDL_Delay(argc > 2 ? 100 : 750);
                    if (argc <= 2)
                        check(!Mix_PlayingMusic(), "MIDI must play once, not repeat unexpectedly");
                    MfxSndPlatMusicHalt();
                }
                MfxSndPlatMusicFree(music);
                music = nullptr;
            }
#endif
            std::array<unsigned char, 8> pixels{};
            std::array<RGBQUAD, 256> palette{};
            palette[1] = {255, 255, 255, 0};
            const auto original = pixels;
            MFXDIB frame{2, 2, pixels.data(), palette.data(), 4};
            const unsigned char bit[]{1}, mask[]{1};
            MFXIMG cursor{1, 1, 0, 0, 0, bit, mask, palette.data(), 1};
            MfxPlatSetCursor(MFXPLAT_CURSOR_IMAGE, &cursor, &cursor, 0, 0);
            MfxPlatPresent(&frame, 1, 1);
            check(pixels == original, "SDL2 cursor must not modify game pixels");
            SDL_PumpEvents();
            auto *window = SDL_GetWindowFromID(windowId.load());
            check(window, "observing the synthetic game window");
            auto *surface = SDL_GetWindowSurface(window);
            auto *captured =
                surface ? SDL_ConvertSurfaceFormat(surface, SDL_PIXELFORMAT_ARGB8888, 0) : nullptr;
            check(captured, "reading the SDL2 window framebuffer");
            bool exact = true;
            for (int y = 0; y < captured->h; ++y) {
                const auto *row = reinterpret_cast<const Uint32 *>(
                    static_cast<const unsigned char *>(captured->pixels) + y * captured->pitch);
                for (int x = 0; x < captured->w; ++x)
                    exact &= row[x] == (x >= captured->w / 2 && y >= captured->h / 2 ? 0xffffffffu
                                                                                     : 0xff000000u);
            }
            SDL_FreeSurface(captured);
            check(exact, "SDL2 cursor inversion must scale with the frame");
            MfxSndPlatClose();
            MfxPlatShutdown();
            MfxSndPlatClose();
            MfxPlatShutdown();
            check(SDL_WasInit(SDL_INIT_VIDEO | SDL_INIT_AUDIO) == (SDL_INIT_VIDEO | SDL_INIT_AUDIO),
                  "backend teardown must preserve host SDL references");
        }
        SDL_DelEventWatch(capture_window, &windowId);
        SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
        check(SDL_WasInit(0) == 0, "SDL2 backend references must be balanced");
        SDL_Quit();
        std::filesystem::remove(synthetic);
        std::filesystem::remove(root);
        std::cout << "SDL2 audio and lifetime checks passed\n";
        if (missingNativeDevice)
            std::cout << "Native MIDI checks skipped: no OS MIDI device is available\n";
        return missingNativeDevice ? 77 : 0;
    } catch (const std::exception &error) {
        if (music) MfxSndPlatMusicFree(music);
        SDL_DelEventWatch(capture_window, &windowId);
        MfxSndPlatClose();
        MfxPlatShutdown();
        SDL_Quit();
        std::error_code cleanup;
        std::filesystem::remove(root / "synthetic.mid", cleanup);
        std::filesystem::remove(root, cleanup);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return oda::sdl::run_app(argc, argv, run_tests); }
