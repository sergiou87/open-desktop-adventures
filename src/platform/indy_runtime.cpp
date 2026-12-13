#include "indy_runtime.h"
#include "installations.h"
#include "pad_bindings.h"

#include <cstring>
#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include "game_layout.h"
#include <vector>
#include <mfxfonts.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "RUNTIME.H"
#include "SCROLL.H"
#include "RESOURCE.H"
#include "WINGAPI.H"
#include <mfxpad.h>
#include <mfxplat.h>
#include <microfx.h>

#define ODA_CONTROLLER_INDY
#include "controller_ui.inl"

namespace
{
struct IndySessionCleanup {
    static void reset_globals()
    {
        std::memset(MusicDeviceOpen, 0, sizeof(MusicDeviceOpen));
        std::memset(LoadedWaves, 0, sizeof(LoadedWaves));
    }
    IndySessionCleanup() { reset_globals(); }
    ~IndySessionCleanup()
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

int oda::run_indy(Installation installation, const std::filesystem::path &state,
                  bool hand_off_on_exit)
{
    try {
        if (installation.game != Game::indydesk)
            throw std::runtime_error("Indy runtime requires a verified Indy installation");
        if (AfxGetApp())
            throw std::runtime_error("Cannot start Indy while another application is active");
        const auto language = installation_language(installation);
        MfxRuntimeScope files(installation.directory, state, "DESKADV.EXE", language);
        MfxResourceScope resources(std::move(installation.resources), resource_language(language));
        MfxInitializeFonts();
        bind_pad_controls('M', ID_OPTIONS_PAUSE, ID_WINDOW_HIDEME);
        IndySessionCleanup session_cleanup;
        CDeskcppApp app;
        ApplicationLifetime lifetime{app};
        if (!app.InitInstance()) throw std::runtime_error("Indy application initialization failed");
        controller_ui::install();
        if (hand_off_on_exit) MfxHandOffWindowOnExit(0);
        return app.Run();
    } catch (CException *error) {
        error->ReportError();
        delete error;
        std::cerr << "open-desktop-adventures: Indy MFC file/memory failure during engine execution\n";
        return 1;
    } catch (const std::exception &error) {
        std::cerr << "open-desktop-adventures: " << error.what() << '\n';
        return 1;
    }
}
