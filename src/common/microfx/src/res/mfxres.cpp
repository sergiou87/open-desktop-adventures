// Runtime EXE resources; no game data is embedded in the portable binary.
#include "executable_resources.h"
#include "windows_text.h"
#include <mfxresources.h>

#include <array>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <afxwin.h>
#include <microfx.h>

namespace
{

struct Image {
    // Generic GDI handle checks inspect the leading tag.
    unsigned nTag = 0x474d4958u;
    int width = 0, height = 0;
    int hotspot_x = 0, hotspot_y = 0;
    int system_cursor = 0;
    bool monochrome = false;
    std::vector<BYTE> indices, mask;
    std::array<RGBQUAD, 256> palette{};
};

struct CachedImage {
    const oda::Resource *resource;
    std::unique_ptr<Image> image;
};

struct Resources {
    std::unique_ptr<oda::ExecutableResources> archive;
    std::uint16_t language = 0x0409;
    std::vector<CachedImage> images;
    std::vector<std::unique_ptr<Image>> system_cursors;
};

Resources &state()
{
    static Resources resources;
    return resources;
}

void report(const char *operation, const char *detail)
{
    fprintf(stderr, "microfx resources: %s: %s\n", operation, detail);
}

bool valid_id(unsigned value) { return value <= 0xffff; }

std::u16string wide_name(const char *name)
{
    // Resource names in the game APIs use the Windows ANSI code page.
    std::u16string result;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(name); *p; ++p) {
        result += oda::decode_windows_1252(*p);
    }
    return result;
}

const oda::Resource *find(unsigned type, const oda::ResourceKey &name)
{
    if (!state().archive) {
        report("lookup", "no executable archive bound");
        return nullptr;
    }
    if (!valid_id(type) || (!name.named && !valid_id(name.id))) {
        report("lookup", "resource ID exceeds 16 bits");
        return nullptr;
    }
    return name.named
               ? state().archive->find(static_cast<std::uint16_t>(type), name.name,
                                       state().language)
               : state().archive->find(static_cast<std::uint16_t>(type),
                                       static_cast<std::uint16_t>(name.id), state().language);
}

oda::ResourceKey resource_key(LPCSTR name)
{
    auto value = reinterpret_cast<ULONG_PTR>(name);
    return value <= 0xffff ? oda::ResourceKey{static_cast<std::uint32_t>(value), {}, false}
                           : oda::ResourceKey{0, wide_name(name), true};
}

WORD read_word(const BYTE *data) { return data[0] | (WORD(data[1]) << 8); }
DWORD read_dword(const BYTE *data) { return read_word(data) | (DWORD(read_word(data + 2)) << 16); }

bool decode_rle(Image &image, const BYTE *data, std::size_t size, unsigned colors, unsigned bits)
{
    auto failure = [](const char *reason) {
        report("RLE decode", reason);
        return false;
    };
    std::size_t offset = 0;
    unsigned x = 0, y = 0;
    auto emit = [&](unsigned index) {
        if (x >= static_cast<unsigned>(image.width) || y >= static_cast<unsigned>(image.height) ||
            index >= colors)
            return false;
        image.indices[std::size_t(image.height - 1 - y) * image.width + x++] =
            static_cast<BYTE>(index);
        return true;
    };
    while (offset < size) {
        if (size - offset < 2) return failure("truncated packet");
        auto count = data[offset++], value = data[offset++];
        if (count) {
            for (unsigned i = 0; i < count; ++i)
                if (!emit(bits == 8 ? value : (value >> (i & 1 ? 0 : 4)) & 15))
                    return failure("run outside image or palette");
        } else if (value == 0) {
            x = 0;
            if (++y > static_cast<unsigned>(image.height)) return failure("row outside image");
        } else if (value == 1) {
            return true;
        } else if (value == 2) {
            if (size - offset < 2) return failure("truncated delta");
            x += data[offset++];
            y += data[offset++];
            if (x > static_cast<unsigned>(image.width) || y >= static_cast<unsigned>(image.height))
                return failure("delta outside image");
        } else {
            unsigned bytes = bits == 8 ? value : (value + 1u) / 2;
            unsigned padded = (bytes + 1u) & ~1u;
            if (padded > size - offset) return failure("truncated absolute packet");
            for (unsigned i = 0; i < value; ++i)
                if (!emit(bits == 8 ? data[offset + i]
                                    : (data[offset + i / 2] >> (i & 1 ? 0 : 4)) & 15))
                    return failure("absolute packet outside image or palette");
            offset += padded;
        }
    }
    return failure("missing end-of-bitmap marker");
}

