#include "winhelp.h"

// Format reference: https://github.com/pmachapman/helpdeco/blob/master/helpfile.txt
// This reader executes no WinHelp macros or Windows code.
#include <algorithm>
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>

namespace oda::help
{
namespace
{
using Bytes = std::vector<std::uint8_t>;
constexpr std::size_t max_file = 16 * 1024 * 1024;
[[noreturn]] void invalid(const std::string &reason)
{
    throw std::runtime_error("WinHelp: " + reason);
}
struct Reader {
    const Bytes &data;
    std::size_t pos = 0, end;
    explicit Reader(const Bytes &bytes) : data(bytes), end(bytes.size()) {}
    Reader(const Bytes &bytes, std::size_t offset, std::size_t count)
        : data(bytes), pos(offset), end(offset)
    {
        if (offset > bytes.size() || count > bytes.size() - offset) invalid("truncated data");
        end += count;
    }
    void need(std::size_t count) const
    {
        if (pos > end || count > end - pos)
            invalid("truncated record at " + std::to_string(pos) + "/" + std::to_string(end) +
                    " reading " + std::to_string(count));
    }
    std::uint8_t byte()
    {
        need(1);
        return data[pos++];
    }
    std::uint16_t word()
    {
        const auto a = byte();
        return a | (byte() << 8);
    }
    std::uint32_t dword()
    {
        const auto a = word();
        return a | (std::uint32_t(word()) << 16);
    }
    void skip(std::size_t count)
    {
        need(count);
        pos += count;
    }
    Bytes take(std::size_t count)
    {
        need(count);
        Bytes result(data.begin() + pos, data.begin() + pos + count);
        pos += count;
        return result;
    }
    std::string string(bool allow_end = false)
    {
        std::string result;
        while (pos < end) {
            const char ch = byte();
            if (!ch) return result;
            result += ch;
        }
        if (allow_end) return result;
        invalid("unterminated string at " + std::to_string(pos) + "/" +
                std::to_string(data.size()));
    }
    unsigned compact_word()
    {
        const unsigned a = byte();
        return (a >> 1) + ((a & 1) ? unsigned(byte()) * 128 : 0);
    }
    int compact_signed_word()
    {
        need(1);
        const bool wide = data[pos] & 1;
        return int(compact_word()) - (wide ? 16384 : 64);
    }
    std::uint32_t compact_long()
    {
        const std::uint32_t a = word();
        return (a >> 1) + ((a & 1) ? std::uint32_t(word()) * 32768 : 0);
    }
    int compact_signed_long()
    {
        need(2);
        const bool wide = data[pos] & 1;
        return int(compact_long()) - (wide ? 67108864 : 16384);
    }
};

Bytes lz77(const Bytes &input, std::size_t limit)
{
    Reader r(input);
    Bytes output;
    while (r.pos < r.end && output.size() < limit) {
        const unsigned flags = r.byte();
        for (unsigned bit = 1; bit <= 128 && r.pos < r.end && output.size() < limit; bit <<= 1) {
            if (!(flags & bit)) {
                output.push_back(r.byte());
            } else {
                const unsigned token = r.word(), distance = (token & 4095) + 1,
                               count = (token >> 12) + 3;
                if (distance > output.size() || count > limit - output.size())
                    invalid("invalid compressed back-reference");
                for (unsigned i = 0; i < count; ++i)
                    output.push_back(output[output.size() - distance]);
            }
        }
    }
    return output;
}

Bytes unpack(const Bytes &input, unsigned packing, std::size_t limit)
{
    if (packing > 3) invalid("unsupported picture compression");
    Bytes data = packing & 2 ? lz77(input, limit * 2 + 1024) : input;
    if (packing & 1) {
        Reader r(data);
        Bytes decoded;
        while (r.pos < r.end) {
            const unsigned n = r.byte(), count = n & 127;
            if (count > limit - decoded.size()) invalid("oversized picture");
            if (n & 128) {
                const auto bytes = r.take(count);
                decoded.insert(decoded.end(), bytes.begin(), bytes.end());
            } else {
                const auto value = r.byte();
                decoded.insert(decoded.end(), count, value);
            }
        }
        data = std::move(decoded);
    }
    if (data.size() > limit) invalid("oversized picture");
    return data;
}

Bytes stream(const Bytes &file, std::size_t offset)
{
    Reader r(file, offset, file.size() - std::min(offset, file.size()));
    const auto reserved = r.dword(), used = r.dword();
    r.byte();
    if (reserved < 9 || used > reserved - 9) invalid("invalid internal file size");
    return r.take(used);
}

// Enumerate B+ tree leaves; all offsets are relative to the tree's bounded internal stream.
template <class Entry> void leaves(const Bytes &data, Entry entry)
{
    Reader h(data);
    if (h.word() != 0x293b) invalid("invalid directory/index signature");
    h.word();
    const unsigned size = h.word();
    h.skip(20);
    int page = static_cast<std::int16_t>(h.word());
    h.word();
    const unsigned pages = h.word(), levels = h.word();
    h.dword();
    if (size < 8 || !pages || pages > 16384 || !levels || levels > 16 ||
        pages > (data.size() - h.pos) / size)
        invalid("invalid directory/index dimensions");
    auto read_page = [&](int id) {
        if (id < 0 || unsigned(id) >= pages) invalid("invalid directory/index page");
        return Reader(data, 38 + std::size_t(id) * size, size);
    };
    for (unsigned i = 1; i < levels; ++i) {
        auto p = read_page(page);
        p.skip(4);
        page = static_cast<std::int16_t>(p.word());
    }
    std::set<int> seen;
    while (page != -1) {
        if (!seen.insert(page).second) invalid("cyclic directory/index");
        auto p = read_page(page);
        const unsigned unused = p.word(), count = p.word();
        p.word();
        const int next = static_cast<std::int16_t>(p.word());
        if (unused > size - 8 || count > size) invalid("invalid directory/index entries");
        p.end -= unused;
        for (unsigned i = 0; i < count; ++i)
            entry(p);
        page = next;
    }
}

Image picture(const Bytes &data)
{
    Reader group(data);
    const unsigned magic = group.word(), count = group.word();
    if ((magic != 0x506c && magic != 0x706c) || !count) invalid("unsupported picture group");
    const unsigned start = group.dword();
    Reader r(data, start, data.size() - std::min<std::size_t>(start, data.size()));
    const unsigned type = r.byte(), packing = r.byte();
    if (type != 6) invalid("unsupported picture type (expected DIB)");
    r.compact_long(); // dpi
    r.compact_long();
    const unsigned planes = r.compact_word(), bits = r.compact_word();
    Image image;
    const unsigned width = r.compact_long(), height = r.compact_long();
    unsigned colors = r.compact_long();
    r.compact_long(); // transparency hint
    const unsigned compressed = r.compact_long();
    r.compact_long(); // hotspot size
    const unsigned offset = r.dword();
    r.dword();
    if (planes != 1 || (bits != 1 && bits != 4 && bits != 8 && bits != 24) || !width || !height ||
        width > 2048 || height > 2048)
        invalid("unsupported picture dimensions/depth: " + std::to_string(width) + "x" +
                std::to_string(height) + ", planes " + std::to_string(planes) + ", bits " +
                std::to_string(bits));
    if (!colors && bits <= 8) colors = 1u << bits;
    if (colors > 256) invalid("oversized picture palette");
    for (unsigned i = 0; i < colors; ++i) {
        const auto b = r.byte(), g = r.byte(), red = r.byte();
        r.byte();
        image.colors[i] = (red << 16) | (g << 8) | b;
    }
    if (offset < r.pos - start) invalid("picture pixels overlap their header/palette");
    const std::size_t pitch = ((width * bits + 31) / 32) * 4;
    Reader pixels(data, std::size_t(start) + offset, compressed);
    const Bytes raw = unpack(pixels.take(compressed), packing, pitch * height);
    if (raw.size() != pitch * height) invalid("truncated picture pixels");
    image.width = width;
    image.height = height;
    if (bits == 24) {
        image.rgb.resize(std::size_t(width) * height);
        for (unsigned y = 0; y < height; ++y)
            for (unsigned x = 0; x < width; ++x) {
                const auto p = (height - 1 - y) * pitch + x * 3;
                image.rgb[y * width + x] = (raw[p + 2] << 16) | (raw[p + 1] << 8) | raw[p];
            }
        return image;
    }
    image.pixels.resize(std::size_t(width) * height);
    for (unsigned y = 0; y < height; ++y)
        for (unsigned x = 0; x < width; ++x) {
            const auto value = raw[(height - 1 - y) * pitch + (x * bits) / 8];
            const unsigned index = (value >> (8 - bits - ((x * bits) % 8))) & ((1u << bits) - 1);
            if (index >= colors) invalid("picture palette index out of range");
            image.pixels[y * width + x] = index;
        }
    return image;
}

void paragraph(Reader &r)
{
    r.skip(4); // two legacy byte fields and paragraph id
    const unsigned flags = r.word();
    if (flags & 1) r.compact_long();
    for (unsigned bit = 2; bit <= 64; bit <<= 1)
        if (flags & bit) r.compact_word();
    if (flags & 256) r.skip(3);
    if (flags & 512) {
        const int count = r.compact_signed_word();
        if (count < 0 || count > 1024) invalid("invalid tab stop count");
        for (int i = 0; i < count; ++i)
            if (r.compact_word() & 0x4000) r.compact_word();
    }
}
} // namespace

Manual Manual::load(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input) throw std::runtime_error("Cannot open original game manual: " + path.u8string());
    const auto size = input.tellg();
    if (size < 16 || size > std::streamoff(max_file)) invalid("invalid file size");
    Bytes data(static_cast<std::size_t>(size));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char *>(data.data()), data.size()))
        invalid("cannot read file");
    return parse(data);
}

