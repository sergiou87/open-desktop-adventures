#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <filesystem>

#include <afxwin.h>
#include <microfx.h>
#include <mfxruntime.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "mfxwnd.h"

#ifndef ODA_RANDOM_INDY
using oda::yoda::CDeskcppApp;
using oda::yoda::CDeskcppDoc;
using oda::yoda::CDeskcppView;
#endif

namespace
{
struct Event {
    int seeded;
    DWORD state;
    int value;
};
struct PrefixComplete {
};
std::vector<Event> events;
bool stop_after_prefix = false;
time_t seconds_input;
clock_t milliseconds_input;
std::string time_order;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void observe(int seeded, DWORD state, int value)
{
    events.push_back({seeded, state, value});
    if (stop_after_prefix && events.size() == 6) throw PrefixComplete{};
}

struct Observation {
    Observation() { MfxSetRandomHook(observe); }
    ~Observation() { MfxSetRandomHook(nullptr); }
};

time_t read_seconds()
{
    time_order += 'T';
    return seconds_input;
}
clock_t read_milliseconds()
{
    time_order += 'C';
    return milliseconds_input;
}
struct ClockInputs {
    POINT previous_cursor = g_mfxCursorPos;
    explicit ClockInputs(POINT cursor)
    {
        g_mfxCursorPos = cursor;
        MfxSetTimeSources(read_seconds, read_milliseconds);
    }
    ~ClockInputs()
    {
        MfxSetTimeSources(nullptr, nullptr);
        g_mfxCursorPos = previous_cursor;
    }
};

std::uint32_t read_bits(std::istream &input)
{
    std::uint64_t value;
    check(bool(input >> value) && value <= 0xffffffffu, "invalid 32-bit RNG input");
    return static_cast<std::uint32_t>(value);
}

std::int32_t signed_bits(std::uint32_t bits)
{
    std::int32_t value;
    std::memcpy(&value, &bits, sizeof value);
    return value;
}

struct Storage {
    std::filesystem::path root;
    Storage()
    {
        root = std::filesystem::temp_directory_path() /
               ("oda-rng-" +
                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        check(std::filesystem::create_directory(root), "RNG probe state already exists");
        std::filesystem::create_directory(root / "assets");
    }
    ~Storage()
    {
        std::error_code error;
        std::filesystem::remove(root / "state" / "SYNTHETIC.INI", error);
        std::filesystem::remove(root / "state", error);
        std::filesystem::remove(root / "assets", error);
        std::filesystem::remove(root, error);
        if (error) std::cerr << "RNG probe cleanup failed: " << error.message() << '\n';
    }
};

void write_events(std::ostream &output)
{
    output << events.size() << '\n';
    for (const auto &event : events)
        output << event.seeded << ' ' << event.state << ' ' << event.value << '\n';
    check(bool(output), "cannot write RNG observations");
}

void run(std::istream &input, std::ostream &output)
{
    unsigned operation, count, draws;
    check(bool(input >> operation >> count >> draws) && operation <= 2 && count > 0 &&
              count <= 128 && draws > 0 && draws <= 4096,
          "invalid RNG request header");
    struct Inputs {
        std::uint32_t seed;
        std::uint32_t milliseconds = 0, cursor_x = 0, cursor_y = 0;
    };
    std::vector<Inputs> cases(count);
    for (auto &item : cases) {
        item.seed = read_bits(input);
        if (operation == 2) {
            item.milliseconds = read_bits(input);
            item.cursor_x = read_bits(input);
            item.cursor_y = read_bits(input);
        }
    }
    input >> std::ws;
    check(input.eof(), "trailing RNG request data");
    output << "ODA-RNG-1 " << count << '\n';
    if (operation == 0) {
        for (const auto &item : cases) {
            auto seed = item.seed;
            events.clear();
            stop_after_prefix = false;
            Observation observation;
#ifdef ODA_RANDOM_INDY
            seed &= 0xffffu;
#endif
            mfx_srand(seed);
            for (unsigned i = 0; i < draws; ++i)
                mfx_rand();
            write_events(output);
        }
        return;
    }
    // Factories create the real types; no original assets or window initialization
    // are needed before the generation method's first five draws.
    Storage storage;
    MfxRuntimeScope files(storage.root / "assets", storage.root / "state", "SYNTHETIC.EXE");
    CDeskcppApp app;
    std::unique_ptr<CDeskcppDoc> document(
        static_cast<CDeskcppDoc *>(RUNTIME_CLASS(CDeskcppDoc)->CreateObject()));
    std::unique_ptr<CDeskcppView> view(
        static_cast<CDeskcppView *>(RUNTIME_CLASS(CDeskcppView)->CreateObject()));
    check(document && view, "cannot create original document/view graph");
    // OnInitialUpdate normally establishes these owned rendering buffers.
    // The seed-only fixture deliberately never creates a window or bitmap.
    view->pBack = nullptr;
    view->pScrn = nullptr;
    view->pIcon = nullptr;
    document->AddView(view.get());
    for (const auto &item : cases) {
        events.clear();
        stop_after_prefix = operation == 1;
        Observation observation;
        if (operation == 2) {
            seconds_input = static_cast<time_t>(signed_bits(item.seed));
            milliseconds_input = static_cast<clock_t>(signed_bits(item.milliseconds));
            time_order.clear();
            ULONG packed;
            {
                ClockInputs clocks({signed_bits(item.cursor_x), signed_bits(item.cursor_y)});
                packed = document->randomPackedValue();
            }
            check(events.size() == 6 && events[0].seeded && time_order == "TC",
                  "packed seed must read time then clock and consume exactly five draws");
            write_events(output);
            output << packed << ' ' << time_order << '\n';
            continue;
        }
        bool stopped = false;
        try {
            document->generateWorld(signed_bits(item.seed));
        } catch (const PrefixComplete &) {
            stopped = true;
        }
        check(stopped && events.size() == 6 && events[0].seeded,
              "generation did not reach exactly one seed and five draws");
        write_events(output);
    }
    document->AddView(nullptr);
}

void self_test()
{
    std::istringstream input("0 1 3 1");
    std::ostringstream output;
    run(input, output);
    check(output.str() == "ODA-RNG-1 1\n4\n1 1 0\n0 2745024 41\n0 3357800067 18467\n"
                          "0 415139642 6334\n",
          "RNG probe must record seed and every full-state transition");
    const auto state = MfxGetRandomState();
    check(mfx_rand() == 26500 && MfxGetRandomState() != state && events.size() == 4,
          "RNG observation must detach without changing subsequent draw order");
    std::istringstream generation("1 3 5 65537 4294901759 2147483648");
    std::ostringstream prefixes;
    run(generation, prefixes);
    check(prefixes.str().find("ODA-RNG-1 3\n6\n1 ") == 0,
          "RNG probe must observe the real generation prefix");
#ifdef ODA_RANDOM_INDY
    check(events[0].state == 0, "Win16 generation truncates the magnitude to sixteen bits");
#else
    check(events[0].state == 0x80000000u,
          "Win32 generation must preserve original minimum-signed seed magnitude");
#endif
    for (std::size_t i = 1; i < events.size(); ++i)
        check(!events[i].seeded, "generation prefix must not reseed between initial draws");
    std::istringstream packed("2 2 5 0 0 0 0 0 0 4294967295 1234");
    std::ostringstream selection;
    run(packed, selection);
    std::istringstream samples(selection.str());
    std::string signature, order;
    unsigned sample_count;
    samples >> signature >> sample_count;
    check(samples && signature == "ODA-RNG-1" && sample_count == 2,
          "packed-seed response must contain both cursor fixtures");
    std::string previous_sample;
    for (unsigned sample = 0; sample < sample_count; ++sample) {
        unsigned event_count;
        samples >> event_count;
        check(samples && event_count == 6, "packed-seed response must contain one seed/five draws");
        for (unsigned i = 0; i < event_count; ++i) {
            DWORD state;
            int seeded, value;
            samples >> seeded >> state >> value;
        }
        ULONG value;
        samples >> value >> order;
        const auto current = std::to_string(value) + order;
        check(samples && order == "TC" && (sample == 0 || current == previous_sample),
              "cursor position must not alter packed seed");
        previous_sample = current;
    }
    for (const char *request : {"0 1 1", "0 1 1 4294967296", "0 1 1 1 extra", "2 1 5 0 0"}) {
        bool rejected = false;
        try {
            std::istringstream malformed(request);
            std::ostringstream ignored;
            run(malformed, ignored);
        } catch (const std::runtime_error &) {
            rejected = true;
        }
        check(rejected, "malformed RNG requests must fail explicitly");
    }
}
} // namespace

int main(int argc, char **argv)
{
    try {
        if (argc == 2 && std::strcmp(argv[1], "--self-test") == 0)
            self_test();
        else {
            check(argc == 1, "Usage: random_probe [--self-test]");
            run(std::cin, std::cout);
        }
        return 0;
    } catch (CException *error) {
        error->ReportError();
        delete error;
        std::cerr << "RNG probe: MFC exception\n";
        return 1;
    } catch (const std::exception &error) {
        std::cerr << "RNG probe: " << error.what() << '\n';
        return 1;
    }
}
