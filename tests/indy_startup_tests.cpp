#include "installations.h"

#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include <microfx.h>
#include <mfxfonts.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "mfxwnd.h"

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
struct ApplicationLifetime {
    CWinApp &app;
    ~ApplicationLifetime() { app.ExitInstance(); }
};
} // namespace

int main(int argc, char **argv)
{
    try {
        check(argc == 3, "Usage: oda-indydesk-check ORIGINAL_FOLDER STATE_FOLDER");
        check(!AfxGetApp(), "Indy application must not activate before selection");
        auto installation =
            oda::verify_installation(oda::Game::indydesk, std::filesystem::u8path(argv[1]));
        check(installation.language == "en", "only English Indy startup is enabled");
        const auto state = std::filesystem::absolute(std::filesystem::u8path(argv[2]));
        {
            MfxRuntimeScope files(installation.directory, state, "DESKADV.EXE");
            MfxResourceScope resources(std::move(installation.resources));
            MfxInitializeFonts();
            CDeskcppApp app;
            ApplicationLifetime lifetime{app};
            check(app.InitInstance(), "original Indy application initialization failed");
            check(app.m_pMainWnd && app.m_pDocTemplate && app.m_pDocTemplate->m_pDoc,
                  "original SDI graph was not created");
            app.m_pMainWnd->UpdateWindow();
            auto *document = static_cast<CDeskcppDoc *>(app.m_pDocTemplate->m_pDoc);
            auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd);
            auto *view = static_cast<CDeskcppView *>(frame->GetActiveView());
            MFXDIB screen{};
            check(view && MfxGetDCDib(::GetDC(view->m_hWnd), &screen),
                  "original Indy title did not render");
            std::cout << "Indy title framebuffer: " << screen.nWidth << 'x' << screen.nHeight
                      << ".\n";
            check(MfxWriteDibBMP(::GetDC(view->m_hWnd), (state / "startup.bmp").u8string().c_str()),
                  "cannot capture Indy title");
            std::cout << "Indy document: " << document->resources.GetSize() << " tiles, "
                      << document->zones.GetSize() << " zones, " << document->animations.GetSize()
                      << " animations, " << document->puzzles.GetSize() << " puzzles.\n";
            check(document->resources.GetSize() == 1144 && document->animations.GetSize() == 27 &&
                      document->puzzles.GetSize() == 157 && document->zones.GetSize() == 366,
                  "original Indy document collections do not match verified data");
            check(document->loadCount == 2,
                  "original OnDraw/loadGameData guard transitions changed");
            check(document->resetWorld(0x1234, 0), "original Indy world generation failed");
            std::cout << "Indy original world generation completed.\n";
        }
        check(!AfxGetApp() && !MfxRootWnd() && MfxModulePath().empty(),
              "Indy application/window/path state survived shutdown");
        return 0;
    } catch (CException *error) {
        error->ReportError();
        delete error;
        std::cerr << "Indy startup failed with an MFC exception\n";
        return 1;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
