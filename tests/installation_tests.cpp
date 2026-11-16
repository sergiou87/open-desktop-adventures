#include "installations.h"
#include "options.h"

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
    rejects([] { options({"oda"}); }, "Specify at least one");
    rejects([] { options({"oda", "--verify"}); }, "Specify at least one");
    rejects([] { options({"oda", "--indydesk"}); }, "Missing folder");
    rejects([] { options({"oda", "--indydesk", ""}); }, "Missing folder");
    rejects([] { options({"oda", "--indydesk", "--yodesk", "Yoda"}); }, "Missing folder");
    rejects([] { options({"oda", "--indydesk", "A", "--indydesk", "B"}); }, "Duplicate option");
    rejects([] { options({"oda", "--indydesk", "Indy", "--fonts", "Unused"}); },
            "Unknown option: --fonts");
    rejects([] { options({"oda", "--verify", "--verify"}); }, "Duplicate option");
    rejects([] { options({"oda", "--mystery"}); }, "Unknown option");
    check(options({"oda", "--yodesk", "Yoda"}).ui == oda::UiMode::desktop, "desktop UI default");
    check(options({"oda", "--ui", "console", "--indydesk", "Indy"}).ui == oda::UiMode::console,
          "console UI");
    check(options({"oda", "--indydesk", "Indy", "--ui", "desktop"}).ui == oda::UiMode::desktop,
          "explicit desktop UI");
    rejects([] { options({"oda", "--indydesk", "Indy", "--ui"}); }, "--ui expects");
    check(options({"oda", "--fullscreen", "--yodesk", "Yoda"}).fullscreen, "fullscreen option");
    rejects([] { options({"oda", "--yodesk", "Y", "--fullscreen", "--fullscreen"}); },
            "Duplicate option");
    rejects([] { options({"oda", "--indydesk", "Indy", "--ui", "tv"}); }, "--ui expects");
    rejects([] { options({"oda", "--indydesk", "Indy", "--ui", "console", "--ui", "desktop"}); },
            "Duplicate option");
}
} // namespace

int main()
{
    try {
        test_hashes_and_installations();
        test_options();
        std::cout << "Installation and option tests passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
