#include "installations.h"
#include "options.h"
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
#ifdef ODA_HAS_MICROFX_UI
#include <microfx/include/mfxfonts.h>
#endif

#include "sdl_host.h"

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

std::filesystem::path user_state(const char *name)
{
    std::unique_ptr<char, decltype(&SDL_free)> preference(
        SDL_GetPrefPath("OpenDesktopAdventures", name), SDL_free);
    if (!preference)
        throw std::runtime_error(std::string("Cannot locate user data: ") + SDL_GetError());
    return std::filesystem::u8path(preference.get());
}

std::filesystem::path game_state(oda::Game game)
{
    return user_state(game == oda::Game::indydesk ? "indydesk" : "yodesk");
}

#ifdef ODA_HAS_GAME_PICKER
// Closes the picker's window if no engine took it over (quit, errors).
struct HandedOffWindow {
    ~HandedOffWindow() { oda::picker::release_handed_off_window(); }
};

// The in-window picker built from both games' art; the system dialog remains the fallback.
int pick_game(const std::vector<oda::Installation> &installations)
{
    oda::picker::PickerSetup setup;
    for (const auto &installation : installations) {
        if (installation.game == oda::Game::indydesk) setup.indy_directory = installation.directory;
        if (installation.game == oda::Game::yodesk) {
            setup.yoda_directory = installation.directory;
            setup.yoda_resources = &installation.resources;
        }
    }
    oda::picker::Choice choice;
    try {
        setup.state_directory = user_state("picker");
        choice = oda::picker::run_game_picker(setup);
    } catch (const std::exception &error) {
        std::cerr << "desktop-adventures: game picker unavailable (" << error.what()
                  << "); using the system chooser.\n";
        return select_game();
    }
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
        auto options = oda::parse_options(argc, argv);
        if (options.help) {
            std::cout << oda::usage();
            return 0;
        }
#ifdef ODA_HAS_MICROFX_UI
        MfxInitializeFonts();
#endif
        std::vector<oda::Installation> installations;
        if (options.indydesk)
            installations.push_back(
                oda::verify_installation(oda::Game::indydesk, *options.indydesk));
        if (options.yodesk)
            installations.push_back(oda::verify_installation(oda::Game::yodesk, *options.yodesk));
        for (const auto &installation : installations) {
            MfxResourceScope resources(installation.resources,
                                       installation.language == "en" ? 0x0409 : 0x040a);
            auto consumed = MfxCheckResources();
            std::cout << oda::game_title(installation.game) << " ["
                      << (installation.language == "en" ? "English" : "Spanish") << "]: verified "
                      << installation.verified_files << " files; loaded "
                      << installation.resources.entries().size() << " EXE resources ("
                      << (installation.resources.format() == oda::ExecutableResources::Format::ne
                              ? "NE"
                              : "PE")
                      << ").\n";
            std::cout << "Microfx consumers: " << consumed.strings << " strings, " << consumed.icons
                      << " icons, " << consumed.cursors << " cursors, " << consumed.bitmaps
                      << " bitmaps.\n";
        }
        if (options.verify) {
            std::cout
                << "Verification only; no engine launched. Spanish gameplay remains deferred.\n";
            return 0;
        }
        for (const auto &installation : installations)
            if (installation.language != "en")
                throw std::runtime_error(
                    "Spanish edition recognized, but Spanish gameplay support is deferred. "
                    "Use --verify to check its files; select English installations for this preview.");
        if (!oda::sdl::initialize_video())
            throw std::runtime_error(std::string("Cannot initialize video: ") + SDL_GetError());
        SdlLifetime sdl;
#ifdef ODA_HAS_GAME_PICKER
        HandedOffWindow handed_off_window;
        int selected = installations.size() == 1 ? 0 : pick_game(installations);
#else
        int selected = installations.size() == 1 ? 0 : select_game();
#endif
        if (selected < 0) return 0;
        auto &installation = installations.at(static_cast<std::size_t>(selected));
        if (installation.game == oda::Game::yodesk) {
#ifdef ODA_HAS_YODA_ENGINE
            return oda::run_yoda(std::move(installation), game_state(oda::Game::yodesk));
#else
            throw std::runtime_error("Yoda engine was disabled at build time");
#endif
        }
#ifdef ODA_HAS_INDY_ENGINE
        return oda::run_indy(std::move(installation), game_state(oda::Game::indydesk));
#else
        throw std::runtime_error("Indy engine was disabled at build time");
#endif
    } catch (const std::exception &error) {
        std::cerr << "desktop-adventures: " << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return oda::sdl::run_app(argc, argv, run_launcher); }
