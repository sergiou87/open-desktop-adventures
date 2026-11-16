#include "winhelp.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <functional>
#include <map>

namespace
{
using Bytes = std::vector<std::uint8_t>;
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
void word(Bytes &b, unsigned value)
{
    b.push_back(value & 255);
    b.push_back((value >> 8) & 255);
}
void dword(Bytes &b, std::uint32_t value)
{
    word(b, value & 65535);
    word(b, value >> 16);
}
void text(Bytes &b, const std::string &value)
{
    b.insert(b.end(), value.begin(), value.end());
    b.push_back(0);
}
void set32(Bytes &b, std::size_t p, std::uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
        b.at(p + i) = (value >> (i * 8)) & 255;
}
Bytes tree(const Bytes &entries, unsigned count)
{
    Bytes b;
    word(b, 0x293b);
    word(b, 2);
    word(b, 256);
    b.resize(26);
    word(b, 0);
    word(b, 0xffff);
    word(b, 1);
    word(b, 1);
    dword(b, count);
    word(b, 256 - 8 - unsigned(entries.size()));
    word(b, count);
    word(b, 0xffff);
    word(b, 0xffff);
    b.insert(b.end(), entries.begin(), entries.end());
    b.resize(38 + 256);
    return b;
}
Bytes fixture(unsigned packing = 0)
{
    std::map<std::string, Bytes> streams;
    auto &system = streams["|SYSTEM"];
    word(system, 0x036c);
    word(system, 21);
    word(system, 1);
    dword(system, 0);
    word(system, 0);
    word(system, 1);
    word(system, 5);
    text(system, "Test");
    auto &font = streams["|FONT"];
    word(font, 1);
    word(font, 1);
    word(font, 8);
    word(font, 28);
    font.resize(28);
    font.push_back(1);
    font.push_back(20);
    font.resize(39);
    Bytes context;
    dword(context, 0x1234);
    dword(context, 0);
    streams["|CONTEXT"] = tree(context, 1);
    Bytes title;
    dword(title, 0);
    text(title, "Start");
    streams["|TTLBTREE"] = tree(title, 1);
    auto &image = streams["|bm0"];
    word(image, 0x506c);
    word(image, 1);
    dword(image, 8);
    image.push_back(6);
    image.push_back(packing);
    word(image, 192);
    word(image, 192);
    image.push_back(2);
    image.push_back(2);
    word(image, 4);
    word(image, 4);
    word(image, 4);
    word(image, 0);
    Bytes pixels{0x40, 0x40, 0x40, 0x40, 0x80, 0x80, 0x80, 0x80};
    if (packing & 1) pixels = {0x81, 0x40, 3, 0x40, 4, 0x80};
    if (packing == 2) {
        // Two overlapping length-three copies after their one-byte seeds.
        pixels = {0x0a, 0x40, 0, 0, 0x80, 0, 0};
    } else if (packing & 2) {
        Bytes compressed;
        for (std::size_t p = 0; p < pixels.size(); p += 8) {
            compressed.push_back(0);
            compressed.insert(compressed.end(), pixels.begin() + p,
                              pixels.begin() + std::min(p + 8, pixels.size()));
        }
        pixels = std::move(compressed);
    }
    word(image, unsigned(pixels.size() * 2));
    word(image, 0);
    dword(image, 36);
    dword(image, 0);
    dword(image, 0);
    dword(image, 0x00ffffff);
    image.insert(image.end(), pixels.begin(), pixels.end());
    auto &topic = streams["|TOPIC"];
    dword(topic, 0xffffffff);
    dword(topic, 12);
    dword(topic, 0);
    dword(topic, 54);
    dword(topic, 5);
    dword(topic, 0xffffffff);
    dword(topic, 66);
    dword(topic, 49);
    topic.push_back(2);
    topic.resize(12 + 49);
    topic.insert(topic.end(), {'S', 't', 'a', 'r', 't'});
    Bytes format;
    word(format, 0x8000);
    format.push_back(18);
    format.insert(format.end(), {0, 128, 0, 0, 0, 0, 0x80, 0, 0, 0xe3});
    dword(format, 0x1234);
    format.insert(format.end(), {0x89, 0x82, 0xff});
    const Bytes data{0, 0, 'L', 'i', 'n', 'k', 0, 0, 0};
    dword(topic, unsigned(21 + format.size() + data.size()));
    dword(topic, unsigned(data.size()));
    dword(topic, 12);
    dword(topic, 0);
    dword(topic, unsigned(21 + format.size()));
    topic.push_back(0x20);
    topic.insert(topic.end(), format.begin(), format.end());
    topic.insert(topic.end(), data.begin(), data.end());
    Bytes file(16), directory;
    for (const auto &item : streams) {
        text(directory, item.first);
        dword(directory, unsigned(file.size()));
        dword(file, unsigned(item.second.size() + 9));
        dword(file, unsigned(item.second.size()));
        file.push_back(4);
        file.insert(file.end(), item.second.begin(), item.second.end());
    }
    const unsigned directoryOffset = unsigned(file.size());
    const auto index = tree(directory, unsigned(streams.size()));
    dword(file, unsigned(index.size() + 9));
    dword(file, unsigned(index.size()));
    file.push_back(4);
    file.insert(file.end(), index.begin(), index.end());
    set32(file, 0, 0x35f3f);
    set32(file, 4, directoryOffset);
    set32(file, 8, 0xffffffff);
    set32(file, 12, unsigned(file.size()));
    return file;
}
void parser_tests()
{
    const Bytes bytes = fixture();
    const auto manual = oda::help::Manual::parse(bytes);
    check(manual.title == "Test" && manual.topics.size() == 1 && manual.topics[0].title == "Start",
          "synthetic title/index decoding");
    bool linked = false;
    for (const auto &run : manual.topics[0].runs)
        if (run.text == "Link") linked = run.clickable && run.link == 0;
    check(linked, "synthetic internal context link resolves to its exact topic");
    for (unsigned packing = 0; packing < 4; ++packing) {
        const auto decoded = oda::help::Manual::parse(fixture(packing));
        check(decoded.images.size() == 1 && decoded.images[0].width == 2 &&
                  decoded.images[0].height == 2 && decoded.images[0].pixels == Bytes({1, 0, 0, 1}),
              "raw, RLE, LZ77 and combined picture compression decode top-down");
    }
    auto rejects = [](const Bytes &bad) {
        try {
            oda::help::Manual::parse(bad);
        } catch (const std::runtime_error &) {
            return;
        }
        throw std::runtime_error("Malformed WinHelp data was accepted");
    };
    Bytes compressed = fixture(2);
    const Bytes backReference{0x0a, 0x40, 0, 0, 0x80, 0, 0};
    const auto token = std::search(compressed.begin(), compressed.end(), backReference.begin(),
                                   backReference.end());
    check(token != compressed.end(), "synthetic compressed picture fixture");
    *(token + 2) = 0xff;
    rejects(compressed);
    for (std::size_t length = 0; length < bytes.size(); length += 17)
        rejects(Bytes(bytes.begin(), bytes.begin() + length));
    Bytes bad = bytes;
    set32(bad, 4, 0xfffffff0);
    rejects(bad);
    bad = bytes;
    set32(bad, 0, 0);
    rejects(bad);
    // A leaf page must never follow itself.
    bad = bytes;
    const auto directory = std::size_t(bytes[4]) | (std::size_t(bytes[5]) << 8) |
                           (std::size_t(bytes[6]) << 16) | (std::size_t(bytes[7]) << 24);
    bad[directory + 9 + 38 + 6] = 0;
    bad[directory + 9 + 38 + 7] = 0;
    rejects(bad);
    bad = bytes;
    const Bytes link{0xe3, 0x34, 0x12, 0, 0};
    const auto at = std::search(bad.begin(), bad.end(), link.begin(), link.end());
    check(at != bad.end(), "synthetic hyperlink fixture");
    *(at + 1) = 0x35;
    rejects(bad);
    for (const Bytes unsupported : {Bytes{0xc8, 5, 0, 'x', 0}, Bytes{0xea, 2, 0, 0, 0}}) {
        bad = bytes;
        const auto start = std::search(bad.begin(), bad.end(), link.begin(), link.end());
        std::copy(unsupported.begin(), unsupported.end(), start);
        const auto decoded = oda::help::Manual::parse(bad);
        bool disabled = false;
        for (const auto &run : decoded.topics[0].runs)
            if (run.text == "Link")
                disabled = run.clickable && run.link == -1 && !run.unavailable.empty();
        check(disabled, "macro and external links remain inert and have an explicit explanation");
    }
    for (std::size_t offset = 0; offset < bytes.size(); offset += 13) {
        bad = bytes;
        bad[offset] ^= 0x80;
        try {
            oda::help::Manual::parse(bad);
        } catch (const std::runtime_error &) { /* A rejected mutation is expected. */
        }
    }
}
} // namespace

