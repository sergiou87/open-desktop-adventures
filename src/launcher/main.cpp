#include "display_config.h"
#include "installations.h"
#include "options.h"
#include "game_setup.h"
#ifdef ODA_HAS_INDY_ENGINE
#include "indy_runtime.h"
#endif
#ifdef ODA_HAS_YODA_ENGINE
#include "yoda_runtime.h"
#endif
#ifdef ODA_HAS_GAME_PICKER
#include "picker/picker_app.h"
#endif
#include <microfx/include/mfxresources.h>
#include <microfx/include/mfxruntime.h>
#ifdef ODA_HAS_MICROFX_UI
#include "setup_app.h"
#include <microfx/include/mfxfonts.h>
extern "C" {
void MfxPlatSetFullscreen(int bOn);
int MfxPlatSupportsWindowMode(void);
int MfxPlatDefaultWindowMode(void);
int MfxPlatGetWindowMode(void);
void MfxPlatSetWindowMode(int nMode);
void MfxPlatGetResolution(int *pnWidth, int *pnHeight);
void MfxPlatSetResolution(int nWidth, int nHeight);
int MfxPlatGetScalingMode(void);
void MfxPlatSetScalingMode(int nMode);
int MfxPlatGetShowFps(void);
void MfxPlatSetShowFps(int bEnabled);
}
#endif

#include "sdl_host.h"

#ifdef __vita__
unsigned int _newlib_heap_size_user = 64 * 1024 * 1024;
#endif
#ifdef __PSP__
#include "psp_dev_server.h"
#include <pspkernel.h>
#include <pspmoduleinfo.h>
#include <psppower.h>
#ifdef ODA_PSP_DEV_SERVER
PSP_HEAP_SIZE_KB(-4096);
#else
PSP_HEAP_SIZE_KB(-2048);
#endif
PSP_MAIN_THREAD_STACK_SIZE_KB(512);
#endif

#include <iostream>
#include <memory>
#include <stdexcept>

namespace
{

int select_game()
{
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, oda::game_title(oda::Game::indydesk)},
        {0, 1, oda::game_title(oda::Game::yodesk)},
        {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, -1, "Cancel"}};
    const SDL_MessageBoxData dialog = {
        SDL_MESSAGEBOX_INFORMATION,
        nullptr,
        "Open Desktop Adventures",
#if defined(ODA_HAS_YODA_ENGINE) || defined(ODA_HAS_INDY_ENGINE)
        "Choose a game.\n\nNative engine bring-up; gameplay fidelity is still under verification.",
#else
        "Choose a game.\n\nNative game engines are disabled in this build.",
#endif
        3,
        buttons,
        nullptr};
    int choice = -1;
    if (!oda::sdl::show_message_box(&dialog, &choice))
        throw std::runtime_error(std::string("Cannot show game selection: ") + SDL_GetError());
    return choice;
}

struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};

#ifdef __PSP__
std::filesystem::path g_psp_eboot_dir;

int psp_exit_callback(int, int, void *)
{
    sceKernelExitGame();
    return 0;
}

int psp_callback_thread(SceSize, void *)
{
    const int cbid = sceKernelCreateCallback("ODA Exit Callback", psp_exit_callback, nullptr);
    if (cbid >= 0) sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

void psp_install_exit_callback()
{
    const int thid =
        sceKernelCreateThread("oda_exit_cb", psp_callback_thread, 0x11, 0xFA0, 0, nullptr);
    if (thid >= 0) sceKernelStartThread(thid, 0, nullptr);
}
#endif

std::filesystem::path console_data_root()
{
#if defined(__SWITCH__)
    return std::filesystem::path("sdmc:/switch/open-desktop-adventures");
#elif defined(__vita__)
    return std::filesystem::path("ux0:/data/open-desktop-adventures");
#elif defined(__PSP__)
    if (!g_psp_eboot_dir.empty()) return g_psp_eboot_dir;
    return std::filesystem::path("ms0:/PSP/GAME/open-desktop-adventures");
#else
    return {};
#endif
}

std::filesystem::path user_state(const char *name)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    const auto dir = console_data_root() / "state" / name;
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    return dir;
#else
    std::unique_ptr<char, decltype(&SDL_free)> preference(
        SDL_GetPrefPath("OpenDesktopAdventures", name), SDL_free);
    if (!preference)
        throw std::runtime_error(std::string("Cannot locate user data: ") + SDL_GetError());
    return std::filesystem::u8path(preference.get());
#endif
}

std::filesystem::path game_state(const oda::Installation &installation)
{
    std::string name = installation.game == oda::Game::indydesk ? "indydesk" : "yodesk";
    if (installation.language != "en") name += "-" + installation.language;
    return user_state(name.c_str());
}

#ifdef ODA_HAS_MICROFX_UI
// Closes a retained setup/picker window if no next application took it over.
struct HandedOffWindow {
    ~HandedOffWindow() { oda::release_setup_window(); }
};
#endif

