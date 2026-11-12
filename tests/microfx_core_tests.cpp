#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>

#include <afxwin.h>
#include <microfx.h>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

class Fixture
{
  public:
    Fixture()
    {
        directory = std::filesystem::temp_directory_path() /
                    ("oda-core-" +
                     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                     "-" + std::to_string(std::random_device{}()));
        check(std::filesystem::create_directory(directory), "cannot create core fixture directory");
        path = directory / "records.bin";
    }
    ~Fixture()
    {
        std::error_code error;
        std::filesystem::remove_all(directory, error);
        if (error) std::cerr << "Core fixture cleanup failed: " << error.message() << '\n';
    }
    std::filesystem::path directory, path;
};

void binary_io()
{
    Fixture fixture;
    const std::array<unsigned char, 10> bytes = {0xff, 0xff, 0x78, 0x56, 0x34,
                                                 0x12, 0xfe, 0xff, 0xff, 0xff};
    {
        std::ofstream out(fixture.path, std::ios::binary);
        out.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        check(bool(out), "cannot write binary fixture");
    }
    CFile file(fixture.path.u8string().c_str(), CFile::modeRead);
    CArchive archive(&file, CArchive::load);
    SHORT sentinel = 0;
    DWORD size = 0;
    LONG signed_value = 0;
    check(archive.Read(&sentinel, sizeof sentinel) == 2 && sentinel == -1,
          "16-bit signed sentinel");
    check(archive.Read(&size, sizeof size) == 4 && size == 0x12345678, "32-bit chunk size on LP64");
    check(archive.Read(&signed_value, sizeof signed_value) == 4 && signed_value == -2,
          "32-bit signed value");
    check(file.GetPosition() == bytes.size() && file.GetLength() == bytes.size(),
          "binary I/O positions");
    check(file.Seek(-4, CFile::current) == 6, "signed relative seek");
    check(file.Read(&signed_value, 4) == 4 && signed_value == -2,
          "seek preserves field boundaries");
    check(file.Read(&signed_value, 4) == 0, "CFile EOF returns a short count");
    file.Close();

    file.Open(fixture.path.u8string().c_str(), CFile::modeWrite | CFile::modeCreate);
    CArchive output(&file, CArchive::store);
    output.Write(&sentinel, sizeof sentinel);
    output.Write(&size, sizeof size);
    output.Write(&signed_value, sizeof signed_value);
    file.Close();
    std::ifstream in(fixture.path, std::ios::binary);
    std::array<unsigned char, 10> actual;
    in.read(reinterpret_cast<char *>(actual.data()), actual.size());
    check(bool(in) && actual == bytes,
          "serialized bytes must retain original widths and byte order");
    check(std::filesystem::file_size(fixture.path) == bytes.size(), "serialized record size");
}

void random_sequence()
{
    constexpr int expected[] = {41, 18467, 6334, 26500, 19169, 15724, 11478, 29358, 26962, 24464};
    mfx_srand(1);
    for (auto value : expected)
        check(mfx_rand() == value, "MSVC rand known sequence");
    for (unsigned seed : {0u, 1u, 0x80000000u, 0xffffffffu}) {
        std::uint32_t state = seed;
        mfx_srand(seed);
        for (int i = 0; i < 10000; ++i) {
            check(MfxGetRandomState() == state && MfxGetRandomState() == state,
                  "observing full RNG state must not consume a draw");
            state = static_cast<std::uint32_t>(std::uint64_t(state) * 214013 + 2531011);
            check(mfx_rand() == int((state / 65536) % 32768),
                  "MSVC rand wrapping and seed conversion");
        }
    }
}

int clock_calls = 0;
void clock_hook() { ++clock_calls; }
time_t fixed_seconds() { return 123456789; }
clock_t fixed_milliseconds() { return 4567; }

struct TimeSources {
    TimeSources() { MfxSetTimeSources(fixed_seconds, fixed_milliseconds); }
    ~TimeSources() { MfxSetTimeSources(nullptr, nullptr); }
};

void timing()
{
    auto before = mfx_clock();
    auto tick_before = GetTickCount();
    MfxSetClockHook(clock_hook);
    auto hooked = mfx_clock();
    MfxSetClockHook(nullptr);
    check(hooked >= before && clock_calls == 1, "clock present hook and monotonic progression");
    Sleep(12);
    auto elapsed = mfx_clock() - before;
    auto ticks = GetTickCount() - tick_before;
    check(elapsed >= 10 && elapsed <= ticks + 100,
          "clock uses wall-clock milliseconds, not CPU ticks");
    check(clock_calls == 1, "unregistered clock hook must not fire");
    {
        TimeSources sources;
        time_t seconds = 0;
        check(mfx_time(&seconds) == 123456789 && seconds == 123456789 &&
                  mfx_time(nullptr) == 123456789,
              "injected wall time must preserve the CRT output-pointer contract");
        MfxSetClockHook(clock_hook);
        const auto sampled = mfx_clock();
        MfxSetClockHook(nullptr);
        check(sampled == 4567 && clock_calls == 2,
              "injected milliseconds must retain the presentation hook");
    }
    const auto host_before = std::time(nullptr);
    const auto seconds = mfx_time(nullptr);
    check(seconds >= host_before && seconds <= std::time(nullptr) && mfx_clock() >= hooked,
          "unregistered time sources must restore host clocks");
}
} // namespace

int main()
{
    try {
        binary_io();
        random_sequence();
        timing();
        std::cout << "Microfx core contracts passed\n";
        return 0;
    } catch (CException *error) {
        delete error;
        std::cerr << "Unexpected MFC exception\n";
        return 1;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
