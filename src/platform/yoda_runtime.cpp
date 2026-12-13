#include "yoda_runtime.h"
#include "installations.h"
#include "pad_bindings.h"
#include <microfx/include/mfxfonts.h>
#include <microfx/include/mfxresources.h>
#include <microfx/include/mfxruntime.h>

#include <cstring>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include "game_layout.h"
#include <vector>
#include <microfx.h>
#include "DESKCPP.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "SCROLL.H"
#include "WAVEPUMP.H"
#include <mfxpad.h>
#include <mfxplat.h>

namespace oda::yoda
{
#include "controller_ui.inl"
}

namespace
{
struct YodaSessionCleanup {
    static void reset_globals()
    {
        oda::yoda::g_bWavePumpShutdown = FALSE;
        oda::yoda::g_hWavePumpEvent = NULL;
        std::memset(oda::yoda::LoadedWaves, 0, sizeof(oda::yoda::LoadedWaves));
        oda::yoda::g_pDoc = NULL;
    }
    YodaSessionCleanup() { reset_globals(); }
    ~YodaSessionCleanup()
    {
        WaveMixCloseSession(nullptr);
        reset_globals();
    }
};

struct ApplicationLifetime {
    CWinApp &app;
    ~ApplicationLifetime() { app.ExitInstance(); }
};
} // namespace

int oda::run_yoda(Installation installation, const std::filesystem::path &state,
                  bool hand_off_on_exit)
{
    try {
        if (installation.game != Game::yodesk)
            throw std::runtime_error("Yoda runtime requires a Yoda installation");
        if (AfxGetApp())
            throw std::runtime_error("Cannot start Yoda while another application is active");
        const auto language = installation_language(installation);
        MfxRuntimeScope files(installation.directory, state, "YODESK.EXE", language);
        MfxResourceScope resources(std::move(installation.resources), resource_language(language));
        MfxInitializeFonts();
        bind_pad_controls('L', ID_OPTIONS_PAUSE, ID_WINDOW_HIDEME);
        YodaSessionCleanup session_cleanup;
        yoda::CDeskcppApp app;
        ApplicationLifetime application{app};
        if (!app.InitInstance()) {
            throw std::runtime_error("Yoda application initialization failed");
        }
#ifdef ODA_HEADLESS
        (void)hand_off_on_exit;
        app.m_pMainWnd->UpdateWindow();
        auto *document = static_cast<yoda::CDeskcppDoc *>(app.m_pDocTemplate->m_pDoc);
        auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd);
        auto *view = static_cast<yoda::CDeskcppView *>(frame->GetActiveView());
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
        yoda::controller_ui::install();
        MfxSetUiModeChangedHandler([&app]() {
            if (auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd)) {
                if (auto *view = static_cast<yoda::CDeskcppView *>(frame->GetActiveView())) {
                    if (auto *doc = view->GetDocument()) {
                        const auto &layout = oda::layout::current();
                        doc->playRect = layout.play;
                        doc->itemsBox = layout.inventory;
                        doc->scrollRc = layout.scrollbar;
                        doc->weaponRect = layout.yoda_weapon;
                        doc->chargeBounds = layout.yoda_charge;
                        doc->statusRc = layout.yoda_status;
                        doc->mapBoxRc = layout.yoda_locator;
                        if (view->m_pScrollBar && view->m_pScrollBar->m_hWnd) {
                            const RECT &rc = doc->scrollRc;
                            ::MoveWindow(view->m_pScrollBar->m_hWnd, rc.left, rc.top,
                                         rc.right - rc.left, rc.bottom - rc.top, FALSE);
                        }
                    }
                }
            }
            bind_pad_controls('L', ID_OPTIONS_PAUSE, ID_WINDOW_HIDEME);
            yoda::controller_ui::install();
        });
        if (hand_off_on_exit) MfxHandOffWindowOnExit(0);
        const int result = app.Run();
#endif
        return result;
    } catch (CException *error) {
        error->ReportError();
        delete error;
        std::cerr
            << "open-desktop-adventures: Yoda MFC file/memory failure during engine execution\n";
        return 1;
    } catch (const std::exception &error) {
        std::cerr << "open-desktop-adventures: " << error.what() << '\n';
        return 1;
    }
}
