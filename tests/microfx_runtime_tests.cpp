#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include <mfxruntime.h>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
} // namespace

int main()
{
    namespace fs = std::filesystem;
    const auto root = fs::temp_directory_path() /
                      ("oda-paths-" +
                       std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        fs::create_directories(root / "assets" / "SFX");
        std::ofstream(root / "assets" / "YODESK.DTA") << "original";
        std::ofstream(root / "assets" / "SFX" / "ARMED.WAV") << "sound";
        bool rejected = false;
        try {
            MfxRuntimeScope invalid(root / "assets", root / "assets" / "state", "YODESK.EXE");
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected && !fs::exists(root / "assets" / "state"),
              "reject overlapping state before writing to originals");
        const auto cwd = fs::current_path();
        {
            MfxRuntimeScope runtime(root / "assets", root / "state", "YODESK.EXE");
            check(MfxLanguage() == oda::Language::english, "runtime defaults to English");
            CWinApp app("Runtime path fixture");
            CFile file;
            CFileException error;
            check(file.Open("yodesk.dta", CFile::modeRead, &error),
                  "case-insensitive asset-root lookup");
            char text[8];
            check(file.Read(text, 8) == 8 && std::string(text, 8) == "original",
                  "read original bytes");
            file.Close();
            check(MfxResolvePath("sfx\\armed.wav", false) ==
                      fs::canonical(root / "assets" / "SFX" / "ARMED.WAV"),
                  "audio uses Windows separators and case-insensitive asset lookup");
            check(file.Open("savegame.wld", CFile::modeCreate | CFile::modeWrite, &error),
                  "relative saves use user state");
            file.Write("saved", 5);
            file.Close();
            check(fs::exists(root / "state" / "savegame.wld") &&
                      !fs::exists(root / "assets" / "savegame.wld"),
                  "saves must not modify original folder");
            check(file.Open("SAVEGAME.WLD", CFile::modeRead, &error),
                  "relative world loads use state directory");
            file.Close();
            check(!file.Open((root / "assets" / "YODESK.DTA").u8string().c_str(), CFile::modeWrite,
                             &error) &&
                      error.m_cause == CFileException::accessDenied,
                  "absolute original writes refused");
            check(!file.Open("../assets/YODESK.DTA", CFile::modeWrite, &error),
                  "relative traversal refused");
            check(app.WriteProfileInt("OPTIONS", "Difficulty", 57) &&
                      app.GetProfileInt("OPTIONS", "Difficulty", 0) == 57,
                  "user profile persists settings");
            check(fs::exists(root / "state" / "YODESK.INI") &&
                      !fs::exists(root / "assets" / "YODESK.INI"),
                  "profile writes remain outside originals");
            char module[1024];
            GetModuleFileNameA(nullptr, module, sizeof module);
            check(fs::u8path(module) == fs::canonical(root / "assets") / "YODESK.EXE",
                  "logical module locates original data");
        }
        check(fs::current_path() == cwd && MfxStateDirectory().empty(),
              "runtime scope must not change process cwd");
        {
            MfxRuntimeScope spanish(root / "assets", root / "spanish-state", "YODESK.EXE",
                                    oda::Language::spanish);
            check(MfxIsSpanish(), "runtime selects Spanish from its installation");
        }
        check(MfxLanguage() == oda::Language::english, "runtime restores English after Spanish");
        fs::remove_all(root);
        std::cout << "Runtime asset/state isolation passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::error_code cleanup;
        fs::remove_all(root, cleanup);
        std::cerr << error.what() << '\n';
        return 1;
    }
}