std::unique_ptr<Image> decode_dib(const BYTE *data, std::size_t size, bool icon, int hotspot_x = 0,
                                  int hotspot_y = 0)
{
    auto failure = [](const char *reason) -> std::unique_ptr<Image> {
        report("DIB decode", reason);
        return nullptr;
    };
    if (size < 12) return failure("truncated header");
    const auto header = read_dword(data);
    const bool core = header == 12;
    if ((!core && header < 40) || header > size) return failure("unsupported or truncated header");
    const auto signed_dword = [](DWORD bits) -> std::int64_t {
        return bits & 0x80000000u ? std::int64_t(bits) - 0x100000000LL : bits;
    };
    const auto width =
        core ? std::int64_t(read_word(data + 4)) : signed_dword(read_dword(data + 4));
    auto height = core ? std::int64_t(read_word(data + 6)) : signed_dword(read_dword(data + 8));
    auto planes = read_word(data + (core ? 8 : 12));
    auto bits = read_word(data + (core ? 10 : 14));
    if (planes != 1 || (bits != 1 && bits != 4 && bits != 8))
        return failure("expected single-plane 1/4/8-bit indexed image");
    const auto compression = core ? BI_RGB : read_dword(data + 16);
    if (compression != BI_RGB && !(compression == BI_RLE4 && bits == 4) &&
        !(compression == BI_RLE8 && bits == 8))
        return failure("unsupported indexed compression");
    const bool top_down = height < 0;
    if (compression != BI_RGB && (top_down || icon))
        return failure("RLE requires a bottom-up bitmap");
    if (height < 0) height = -height;
    if (icon) {
        if (height % 2) return failure("icon/cursor height must include both XOR and AND planes");
        height /= 2;
    }
    if (width <= 0 || height <= 0 || width > 512 || height > 512)
        return failure("image dimensions exceed 512 pixels");
    if (hotspot_x < 0 || hotspot_y < 0 || hotspot_x >= width || hotspot_y >= height)
        return failure("cursor hotspot outside image");
    unsigned colors = core ? 0 : read_dword(data + 32);
    if (!colors) colors = 1u << bits;
    if (colors > (1u << bits)) return failure("palette larger than indexed bit depth");
    const std::size_t palette_bytes = colors * (core ? 3 : 4);
    if (palette_bytes > size - header) return failure("truncated palette");
    const std::size_t xor_offset = header + palette_bytes;
    const std::size_t xor_pitch = ((std::size_t(width) * bits + 31) / 32) * 4;
    const std::size_t xor_size = xor_pitch * height;
    const std::size_t mask_pitch = ((std::size_t(width) + 31) / 32) * 4;
    const std::size_t mask_size = icon ? mask_pitch * height : 0;
    if (compression == BI_RGB &&
        (xor_size > size - xor_offset || mask_size > size - xor_offset - xor_size))
        return failure("truncated image planes");

    auto image = std::make_unique<Image>();
    image->width = static_cast<int>(width);
    image->height = static_cast<int>(height);
    image->hotspot_x = hotspot_x;
    image->hotspot_y = hotspot_y;
    image->monochrome = icon && bits == 1;
    image->indices.resize(std::size_t(width) * height);
    if (icon) image->mask.resize(image->indices.size());
    for (unsigned i = 0; i < colors; ++i) {
        const auto color = data + header + i * (core ? 3 : 4);
        image->palette[i] = {color[0], color[1], color[2], 0};
    }
    if (compression != BI_RGB) {
        const auto stored_size = read_dword(data + 20);
        if (stored_size > size - xor_offset) return failure("truncated RLE data");
        if (!decode_rle(*image, data + xor_offset, stored_size ? stored_size : size - xor_offset,
                        colors, bits))
            return nullptr;
        return image;
    }
    for (int y = 0; y < height; ++y) {
        const std::size_t source_row = top_down ? y : height - 1 - y;
        const auto source = data + xor_offset + source_row * xor_pitch;
        for (int x = 0; x < width; ++x) {
            auto index = bits == 8   ? source[x]
                         : bits == 4 ? (source[x / 2] >> (x & 1 ? 0 : 4)) & 15
                                     : (source[x / 8] >> (7 - (x & 7))) & 1;
            if (index >= colors) return failure("pixel index outside palette");
            auto offset = std::size_t(y) * width + x;
            image->indices[offset] = static_cast<BYTE>(index);
            if (icon) {
                const auto mask = data + xor_offset + xor_size + source_row * mask_pitch;
                image->mask[offset] = (mask[x / 8] >> (7 - (x & 7))) & 1;
            }
        }
    }
    return image;
}