Manual Manual::parse(const Bytes &bytes)
{
    if (bytes.size() > max_file) invalid("file too large");
    Reader file(bytes);
    if (file.dword() != 0x35f3f) invalid("invalid file signature");
    const unsigned directory = file.dword();
    file.dword();
    const unsigned declared = file.dword();
    if (declared < 16 || declared > bytes.size()) invalid("truncated file");
    // Some original files have a trailer beyond EntireFileSize; it is not part of any stream.
    const Bytes bounded(bytes.begin(), bytes.begin() + declared);
    std::map<std::string, Bytes> streams;
    std::size_t streamBytes = 0;
    leaves(stream(bounded, directory), [&](Reader &entry) {
        const auto name = entry.string();
        const auto offset = entry.dword();
        if (name.size() > 1024 || streams.size() >= 4096 || streams.count(name))
            invalid("invalid internal directory");
        auto data = stream(bounded, offset);
        streamBytes += data.size();
        if (streamBytes > max_file * 4) invalid("oversized internal directory");
        streams.emplace(name, std::move(data));
    });
    auto required = [&](const char *name) -> const Bytes & {
        const auto found = streams.find(name);
        if (found == streams.end()) invalid(std::string("missing ") + name);
        return found->second;
    };
    Manual manual;
    Reader system(required("|SYSTEM"));
    if (system.word() != 0x036c) invalid("invalid system signature");
    const unsigned version = system.word();
    system.word();
    system.dword();
    const unsigned flags = system.word();
    if ((version != 21 && version != 33) || (flags != 0 && flags != 4 && flags != 8))
        invalid("unsupported help version/compression");
    std::uint32_t contents = 0;
    while (system.pos < system.end) {
        const auto kind = system.word(), count = system.word();
        Reader rec(system.data, system.pos, count);
        system.skip(count);
        if (kind == 1) manual.title = rec.string();
        if (kind == 3) contents = rec.dword();
        // Other records describe Windows UI or executable macros, never executed by this reader.
    }
    Reader font(required("|FONT"));
    const unsigned faces = font.word(), descriptors = font.word(), names = font.word(),
                   offset = font.word();
    if (names != 8 || !faces || !descriptors || offset < names || offset - names < faces ||
        descriptors > 512)
        invalid("unsupported font table");
    Reader styles(font.data, offset, descriptors * 11);
    for (unsigned i = 0; i < descriptors; ++i) {
        Font value;
        const unsigned attributes = styles.byte();
        value.bold = attributes & 1;
        value.italic = attributes & 2;
        value.underline = attributes & 4;
        value.half_points = styles.byte();
        styles.skip(9);
        manual.fonts.push_back(value);
    }
    std::map<int, int> images;
    std::size_t picturePixels = 0;
    for (const auto &entry : streams) {
        if (entry.first.compare(0, 3, "|bm") != 0) continue;
        const auto suffix = entry.first.substr(3);
        if (suffix.empty() || suffix.size() > 5 ||
            suffix.find_first_not_of("0123456789") != std::string::npos)
            invalid("invalid picture name");
        images.emplace(std::stoi(suffix), int(manual.images.size()));
        manual.images.push_back(picture(entry.second));
        picturePixels += std::size_t(manual.images.back().width) * manual.images.back().height;
        if (picturePixels > max_file) invalid("too many decoded picture pixels");
    }
    const auto &topicData = required("|TOPIC");
    const unsigned blockSize = flags == 8 ? 2048 : 4096;
    std::vector<Bytes> blocks;
    std::size_t blockBytes = 0;
    for (std::size_t p = 0; p < topicData.size(); p += blockSize) {
        const auto count = std::min<std::size_t>(blockSize, topicData.size() - p);
        if (count < 12) invalid("truncated topic block");
        Reader block(topicData, p + 12, count - 12);
        Bytes payload = block.take(count - 12);
        blocks.push_back(flags ? lz77(payload, 16384) : std::move(payload));
        blockBytes += blocks.back().size();
        if (blockBytes > max_file * 4) invalid("too many decoded topic bytes");
    }
    auto topic_bytes = [&](std::uint32_t position, std::size_t size) {
        if (position < 12 || size > max_file) invalid("invalid topic position/size");
        std::size_t block = (position - 12) / 16384, offsetInBlock = (position - 12) % 16384;
        Bytes result;
        while (size) {
            if (block >= blocks.size() || offsetInBlock >= blocks[block].size())
                invalid("invalid topic block offset");
            const auto count = std::min(size, blocks[block].size() - offsetInBlock);
            result.insert(result.end(), blocks[block].begin() + offsetInBlock,
                          blocks[block].begin() + offsetInBlock + count);
            size -= count;
            ++block;
            offsetInBlock = 0;
        }
        return result;
    };
    std::map<std::uint32_t, std::uint32_t> contexts;
    leaves(required("|CONTEXT"), [&](Reader &r) {
        if (contexts.size() >= 65536) invalid("too many link contexts");
        const auto hash = r.dword(), target = r.dword();
        contexts.emplace(hash, target);
    });
    std::set<std::uint32_t> visited;
    std::map<unsigned, unsigned> characters;
    std::uint32_t position = 12;
    std::size_t decodedBytes = 0;
    while (position != 0 && position != 0xffffffffu) {
        if (!visited.insert(position).second || visited.size() > 65536)
            invalid("cyclic topic chain");
        const auto header = topic_bytes(position, 21);
        Reader h(header);
        const unsigned size = h.dword(), textSize = h.dword();
        h.dword();
        const auto next = h.dword();
        const unsigned formatSize = h.dword(), type = h.byte();
        if (size == 0 && (!next || next == 0xffffffffu)) break; // terminal marker
        if (size < 21 || formatSize < 21 || formatSize > size || textSize > size - formatSize)
            invalid("invalid topic record (phrase-compressed manuals are not supported)");
        if (size > max_file * 4 - decodedBytes) invalid("too much decoded topic data");
        decodedBytes += size;
        const auto data = topic_bytes(position, size);
        Reader format(data, 21, formatSize - 21), text(data, formatSize, textSize);
        const unsigned block = (position - 12) / 16384;
        try {
            if (type == 2) {
                if (manual.topics.size() >= 4096) invalid("too many topics");
                Topic topic;
                topic.title = text.string(true);
                topic.offset = block * 32768 + characters[block];
                manual.topics.push_back(std::move(topic));
            } else if (type == 0x20 && !manual.topics.empty()) {
                format.compact_long();
                const unsigned length = format.compact_word();
                paragraph(format);
                Run style;
                auto emit = [&](std::string value, int image = -1) {
                    if (value.empty() && image < 0) return;
                    if (manual.topics.back().runs.size() >= 65536) invalid("too many text runs");
                    Run run = style;
                    run.text = std::move(value);
                    run.image = image;
                    manual.topics.back().runs.push_back(std::move(run));
                };
                for (;;) {
                    if (text.pos < text.end) emit(text.string());
                    const unsigned command = format.byte();
                    if (command == 0xff) break;
                    switch (command) {
                    case 0x80:
                        style.font = format.word();
                        if (unsigned(style.font) >= manual.fonts.size())
                            invalid("invalid font reference");
                        break;
                    case 0x81:
                    case 0x82: emit("\n"); break;
                    case 0x83: emit("\t"); break;
                    case 0x89:
                        style.clickable = false;
                        style.unavailable.clear();
                        break;
                    case 0x8b: emit(" "); break;
                    case 0x8c: break;
                    case 0x86:
                    case 0x87:
                    case 0x88: {
                        const unsigned kind = format.byte();
                        const int count = format.compact_signed_long();
                        if (count < 0) invalid("invalid picture record size");
                        if (kind == 0x22)
                            format.compact_word(); // hotspot count precedes the picture union
                        Reader image(format.data, format.pos, count);
                        format.skip(count);
                        if (kind != 3 && kind != 0x22) invalid("unsupported embedded object");
                        if (image.word() != 0) invalid("unsupported inline picture");
                        const unsigned number = image.word();
                        const auto found = images.find(number);
                        if (found == images.end()) invalid("missing picture reference");
                        emit("", found->second);
                        break;
                    }
                    case 0xe0:
                    case 0xe1:
                    case 0xe2:
                    case 0xe3:
                    case 0xe6:
                    case 0xe7:
                        style.clickable = true;
                        style.context = command != 0xe0 && command != 0xe1;
                        style.reference = format.dword();
                        style.unavailable.clear();
                        break;
                    case 0xc8:
                    case 0xcc: {
                        const unsigned length = format.word();
                        if (length < 3) invalid("invalid macro link");
                        format.skip(length - 3);
                        style.clickable = true;
                        style.unavailable =
                            "This link uses a Windows Help macro, which is not executed.";
                        break;
                    }
                    case 0xea:
                    case 0xeb:
                    case 0xee:
                    case 0xef: {
                        const unsigned length = format.word();
                        format.skip(length);
                        style.clickable = true;
                        style.unavailable =
                            "Links to external Windows help files are not supported.";
                        break;
                    }
                    default: invalid("unsupported text command " + std::to_string(command));
                    }
                }
                Run newline;
                newline.text = "\n";
                manual.topics.back().runs.push_back(std::move(newline));
                characters[block] += length;
            } else {
                invalid("unsupported topic record type " + std::to_string(type));
            }
        } catch (const std::runtime_error &error) {
            invalid("topic record " + std::to_string(position) + ": " + error.what());
        }
        position = next;
    }
    if (manual.topics.empty()) invalid("manual has no topics");
    // The title index supplies exact character-based offsets, including embedded hotspots.
    std::map<std::uint32_t, std::string> titles;
    leaves(required("|TTLBTREE"), [&](Reader &r) {
        if (titles.size() >= 4096) invalid("too many topic titles");
        const auto offset = r.dword();
        titles.emplace(offset, r.string());
    });
    if (titles.size() != manual.topics.size())
        invalid("topic/title index count mismatch " + std::to_string(manual.topics.size()) + "/" +
                std::to_string(titles.size()));
    std::size_t titleIndex = 0;
    for (const auto &entry : titles) {
        auto &topic = manual.topics[titleIndex++];
        if (topic.title != entry.second) invalid("topic/title index order mismatch");
        topic.offset = entry.first;
    }
    auto resolve = [&](std::uint32_t offset) {
        if (offset / 32768 >= blocks.size()) return -1;
        int result = -1;
        for (std::size_t i = 0; i < manual.topics.size(); ++i)
            if (manual.topics[i].offset <= offset) result = int(i);
        return result;
    };
    const int first = resolve(contents);
    if (first < 0) invalid("invalid contents topic offset");
    manual.contents = std::size_t(first);
    for (auto &topic : manual.topics)
        for (auto &run : topic.runs) {
            if (!run.clickable || !run.unavailable.empty()) continue;
            auto ref = run.reference;
            if (run.context) {
                const auto found = contexts.find(ref);
                if (found == contexts.end()) invalid("unknown internal link context");
                ref = found->second;
            }
            run.link = resolve(ref);
            if (run.link < 0) invalid("unknown internal link target");
        }
    return manual;
}
} // namespace oda::help
