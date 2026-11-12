#include "sdl_host.h"
#include <SDL3_native_midi/SDL_native_midi.h>
#include <mfxplat.h>

#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(std::string(message) + ": " + SDL_GetError());
}

int run_tests(int argc, char **argv)
{
    const auto root = std::filesystem::temp_directory_path() /
                      ("oda-sdl3-midi-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto synthetic = root / "synthetic.mid";
    const auto invalid = root / "invalid.mid";
    void *music = nullptr, *other = nullptr;
    bool missingDevice = false;
    try {
        check(argc == 1 || ((argc == 2 || argc == 3) && !std::strcmp(argv[1], "--play")),
              "Usage: sdl3_native_midi_tests [--play [MIDI_FILE]]");
        std::filesystem::create_directories(root);
        const unsigned char midi[]{'M',  'T', 'h', 'd', 0,    0,  0, 6, 0,    0,    0,    1, 0,
                                   96,   'M', 'T', 'r', 'k',  0,  0, 0, 15,   0,    0xc0, 0, 0,
                                   0x90, 60,  64,  96,  0x80, 60, 0, 0, 0xff, 0x2f, 0};
        {
            std::ofstream file(synthetic, std::ios::binary);
            file.write(reinterpret_cast<const char *>(midi), sizeof midi);
            check(bool(file), "writing synthetic MIDI");
            std::ofstream bad(invalid, std::ios::binary);
            bad << "not a MIDI file";
            check(bool(bad), "writing invalid MIDI fixture");
        }
        check(!MfxSndPlatMusicLoad(synthetic.u8string().c_str()) &&
                  MfxSndPlatMusicPlay(nullptr) != 0,
              "closed backend must reject music operations");
        check(SDL_Init(SDL_INIT_AUDIO), "host audio initialization");
        for (int attempt = 0; attempt < 2; ++attempt) {
            check(MfxSndPlatOpen() == 1 && MfxSndPlatOpen() == 1,
                  "audio startup must be idempotent");
            const auto path = argc > 2 ? std::filesystem::u8path(argv[2]) : synthetic;
            music = MfxSndPlatMusicLoad(path.u8string().c_str());
#ifdef SDL_PLATFORM_MACOS
            check(music, "native macOS MIDI load without a SoundFont");
#else
            if (argc > 1) check(music, "native MIDI device unavailable for requested playback");
#endif
            missingDevice |= !music;
            if (music) {
                check(!MfxSndPlatMusicLoad(invalid.u8string().c_str()) &&
                          !MfxSndPlatMusicLoad((root / "missing.mid").u8string().c_str()),
                      "invalid and missing MIDI files must report failure");
                if (argc > 1) {
                    check(MfxSndPlatMusicPlay(music) == 0 && NativeMidi_Active(),
                          "native MIDI start");
                    other = MfxSndPlatMusicLoad(synthetic.u8string().c_str());
                    check(other, "loading a second MIDI while another plays");
                    MfxSndPlatMusicFree(other);
                    other = nullptr;
                    check(NativeMidi_Active(), "freeing an inactive song must not halt playback");
                    SDL_Delay(argc > 2 ? 2000 : 100);
                    MfxSndPlatMusicHalt();
                    check(!NativeMidi_Active(), "native MIDI stop");
                    check(MfxSndPlatMusicPlay(music) == 0 && NativeMidi_Active(),
                          "native MIDI restart");
                    SDL_Delay(argc > 2 ? 100 : 750);
                    if (argc <= 2)
                        check(!NativeMidi_Active(),
                              "native MIDI must play once, without an extra loop");
                    MfxSndPlatMusicHalt();
                }
                MfxSndPlatMusicFree(music);
                music = nullptr;
            }
            MfxSndPlatClose();
            MfxSndPlatClose();
            check(SDL_WasInit(SDL_INIT_AUDIO) == SDL_INIT_AUDIO,
                  "native music teardown must preserve host SDL audio");
        }
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        check(SDL_WasInit(0) == 0, "native MIDI backend must balance SDL references");
        SDL_Quit();
        std::filesystem::remove(synthetic);
        std::filesystem::remove(invalid);
        std::filesystem::remove(root);
        std::cout << "SDL3 native MIDI ownership and transport checks passed\n";
        if (missingDevice) std::cout << "MIDI checks skipped: no OS MIDI device available\n";
        return missingDevice ? 77 : 0;
    } catch (const std::exception &error) {
        if (other) MfxSndPlatMusicFree(other);
        if (music) MfxSndPlatMusicFree(music);
        MfxSndPlatClose();
        SDL_Quit();
        std::error_code cleanup;
        std::filesystem::remove(synthetic, cleanup);
        std::filesystem::remove(invalid, cleanup);
        std::filesystem::remove(root, cleanup);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return oda::sdl::run_app(argc, argv, run_tests); }
