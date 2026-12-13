#include "picker_resources.h"

#include <string>
#include <utility>
#include <vector>

namespace oda::picker
{
namespace
{

constexpr std::uint16_t rt_menu = 4;
constexpr std::uint16_t rt_string = 6;
constexpr std::uint16_t rt_accelerator = 9;
constexpr std::uint16_t english = 0x0409;
constexpr std::uint16_t app_title_string = 0xE000; // AFX_IDS_APP_TITLE

class Writer
{
  public:
    void word(std::uint16_t value)
    {
        bytes.push_back(static_cast<std::uint8_t>(value & 0xff));
        bytes.push_back(static_cast<std::uint8_t>(value >> 8));
    }
    void text(const std::string &value)
    {
        for (unsigned char c : value)
            word(c);
        word(0);
    }
    std::vector<std::uint8_t> bytes;
};

// MENUITEMTEMPLATE: popups carry MF_POPUP (0x10), the last entry of each level MF_END (0x80).
std::vector<std::uint8_t> menu_template(Language language)
{
    const bool spanish = language == Language::spanish;
    constexpr std::uint16_t popup = 0x10, end = 0x80;
    Writer out;
    out.word(0);
    out.word(0);
    out.word(popup);
    out.text(spanish ? "&Juego" : "&Game");
    out.word(0);
    out.word(command_play_indy);
    out.text(spanish ? "&Indiana Jones y sus Aventuras de Despacho"
                     : "&Indiana Jones and his Desktop Adventures");
    out.word(0);
    out.word(command_play_yoda);
    out.text("&Star Wars: Yoda Stories");
    out.word(0);
    out.word(0);
    out.text("");
    out.word(end);
    out.word(command_exit);
    out.text(spanish ? "&Salir" : "E&xit");
    out.word(popup | end);
    out.text(spanish ? "&Ayuda" : "&Help");
    out.word(end);
    out.word(command_about);
    out.text(spanish ? "&Acerca de Open Desktop Adventures..."
                     : "&About Open Desktop Adventures...");
    return out.bytes;
}

std::vector<std::uint8_t> string_block(std::uint16_t first, std::uint16_t id,
                                       const std::string &value)
{
    Writer out;
    for (std::uint16_t index = first; index < first + 16; ++index) {
        if (index != id) {
            out.word(0);
            continue;
        }
        out.word(static_cast<std::uint16_t>(value.size()));
        for (unsigned char c : value)
            out.word(c);
    }
    return out.bytes;
}

Resource resource(std::uint16_t type, std::uint16_t id, std::vector<std::uint8_t> data)
{
    Resource entry;
    entry.type.id = type;
    entry.name.id = id;
    entry.language = english;
    entry.data = std::move(data);
    return entry;
}

} // namespace

ExecutableResources picker_resources(const ExecutableResources &base, Language language)
{
    std::vector<Resource> entries;
    for (const auto &entry : base.entries()) {
        const auto type = entry.type.named ? 0 : entry.type.id;
        if (type == rt_menu || type == rt_string || type == rt_accelerator) continue;
        entries.push_back(entry);
    }
    entries.push_back(resource(rt_menu, 2, menu_template(language)));
    const std::uint16_t first = app_title_string & ~15u;
    entries.push_back(resource(rt_string, static_cast<std::uint16_t>((app_title_string >> 4) + 1),
                               string_block(first, app_title_string, picker_title)));
    return ExecutableResources::from_entries(base.format(), std::move(entries));
}

} // namespace oda::picker
