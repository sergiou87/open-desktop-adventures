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
    check(bool(input >> operation >> count >> draws) && operation <= 1 && count > 0 &&
              count <= 128 && draws > 0 && draws <= 4096,
          "invalid RNG request header");
    std::vector<std::uint32_t> seeds(count);
    for (auto &seed : seeds) {
        std::uint64_t value;
        check(bool(input >> value) && value <= 0xffffffffu, "invalid 32-bit RNG seed");
        seed = static_cast<std::uint32_t>(value);
    }
    input >> std::ws;
    check(input.eof(), "trailing RNG request data");
    output << "ODA-RNG-1 " << count << '\n';
    if (operation == 0) {
        for (auto seed : seeds) {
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
    for (auto seed : seeds) {
        events.clear();
        stop_after_prefix = true;
        Observation observation;
        bool stopped = false;
        try {
            document->generateWorld(static_cast<LONG>(seed));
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
    for (const char *request : {"0 1 1", "0 1 1 4294967296", "0 1 1 1 extra"}) {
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