#ifdef ODA_HAS_GAME_PICKER
// The in-window picker built from both games' art; the system dialog remains the fallback.
int pick_game(const std::vector<oda::Installation> &installations)
{
    oda::picker::PickerSetup setup;
    for (const auto &installation : installations) {
        if (installation.game == oda::Game::indydesk) {
            setup.indy_directory = installation.directory;
            setup.indy_language = oda::installation_language(installation);
        }
        if (installation.game == oda::Game::yodesk) {
            setup.yoda_directory = installation.directory;
            setup.yoda_resources = &installation.resources;
            setup.yoda_language = oda::installation_language(installation);
        }
    }
    oda::picker::Choice choice;
    try {
        setup.state_directory = user_state("picker");
        choice = oda::picker::run_game_picker(setup);
    } catch (const std::exception &error) {
        std::cerr << "open-desktop-adventures: game picker unavailable (" << error.what()
                  << "); using the system chooser.\n";
        return select_game();
    }
    if (choice == oda::picker::Choice::folders_changed) return -2;
    if (choice == oda::picker::Choice::quit) return -1;
    const auto game = choice == oda::picker::Choice::indy ? oda::Game::indydesk : oda::Game::yodesk;
    for (std::size_t index = 0; index < installations.size(); ++index)
        if (installations[index].game == game) return static_cast<int>(index);
    return -1;
}
#endif

