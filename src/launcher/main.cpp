#include "installations.h"
#include "options.h"
#include <microfx/include/mfxresources.h>
#ifdef ODA_HAS_MICROFX_UI
#include <microfx/include/mfxfonts.h>
#endif

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <iostream>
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

} // namespace

int main(int argc, char **argv)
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
        const auto &installation = installations.at(static_cast<std::size_t>(selected));
        if (installation.game == oda::Game::yodesk) {
#ifdef ODA_HAS_YODA_ENGINE
            const char *base = SDL_GetBasePath();
            if (!base)
                throw std::runtime_error(std::string("Cannot locate game runtime: ") +
                                         SDL_GetError());
            auto runtime = std::filesystem::u8path(base) /
#ifdef _WIN32
                           "oda-yodesk.exe";
#else
                           "oda-yodesk";
#endif
            const auto executable = runtime.u8string();
            const auto directory = installation.directory.u8string();
            const char *arguments[] = {executable.c_str(), directory.c_str(), nullptr};
            auto *process = SDL_CreateProcess(arguments, false);
            if (!process)
                throw std::runtime_error(std::string("Cannot start Yoda runtime: ") +
                                         SDL_GetError());
            int result = 1;
            const bool waited = SDL_WaitProcess(process, true, &result);
            SDL_DestroyProcess(process);
            if (!waited)
                throw std::runtime_error(std::string("Cannot wait for Yoda runtime: ") +
                                         SDL_GetError());
            return result;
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
