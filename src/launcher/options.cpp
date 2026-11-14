#include "options.h"

#include <stdexcept>
#include <string>

namespace oda
{

Options parse_options(int argc, const char *const *argv)
{
    Options result;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            result.help = true;
        } else if (arg == "--verify") {
            if (result.verify) throw std::runtime_error("Duplicate option: --verify");
            result.verify = true;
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
    if (!result.help && !result.indydesk && !result.yodesk)
        throw std::runtime_error("Specify at least one of --indydesk or --yodesk.");
    return result;
}

const char *usage()
{
    return "Usage: desktop-adventures [--indydesk FOLDER] [--yodesk FOLDER] [--verify]\n"
           "\n"
           "Provide at least one original game installation; quote paths containing spaces.\n"
           "English/Spanish editions are detected automatically; either can be supplied per game.\n"
           "  --indydesk FOLDER   Original DESKADV.EXE, DESKTOP.DAW, and referenced audio\n"
           "  --yodesk FOLDER     Original YODESK.EXE, YODESK.DTA, and referenced SFX audio\n"
           "  --verify           Verify known English/Spanish files and resources, without GUI\n"
           "  --help, -h         Show this help\n"
           "\n"
           "Fonts are built in. See README for native-engine support and current limitations.\n";
}

} // namespace oda
