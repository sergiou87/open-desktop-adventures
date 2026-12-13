#include "options.h"
#include "handheld_detect.h"

#include <stdexcept>
#include <string>

namespace oda
{

Options parse_options(int argc, const char *const *argv)
{
    Options result;
    if (is_handheld()) result.ui = UiMode::console;
    bool ui_given = false;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
#if defined(__APPLE__)
        if (arg.rfind("-psn_", 0) == 0) {
            continue;
        }
#endif
        if (arg == "--help" || arg == "-h") {
            result.help = true;
        } else if (arg == "--verify") {
            if (result.verify) throw std::runtime_error("Duplicate option: --verify");
            result.verify = true;
        } else if (arg == "--fullscreen") {
            if (result.fullscreen) throw std::runtime_error("Duplicate option: --fullscreen");
            result.fullscreen = true;
        } else if (arg == "--ui") {
            if (ui_given) throw std::runtime_error("Duplicate option: --ui");
            ui_given = true;
            result.ui_explicit = true;
            const std::string mode = ++i < argc ? argv[i] : "";
            if (mode == "desktop")
                result.ui = UiMode::desktop;
            else if (mode == "console")
                result.ui = UiMode::console;
            else
                throw std::runtime_error("--ui expects desktop or console");
        } else if (arg == "--indydesk" || arg == "--yodesk") {
            auto &folder = arg == "--indydesk" ? result.indydesk : result.yodesk;
            if (folder) throw std::runtime_error("Duplicate option: " + arg);
            if (++i >= argc || !*argv[i] || std::string(argv[i]).rfind("--", 0) == 0)
                throw std::runtime_error("Missing folder after " + arg);
            folder = std::filesystem::u8path(argv[i]);
        } else {
            throw std::runtime_error("Unknown option: " + arg);
        }
    }
    return result;
}

const char *usage()
{
    return "Usage: open-desktop-adventures [--indydesk FOLDER] [--yodesk FOLDER] [--ui MODE]\n"
           "                               [--fullscreen] [--verify]\n"
           "\n"
           "Use saved game folders, or choose originals in the first-run setup screen.\n"
           "Each game path overrides its saved folder; quote paths containing spaces.\n"
           "English/Spanish editions are detected automatically; either can be supplied per game.\n"
           "  --indydesk FOLDER   Original DESKADV.EXE, DESKTOP.DAW, and referenced audio\n"
           "  --yodesk FOLDER     Original YODESK.EXE, YODESK.DTA, and referenced SFX audio\n"
           "  --ui MODE          desktop (default): original window, menu bar and mouse\n"
           "                     console: 16:9 TV layout for game controllers or keyboard\n"
           "  --fullscreen       Start fullscreen (whole-pixel scaling, black borders); F11 toggles\n"
           "  --verify           Verify known English/Spanish files and resources, without GUI\n"
           "  --help, -h         Show this help\n"
           "\n"
           "Fonts are built in. See README for native-engine support and current limitations.\n";
}

} // namespace oda
