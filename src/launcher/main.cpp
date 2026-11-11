#include "installations.h"
#include "options.h"
#ifdef ODA_HAS_YODA_ENGINE
#include "yoda_runtime.h"
#endif
#include <microfx/include/mfxresources.h>
#ifdef ODA_HAS_MICROFX_UI
#include <microfx/include/mfxfonts.h>
#endif

#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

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
#ifdef ODA_HAS_YODA_ENGINE
        "Choose a game.\n\nYoda: native engine bring-up.\nIndy: engine integration pending.",
#else
        "Choose a game.\n\nNative game engines are disabled in this build.",
#endif
        3,
        buttons,
        nullptr};
    int choice = -1;
    if (!SDL_ShowMessageBox(&dialog, &choice))
        throw std::runtime_error(std::string("Cannot show game selection: ") + SDL_GetError());
    return choice;
}

struct SdlLifetime {
    ~SdlLifetime() { SDL_Quit(); }
};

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
        if (!SDL_Init(SDL_INIT_VIDEO))
            throw std::runtime_error(std::string("Cannot initialize video: ") + SDL_GetError());
        SdlLifetime sdl;
        int selected = installations.size() == 1 ? 0 : select_game();
        if (selected < 0) return 0;
        auto &installation = installations.at(static_cast<std::size_t>(selected));
        if (installation.game == oda::Game::yodesk) {
#ifdef ODA_HAS_YODA_ENGINE
            std::unique_ptr<char, decltype(&SDL_free)> preference(
                SDL_GetPrefPath("OpenDesktopAdventures", "yodesk"), SDL_free);
            if (!preference)
                throw std::runtime_error(std::string("Cannot locate user data: ") + SDL_GetError());
            const auto state = std::filesystem::u8path(preference.get());
            return oda::run_yoda(std::move(installation), state);
#else
            throw std::runtime_error("Yoda engine was disabled at build time");
#endif
        }
        if (!SDL_ShowSimpleMessageBox(
                SDL_MESSAGEBOX_INFORMATION, oda::game_title(installation.game),
                "Original files verified; executable resources loaded into memory.\n\n"
                "Game engine integration is not implemented yet. This is a foundation preview, not a playable port.\n\n"
                "No files were written to the original installation.",
                nullptr))
            throw std::runtime_error(std::string("Cannot show preview status: ") + SDL_GetError());
        return 3;
    } catch (const std::exception &error) {
        std::cerr << "desktop-adventures: " << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv) { return SDL_RunApp(argc, argv, run_launcher, nullptr); }
