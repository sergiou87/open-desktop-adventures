#include "installations.h"
#include "indy_runtime.h"
#include "yoda_runtime.h"
#include "setup_app.h"

#include "sdl_host.h"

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
        if (argc != 4 && argc != 5)
            throw std::runtime_error(
                "Usage: native_engine_tests indydesk|yodesk ORIGINAL_FOLDER STATE_FOLDER");
        const std::string name = argv[1];
        if (name != "indydesk" && name != "yodesk")
            throw std::runtime_error("Unknown native test engine");
        if (AfxGetApp() || MfxRootWnd())
            throw std::runtime_error("Engine activated before selection");
        if (!oda::sdl::initialize_video()) throw std::runtime_error(SDL_GetError());
        SdlLifetime sdl;
        const auto game = name == "indydesk" ? oda::Game::indydesk : oda::Game::yodesk;
        auto installation = oda::verify_installation(game, std::filesystem::u8path(argv[2]));
        const auto state = std::filesystem::absolute(std::filesystem::u8path(argv[3]));
        oda::GameSetup setup(game == oda::Game::indydesk
                                 ? oda::GamePaths{installation.directory, {}}
                                 : oda::GamePaths{{}, installation.directory});
        bool opened = false, drawingRestored = true;
        const bool folders = argc == 5;
        if (folders) {
            oda::set_ui_mode(std::string(argv[4]) == "folders-console" ? oda::UiMode::console
                                                                       : oda::UiMode::desktop);
            MfxSetGameFoldersHandler([&] {
                opened = true;
                bool found = false;
                for (int top = 0; top < MfxMenuTopCount(); ++top)
                    for (int item = 0; item < MfxMenuItemCount(top); ++item)
                        if (MfxMenuItemCommand(top, item) == MFX_ID_GAME_FOLDERS) {
                            if (MfxMenuTopText(top) != "Options" &&
                                MfxMenuTopText(top) != "Opciones")
                                throw std::runtime_error("Game folders is outside Options");
                            if (item != 0 || MfxMenuItemCount(top) < 4 ||
                                MfxMenuItemCommand(top, 1) != MFX_ID_DISPLAY_OPTIONS ||
                                MfxMenuItemCommand(top, 2) != 0 ||
                                !MfxMenuItemText(top, 2).IsEmpty())
                                throw std::runtime_error(
                                    "Game folders and Display options must be first, followed by a separator");
                            found = true;
                        }
                if (!found) throw std::runtime_error("Game folders is missing from Options");
                const auto module = MfxModulePath();
                const auto root = MfxRootWnd();
                const auto dc = MfxScreenDC();
                const auto textColor = ::SetTextColor(dc, RGB(0, 0, 0));
                ::SetTextColor(dc, textColor);
                const auto backgroundMode = ::SetBkMode(dc, TRANSPARENT);
                ::SetBkMode(dc, backgroundMode);
                for (const bool down : {true, false}) {
                    SDL_Event event{};
#if ODA_SDL_VERSION == 2
                    event.type = down ? SDL_KEYDOWN : SDL_KEYUP;
                    event.key.keysym.sym = SDLK_ESCAPE;
#else
                    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
                    event.key.key = SDLK_ESCAPE;
#endif
                    if (SDL_PushEvent(&event) != 1) throw std::runtime_error(SDL_GetError());
                }
                if (oda::edit_game_setup(setup, state / "folders.cfg", game) ||
                    MfxRootWnd() != root || MfxModulePath() != module || g_mfxModalDepth)
                    throw std::runtime_error("Folder editor did not resume the same engine");
                drawingRestored = ::SetTextColor(dc, textColor) == textColor &&
                                  ::SetBkMode(dc, backgroundMode) == backgroundMode;
                ::PostQuitMessage(0);
                return false;
            });
        }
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
        MfxSetGameFoldersHandler({});
        if (folders && !opened) throw std::runtime_error("Engine did not open Game folders");
        if (!drawingRestored)
            throw std::runtime_error("Game folders changed the inventory drawing color or mode");
        if (AfxGetApp() || MfxRootWnd() || !MfxModulePath().empty())
            throw std::runtime_error("Native engine retained application/window/path state");
        return result;
    } catch (const std::exception &error) {
        std::cerr << "Native engine check: " << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return oda::sdl::run_app(argc, argv, run_test); }