int main(int argc, char **argv)
{
    try {
        parser_tests();
        for (int i = 1; i < argc; ++i) {
            const auto manual = oda::help::Manual::load(std::filesystem::u8path(argv[i]));
            std::size_t links = 0, pictures = 0;
            for (const auto &topic : manual.topics)
                for (const auto &run : topic.runs) {
                    if (run.link >= 0) ++links;
                    if (run.image >= 0) ++pictures;
                }
            std::cout << manual.topics.size() << " topics, " << links << " links, " << pictures
                      << " pictures\n";
            if (manual.topics.size() < 20 || !pictures)
                throw std::runtime_error("Original manual must contain topics and images");
            if (manual.images.size() == 16) {
                check(manual.topics.size() == 34 && links == 32 && pictures == 16,
                      "all original Indy topics, hyperlinks and pictures must be decoded");
                int first = -1;
                for (const auto &run : manual.topics[manual.contents].runs)
                    if (run.link >= 0) {
                        first = run.link;
                        break;
                    }
                check(first == 1, "Indy's first contents hyperlink opens the original story topic");
            } else {
                check(manual.topics.size() == 25 && manual.images.size() == 32 && links == 0 &&
                          pictures == 32,
                      "all original Yoda topics and pictures must be decoded");
            }
            for (const auto &topic : manual.topics)
                for (const auto &run : topic.runs)
                    if (run.clickable && run.unavailable.empty())
                        check(run.link >= 0 && std::size_t(run.link) < manual.topics.size(),
                              "every original internal hyperlink must resolve");
        }
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
