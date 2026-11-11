#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace resource_fixture
{
using Bytes = std::vector<std::uint8_t>;

inline void word(Bytes &b, std::size_t p, std::uint16_t v)
{
    b.at(p) = v & 255;
    b.at(p + 1) = v >> 8;
}
inline void dword(Bytes &b, std::size_t p, std::uint32_t v)
{
    word(b, p, v & 65535);
    word(b, p + 2, v >> 16);
}
inline void append_word(Bytes &b, std::uint16_t v)
{
    b.push_back(v & 255);
    b.push_back(v >> 8);
}
inline void append_dword(Bytes &b, std::uint32_t v)
{
    append_word(b, v & 65535);
    append_word(b, v >> 16);
}
inline void text(Bytes &b, const std::string &value)
{
    b.insert(b.end(), value.begin(), value.end());
    b.push_back(0);
}
inline Bytes strings(const std::u16string &value)
{
    Bytes b;
    append_word(b, static_cast<std::uint16_t>(value.size()));
    for (auto c : value)
        append_word(b, c);
    for (int i = 1; i < 16; ++i)
        append_word(b, 0);
    return b;
}
inline Bytes ne(std::uint16_t type, const Bytes &data, bool named = false)
{
    Bytes b(0x200 + data.size());
    word(b, 0, 0x5a4d);
    dword(b, 0x3c, 0x40);
    word(b, 0x40, 0x454e);
    word(b, 0x64, 0x40);
    word(b, 0x66, 0xc0);
    word(b, 0x80, 0);
    word(b, 0x82, 0x8000 | type);
    word(b, 0x84, 1);
    word(b, 0x8a, 0x200);
    word(b, 0x8c, static_cast<std::uint16_t>(data.size()));
    word(b, 0x90, named ? 0x30 : 0x8001);
    b[0xb0] = 6;
    for (int i = 0; i < 6; ++i)
        b[0xb1 + i] = "CLOSEU"[i];
    std::copy(data.begin(), data.end(), b.begin() + 0x200);
    return b;
}
inline Bytes pe(bool named = false)
{
    Bytes b(0x600);
    word(b, 0, 0x5a4d);
    dword(b, 0x3c, 0x40);
    dword(b, 0x40, 0x4550);
    word(b, 0x46, 1);
    word(b, 0x54, 224);
    word(b, 0x58, 0x10b);
    dword(b, 0x58 + 92, 16);
    dword(b, 0x58 + 112, 0x3020);
    dword(b, 0x58 + 116, 0x180);
    auto section = 0x58 + 224;
    dword(b, section + 12, 0x3000);
    dword(b, section + 16, 0x400);
    dword(b, section + 20, 0x200);
    constexpr auto root = 0x220;
    word(b, root + 14, 1);
    dword(b, root + 16, named ? 2 : 6);
    dword(b, root + 20, 0x80000020);
    word(b, root + 0x20 + (named ? 12 : 14), 1);
    dword(b, root + 0x30, named ? 0x800000b0 : 1);
    dword(b, root + 0x34, 0x80000040);
    word(b, root + 0x40 + 14, 2);
    dword(b, root + 0x50, 0x040a);
    dword(b, root + 0x54, 0x80);
    dword(b, root + 0x58, 0x0409);
    dword(b, root + 0x5c, 0x90);
    auto spanish = strings(u"Espanol"), english = strings(u"English");
    dword(b, root + 0x80, 0x3120);
    dword(b, root + 0x84, static_cast<std::uint32_t>(spanish.size()));
    dword(b, root + 0x90, 0x3160);
    dword(b, root + 0x94, static_cast<std::uint32_t>(english.size()));
    std::copy(spanish.begin(), spanish.end(), b.begin() + root + 0x100);
    std::copy(english.begin(), english.end(), b.begin() + root + 0x140);
    word(b, root + 0xb0, 6);
    for (int i = 0; i < 6; ++i)
        word(b, root + 0xb2 + i * 2, u"CLOSEU"[i]);
    return b;
}

struct NeResource {
    std::uint16_t type, id;
    std::string name;
    Bytes data;
};

inline Bytes ne(const std::vector<NeResource> &resources)
{
    Bytes b(0x2000);
    word(b, 0, 0x5a4d);
    dword(b, 0x3c, 0x40);
    word(b, 0x40, 0x454e);
    word(b, 0x64, 0x40);
    word(b, 0x66, 0x1fc0);
    std::size_t offset = 0x82, name_offset = offset + resources.size() * 20 + 2;
    for (const auto &resource : resources) {
        word(b, offset, resource.type | 0x8000);
        word(b, offset + 2, 1);
        word(b, offset + 8, static_cast<std::uint16_t>(b.size()));
        word(b, offset + 10, static_cast<std::uint16_t>(resource.data.size()));
        if (resource.name.empty()) {
            word(b, offset + 14, resource.id | 0x8000);
        } else {
            word(b, offset + 14, static_cast<std::uint16_t>(name_offset - 0x80));
            b.at(name_offset++) = static_cast<std::uint8_t>(resource.name.size());
            for (auto ch : resource.name)
                b.at(name_offset++) = ch;
        }
        b.insert(b.end(), resource.data.begin(), resource.data.end());
        offset += 20;
    }
    return b;
}
} // namespace resource_fixture