int run_launcher(int argc, char **argv)
{
    try {
#ifdef __PSP__
        psp_install_exit_callback();
        scePowerSetClockFrequency(333, 333, 166);
        if (argc > 0 && argv && argv[0] && argv[0][0]) {
            const auto parent = std::filesystem::u8path(argv[0]).parent_path();
            if (!parent.empty()) g_psp_eboot_dir = parent;
        }
        oda::psp_dev::start((argc > 0 && argv && argv[0]) ? argv[0] : nullptr);
        oda::psp_dev::log("[boot] start\n");
#endif
        auto options = oda::parse_options(argc, argv);
        if (options.help) {
            std::cout << oda::usage();
            return 0;
        }
        const auto launcher_dir = user_state("launcher");
        const auto configuration = launcher_dir / "games.cfg";
#ifdef ODA_HAS_MICROFX_UI
        const auto display_configuration = launcher_dir / "display.cfg";
        const auto display =
            oda::load_display_config(display_configuration, MfxPlatDefaultWindowMode());
        oda::UiMode startup_ui = options.ui;
        if (!options.ui_explicit && MfxPlatSupportsWindowMode() && display.ui_mode)
            startup_ui = *display.ui_mode;
        oda::set_ui_mode(startup_ui);
        MfxPlatSetResolution(display.resolution_width, display.resolution_height);
        MfxPlatSetScalingMode(display.scaling_mode);
        MfxPlatSetShowFps(display.show_fps ? 1 : 0);
        MfxPlatSetWindowMode(display.window_mode);
        if (options.fullscreen) MfxPlatSetFullscreen(1);
        MfxSetDisplayOptionsSavedHandler([display_configuration]() {
            oda::DisplayConfig current;
            current.window_mode = MfxPlatGetWindowMode();
            MfxPlatGetResolution(&current.resolution_width, &current.resolution_height);
            current.scaling_mode = MfxPlatGetScalingMode();
            current.show_fps = MfxPlatGetShowFps() != 0;
            if (MfxPlatSupportsWindowMode()) current.ui_mode = oda::ui_mode();
            oda::save_display_config(display_configuration, current);
        });
        MfxInitializeFonts();
#ifdef __PSP__
        oda::psp_dev::log("[boot] fonts initialized\n");
#endif
#else
        oda::set_ui_mode(options.ui);
#endif
        const auto fixed_console = oda::fixed_console_game_directories();
        oda::GamePaths saved;
        std::string configuration_error;
        if (!options.indydesk || !options.yodesk) {
            if (fixed_console) {
                std::error_code ec;
                if (!options.indydesk && std::filesystem::is_directory(fixed_console->indydesk, ec))
                    saved.indydesk = std::filesystem::u8path(fixed_console->indydesk);
                if (!options.yodesk && std::filesystem::is_directory(fixed_console->yodesk, ec))
                    saved.yodesk = std::filesystem::u8path(fixed_console->yodesk);
            } else {
                try {
                    saved = oda::load_game_paths(configuration);
                } catch (const std::exception &error) {
                    if (options.verify) throw;
                    configuration_error = error.what();
                    std::cerr << "open-desktop-adventures: " << configuration_error << '\n';
                }
            }
        }
        oda::GameSetup setup(oda::resolve_game_paths(options, saved), oda::known_editions(),
                             options.verify ? std::nullopt
                                            : std::optional<std::filesystem::path>(launcher_dir));
#ifdef __PSP__
        oda::psp_dev::log("[boot] GameSetup done (needs_setup=%d)\n", setup.needs_setup() ? 1 : 0);
#endif
        if (options.verify && setup.needs_setup()) {
            for (const auto &source : setup.sources)
                if (!source.error.empty()) throw std::runtime_error(source.error);
            throw std::runtime_error(
                "No game folders configured. Supply --indydesk/--yodesk or run setup without --verify.");
        }
        std::unique_ptr<SdlLifetime> sdl;
#ifdef ODA_HAS_MICROFX_UI
        HandedOffWindow handed_off_window;
#endif
        if (!options.verify) {
            if (!oda::sdl::initialize_video())
                throw std::runtime_error(std::string("Cannot initialize video: ") + SDL_GetError());
            sdl = std::make_unique<SdlLifetime>();
#ifdef __PSP__
            oda::psp_dev::log("[boot] SDL video initialized\n");
#endif
            if (setup.needs_setup() || !configuration_error.empty()) {
#ifdef ODA_HAS_MICROFX_UI
                std::string notice = configuration_error;
                for (const auto &source : setup.sources)
                    if (!source.error.empty()) {
                        std::cerr << "open-desktop-adventures: " << source.error << '\n';
                        if (notice.empty())
                            notice =
                                fixed_console
                                    ? "Check the game files in the folder shown below."
                                    : "A game folder is invalid. Choose another folder or remove it.";
                    }
                if (!oda::run_game_setup(setup, configuration, notice, fixed_console)) return 0;
#else
                throw std::runtime_error(
                    "Game setup requires a UI build. Supply valid --indydesk/--yodesk folders.");
#endif
            } else if (!fixed_console && (options.indydesk || options.yodesk)) {
                oda::save_game_paths(configuration, setup.verified_paths());
            }
        }
        auto installations = setup.installations();
        if (options.verify) {
            for (const auto &installation : installations) {
                MfxResourceScope resources(
                    installation.resources,
                    oda::resource_language(oda::installation_language(installation)));
                auto consumed = MfxCheckResources();
                std::cout << oda::game_title(installation.game) << " ["
                          << (installation.language == "en" ? "English" : "Spanish")
                          << "]: verified " << installation.verified_files << " files; loaded "
                          << installation.resources.entries().size() << " EXE resources ("
                          << (installation.resources.format() ==
                                      oda::ExecutableResources::Format::ne
                                  ? "NE"
                                  : "PE")
                          << ").\n";
                std::cout << "Microfx consumers: " << consumed.strings << " strings, "
                          << consumed.icons << " icons, " << consumed.cursors << " cursors, "
                          << consumed.bitmaps << " bitmaps.\n";
            }
            std::cout << "Verification only; no engine launched.\n";
            return 0;
        }
#ifdef ODA_HAS_MICROFX_UI
        std::optional<oda::Game> playing;
        struct FoldersMenu {
            ~FoldersMenu() { MfxSetGameFoldersHandler({}); }
        } folders_menu;
        if (!fixed_console)
            MfxSetGameFoldersHandler(
                [&] { return oda::edit_game_setup(setup, configuration, playing); });
#endif
        for (;;) {
            int selected;
            for (;;) {
#ifdef ODA_HAS_GAME_PICKER
                selected = installations.size() == 1 ? 0 : pick_game(installations);
#else
                selected = installations.size() == 1 ? 0 : select_game();
#endif
                if (selected != -2) break;
                installations = setup.installations();
            }
            if (selected < 0) return 0;
            const bool launched_from_picker = installations.size() > 1;
            const auto installation = installations.at(static_cast<std::size_t>(selected));
#ifdef ODA_HAS_MICROFX_UI
            playing = installation.game;
#endif
            const auto state = game_state(installation);
            int status = 0;
            if (installation.game == oda::Game::yodesk) {
#ifdef ODA_HAS_YODA_ENGINE
                status = oda::run_yoda(installation, state, launched_from_picker);
#else
                throw std::runtime_error("Yoda engine was disabled at build time");
#endif
            } else {
#ifdef ODA_HAS_INDY_ENGINE
                status = oda::run_indy(installation, state, launched_from_picker);
#else
                throw std::runtime_error("Indy engine was disabled at build time");
#endif
            }
#ifdef ODA_HAS_MICROFX_UI
            playing.reset();
#endif
            if (status != 0 || !launched_from_picker) return status;
            installations = setup.installations();
            if (installations.size() < 2) return 0;
        }
    } catch (const std::exception &error) {
        std::cerr << "open-desktop-adventures: " << error.what() << '\n';
#ifdef __PSP__
        oda::psp_dev::log("FATAL: %s\n", error.what());
        const auto log_path = (console_data_root() / "error.log").u8string();
        if (FILE *f = std::fopen(log_path.c_str(), "w")) {
            std::fprintf(f, "open-desktop-adventures: %s\n", error.what());
            std::fclose(f);
        }
#ifdef ODA_PSP_DEV_SERVER
        // Keep dev server alive after fatal errors so logs can be read and a fix deployed.
        for (;;)
            sceKernelDelayThread(500 * 1000);
#endif
#endif
        return 1;
    }
}
} // namespace

int main(int argc, char **argv)
{
    const int status = oda::sdl::run_app(argc, argv, run_launcher);
#ifdef __PSP__
    sceKernelExitGame();
#endif
    return status;
}
