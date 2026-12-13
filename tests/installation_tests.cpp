#include "installations.h"
#include "options.h"
#include "game_setup.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

namespace
{
namespace fs = std::filesystem;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

template <class F> void rejects(F operation, const std::string &expected)
{
    try {
        operation();
    } catch (const std::runtime_error &error) {
        check(std::string(error.what()).find(expected) != std::string::npos, error.what());
        return;
    }
    throw std::runtime_error("Expected failure: " + expected);
}

class TemporaryDirectory
{
  public:
    TemporaryDirectory()
    {
        path = fs::temp_directory_path() /
               ("oda-test-" +
                std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "-" +
                std::to_string(std::random_device{}()));
        check(fs::create_directory(path), "cannot create unique test directory");
    }
    ~TemporaryDirectory()
    {
        std::error_code error;
        fs::remove_all(path, error);
        if (error) std::cerr << "Test cleanup failed: " << error.message() << '\n';
    }
    fs::path path;
};

void write(const fs::path &path, const std::string &data)
{
    std::ofstream out(path, std::ios::binary);
    out.write(data.data(), data.size());
    check(bool(out), "cannot write synthetic fixture");
}

std::string executable(char value)
{
    std::string bytes(0x201, '\0');
    auto word = [&](std::size_t offset, unsigned n) {
        bytes[offset] = n & 255;
        bytes[offset + 1] = (n >> 8) & 255;
    };
    word(0, 0x5a4d);
    word(0x3c, 0x40);
    word(0x40, 0x454e);
    word(0x64, 0x40);
    word(0x66, 0xc0);
    word(0x82, 0x8002);
    word(0x84, 1);
    word(0x8a, 0x200);
    word(0x8c, 1);
    word(0x90, 0x8001);
    bytes.back() = value;
    return bytes;
}

void test_hashes_and_installations()
{
    TemporaryDirectory temporary;
    auto root = temporary.path / "Game with spaces";
    fs::create_directory(root);
    write(root / "hash", "");
    check(oda::sha256_file(root / "hash") ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
          "empty SHA-256");
    write(root / "hash", "abc");
    check(oda::sha256_file(root / "hash") ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "abc SHA-256");
    check(oda::sha256_bytes({'a', 'b', 'c'}) == oda::sha256_file(root / "hash"),
          "in-memory executable fingerprint matches file hashing");
    write(root / "hash", std::string(1000000, 'a'));
    check(oda::sha256_file(root / "hash") ==
              "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0",
          "streaming SHA-256");
    rejects([&] { oda::sha256_file(root / "absent"); }, "Cannot read file");

    write(root / "deskadv.exe", executable('E'));
    write(root / "desktop.daw", "English");
    const auto snapshot = oda::ExecutableResources::read_file(root / "deskadv.exe");
    const auto snapshot_hash = oda::sha256_bytes(snapshot);
    write(root / "deskadv.exe", executable('S'));
    check(snapshot_hash != oda::sha256_file(root / "deskadv.exe") &&
              oda::ExecutableResources::parse(snapshot).find(2, 1)->data[0] == 'E',
          "resource parsing must use the fingerprinted snapshot, not reopen a changed executable");
    write(root / "deskadv.exe", executable('E'));
    fs::create_directory(root / "sfx");
    write(root / "sfx" / "sound.wav", "sound");
    oda::Edition english{
        oda::Game::indydesk,
        "en",
        {{"DESKADV.EXE", executable('E').size(), oda::sha256_file(root / "deskadv.exe")},
         {"DESKTOP.DAW", 7, oda::sha256_file(root / "desktop.daw")},
         {"SFX/SOUND.WAV", 5, oda::sha256_file(root / "sfx" / "sound.wav")}}};
    auto spanish = english;
    spanish.language = "es";
    write(root / "deskadv.exe", executable('S'));
    write(root / "desktop.daw", "Spanish");
    spanish.files[0].sha256 = oda::sha256_file(root / "deskadv.exe");
    spanish.files[1].sha256 = oda::sha256_file(root / "desktop.daw");
    const std::vector<oda::Edition> editions{english, spanish};
    auto verified = oda::verify_installation(oda::Game::indydesk, root, editions);
    check(verified.language == "es", "Spanish is identified by file contents");
    write(root / "deskadv.exe", executable('E'));
    rejects([&] { oda::verify_installation(oda::Game::indydesk, root, editions); },
            "Original file mismatch");
    write(root / "desktop.daw", "English");
    verified = oda::verify_installation(oda::Game::indydesk, root, editions);
    check(verified.language == "en" && verified.verified_files == 3 &&
              verified.resources.find(2, 1)->data[0] == 'E',
          "English installation and resources");
    oda::GameSetup setup({root, root / "absent"}, editions);
    check(setup.can_start() && setup.needs_setup() && setup.sources[0].installation &&
              !setup.sources[1].error.empty() && setup.verified_paths().indydesk &&
              !setup.verified_paths().yodesk,
          "one valid game can start, but an invalid second path requires repair");
    setup.choose(0, root / "wrong");
    check(!setup.can_start() && !setup.sources[0].installation && !setup.sources[0].error.empty(),
          "a failed replacement cannot keep a stale verified installation");
    setup.choose(0, root);
    setup.clear(1);
    check(setup.can_start() && !setup.needs_setup() &&
              setup.sources[0].directory == fs::canonical(root),
          "verified single-game setup uses an absolute canonical folder");
    setup.clear(0);
    check(!setup.can_start() && setup.needs_setup(), "empty setup requires an original game");
    check(fs::current_path() != root, "verification must not change cwd");
    write(root / "sfx" / "sound.wav", "other");
    rejects([&] { oda::verify_installation(oda::Game::indydesk, root, editions); },
            "Original file mismatch");
    fs::remove(root / "sfx" / "sound.wav");
    rejects([&] { oda::verify_installation(oda::Game::indydesk, root, editions); },
            "Missing required file");
    write(root / "deskadv.exe", executable('X'));
    rejects([&] { oda::verify_installation(oda::Game::indydesk, root, editions); },
            "Unknown executable revision");
    rejects([&] { oda::resolve_file(root, "../hash"); }, "Invalid relative asset path");
    rejects([&] { oda::verify_installation(oda::Game::indydesk, root / "absent", editions); },
            "Game folder is not a directory");

    write(root / "case.wav", "one");
    write(root / "CASE.WAV", "two");
    if (!fs::equivalent(root / "case.wav", root / "CASE.WAV"))
        rejects([&] { oda::resolve_file(root, "CaSe.WaV"); },
                "Ambiguous case-insensitive asset path");

    write(temporary.path / "outside", "outside");
    std::error_code error;
    fs::create_symlink(temporary.path / "outside", root / "escape", error);
    if (!error) {
        rejects([&] { oda::resolve_file(root, "escape"); }, "Asset symlink escapes game folder");
        fs::create_symlink(root / "hash", root / "inside");
        check(oda::resolve_file(root, "inside") == fs::canonical(root / "hash"),
              "internal symlink");
    } else {
        std::cout << "Symlink test unavailable on this host: " << error.message() << '\n';
    }
    check(oda::known_editions().size() == 4, "built-in manifest loads coherently");
}

oda::Options options(std::initializer_list<const char *> args)
{
    std::vector<const char *> argv(args);
    return oda::parse_options(static_cast<int>(argv.size()), argv.data());
}

void test_options()
{
    auto indy = options({"oda", "--indydesk", "/Game with spaces"});
    check(indy.indydesk && !indy.yodesk && !indy.verify, "Indy only");
    auto both = options({"oda", "--verify", "--yodesk", "Yoda", "--indydesk", "Indy"});
    check(both.indydesk && both.yodesk && both.verify, "both games and verification");
    check(options({"oda", "--yodesk", "Yoda"}).yodesk.has_value(), "Yoda only");
    check(options({"oda", "--help"}).help, "help without game folders");
    check(!options({"oda"}).indydesk && !options({"oda"}).yodesk, "no paths enters setup");
    check(options({"oda", "--verify"}).verify, "verification may use configured paths");
    rejects([] { options({"oda", "--indydesk"}); }, "Missing folder");
    rejects([] { options({"oda", "--indydesk", ""}); }, "Missing folder");
    rejects([] { options({"oda", "--indydesk", "--yodesk", "Yoda"}); }, "Missing folder");
    rejects([] { options({"oda", "--indydesk", "A", "--indydesk", "B"}); }, "Duplicate option");
    rejects([] { options({"oda", "--indydesk", "Indy", "--fonts", "Unused"}); },
            "Unknown option: --fonts");
    rejects([] { options({"oda", "--verify", "--verify"}); }, "Duplicate option");
    rejects([] { options({"oda", "--mystery"}); }, "Unknown option");
    check(options({"oda", "--yodesk", "Yoda"}).ui == oda::UiMode::desktop, "desktop UI default");
    check(!options({"oda", "--yodesk", "Yoda"}).ui_explicit, "implicit UI not flagged explicit");
    check(options({"oda", "--ui", "console", "--indydesk", "Indy"}).ui == oda::UiMode::console,
          "console UI");
    check(options({"oda", "--ui", "console", "--indydesk", "Indy"}).ui_explicit,
          "explicit console UI flagged");
    check(options({"oda", "--indydesk", "Indy", "--ui", "desktop"}).ui == oda::UiMode::desktop,
          "explicit desktop UI");
    check(options({"oda", "--indydesk", "Indy", "--ui", "desktop"}).ui_explicit,
          "explicit desktop UI flagged");
    rejects([] { options({"oda", "--indydesk", "Indy", "--ui"}); }, "--ui expects");
    check(options({"oda", "--fullscreen", "--yodesk", "Yoda"}).fullscreen, "fullscreen option");
    rejects([] { options({"oda", "--yodesk", "Y", "--fullscreen", "--fullscreen"}); },
            "Duplicate option");
    rejects([] { options({"oda", "--indydesk", "Indy", "--ui", "tv"}); }, "--ui expects");
    rejects([] { options({"oda", "--indydesk", "Indy", "--ui", "console", "--ui", "desktop"}); },
            "Duplicate option");
    {
        const char *prev = std::getenv("SteamDeck");
        const std::string saved = prev ? prev : "";
        const bool had = prev != nullptr;
#ifdef _WIN32
        _putenv_s("SteamDeck", "1");
#else
        setenv("SteamDeck", "1", 1);
#endif
        check(options({"oda", "--yodesk", "Yoda"}).ui == oda::UiMode::console,
              "handheld PC defaults to console UI");
        check(options({"oda", "--yodesk", "Yoda", "--ui", "desktop"}).ui == oda::UiMode::desktop,
              "explicit --ui desktop overrides handheld default");
#ifdef _WIN32
        _putenv_s("SteamDeck", had ? saved.c_str() : "");
#else
        if (had)
            setenv("SteamDeck", saved.c_str(), 1);
        else
            unsetenv("SteamDeck");
#endif
    }
}

void test_game_paths()
{
    TemporaryDirectory temporary;
    const auto file = temporary.path / "launcher" / "games.cfg";
    check(!oda::load_game_paths(file).indydesk, "missing configuration is a first launch");
    const oda::GamePaths paths{temporary.path / fs::u8path(u8"Indy \u00e9 with spaces"),
                               temporary.path / "Yoda\\quoted\"path"};
    oda::save_game_paths(file, paths);
    auto saved = oda::load_game_paths(file);
    check(saved.indydesk == paths.indydesk && saved.yodesk == paths.yodesk,
          "saved absolute UTF-8 paths, spaces, quotes and backslashes must round-trip");
    auto resolved = oda::resolve_game_paths(options({"oda", "--indydesk", "Explicit Indy"}), saved);
    check(resolved.indydesk == fs::path("Explicit Indy") && resolved.yodesk == paths.yodesk,
          "each missing CLI path falls back independently to configuration");
    resolved = oda::resolve_game_paths(options({"oda", "--yodesk", "Explicit Yoda"}), saved);
    check(resolved.indydesk == paths.indydesk && resolved.yodesk == fs::path("Explicit Yoda"),
          "explicit Yoda must override only its saved path");
    resolved = oda::resolve_game_paths(options({"oda"}), saved);
    check(resolved.indydesk == paths.indydesk && resolved.yodesk == paths.yodesk,
          "no CLI paths uses both saved games");
    oda::save_game_paths(file, {paths.indydesk, {}});
    saved = oda::load_game_paths(file);
    check(saved.indydesk == paths.indydesk && !saved.yodesk,
          "replacing configuration must persist clearing one game");
    for (const auto &entry : fs::directory_iterator(file.parent_path()))
        check(entry.path() == file, "successful save leaves no staging files or directories");
    const auto occupied = fs::path(file.string() + ".tmp-0");
    fs::create_directory(occupied);
    write(occupied / "owned-by-another-writer", "preserve");
    oda::save_game_paths(file, paths);
    check(fs::exists(occupied / "owned-by-another-writer") &&
              oda::load_game_paths(file).yodesk == paths.yodesk &&
              !fs::exists(file.string() + ".tmp-1"),
          "concurrent staging directories are not shared, overwritten or removed");
    write(file, "bad header\n");
    rejects([&] { oda::load_game_paths(file); }, "Invalid launcher configuration");
    write(file, "Open Desktop Adventures paths 1\nindydesk \"relative\"\n");
    rejects([&] { oda::load_game_paths(file); }, "must be absolute");
    write(file, "Open Desktop Adventures paths 1\nunknown \"path\"\n");
    rejects([&] { oda::load_game_paths(file); }, "Invalid game path");
    write(file, "Open Desktop Adventures paths 1\nindydesk \"unterminated");
    rejects([&] { oda::load_game_paths(file); }, "Invalid game path");
    write(file, std::string(65537, 'x'));
    rejects([&] { oda::load_game_paths(file); }, "too large");
    const auto directory = temporary.path / "replace-directory";
    fs::create_directory(directory);
    rejects([&] { oda::save_game_paths(directory, paths); }, "");
    check(fs::is_directory(directory) && !fs::exists(directory.string() + ".tmp-0"),
          "failed replacement preserves its destination and cleans up the temporary file");
}
} // namespace

int main()
{
    try {
        test_hashes_and_installations();
        test_options();
        test_game_paths();
        std::cout << "Installation and option tests passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
