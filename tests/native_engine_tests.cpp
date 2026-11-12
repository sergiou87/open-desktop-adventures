#include "installations.h"
#include "indy_runtime.h"
#include "yoda_runtime.h"

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include <mfxruntime.h>
#include "mfxwnd.h"

namespace
{
struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};

int run_test(int argc, char **argv)
{
    try {
        if (argc != 4)
            throw std::runtime_error(
                "Usage: native_engine_tests indydesk|yodesk ORIGINAL_FOLDER STATE_FOLDER");
        const std::string name = argv[1];
        if (name != "indydesk" && name != "yodesk")
            throw std::runtime_error("Unknown native test engine");
        if (AfxGetApp() || MfxRootWnd())
            throw std::runtime_error("Engine activated before selection");
        if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
        SdlLifetime sdl;
        const auto game = name == "indydesk" ? oda::Game::indydesk : oda::Game::yodesk;
        auto installation = oda::verify_installation(game, std::filesystem::u8path(argv[2]));
        const auto state = std::filesystem::absolute(std::filesystem::u8path(argv[3]));
        int result = 1;
        if (game == oda::Game::indydesk) {
#ifdef ODA_HAS_INDY_ENGINE
            result = oda::run_indy(std::move(installation), state);
#else
            throw std::runtime_error("Indy is disabled in this test build");
#endif
        } else {
#ifdef ODA_HAS_YODA_ENGINE
            result = oda::run_yoda(std::move(installation), state);
#else
            throw std::runtime_error("Yoda is disabled in this test build");
#endif
        }
        if (AfxGetApp() || MfxRootWnd() || !MfxModulePath().empty())
            throw std::runtime_error("Native engine retained application/window/path state");
        return result;
    } catch (const std::exception &error) {
        std::cerr << "Native engine check: " << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return SDL_RunApp(argc, argv, run_test, nullptr); }
