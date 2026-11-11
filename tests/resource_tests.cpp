#include "executable_resources.h"
#include "resource_fixtures.h"

#include <iostream>
#include <stdexcept>

namespace
{
using namespace resource_fixture;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
template <class F> void rejects(F operation)
{
    bool rejected = false;
    try {
        operation();
    } catch (const std::runtime_error &) {
        rejected = true;
    }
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
    bad = pe();
    dword(bad, 0x220 + 0x90, 0xfffffff0);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe();
    dword(bad, 0x220 + 0x94, 0xffffffff);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe();
    dword(bad, 0x220 + 0x34, 0x80000180);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe();
    word(bad, 0x58 + 92, 2);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = pe(true);
    word(bad, 0x220 + 0xb0, 65535);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    for (std::size_t n = 0; n < 0x220 + 0x180; ++n) {
        auto truncated = pe();
        truncated.resize(n);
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
              Bytes({1, 2, 3}),
          "named NE bitmap preserved");
    for (auto type : {1, 3, 12, 14})
        check(oda::ExecutableResources::parse(ne(type, {3, 2, 1})).find(type, 1)->data ==
                  Bytes({3, 2, 1}),
              "icon/cursor data preserved");
    Bytes menu(4);
    append_word(menu, 0x90);
    text(menu, "File");
    append_word(menu, 0x80);
    append_word(menu, 42);
    text(menu, "Exit");
    Bytes expected(4);
    append_word(expected, 0x90);
    for (auto c : u"File")
        append_word(expected, c);
    append_word(expected, 0x80);
    append_word(expected, 42);
    for (auto c : u"Exit")
        append_word(expected, c);
    check(oda::ExecutableResources::parse(ne(4, menu)).find(4, 1)->data == expected,
          "NE menu normalization");

    Bytes dialog;
    append_dword(dialog, 0x40);
    dialog.push_back(1);
    for (auto v : {0, 0, 100, 50})
        append_word(dialog, v);
    dialog.push_back(0);
    dialog.push_back(0);
    text(dialog, "Test");
    append_word(dialog, 8);
    text(dialog, "System");
    for (auto v : {10, 10, 40, 14, 1})
        append_word(dialog, v);
    append_dword(dialog, 0x50000001);
    dialog.push_back(0x80);
    text(dialog, "OK");
    dialog.push_back(2);
    dialog.push_back(0xab);
    dialog.push_back(0xcd);
    const auto normalized = oda::ExecutableResources::parse(ne(5, dialog)).find(5, 1)->data;
    check(normalized[0] == 0x40 && normalized[8] == 1, "NE dialog header");
    check(normalized[48] == 1 && normalized[51] == 0x50, "aligned Win32 dialog control");
    check(normalized[66] == 0xff && normalized[68] == 0x80, "dialog control class atom");
    check(normalized[76] == 4 && normalized[78] == 0xab && normalized[79] == 0xcd,
          "dialog creation-data size");
    check(oda::ExecutableResources::parse(ne(9, {0x81, 65, 0, 42, 0})).find(9, 1)->data ==
              Bytes({0x81, 0, 65, 0, 42, 0, 0, 0}),
          "NE accelerator normalization");

    auto bad = ne(6, {255});
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = ne(6, block);
    word(bad, 0x80, 31);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = ne(6, block);
    word(bad, 0x84, 65535);
    rejects([&] { oda::ExecutableResources::parse(bad); });
    bad = ne(6, block);
    word(bad, 0x90, 0x7fff);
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
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
