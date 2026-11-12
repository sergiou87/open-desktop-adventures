#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "BITMAP.H"

namespace
{
constexpr std::size_t guard = 64;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void read_bytes(std::istream &input, void *data, std::size_t size)
{
    check(bool(input.read(static_cast<char *>(data), static_cast<std::streamsize>(size))),
          "truncated bitmap request");
}

std::uint32_t read_u32(std::istream &input)
{
    std::array<unsigned char, 4> bytes{};
    read_bytes(input, bytes.data(), bytes.size());
    return std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1]) << 8) |
           (std::uint32_t(bytes[2]) << 16) | (std::uint32_t(bytes[3]) << 24);
}

void write_u32(std::ostream &output, std::uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
        output.put(static_cast<char>(value >> shift));
}

void run(std::istream &input, std::ostream &output)
{
    std::array<char, 4> magic{};
    read_bytes(input, magic.data(), magic.size());
    check(std::memcmp(magic.data(), "ODB1", 4) == 0, "invalid bitmap request signature");
    const auto count = read_u32(input);
    check(count > 0 && count <= 4096, "invalid bitmap case count");
    output.write("ODR1", 4);
    write_u32(output, count);
    for (std::uint32_t index = 0; index < count; ++index) {
        std::array<std::int32_t, 9> fields{};
        for (auto &field : fields)
            field = static_cast<std::int32_t>(read_u32(input));
        const auto operation = fields[0], width = fields[1], height = fields[2];
        const auto requested_width = fields[3], rows = fields[4], stride = fields[5];
        const auto x = fields[6], y = fields[7], key = fields[8];
        check(operation == 0 || operation == 1, "invalid bitmap operation");
        check(width >= 32 && width <= 512 && width % 4 == 0 && height > 0 && height <= 512,
              "invalid destination extent");
        check(rows > 0 && rows <= 64 && stride >= 32 && stride <= 4096 && x >= 0 &&
                  x <= width - 32 && y >= 0 && y < height && key >= 0 && key <= 255,
              "request is outside the defined positive-stride tile-copy domain");
        const auto destination_size = read_u32(input), source_size = read_u32(input);
        check(destination_size == std::size_t(width) * height + 2 * guard &&
                  source_size == std::size_t(stride) * rows,
              "bitmap payload length does not match request");
        std::vector<unsigned char> destination(destination_size), source(source_size);
        read_bytes(input, destination.data(), destination.size());
        read_bytes(input, source.data(), source.size());
        const auto original_source = source;
        {
            oda::yoda::GameBitmapSurface surface(width, height);
            check(surface.bitmap && surface.pixels, "portable bitmap allocation failed");
            auto *owned_pixels = surface.pixels;
            surface.pixels = destination.data() + guard;
            if (operation == 0)
                surface.copyPixels(source.data(), requested_width, static_cast<short>(rows),
                                   static_cast<short>(stride), static_cast<short>(x),
                                   static_cast<short>(y));
            else
                surface.copyTransparent(source.data(), static_cast<short>(stride),
                                        static_cast<short>(rows), static_cast<short>(x),
                                        static_cast<short>(y), static_cast<unsigned char>(key));
            surface.pixels = owned_pixels;
        }
        check(source == original_source, "portable blitter changed source pixels");
        write_u32(output, destination_size);
        output.write(reinterpret_cast<const char *>(destination.data()), destination.size());
    }
    check(input.peek() == std::char_traits<char>::eof(), "trailing bitmap request bytes");
    check(bool(output), "cannot write bitmap response");
}

void self_test()
{
    std::ostringstream request;
    request.write("ODB1", 4);
    write_u32(request, 1);
    for (std::uint32_t field : {0, 64, 2, 28, 1, 32, 1, 1, 0})
        write_u32(request, field);
    write_u32(request, 256);
    write_u32(request, 32);
    request << std::string(256, static_cast<char>(0xa5));
    for (unsigned i = 0; i < 32; ++i)
        request.put(static_cast<char>(i));
    std::istringstream input(request.str());
    std::ostringstream response;
    run(input, response);
    const auto bytes = response.str();
    check(bytes.size() == 268 && bytes.substr(0, 4) == "ODR1", "bitmap response shape");
    for (unsigned i = 0; i < 256; ++i)
        check(static_cast<unsigned char>(bytes[12 + i]) == (i >= 129 && i < 161 ? i - 129 : 0xa5),
              "bitmap protocol must preserve guards and copy 32 bytes despite width 28");
    bool rejected = false;
    try {
        std::istringstream truncated("ODB1");
        std::ostringstream ignored;
        run(truncated, ignored);
    } catch (const std::runtime_error &) {
        rejected = true;
    }
    check(rejected, "truncated bitmap protocol must fail");
}
} // namespace

int main(int argc, char **argv)
{
    try {
        if (argc == 2 && std::strcmp(argv[1], "--self-test") == 0) {
            self_test();
            return 0;
        }
        check(argc == 1, "Usage: yoda_bitmap_probe [--self-test]");
#ifdef _WIN32
        check(_setmode(_fileno(stdin), _O_BINARY) != -1 &&
                  _setmode(_fileno(stdout), _O_BINARY) != -1,
              "cannot select binary bitmap streams");
#endif
        run(std::cin, std::cout);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Yoda bitmap probe: " << error.what() << '\n';
        return 1;
    }
}