Image *load_image(unsigned type, const oda::ResourceKey &name)
{
    auto resource = find(type, name);
    if (!resource) {
        report("image lookup", "resource not found");
        return nullptr;
    }
    for (const auto &entry : state().images)
        if (entry.resource == resource) return entry.image.get();

    std::unique_ptr<Image> image;
    if (type == 2) {
        image = decode_dib(resource->data.data(), resource->data.size(), false);
    } else {
        const auto &group = resource->data;
        if (group.size() < 6 || read_word(group.data()) != 0 ||
            read_word(group.data() + 2) != (type == 14 ? 1 : 2) ||
            read_word(group.data() + 4) == 0 ||
            read_word(group.data() + 4) > (group.size() - 6) / 14) {
            report("image group", "invalid icon/cursor directory");
            return nullptr;
        }
        auto member = find(type == 14 ? 3 : 1, {read_word(group.data() + 18), {}, false});
        if (!member) {
            report("image group", "missing icon/cursor member");
            return nullptr;
        }
        const auto &data = member->data;
        if (type == 14) {
            image = decode_dib(data.data(), data.size(), true);
        } else {
            if (data.size() < 4) {
                report("cursor decode", "truncated hotspot");
                return nullptr;
            }
            image = decode_dib(data.data() + 4, data.size() - 4, true, read_word(data.data()),
                               read_word(data.data() + 2));
        }
    }
    if (!image) return nullptr;
    state().images.push_back({resource, std::move(image)});
    return state().images.back().image.get();
}

Image *system_cursor(int id)
{
    for (const auto &image : state().system_cursors)
        if (image->system_cursor == id) return image.get();
    auto image = std::make_unique<Image>();
    image->system_cursor = id;
    state().system_cursors.push_back(std::move(image));
    return state().system_cursors.back().get();
}

const Image *find_handle(const void *handle)
{
    for (const auto &entry : state().images)
        if (entry.image.get() == handle) return entry.image.get();
    for (const auto &image : state().system_cursors)
        if (image.get() == handle) return image.get();
    return nullptr;
}

} // namespace

MfxResourceScope::MfxResourceScope(oda::ExecutableResources resources, std::uint16_t language)
{
    if (state().archive) throw std::logic_error("A microfx executable archive is already bound");
    if (resources.entries().empty())
        throw std::invalid_argument("Cannot bind an empty microfx executable archive");
    state().archive = std::make_unique<oda::ExecutableResources>(std::move(resources));
    state().language = language;
}

MfxResourceScope::~MfxResourceScope()
{
    state().images.clear();
    state().archive.reset();
}

bool MfxUsesWin16Resources()
{
    if (!state().archive) throw std::logic_error("No microfx executable archive bound");
    return state().archive->format() == oda::ExecutableResources::Format::ne;
}

BOOL MfxLoadString(UINT id, CString &text)
{
    text.Empty();
    if (!valid_id(id)) {
        report("LoadString", "string ID exceeds 16 bits");
        return FALSE;
    }
    auto resource = find(6, {(id >> 4) + 1, {}, false});
    if (!resource) return FALSE;
    const auto &bytes = resource->data;
    std::size_t offset = 0;
    for (unsigned i = 0; i <= (id & 15); ++i) {
        if (offset > bytes.size() || bytes.size() - offset < 2) {
            report("LoadString", "truncated string table");
            return FALSE;
        }
        auto length = read_word(bytes.data() + offset);
        offset += 2;
        if (length > (bytes.size() - offset) / 2) {
            report("LoadString", "truncated string");
            return FALSE;
        }
        if (i == (id & 15)) {
            std::string encoded;
            encoded.reserve(length);
            for (unsigned j = 0; j < length; ++j)
                encoded += oda::encode_windows_1252(read_word(bytes.data() + offset + j * 2));
            text = CString(encoded.data(), static_cast<int>(encoded.size()));
            return length != 0;
        }
        offset += std::size_t(length) * 2;
    }
    return FALSE;
}

