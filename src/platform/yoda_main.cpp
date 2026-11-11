#include "installations.h"
#include <microfx/include/mfxfonts.h>
#include <microfx/include/mfxresources.h>
#include <microfx/include/mfxruntime.h>

#include <filesystem>
#include <iostream>
#include <stdexcept>

#ifndef ODA_HEADLESS
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#endif

#include <afxwin.h>
#include <microfx.h>
#include "DESKCPP.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"

extern CDeskcppApp theApp;

namespace
{
struct ApplicationLifetime {
    CWinApp &app;
    ~ApplicationLifetime() { app.ExitInstance(); }
};

int run_game(int argc, char **argv)
{
    try {
#ifdef ODA_HEADLESS
        if (argc != 3)
            throw std::runtime_error("Usage: oda-yodesk-check ORIGINAL_FOLDER STATE_FOLDER");
        auto state = std::filesystem::u8path(argv[2]);
#else
        if (argc != 2) throw std::runtime_error("Usage: oda-yodesk ORIGINAL_FOLDER");
        char *preference = SDL_GetPrefPath("OpenDesktopAdventures", "yodesk");
        if (!preference)
            throw std::runtime_error(std::string("Cannot locate user data: ") + SDL_GetError());
        auto state = std::filesystem::u8path(preference);
        SDL_free(preference);
#endif
        auto installation =
            oda::verify_installation(oda::Game::yodesk, std::filesystem::u8path(argv[1]));
        if (installation.language != "en")
            throw std::runtime_error("Only English Yoda gameplay is currently supported");
        MfxRuntimeScope files(installation.directory, state, "YODESK.EXE");
        MfxResourceScope resources(std::move(installation.resources));
        MfxInitializeFonts();
        ApplicationLifetime application{theApp};
        if (!theApp.InitInstance()) {
            throw std::runtime_error("Yoda application initialization failed");
        }
#ifdef ODA_HEADLESS
        theApp.m_pMainWnd->UpdateWindow();
        auto *document = static_cast<CDeskcppDoc *>(theApp.m_pDocTemplate->m_pDoc);
        auto *frame = static_cast<CFrameWnd *>(theApp.m_pMainWnd);
        auto *view = static_cast<CDeskcppView *>(frame->GetActiveView());
        if (!document || !view || document->loadCount != 1 || document->resources.GetSize() == 0 ||
            document->zones.GetSize() == 0 || !document->bitmap)
            throw std::runtime_error("Original Yoda startup/data loading did not complete");
        MFXDIB screen{};
        if (!MfxGetDCDib(::GetDC(view->m_hWnd), &screen))
            throw std::runtime_error("Yoda startup did not render a framebuffer");
        std::cout << "Yoda startup: " << document->resources.GetSize() << " tiles, "
                  << document->zones.GetSize() << " zones, " << document->puzzles.GetSize()
                  << " puzzles; framebuffer " << screen.nWidth << 'x' << screen.nHeight << ".\n";
        const auto shot = state / "startup.bmp";
        if (!MfxWriteDibBMP(::GetDC(view->m_hWnd), shot.u8string().c_str()))
            throw std::runtime_error("Cannot record Yoda startup framebuffer");
        const int result = 0;
#else
        const int result = theApp.Run();
#endif
        return result;
    } catch (CException *error) {
        error->ReportError();
        delete error;
        std::cerr << "oda-yodesk: MFC file/memory failure during engine execution\n";
        return 1;
    } catch (const std::exception &error) {
        std::cerr << "oda-yodesk: " << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv)
{
#ifdef ODA_HEADLESS
    return run_game(argc, argv);
#else
    return SDL_RunApp(argc, argv, run_game, nullptr);
#endif
}
