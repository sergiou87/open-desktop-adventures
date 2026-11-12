#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <mfxplat.h>

#include <iostream>
#include <stdexcept>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(std::string(message) + ": " + SDL_GetError());
}

int run_tests(int, char **)
{
    constexpr auto subsystems = SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD;
    try {
        check(SDL_Init(subsystems), "Host SDL initialization");
        for (int attempt = 0; attempt < 2; ++attempt) {
            check(MfxPlatInit("Synthetic in-process engine", 32, 32, 1) == 1, "Game video startup");
            char selected[] = "old";
            check(MfxPlatShowFileDialog(0, ".", "WLD", "SAVE.WLD", nullptr, 0) ==
                          MFXPLAT_FILE_DIALOG_ERROR &&
                      MfxPlatShowFileDialog(0, ".", "WLD", "SAVE.WLD", selected, 0) ==
                          MFXPLAT_FILE_DIALOG_ERROR,
                  "invalid native picker output storage must fail before showing a panel");
            check(MfxSndPlatOpen() == 1, "Game audio startup");
            MfxSndPlatClose();
            MfxPlatShutdown();
            MfxSndPlatClose();
            MfxPlatShutdown();
            check(SDL_WasInit(subsystems) == subsystems,
                  "Engine shutdown must not shut down the host's SDL subsystems");
        }
        SDL_QuitSubSystem(subsystems);
        check(SDL_WasInit(0) == 0, "Engine subsystem references must be balanced");
        SDL_Quit();
        std::cout << "In-process SDL subsystem ownership passed\n";
        return 0;
    } catch (const std::exception &error) {
        MfxSndPlatClose();
        MfxPlatShutdown();
        SDL_Quit();
        std::cerr << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return SDL_RunApp(argc, argv, run_tests, nullptr); }