HICON LoadIconA(HINSTANCE, LPCSTR name)
{
    return reinterpret_cast<HICON>(load_image(14, resource_key(name)));
}

HCURSOR LoadCursorA(HINSTANCE instance, LPCSTR name)
{
    auto key = resource_key(name);
    if (!instance && !key.named && key.id >= 32000)
        return reinterpret_cast<HCURSOR>(system_cursor(static_cast<int>(key.id)));
    return reinterpret_cast<HCURSOR>(load_image(12, key));
}

HBITMAP LoadBitmapA(HINSTANCE, LPCSTR name)
{
    return reinterpret_cast<HBITMAP>(load_image(2, resource_key(name)));
}

const unsigned char *MfxFindResourceData(unsigned type, unsigned id, unsigned *size)
{
    if (size) *size = 0;
    auto resource = find(type, {id, {}, false});
    if (!resource) return nullptr;
    if (size) *size = static_cast<unsigned>(resource->data.size());
    return resource->data.data();
}

int MfxGetImage(const void *handle, MFXIMG *out)
{
    if (!handle || !out) return 0;
    auto image = find_handle(handle);
    if (!image) return 0;
    out->nWidth = image->width;
    out->nHeight = image->height;
    out->xHot = image->hotspot_x;
    out->yHot = image->hotspot_y;
    out->nSysCursor = image->system_cursor;
    out->pIdx = image->indices.empty() ? nullptr : image->indices.data();
    out->pMask = image->mask.empty() ? nullptr : image->mask.data();
    out->pPal = image->palette.data();
    out->bMonochrome = image->monochrome;
    return 1;
}

MfxResourceSummary MfxCheckResources()
{
    if (!state().archive) throw std::logic_error("No microfx executable archive bound");
    MfxResourceSummary summary;
    for (const auto &resource : state().archive->entries()) {
        if (resource.type.named || !valid_id(resource.type.id)) continue;
        if (!resource.name.named && !valid_id(resource.name.id))
            throw std::runtime_error("MFC resource ID exceeds 16 bits");
        if (find(resource.type.id, resource.name) != &resource) continue;
        if (resource.type.id == 6 && !resource.name.named) {
            if (resource.name.id == 0 || resource.name.id > 4096)
                throw std::runtime_error("Invalid string block ID in executable archive");
            for (unsigned i = 0; i < 16; ++i) {
                auto id = static_cast<std::uint16_t>((resource.name.id - 1) * 16 + i);
                auto wide = state().archive->string(id, state().language);
                CString text;
                const bool loaded = MfxLoadString(id, text) != FALSE;
                if (loaded != !wide.empty() || text.GetLength() != static_cast<int>(wide.size()))
                    throw std::runtime_error("MFC string consumer rejected executable string");
                if (loaded) ++summary.strings;
            }
        } else if (resource.type.id == 2 || resource.type.id == 12 || resource.type.id == 14) {
            // Use the same handle APIs as the games, for numeric and named resources.
            std::string name;
            if (resource.name.named)
                for (auto ch : resource.name.name)
                    name += oda::encode_windows_1252(ch);
            LPCSTR key = resource.name.named ? name.c_str() : MAKEINTRESOURCE(resource.name.id);
            const void *handle =
                resource.type.id == 2 ? static_cast<const void *>(LoadBitmapA(nullptr, key))
                : resource.type.id == 12
                    ? static_cast<const void *>(LoadCursorA(reinterpret_cast<HINSTANCE>(1), key))
                    : static_cast<const void *>(LoadIconA(nullptr, key));
            MFXIMG image;
            if (!handle || !MfxGetImage(handle, &image))
                throw std::runtime_error(
                    "MFC image consumer rejected type " + std::to_string(resource.type.id) +
                    " resource " + (resource.name.named ? name : std::to_string(resource.name.id)));
            if (resource.type.id == 2)
                ++summary.bitmaps;
            else if (resource.type.id == 12)
                ++summary.cursors;
            else
                ++summary.icons;
        }
    }
    return summary;
}
