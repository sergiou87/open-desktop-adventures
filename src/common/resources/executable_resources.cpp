#include "executable_resources.h"
#include "windows_text.h"

#include <algorithm>
#include <cstdio>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

namespace oda
{
namespace
{

constexpr std::size_t max_file_size = 64 * 1024 * 1024;
constexpr std::size_t max_resources = 4096;

[[noreturn]] void invalid(const char *detail)
{
    throw std::runtime_error(std::string("Invalid executable resources: ") + detail);
}

void charge(std::size_t &total, std::size_t size)
{
    if (size > max_file_size - total) invalid("resource payload limit exceeded");
    total += size;
}

class Reader
{
  public:
    explicit Reader(const std::vector<std::uint8_t> &bytes) : bytes_(bytes) {}
    void require(std::size_t offset, std::size_t size) const
    {
        if (offset > bytes_.size() || size > bytes_.size() - offset)
            invalid("truncated or out-of-range data");
    }
    std::uint8_t byte(std::size_t offset) const
    {
        require(offset, 1);
        return bytes_[offset];
    }
    std::uint16_t word(std::size_t offset) const
    {
        require(offset, 2);
        return bytes_[offset] | (std::uint16_t(bytes_[offset + 1]) << 8);
    }
    std::uint32_t dword(std::size_t offset) const
    {
        return word(offset) | (std::uint32_t(word(offset + 2)) << 16);
    }
    std::vector<std::uint8_t> copy(std::size_t offset, std::size_t size) const
    {
        require(offset, size);
        return {bytes_.begin() + offset, bytes_.begin() + offset + size};
    }

