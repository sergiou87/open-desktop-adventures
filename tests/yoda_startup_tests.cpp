#include "installations.h"
#include "yoda_runtime.h"

#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include <mfxruntime.h>
#include "mfxwnd.h"

int main(int argc, char **argv)
{
    try {
        if (argc != 3)
            throw std::runtime_error("Usage: oda-yodesk-check ORIGINAL_FOLDER STATE_FOLDER");
        if (AfxGetApp() || MfxRootWnd())
            throw std::runtime_error("An engine was initialized before selection");
        auto installation =
            oda::verify_installation(oda::Game::yodesk, std::filesystem::u8path(argv[1]));
        const auto state = std::filesystem::u8path(argv[2]);
        const auto rejected_state = state / "unselected";
        {
            CWinApp other;
            if (oda::run_yoda(installation, rejected_state) != 1 || AfxGetApp() != &other ||
                std::filesystem::exists(rejected_state))
                throw std::runtime_error("Yoda startup stole another application's state");
        }
        if (oda::run_yoda(installation, installation.directory) != 1 || AfxGetApp() ||
            !MfxModulePath().empty())
            throw std::runtime_error("Failed startup retained engine state");
        const auto result = oda::run_yoda(std::move(installation), state);
        if (AfxGetApp() || MfxRootWnd() || !MfxModulePath().empty() || !MfxProfilePath().empty())
            throw std::runtime_error("Yoda runtime state survived scoped shutdown");
        if (!result && !std::filesystem::is_regular_file(state / "YODESK.INI"))
            throw std::runtime_error("Document settings were not saved before runtime teardown");
        return result;
    } catch (const std::exception &error) {
        std::cerr << "Yoda startup check: " << error.what() << '\n';
        return 1;
    }
}
