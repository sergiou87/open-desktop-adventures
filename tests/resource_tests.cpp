#include "executable_resources.h"

#include <iostream>
#include <stdexcept>

namespace {
using Bytes = std::vector<std::uint8_t>;

void check(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}
void word(Bytes& b, std::size_t p, std::uint16_t v)
{
    b.at(p) = v & 255; b.at(p + 1) = v >> 8;
}
void dword(Bytes& b, std::size_t p, std::uint32_t v)
{
    word(b, p, v & 65535); word(b, p + 2, v >> 16);
}
void append_word(Bytes& b, std::uint16_t v) { b.push_back(v & 255); b.push_back(v >> 8); }
void append_dword(Bytes& b, std::uint32_t v)
{
    append_word(b, v & 65535); append_word(b, v >> 16);
}
void text(Bytes& b, const std::string& value)
{
    b.insert(b.end(), value.begin(), value.end()); b.push_back(0);
}
Bytes strings(const std::u16string& value)
{
    Bytes b;
    append_word(b, static_cast<std::uint16_t>(value.size()));
    for (auto c : value) append_word(b, c);
    for (int i = 1; i < 16; ++i) append_word(b, 0);
    return b;
}
Bytes ne(std::uint16_t type, const Bytes& data, bool named = false)
{
    Bytes b(0x200 + data.size());
    word(b, 0, 0x5a4d); dword(b, 0x3c, 0x40); word(b, 0x40, 0x454e);
    word(b, 0x64, 0x40); word(b, 0x66, 0xc0);
    word(b, 0x80, 0);
    word(b, 0x82, 0x8000 | type); word(b, 0x84, 1);
    word(b, 0x8a, 0x200); word(b, 0x8c, static_cast<std::uint16_t>(data.size()));
    word(b, 0x90, named ? 0x30 : 0x8001);
    b[0xb0] = 6;
    for (int i = 0; i < 6; ++i) b[0xb1 + i] = "CLOSEU"[i];
    std::copy(data.begin(), data.end(), b.begin() + 0x200);
    return b;
}
Bytes pe(bool named = false)
{
    Bytes b(0x600);
    word(b, 0, 0x5a4d); dword(b, 0x3c, 0x40); dword(b, 0x40, 0x4550);
    word(b, 0x46, 1); word(b, 0x54, 224); word(b, 0x58, 0x10b);
    dword(b, 0x58 + 92, 16);
    dword(b, 0x58 + 112, 0x3020); dword(b, 0x58 + 116, 0x180);
    auto section = 0x58 + 224;
    dword(b, section + 12, 0x3000); dword(b, section + 16, 0x400);
    dword(b, section + 20, 0x200);
    constexpr auto root = 0x220;
    word(b, root + 14, 1);
    dword(b, root + 16, named ? 2 : 6); dword(b, root + 20, 0x80000020);
    word(b, root + 0x20 + (named ? 12 : 14), 1);
    dword(b, root + 0x30, named ? 0x800000b0 : 1);
    dword(b, root + 0x34, 0x80000040);
    word(b, root + 0x40 + 14, 2);
    dword(b, root + 0x50, 0x040a); dword(b, root + 0x54, 0x80);
    dword(b, root + 0x58, 0x0409); dword(b, root + 0x5c, 0x90);
    auto spanish = strings(u"Espanol"), english = strings(u"English");
    dword(b, root + 0x80, 0x3120); dword(b, root + 0x84, static_cast<std::uint32_t>(spanish.size()));
    dword(b, root + 0x90, 0x3160); dword(b, root + 0x94, static_cast<std::uint32_t>(english.size()));
    std::copy(spanish.begin(), spanish.end(), b.begin() + root + 0x100);
    std::copy(english.begin(), english.end(), b.begin() + root + 0x140);
    word(b, root + 0xb0, 6);
    for (int i = 0; i < 6; ++i) word(b, root + 0xb2 + i * 2, u"CLOSEU"[i]);
    return b;
}
template<class F> void rejects(F operation)
{
    bool rejected = false;
    try { operation(); } catch (const std::runtime_error&) { rejected = true; }
    check(rejected, "malformed input was accepted");
}

void test_pe()
{
    auto resources = oda::ExecutableResources::parse(pe());
    check(resources.format() == oda::ExecutableResources::Format::pe, "PE format");
    check(resources.entries().size() == 2, "PE languages");
    check(resources.string(0) == u"English", "prefer English over directory order");
    check(resources.string(0, 0x040a) == u"Espanol", "explicit Spanish lookup");
    check(resources.find(3, 1) == nullptr, "absent resource");
    auto named = oda::ExecutableResources::parse(pe(true));
    check(named.find(2, u"closeu") != nullptr, "case-insensitive named PE lookup");
    auto bad = pe();
    dword(bad, 0x220 + 20, 0x80000000);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe(); dword(bad, 0x220 + 0x90, 0xfffffff0);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe(); dword(bad, 0x220 + 0x94, 0xffffffff);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe(); dword(bad, 0x220 + 0x34, 0x80000180);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe(); word(bad, 0x58 + 92, 2);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe(true); word(bad, 0x220 + 0xb0, 65535);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    for (std::size_t n = 0; n < 0x220 + 0x180; ++n) {
        auto truncated = pe(); truncated.resize(n);
        rejects([&] { oda::ExecutableResources::parse(truncated); });
    }
}

void test_ne()
{
    Bytes block = {3, 'A', 0x80, 0xe9};
    block.resize(block.size() + 15);
    auto resources = oda::ExecutableResources::parse(ne(6, block));
    check(resources.format() == oda::ExecutableResources::Format::ne, "NE format");
    check(resources.string(0) == u"A\u20ac\u00e9", "NE CP1252 string conversion");
    check(oda::ExecutableResources::parse(ne(2, {1, 2, 3}, true)).find(2, u"closeu")->data ==
          Bytes({1, 2, 3}), "named NE bitmap preserved");
    for (auto type : {1, 3, 12, 14})
        check(oda::ExecutableResources::parse(ne(type, {3, 2, 1})).find(type, 1)->data ==
              Bytes({3, 2, 1}), "icon/cursor data preserved");
    Bytes menu(4);
    append_word(menu, 0x90); text(menu, "File");
    append_word(menu, 0x80); append_word(menu, 42); text(menu, "Exit");
    Bytes expected(4);
    append_word(expected, 0x90);
    for (auto c : u"File") append_word(expected, c);
    append_word(expected, 0x80); append_word(expected, 42);
    for (auto c : u"Exit") append_word(expected, c);
    check(oda::ExecutableResources::parse(ne(4, menu)).find(4, 1)->data == expected,
          "NE menu normalization");

    Bytes dialog;
    append_dword(dialog, 0x40); dialog.push_back(1);
    for (auto v : {0, 0, 100, 50}) append_word(dialog, v);
    dialog.push_back(0); dialog.push_back(0); text(dialog, "Test");
    append_word(dialog, 8); text(dialog, "System");
    for (auto v : {10, 10, 40, 14, 1}) append_word(dialog, v);
    append_dword(dialog, 0x50000001); dialog.push_back(0x80); text(dialog, "OK");
    dialog.push_back(2); dialog.push_back(0xab); dialog.push_back(0xcd);
    const auto normalized = oda::ExecutableResources::parse(ne(5, dialog)).find(5, 1)->data;
    check(normalized[0] == 0x40 && normalized[8] == 1, "NE dialog header");
    check(normalized[48] == 1 && normalized[51] == 0x50, "aligned Win32 dialog control");
    check(normalized[66] == 0xff && normalized[68] == 0x80, "dialog control class atom");
    check(normalized[76] == 4 && normalized[78] == 0xab && normalized[79] == 0xcd,
          "dialog creation-data size");
    check(oda::ExecutableResources::parse(ne(9, {0x81, 65, 0, 42, 0})).find(9, 1)->data ==
          Bytes({0x81, 0, 65, 0, 42, 0, 0, 0}), "NE accelerator normalization");

    auto bad = ne(6, {255});
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = ne(6, block); word(bad, 0x80, 31);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = ne(6, block); word(bad, 0x84, 65535);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = ne(6, block); word(bad, 0x90, 0x7fff);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    auto original = ne(5, dialog);
    for (std::size_t n = 0; n < original.size(); ++n) {
        Bytes truncated(original.begin(), original.begin() + n);
        rejects([&] { oda::ExecutableResources::parse(truncated); });
    }
}
} // namespace

int main()
{
    try {
        test_pe();
        test_ne();
        std::cout << "Executable resource tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
