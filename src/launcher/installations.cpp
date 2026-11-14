#include "installations.h"
#include "known_files.h"

#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace oda
{
namespace fs = std::filesystem;
namespace
{

std::string lower_ascii(std::string value)
{
    for (auto &ch : value)
        if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    return value;
}

bool within(const fs::path &root, const fs::path &path)
{
    auto a = root.begin(), b = path.begin();
    for (; a != root.end(); ++a, ++b)
        if (b == path.end() || *a != *b) return false;
    return true;
}

std::string hex_digest(const unsigned char *digest, unsigned size)
{
    std::ostringstream result;
    result << std::hex << std::setfill('0');
    for (unsigned i = 0; i < size; ++i)
        result << std::setw(2) << unsigned(digest[i]);
    return result.str();
}

} // namespace

const char *game_title(Game game)
{
    return game == Game::indydesk ? "Indiana Jones and his Desktop Adventures"
                                  : "Star Wars: Yoda Stories";
}

Language installation_language(const Installation &installation)
{
    if (installation.language == "en") return Language::english;
    if (installation.language == "es") return Language::spanish;
    throw std::invalid_argument("Unsupported installation language: " + installation.language);
}

const char *executable_name(Game game)
{
    return game == Game::indydesk ? "DESKADV.EXE" : "YODESK.EXE";
}

const std::vector<Edition> &known_editions()
{
    static const auto editions = [] {
        std::vector<Edition> result = {{Game::indydesk, "en", {}},
                                       {Game::indydesk, "es", {}},
                                       {Game::yodesk, "en", {}},
                                       {Game::yodesk, "es", {}}};
        std::istringstream input(known_files_tsv);
        std::string line;
        while (std::getline(input, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream row(line);
            std::string game, language, extra;
            KnownFile file;
            if (!(row >> game >> language >> file.path >> file.size >> file.sha256) ||
                (row >> extra) || (game != "indydesk" && game != "yodesk") ||
                (language != "*" && language != "en" && language != "es") ||
                file.sha256.size() != 64 ||
                file.sha256.find_first_not_of("0123456789abcdef") != std::string::npos)
                throw std::runtime_error("Invalid built-in original-file manifest");
            auto id = game == "indydesk" ? Game::indydesk : Game::yodesk;
            for (auto &edition : result)
                if (edition.game == id && (language == "*" || edition.language == language))
                    edition.files.push_back(file);
        }
        for (const auto &edition : result) {
            std::vector<std::string> paths;
            for (const auto &file : edition.files)
                paths.push_back(lower_ascii(file.path));
            std::sort(paths.begin(), paths.end());
            if (paths.empty() || std::adjacent_find(paths.begin(), paths.end()) != paths.end() ||
                !std::binary_search(paths.begin(), paths.end(),
                                    lower_ascii(executable_name(edition.game))))
                throw std::runtime_error("Incomplete or duplicate built-in original-file manifest");
        }
        return result;
    }();
    return editions;
}

std::string sha256_file(const fs::path &path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot read file: " + path.u8string());
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(),
                                                                    EVP_MD_CTX_free);
    if (!context || EVP_DigestInit_ex(context.get(), EVP_sha256(), nullptr) != 1)
        throw std::runtime_error("SHA-256 initialization failed");
    std::array<char, 65536> buffer;
    while (input) {
        input.read(buffer.data(), buffer.size());
        if (input.gcount() && EVP_DigestUpdate(context.get(), buffer.data(),
                                               static_cast<std::size_t>(input.gcount())) != 1)
            throw std::runtime_error("SHA-256 update failed: " + path.u8string());
    }
    if (!input.eof()) throw std::runtime_error("File read failed: " + path.u8string());
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest;
    unsigned size = 0;
    if (EVP_DigestFinal_ex(context.get(), digest.data(), &size) != 1 || size != 32)
        throw std::runtime_error("SHA-256 finalization failed: " + path.u8string());
    return hex_digest(digest.data(), size);
}

std::string sha256_bytes(const std::vector<std::uint8_t> &bytes)
{
    std::array<unsigned char, EVP_MAX_MD_SIZE> digest;
    unsigned size = 0;
    if (EVP_Digest(bytes.data(), bytes.size(), digest.data(), &size, EVP_sha256(), nullptr) != 1 ||
        size != 32)
        throw std::runtime_error("SHA-256 snapshot fingerprint failed");
    return hex_digest(digest.data(), size);
}

fs::path resolve_file(const fs::path &root, const std::string &relative)
{
    const auto requested = fs::u8path(relative);
    if (requested.empty() || requested.is_absolute() || requested.has_root_path())
        throw std::runtime_error("Invalid relative asset path: " + relative);
    const auto canonical_root = fs::canonical(root);
    auto current = canonical_root;
    for (const auto &component : requested) {
        if (component == "." || component == "..")
            throw std::runtime_error("Invalid relative asset path: " + relative);
        if (!fs::is_directory(current))
            throw std::runtime_error("Missing asset directory: " + current.u8string());
        std::vector<fs::path> matches;
        auto wanted = lower_ascii(component.u8string());
        for (const auto &entry : fs::directory_iterator(current))
            if (lower_ascii(entry.path().filename().u8string()) == wanted)
                matches.push_back(entry.path());
        if (matches.empty())
            throw std::runtime_error("Missing required file: " + (current / component).u8string());
        if (matches.size() != 1)
            throw std::runtime_error("Ambiguous case-insensitive asset path: " +
                                     (current / component).u8string());
        current = fs::canonical(matches.front());
        if (!within(canonical_root, current))
            throw std::runtime_error("Asset symlink escapes game folder: " + relative);
    }
    if (!fs::is_regular_file(current))
        throw std::runtime_error("Required asset is not a regular file: " + current.u8string());
    return current;
}

Installation verify_installation(Game game, const fs::path &directory,
                                 const std::vector<Edition> &editions)
{
    if (!fs::is_directory(directory))
        throw std::runtime_error("Game folder is not a directory: " + directory.u8string());
    auto root = fs::canonical(directory);
    auto executable = resolve_file(root, executable_name(game));
    auto executable_bytes = ExecutableResources::read_file(executable);
    auto executable_hash = sha256_bytes(executable_bytes);
    const Edition *match = nullptr;
    for (const auto &edition : editions) {
        if (edition.game != game) continue;
        for (const auto &file : edition.files) {
            if (lower_ascii(file.path) == lower_ascii(executable_name(game)) &&
                file.sha256 == executable_hash) {
                if (match)
                    throw std::runtime_error(
                        "Ambiguous executable edition in original-file manifest");
                match = &edition;
            }
        }
    }
    if (!match)
        throw std::runtime_error("Unknown executable revision: " + executable.u8string() +
                                 "\nSHA-256: " + executable_hash +
                                 "\nOnly catalogued original editions are accepted.");
    for (const auto &file : match->files) {
        const bool is_executable = lower_ascii(file.path) == lower_ascii(executable_name(game));
        auto path = is_executable ? executable : resolve_file(root, file.path);
        auto actual_hash = is_executable ? executable_hash : sha256_file(path);
        auto actual_size = is_executable ? executable_bytes.size() : fs::file_size(path);
        if (actual_size != file.size || actual_hash != file.sha256)
            throw std::runtime_error(
                "Original file mismatch: " + path.u8string() +
                "\nExpected SHA-256: " + file.sha256 + "\nActual SHA-256:   " + actual_hash +
                "\nRestore the matching original edition; mixed or modified files are not supported.");
    }
    return {game,       match->language,     root,
            executable, match->files.size(), ExecutableResources::parse(executable_bytes)};
}

} // namespace oda
