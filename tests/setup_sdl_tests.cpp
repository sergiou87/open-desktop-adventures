#include "setup_app.h"
#include "sdl_host.h"
#include "resource_fixtures.h"
#include <mfxfonts.h>
#include <mfxplat.h>

#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <thread>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
int run(int argc, char **argv)
{
    const auto root = std::filesystem::temp_directory_path() /
                      ("oda-setup-sdl-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                       "-" + std::to_string(std::random_device{}()));
    std::error_code creationError;
    if (!std::filesystem::create_directory(root, creationError)) {
        std::cerr << "Cannot create unique native setup fixture: " << creationError.message()
                  << '\n';
        return 1;
    }
    struct Cleanup {
        std::filesystem::path root;
        ~Cleanup()
        {
            oda::release_setup_window();
            SDL_Quit();
            std::error_code error;
            std::filesystem::remove_all(root, error);
            if (error)
                std::cerr << "Cannot clean native setup fixture: " << error.message() << '\n';
        }
    } cleanup{root};
    try {
        std::filesystem::create_directories(root / "originals");
        const auto exe = root / "originals" / "DESKADV.EXE";
        const auto bytes = resource_fixture::ne(2, {1});
        std::ofstream output(exe, std::ios::binary);
        output.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        output.close();
        const std::vector<oda::Edition> editions{
            {oda::Game::indydesk, "en", {{"DESKADV.EXE", bytes.size(), oda::sha256_bytes(bytes)}}}};
        check(oda::sdl::initialize_video(), "initialize native setup video");
        oda::set_ui_mode(argc > 1 && std::string(argv[1]) == "console" ? oda::UiMode::console
                                                                       : oda::UiMode::desktop);
        MfxInitializeFonts();
        for (const bool start : {false, true}) {
            oda::GameSetup setup(start ? oda::GamePaths{exe.parent_path(), {}} : oda::GamePaths{},
                                 editions);
            std::atomic<bool> done{false}, failed{false};
            std::thread input([&] {
                for (int i = 0; i < 50 && !done; ++i)
                    SDL_Delay(10);
                auto key = [&](SDL_Keycode key) {
                    for (const bool down : {true, false}) {
                        SDL_Event event{};
#if ODA_SDL_VERSION == 2
                        event.type = down ? SDL_KEYDOWN : SDL_KEYUP;
                        event.key.keysym.sym = key;
#else
                        event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
                        event.key.key = key;
#endif
                        if (SDL_PushEvent(&event) != 1) failed = true;
                    }
                };
                if (done) return;
                if (start) {
                    // Skip Choose Indy, Remove Indy and Choose Yoda where browsing is supported.
                    const int tabs = MfxPlatCanSelectFolder() ? 3 : 1;
                    for (int i = 0; i < tabs; ++i)
                        key(SDLK_TAB);
                    key(SDLK_RETURN);
                } else {
                    key(SDLK_ESCAPE);
                }
                for (int i = 0; i < 500 && !done; ++i)
                    SDL_Delay(10);
                if (!done) {
                    failed = true;
                    key(SDLK_ESCAPE);
                }
            });
            struct Join {
                std::atomic<bool> &done;
                std::thread &thread;
                ~Join()
                {
                    done = true;
                    if (thread.joinable()) thread.join();
                }
            } join{done, input};
            const auto configuration = root / "settings" / "games.cfg";
            const bool accepted = oda::run_game_setup(setup, configuration);
            done = true;
            input.join();
            check(!failed && accepted == start, "real SDL keyboard must cancel and start setup");
            check(std::filesystem::exists(configuration) == start,
                  "only successful native setup writes configuration");
            oda::release_setup_window();
        }
        std::cout << "Native setup window, keyboard input and configuration handoff passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return oda::sdl::run_app(argc, argv, run); }
