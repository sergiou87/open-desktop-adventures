#include "executable_resources.h"
#include "resource_fixtures.h"

#include <iostream>
#include <stdexcept>
#include <string>

#include <afxwin.h>
#include <microfx.h>
#include <mfxresources.h>

namespace
{
using namespace resource_fixture;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

template <class F> void rejects(F operation)
{
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected resource consumer failure");
}

Bytes dib(unsigned width, unsigned height, unsigned bits, const Bytes &pixels,
          const Bytes &mask = {}, bool top_down = false)
{
    auto colors = 1u << bits;
    auto pitch = ((width * bits + 31) / 32) * 4;
    auto mask_pitch = ((width + 31) / 32) * 4;
    Bytes bytes(40 + colors * 4 + pitch * height + (mask.empty() ? 0 : mask_pitch * height));
    dword(bytes, 0, 40);
    dword(bytes, 4, width);
    auto stored_height = height * (mask.empty() ? 1 : 2);
    dword(bytes, 8, top_down ? 0u - stored_height : stored_height);
    word(bytes, 12, 1);
    word(bytes, 14, bits);
    for (unsigned i = 0; i < colors; ++i) {
        bytes[40 + i * 4] = 255 - i;
        bytes[41 + i * 4] = i ^ 0x55;
        bytes[42 + i * 4] = i;
    }
    for (unsigned y = 0; y < height; ++y) {
        auto source = top_down ? y : height - 1 - y;
        auto row = 40 + colors * 4 + source * pitch;
        for (unsigned x = 0; x < width; ++x) {
            auto value = pixels.at(y * width + x);
            if (bits == 8)
                bytes[row + x] = value;
            else if (bits == 4)
                bytes[row + x / 2] |= value << (x & 1 ? 0 : 4);
            else
                bytes[row + x / 8] |= value << (7 - (x & 7));
            if (!mask.empty() && mask.at(y * width + x))
                bytes[40 + colors * 4 + pitch * height + source * mask_pitch + x / 8] |=
                    1 << (7 - (x & 7));
        }
    }
    return bytes;
}

Bytes rle(unsigned width, unsigned height, unsigned bits, const Bytes &stream)
{
    Bytes bytes(40 + (1u << bits) * 4);
    dword(bytes, 0, 40);
    dword(bytes, 4, width);
    dword(bytes, 8, height);
    word(bytes, 12, 1);
    word(bytes, 14, bits);
    dword(bytes, 16, bits == 4 ? BI_RLE4 : BI_RLE8);
    dword(bytes, 20, static_cast<std::uint32_t>(stream.size()));
    bytes.insert(bytes.end(), stream.begin(), stream.end());
    return bytes;
}

Bytes group(unsigned type, unsigned member)
{
    Bytes bytes(20);
    word(bytes, 2, type);
    word(bytes, 4, 1);
    word(bytes, 18, member);
    return bytes;
}

MFXIMG image(const void *handle)
{
    MFXIMG result{};
    check(handle && MfxGetImage(handle, &result), "expected decoded image handle");
    return result;
}

void pixels(const MFXIMG &value, const Bytes &expected)
{
    check(value.pIdx && expected.size() == std::size_t(value.nWidth * value.nHeight) &&
              std::equal(expected.begin(), expected.end(), value.pIdx),
          "decoded pixels differ");
}

void strings_and_lifetime()
{
    CString text("stale");
    check(!text.LoadString(0) && text.IsEmpty(), "unbound resource lookup must not fabricate text");
    const void *handle = nullptr;
    {
        Bytes source = {5, 0x80, 0x93, 0x94, 0xe9, '?'};
        source.resize(source.size() + 15);
        auto archive = oda::ExecutableResources::parse(
            ne({{6, 1, {}, source}, {2, 1, {}, dib(1, 1, 1, {1})}}));
        MfxResourceScope scope(std::move(archive));
        check(text.LoadString(0) &&
                  std::string(text, text.GetLength()) == std::string("\x80\x93\x94\xe9?", 5),
              "NE ANSI text must round-trip through UTF-16 as Windows-1252");
        check(!text.LoadString(999) && text.IsEmpty(), "absent string clears previous text");
        check(!text.LoadString(0x10000), "string IDs must not silently truncate to 16 bits");
        handle = LoadBitmapA(nullptr, MAKEINTRESOURCE(1));
        rejects([] { MfxResourceScope nested(oda::ExecutableResources::parse(ne(2, {}))); });
        check(LoadBitmapA(nullptr, MAKEINTRESOURCE(1)) == handle,
              "failed nested binding preserves original cache");
        auto summary = MfxCheckResources();
        check(summary.strings == 1 && summary.bitmaps == 1,
              "consumer checks traverse bound archive");
        unsigned size = 123;
        check(MfxFindResourceData(6, 1, &size) && size == 42, "normalized raw string resource");
        check(!MfxFindResourceData(0x10006, 1, &size) && size == 0,
              "raw resource IDs must not truncate");
    }
    MFXIMG invalid{};
    check(!MfxGetImage(handle, &invalid),
          "released resource handles must not dereference freed memory");
    check(!MfxGetImage(reinterpret_cast<void *>(1), &invalid),
          "unrelated opaque handles are not images");
    rejects([] { MfxResourceScope empty(oda::ExecutableResources{}); });

    auto bilingual = pe();
    auto unicode = strings(u"\u20ac\u201c\u201d\u00e9\u6f22");
    std::copy(unicode.begin(), unicode.end(), bilingual.begin() + 0x360);
    dword(bilingual, 0x220 + 0x94, static_cast<std::uint32_t>(unicode.size()));
    {
        MfxResourceScope scope(oda::ExecutableResources::parse(bilingual));
        check(
            text.LoadString(0) &&
                std::string(text, text.GetLength()) == std::string("\x80\x93\x94\xe9?", 5),
            "PE strings use Windows-1252 with default replacement for unrepresentable characters");
    }
    {
        MfxResourceScope scope(oda::ExecutableResources::parse(bilingual), 0x040a);
        check(text.LoadString(0) && text == "Espanol",
              "binding chooses requested resource language");
    }
    word(bilingual, 0x360, 0xffff);
    {
        MfxResourceScope scope(oda::ExecutableResources::parse(bilingual));
        check(!text.LoadString(0) && text.IsEmpty(),
              "truncated PE string must not read beyond its resource");
        rejects([] { MfxCheckResources(); });
    }
    auto invalid_id = pe();
    dword(invalid_id, 0x220 + 0x30, 0x10001);
    {
        MfxResourceScope scope(oda::ExecutableResources::parse(invalid_id));
        rejects([] { MfxCheckResources(); });
    }
}

void indexed_images_and_masks()
{
    Bytes logical = {0, 1, 2, 3, 4, 5};
    auto icon = dib(2, 2, 1, {1, 0, 0, 1}, {1, 1, 0, 0});
    Bytes cursor = {1, 0, 1, 0};
    cursor.insert(cursor.end(), icon.begin(), icon.end());
    Bytes core(22);
    dword(core, 0, 12);
    word(core, 4, 3);
    word(core, 6, 1);
    word(core, 8, 1);
    word(core, 10, 1);
    core[15] = core[16] = core[17] = 255;
    core[18] = 0x40;
    MfxResourceScope scope(
        oda::ExecutableResources::parse(ne({{2, 1, {}, dib(3, 2, 4, logical)},
                                            {2, 2, {}, dib(3, 2, 8, logical, {}, true)},
                                            {2, 3, {}, core},
                                            {3, 1, {}, icon},
                                            {14, 100, {}, group(1, 1)},
                                            {1, 2, {}, cursor},
                                            {12, 101, {}, group(2, 2)}})));
    auto bottom_up = image(LoadBitmapA(nullptr, MAKEINTRESOURCE(1)));
    pixels(bottom_up, logical);
    check(!bottom_up.pMask && bottom_up.pPal[1].rgbBlue == 254 && bottom_up.pPal[1].rgbRed == 1,
          "indexed palette channels and bitmap opacity");
    pixels(image(LoadBitmapA(nullptr, MAKEINTRESOURCE(2))), logical);
    pixels(image(LoadBitmapA(nullptr, MAKEINTRESOURCE(3))), {0, 1, 0});
    auto icon_view = image(LoadIconA(nullptr, MAKEINTRESOURCE(100)));
    pixels(icon_view, {1, 0, 0, 1});
    check(icon_view.bMonochrome &&
              std::equal(icon_view.pMask, icon_view.pMask + 4, Bytes({1, 1, 0, 0}).begin()),
          "monochrome XOR and AND planes must remain distinct, including inversion pixels");
    auto cursor_view = image(LoadCursorA(reinterpret_cast<HINSTANCE>(1), MAKEINTRESOURCE(101)));
    check(cursor_view.xHot == 1 && cursor_view.yHot == 1,
          "cursor hotspot from original member resource");
    pixels(cursor_view, {1, 0, 0, 1});
    check(MfxCheckResources().icons == 1, "icon consumer coverage");
}

void rle_images()
{
    const Bytes stream4 = {0, 5, 0x12, 0x34, 0x50, 0, 0, 0, 5, 0x67, 0, 1};
    const Bytes stream8 = {0, 3, 1, 2, 3, 0, 2, 4, 0, 0, 0, 2, 2, 0, 3, 5, 0, 1};
    MfxResourceScope scope(oda::ExecutableResources::parse(
        ne({{2, 1, {}, rle(5, 2, 4, stream4)}, {2, 2, {}, rle(5, 2, 8, stream8)}})));
    pixels(image(LoadBitmapA(nullptr, MAKEINTRESOURCE(1))), {6, 7, 6, 7, 6, 1, 2, 3, 4, 5});
    pixels(image(LoadBitmapA(nullptr, MAKEINTRESOURCE(2))), {0, 0, 5, 5, 5, 1, 2, 3, 4, 4});
}

void cache_and_system_cursors()
{
    std::vector<NeResource> resources;
    for (unsigned i = 1; i <= 65; ++i)
        resources.push_back({2, static_cast<std::uint16_t>(i), {}, dib(1, 1, 1, {1})});
    resources.push_back({2, 0, "LONG_BITMAP_RESOURCE_ONE", dib(1, 1, 1, {1})});
    resources.push_back({2, 0, "LONG_BITMAP_RESOURCE_TWO", dib(2, 1, 1, {0, 1})});
    const auto arrow = LoadCursorA(nullptr, IDC_ARROW);
    const auto wait = LoadCursorA(nullptr, IDC_WAIT);
    check(arrow != wait && image(arrow).nSysCursor == 32512 && image(wait).nSysCursor == 32514,
          "system cursors have independent stable handles without an archive");
    {
        MfxResourceScope scope(oda::ExecutableResources::parse(ne(resources)));
        std::vector<HBITMAP> handles;
        for (unsigned i = 1; i <= 65; ++i)
            handles.push_back(LoadBitmapA(nullptr, MAKEINTRESOURCE(i)));
        for (unsigned i = 1; i <= 65; ++i)
            check(handles[i - 1] && handles[i - 1] == LoadBitmapA(nullptr, MAKEINTRESOURCE(i)),
                  "shared image handles remain cached beyond the old 64-entry limit");
        auto one = LoadBitmapA(nullptr, "LONG_BITMAP_RESOURCE_ONE");
        auto two = LoadBitmapA(nullptr, "LONG_BITMAP_RESOURCE_TWO");
        check(one && two && one != two && image(two).nWidth == 2,
              "long resource names must not alias");
        check(one == LoadBitmapA(nullptr, "long_bitmap_resource_one"),
              "named cache uses case-insensitive archive lookup");
    }
    check(arrow == LoadCursorA(nullptr, IDC_ARROW) && image(arrow).nSysCursor == 32512,
          "system cursors outlive game resource bindings");
}

void reject_bitmap(const Bytes &data)
{
    MfxResourceScope scope(oda::ExecutableResources::parse(ne(2, data)));
    check(!LoadBitmapA(nullptr, MAKEINTRESOURCE(1)), "malformed bitmap accepted");
    rejects([] { MfxCheckResources(); });
}

void malformed_images()
{
    auto valid = dib(3, 2, 4, {0, 1, 2, 3, 4, 5});
    for (auto size : {0u, 11u, 39u, 40u, 103u, static_cast<unsigned>(valid.size() - 1)})
        reject_bitmap(Bytes(valid.begin(), valid.begin() + size));
    auto bad = valid;
    dword(bad, 0, 0xfffffff0);
    reject_bitmap(bad);
    bad = valid;
    dword(bad, 8, 0x80000000);
    reject_bitmap(bad);
    bad = valid;
    dword(bad, 4, 513);
    reject_bitmap(bad);
    bad = valid;
    dword(bad, 32, 17);
    reject_bitmap(bad);
    bad = valid;
    dword(bad, 16, BI_RLE8);
    reject_bitmap(bad);
    auto mono = dib(2, 1, 1, {0, 1}, {0, 1});
    mono.pop_back();
    {
        MfxResourceScope scope(oda::ExecutableResources::parse(
            ne({{3, 1, {}, mono}, {14, 1, {}, group(1, 1)}, {14, 2, {}, group(1, 99)}})));
        check(!LoadIconA(nullptr, MAKEINTRESOURCE(1)), "truncated AND plane must fail");
        check(!LoadIconA(nullptr, MAKEINTRESOURCE(2)), "missing group member must fail");
    }
    reject_bitmap(rle(3, 1, 4, {4, 0x12, 0, 1}));
    reject_bitmap(rle(3, 1, 4, {0, 3, 0x12}));
    reject_bitmap(rle(3, 1, 8, {0, 2, 4, 0, 0, 1}));
    reject_bitmap(rle(3, 1, 8, {3, 1}));
}
} // namespace

int main()
{
    try {
        strings_and_lifetime();
        indexed_images_and_masks();
        rle_images();
        cache_and_system_cursors();
        malformed_images();
        std::cout << "Microfx resource consumers passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