  private:
    const std::vector<std::uint8_t> &bytes_;
};

void put_word(std::vector<std::uint8_t> &out, std::uint16_t value)
{
    out.push_back(value & 0xff);
    out.push_back(value >> 8);
}

void put_dword(std::vector<std::uint8_t> &out, std::uint32_t value)
{
    put_word(out, value & 0xffff);
    put_word(out, value >> 16);
}

class NeTemplate
{
  public:
    explicit NeTemplate(const std::vector<std::uint8_t> &data) : reader(data) {}
    std::uint8_t byte() { return reader.byte(position++); }
    std::uint16_t word()
    {
        auto v = reader.word(position);
        position += 2;
        return v;
    }
    std::uint32_t dword()
    {
        auto v = reader.dword(position);
        position += 4;
        return v;
    }
    void text(std::vector<std::uint8_t> &out)
    {
        for (auto ch = byte(); ch; ch = byte())
            put_word(out, decode_windows_1252(ch));
        put_word(out, 0);
    }
    void name(std::vector<std::uint8_t> &out, bool control_class = false)
    {
        auto ch = reader.byte(position);
        if (ch == 0xff) {
            byte();
            put_word(out, 0xffff);
            put_word(out, word());
        } else if (control_class && ch >= 0x80 && ch <= 0x85) {
            put_word(out, 0xffff);
            put_word(out, byte());
        } else {
            text(out);
        }
    }
    Reader reader;
    std::size_t position = 0;
};

void convert_menu(NeTemplate &in, std::vector<std::uint8_t> &out, unsigned depth, unsigned &count)
{
    if (depth > 16) invalid("menu nesting limit exceeded");
    for (;;) {
        if (++count > max_resources) invalid("menu item limit exceeded");
        auto flags = in.word();
        put_word(out, flags);
        if (!(flags & 0x10)) put_word(out, in.word());
        in.text(out);
        if (flags & 0x10) convert_menu(in, out, depth + 1, count);
        if (flags & 0x80) return;
    }
}

std::vector<std::uint8_t> normalize_ne(std::uint32_t type, const std::vector<std::uint8_t> &data)
{
    NeTemplate in(data);
    std::vector<std::uint8_t> out;
    if (type == 6) {
        for (int i = 0; i < 16; ++i) {
            auto size = in.byte();
            put_word(out, size);
            for (unsigned j = 0; j < size; ++j)
                put_word(out, decode_windows_1252(in.byte()));
        }
    } else if (type == 4) {
        if (in.word() != 0 || in.word() != 0) invalid("unsupported NE menu header");
        put_dword(out, 0);
        unsigned count = 0;
        convert_menu(in, out, 0, count);
    } else if (type == 5) {
        auto style = in.dword();
        auto count = in.byte();
        put_dword(out, style);
        put_dword(out, 0);
        put_word(out, count);
        for (int i = 0; i < 4; ++i)
            put_word(out, in.word());
        in.name(out);
        in.name(out);
        in.text(out);
        if (style & 0x40) {
            put_word(out, in.word());
            in.text(out);
        }
        for (unsigned i = 0; i < count; ++i) {
            while (out.size() % 4)
                out.push_back(0);
            std::uint16_t rect_and_id[5];
            for (auto &value : rect_and_id)
                value = in.word();
            put_dword(out, in.dword());
            put_dword(out, 0);
            for (auto value : rect_and_id)
                put_word(out, value);
            in.name(out, true);
            in.name(out);
            auto extra = in.byte();
            // Win32's size includes its own WORD; NE's byte counts data only.
            put_word(out, extra ? extra + 2 : 0);
            for (unsigned j = 0; j < extra; ++j)
                out.push_back(in.byte());
        }
    } else if (type == 9) {
        std::uint8_t flags;
        do {
            flags = in.byte();
            put_word(out, flags);
            put_word(out, in.word());
            put_word(out, in.word());
            put_word(out, 0);
        } while (!(flags & 0x80));
    } else {
        return data;
    }
    return out;
}

std::vector<Resource> read_ne(const Reader &in, std::size_t base)
{
    in.require(base, 0x40);
    auto start = base + in.word(base + 0x24);
    auto end = base + in.word(base + 0x26);
    if (end < start + 2) invalid("invalid NE resource table");
    in.require(start, end - start);
    auto shift = in.word(start);
    if (shift > 16) invalid("invalid NE resource alignment");
    auto key = [&](std::uint16_t value) {
        ResourceKey result;
        if (value & 0x8000) {
            result.id = value & 0x7fff;
        } else {
            auto offset = start + value;
            if (offset >= end) invalid("NE name outside resource table");
            auto length = in.byte(offset++);
            if (length > end - offset) invalid("truncated NE resource name");
            result.named = true;
            for (unsigned i = 0; i < length; ++i)
                result.name += decode_windows_1252(in.byte(offset + i));
        }
        return result;
    };
    std::vector<Resource> resources;
    std::size_t total = 0;
    std::size_t offset = start + 2;
    for (;;) {
        if (offset > end || end - offset < 2) invalid("unterminated NE resource table");
        auto type = in.word(offset);
        if (!type) break;
        if (end - offset < 8) invalid("truncated NE type");
        auto count = in.word(offset + 2);
        offset += 8;
        if (count > max_resources - resources.size() || count > (end - offset) / 12)
            invalid("invalid NE resource count");
        for (unsigned i = 0; i < count; ++i, offset += 12) {
            Resource resource;
            resource.type = key(type);
            resource.name = key(in.word(offset + 6));
            auto size = std::size_t(in.word(offset + 2)) << shift;
            charge(total, size);
            auto data = in.copy(std::size_t(in.word(offset)) << shift, size);
            resource.data =
                resource.type.named ? std::move(data) : normalize_ne(resource.type.id, data);
            resources.push_back(std::move(resource));
        }
    }
    return resources;
}

std::vector<Resource> read_pe(const Reader &in, std::size_t base)
{
    in.require(base, 24);
    auto section_count = in.word(base + 6);
    auto optional_size = in.word(base + 20);
    auto optional = base + 24;
    in.require(optional, optional_size);
    auto magic = in.word(optional);
    std::size_t directory = magic == 0x10b ? 96 : magic == 0x20b ? 112 : 0;
    if (!directory || optional_size < directory + 24 || in.dword(optional + directory - 4) < 3)
        invalid("missing PE resource data directory");
    auto section_table = optional + optional_size;
    in.require(section_table, std::size_t(section_count) * 40);
    auto map_rva = [&](std::uint32_t rva, std::size_t size) -> std::size_t {
        for (unsigned i = 0; i < section_count; ++i) {
            auto section = section_table + i * 40;
            auto address = in.dword(section + 12);
            auto raw_size = in.dword(section + 16);
            if (rva < address) continue;
            auto delta = std::uint64_t(rva) - address;
            if (delta <= raw_size && size <= raw_size - delta) {
                auto result = std::uint64_t(in.dword(section + 20)) + delta;
                if (result > std::numeric_limits<std::size_t>::max()) invalid("PE offset overflow");
                in.require(static_cast<std::size_t>(result), size);
                return static_cast<std::size_t>(result);
            }
        }
        invalid("PE RVA outside file-backed sections");
    };
    auto root_size = in.dword(optional + directory + 20);
    if (root_size < 16) invalid("empty PE resource directory");
    auto root = map_rva(in.dword(optional + directory + 16), root_size);
    auto relative = [&](std::uint32_t offset, std::size_t size) {
        if (offset > root_size || size > root_size - offset)
            invalid("PE directory offset outside resource section");
        return root + offset;
    };
    auto key = [&](std::uint32_t value) {
        ResourceKey result;
        if (value & 0x80000000u) {
            auto offset = value & 0x7fffffffu;
            auto length = in.word(relative(offset, 2));
            auto text = relative(offset, 2 + std::size_t(length) * 2) + 2;
            result.named = true;
            for (unsigned i = 0; i < length; ++i)
                result.name += in.word(text + i * 2);
        } else {
            result.id = value;
        }
        return result;
    };
    std::vector<Resource> resources;
    std::size_t total = 0;
    ResourceKey path[3];
    std::size_t directories = 0;
    auto walk = [&](auto &&self, std::uint32_t offset, unsigned depth) -> void {
        if (++directories > max_resources) invalid("PE directory limit exceeded");
        auto table = relative(offset, 16);
        std::size_t count = std::size_t(in.word(table + 12)) + in.word(table + 14);
        if (count > max_resources) invalid("PE directory entry limit exceeded");
        relative(offset, 16 + count * 8);
        for (std::size_t i = 0; i < count; ++i) {
            auto entry = table + 16 + i * 8;
            path[depth] = key(in.dword(entry));
            auto child = in.dword(entry + 4);
            if (depth < 2) {
                if (!(child & 0x80000000u)) invalid("premature PE resource leaf");
                self(self, child & 0x7fffffffu, depth + 1);
            } else {
                if (child & 0x80000000u) invalid("excessive PE resource nesting");
                if (path[2].named || path[2].id > 0xffff) invalid("invalid PE resource language");
                if (resources.size() >= max_resources) invalid("PE resource limit exceeded");
                auto data = relative(child, 16);
                auto size = in.dword(data + 4);
                charge(total, size);
                resources.push_back({path[0], path[1], static_cast<std::uint16_t>(path[2].id),
                                     in.copy(map_rva(in.dword(data), size), size)});
            }
        }
    };
    walk(walk, 0, 0);
    return resources;
}

char16_t fold(char16_t ch) { return ch >= u'a' && ch <= u'z' ? ch - u'a' + u'A' : ch; }

bool same_name(const ResourceKey &a, const ResourceKey &b)
{
    if (a.named != b.named) return false;
    if (!a.named) return a.id == b.id;
    return a.name.size() == b.name.size() &&
           std::equal(a.name.begin(), a.name.end(), b.name.begin(),
                      [](char16_t x, char16_t y) { return fold(x) == fold(y); });
}

const Resource *find_resource(const std::vector<Resource> &entries, std::uint16_t type,
                              const ResourceKey &name, std::uint16_t language)
{
    const Resource *best = nullptr;
    auto rank = [language](std::uint16_t lang) {
        return lang == language ? 0u : lang == 0 ? 1u : 2u + lang;
    };
    for (const auto &entry : entries) {
        if (!entry.type.named && entry.type.id == type && same_name(entry.name, name) &&
            (!best || rank(entry.language) < rank(best->language)))
            best = &entry;
    }
    return best;
}

} // namespace

std::vector<std::uint8_t> ExecutableResources::read_file(const std::filesystem::path &path)
{
    auto open_binary = [&]() -> std::FILE * {
#ifdef _WIN32
        return _wfopen(path.c_str(), L"rb");
#else
        return std::fopen(path.u8string().c_str(), "rb");
#endif
    };
    std::unique_ptr<std::FILE, decltype(&std::fclose)> fp(open_binary(), &std::fclose);
    if (!fp) throw std::runtime_error("Cannot open executable: " + path.u8string());
    std::setvbuf(fp.get(), nullptr, _IONBF, 0);
    if (std::fseek(fp.get(), 0, SEEK_END) != 0)
        throw std::runtime_error("Cannot read executable: " + path.u8string());
    const long size = std::ftell(fp.get());
    if (size < 0 || static_cast<std::size_t>(size) > max_file_size)
        throw std::runtime_error("Executable exceeds 64 MiB limit: " + path.u8string());
    if (std::fseek(fp.get(), 0, SEEK_SET) != 0)
        throw std::runtime_error("Cannot read executable: " + path.u8string());
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    if (size > 0 && std::fread(bytes.data(), 1, bytes.size(), fp.get()) != bytes.size())
        throw std::runtime_error("Cannot read executable: " + path.u8string());
    return bytes;
}

ExecutableResources ExecutableResources::load(const std::filesystem::path &path)
{
    return parse(read_file(path));
}

ExecutableResources ExecutableResources::parse(const std::vector<std::uint8_t> &bytes)
{
    if (bytes.size() > max_file_size) invalid("executable exceeds 64 MiB limit");
    Reader in(bytes);
    if (in.word(0) != 0x5a4d) invalid("missing DOS signature");
    auto base = in.dword(0x3c);
    ExecutableResources result;
    if (in.word(base) == 0x454e) {
        result.format_ = Format::ne;
        result.entries_ = read_ne(in, base);
    } else if (in.dword(base) == 0x00004550) {
        result.format_ = Format::pe;
        result.entries_ = read_pe(in, base);
    } else {
        invalid("expected NE or PE executable");
    }
    if (result.entries_.empty()) invalid("no resources found");
    std::size_t total = 0;
    for (const auto &entry : result.entries_) {
        if (entry.data.size() > max_file_size - total) invalid("resource payload limit exceeded");
        total += entry.data.size();
    }
    return result;
}

ExecutableResources ExecutableResources::from_entries(Format format, std::vector<Resource> entries)
{
    ExecutableResources result;
    result.format_ = format;
    result.entries_ = std::move(entries);
    return result;
}

const Resource *ExecutableResources::find(std::uint16_t type, std::uint16_t id,
                                          std::uint16_t language) const
{
    return find_resource(entries_, type, {id, {}, false}, language);
}

const Resource *ExecutableResources::find(std::uint16_t type, const std::u16string &name,
                                          std::uint16_t language) const
{
    return find_resource(entries_, type, {0, name, true}, language);
}

std::u16string ExecutableResources::string(std::uint16_t id, std::uint16_t language) const
{
    auto block = find(6, (id >> 4) + 1, language);
    if (!block) return {};
    Reader in(block->data);
    std::size_t offset = 0;
    for (unsigned i = 0; i <= (id & 15u); ++i) {
        auto size = in.word(offset);
        offset += 2;
        in.require(offset, std::size_t(size) * 2);
        if (i == (id & 15u)) {
            std::u16string result;
            for (unsigned j = 0; j < size; ++j)
                result += in.word(offset + j * 2);
            return result;
        }
        offset += std::size_t(size) * 2;
    }
    return {};
}

} // namespace oda
