#include "installations.h"
#include "known_files.h"
#ifdef __PSP__
#include "../platform/psp_dev_server.h"
#include <pspiofilemgr.h>
#endif

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#ifndef _WIN32
#include <sys/stat.h>
#endif

namespace oda
{
namespace fs = std::filesystem;
namespace
{

class Sha256
{
  public:
    Sha256()
    {
        state_ = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                  0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    }

    void update(const std::uint8_t *data, std::size_t len)
    {
        total_bits_ += static_cast<std::uint64_t>(len) * 8u;
        while (len > 0) {
            const std::size_t take = std::min(len, 64u - buffer_len_);
            std::memcpy(buffer_.data() + buffer_len_, data, take);
            buffer_len_ += take;
            data += take;
            len -= take;
            if (buffer_len_ == 64u) {
                compress(buffer_.data());
                buffer_len_ = 0;
            }
        }
    }

    std::array<unsigned char, 32> finalize()
    {
        buffer_[buffer_len_++] = 0x80u;
        if (buffer_len_ > 56u) {
            std::memset(buffer_.data() + buffer_len_, 0, 64u - buffer_len_);
            compress(buffer_.data());
            buffer_len_ = 0;
        }
        std::memset(buffer_.data() + buffer_len_, 0, 56u - buffer_len_);
        for (int i = 0; i < 8; ++i)
            buffer_[56 + i] = static_cast<std::uint8_t>((total_bits_ >> (56 - i * 8)) & 0xffu);
        compress(buffer_.data());

        std::array<unsigned char, 32> out{};
        for (int i = 0; i < 8; ++i) {
            out[i * 4 + 0] = static_cast<unsigned char>((state_[i] >> 24) & 0xffu);
            out[i * 4 + 1] = static_cast<unsigned char>((state_[i] >> 16) & 0xffu);
            out[i * 4 + 2] = static_cast<unsigned char>((state_[i] >> 8) & 0xffu);
            out[i * 4 + 3] = static_cast<unsigned char>(state_[i] & 0xffu);
        }
        return out;
    }

  private:
    static std::uint32_t rotr(std::uint32_t x, unsigned n) { return (x >> n) | (x << (32u - n)); }

    void compress(const std::uint8_t block[64])
    {
        static constexpr std::uint32_t k[64] = {
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u,
            0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
            0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u,
            0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
            0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u,
            0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
            0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu,
            0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
            0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au,
            0x5b9cca4fu, 0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
            0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (static_cast<std::uint32_t>(block[i * 4 + 0]) << 24) |
                   (static_cast<std::uint32_t>(block[i * 4 + 1]) << 16) |
                   (static_cast<std::uint32_t>(block[i * 4 + 2]) << 8) |
                   static_cast<std::uint32_t>(block[i * 4 + 3]);
        for (int i = 16; i < 64; ++i) {
            const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }

        std::uint32_t a = state_[0], b = state_[1], c = state_[2], d = state_[3];
        std::uint32_t e = state_[4], f = state_[5], g = state_[6], h = state_[7];
        for (int i = 0; i < 64; ++i) {
            const std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const std::uint32_t ch = (e & f) ^ ((~e) & g);
            const std::uint32_t temp1 = h + S1 + ch + k[i] + w[i];
            const std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const std::uint32_t temp2 = S0 + maj;
            h = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = b;
            b = a;
            a = temp1 + temp2;
        }
        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
        state_[4] += e;
        state_[5] += f;
        state_[6] += g;
        state_[7] += h;
    }

    std::array<std::uint32_t, 8> state_{};
    std::array<std::uint8_t, 64> buffer_{};
    std::size_t buffer_len_ = 0;
    std::uint64_t total_bits_ = 0;
};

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

fs::path canonical_path(const fs::path &path)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return path.lexically_normal();
#else
    return fs::canonical(path);
#endif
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
    Sha256 sha;
    std::vector<char> buffer(65536);
    while (input) {
        input.read(buffer.data(), buffer.size());
        if (input.gcount())
            sha.update(reinterpret_cast<const std::uint8_t *>(buffer.data()),
                       static_cast<std::size_t>(input.gcount()));
    }
    if (!input.eof()) throw std::runtime_error("File read failed: " + path.u8string());
    const auto digest = sha.finalize();
    return hex_digest(digest.data(), static_cast<unsigned>(digest.size()));
}

std::string sha256_bytes(const std::vector<std::uint8_t> &bytes)
{
    Sha256 sha;
    if (!bytes.empty()) sha.update(bytes.data(), bytes.size());
    const auto digest = sha.finalize();
    return hex_digest(digest.data(), static_cast<unsigned>(digest.size()));
}

fs::path resolve_file(const fs::path &root, const std::string &relative)
{
    const auto requested = fs::u8path(relative);
    if (requested.empty() || requested.is_absolute() || requested.has_root_path())
        throw std::runtime_error("Invalid relative asset path: " + relative);
    const auto canonical_root = canonical_path(root);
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
        current = canonical_path(matches.front());
        if (!within(canonical_root, current))
            throw std::runtime_error("Asset symlink escapes game folder: " + relative);
    }
    if (!fs::is_regular_file(current))
        throw std::runtime_error("Required asset is not a regular file: " + current.u8string());
    return current;
}

struct DirEntry {
    fs::path path;
    bool has_stat = false;
    bool is_reg = false;
    std::uintmax_t size = 0;
    std::int64_t mtime_ticks = 0;
};

using DirIndex = std::unordered_map<std::string, std::vector<DirEntry>>;

#ifdef __PSP__
std::int64_t pack_psp_mtime(const ScePspDateTime &t)
{
    return (((((static_cast<std::int64_t>(t.year) * 16 + t.month) * 32 + t.day) * 32 + t.hour) *
                 64 +
             t.minute) *
                64 +
            t.second);
}
#endif

DirEntry resolve_file_cached(const fs::path &canonical_root, const std::string &relative,
                             std::unordered_map<std::string, DirIndex> &dir_cache,
                             bool verify_regular = true)
{
    const auto requested = fs::u8path(relative);
    if (requested.empty() || requested.is_absolute() || requested.has_root_path())
        throw std::runtime_error("Invalid relative asset path: " + relative);
    auto current = canonical_root;
    DirEntry matched{};
    for (const auto &component : requested) {
        if (component == "." || component == "..")
            throw std::runtime_error("Invalid relative asset path: " + relative);
        const auto dir_key = current.u8string();
        auto cache_it = dir_cache.find(dir_key);
        if (cache_it == dir_cache.end()) {
            DirIndex index;
#ifdef __PSP__
            SceUID dfd = sceIoDopen(dir_key.c_str());
            if (dfd < 0) throw std::runtime_error("Missing asset directory: " + dir_key);
            SceIoDirent ent;
            for (;;) {
                std::memset(&ent, 0, sizeof(ent));
                if (sceIoDread(dfd, &ent) <= 0) break;
                if (ent.d_name[0] == '\0' || std::strcmp(ent.d_name, ".") == 0 ||
                    std::strcmp(ent.d_name, "..") == 0)
                    continue;
                DirEntry de;
                de.path = current / fs::u8path(ent.d_name);
                de.has_stat = true;
                de.is_reg = FIO_S_ISREG(ent.d_stat.st_mode);
                de.size = static_cast<std::uintmax_t>(ent.d_stat.st_size);
                de.mtime_ticks = pack_psp_mtime(ent.d_stat.sce_st_mtime);
                index[lower_ascii(ent.d_name)].push_back(std::move(de));
            }
            sceIoDclose(dfd);
#else
            if (!fs::is_directory(current))
                throw std::runtime_error("Missing asset directory: " + dir_key);
            for (const auto &entry : fs::directory_iterator(current)) {
                DirEntry de;
                de.path = entry.path();
                index[lower_ascii(entry.path().filename().u8string())].push_back(std::move(de));
            }
#endif
            cache_it = dir_cache.emplace(dir_key, std::move(index)).first;
        }
        auto wanted = lower_ascii(component.u8string());
        auto it = cache_it->second.find(wanted);
        if (it == cache_it->second.end() || it->second.empty())
            throw std::runtime_error("Missing required file: " + (current / component).u8string());
        if (it->second.size() != 1)
            throw std::runtime_error("Ambiguous case-insensitive asset path: " +
                                     (current / component).u8string());
        matched = it->second.front();
        matched.path = canonical_path(matched.path);
        current = matched.path;
        if (!within(canonical_root, current))
            throw std::runtime_error("Asset symlink escapes game folder: " + relative);
    }
    if (verify_regular) {
        const bool is_reg = matched.has_stat ? matched.is_reg : fs::is_regular_file(current);
        if (!is_reg)
            throw std::runtime_error("Required asset is not a regular file: " + current.u8string());
    }
    return matched;
}

struct CachedFileStamp {
    std::uintmax_t size = 0;
    std::int64_t mtime_ticks = 0;
};

struct VerificationCache {
    std::string language;
    std::string exe_hash;
    std::unordered_map<std::string, CachedFileStamp> stamps;
};

fs::path verification_cache_file(const fs::path &cache_dir, Game game)
{
    return cache_dir /
           (game == Game::indydesk ? "verified-indydesk.cfg" : "verified-yodesk.cfg");
}

bool stat_regular_file(const fs::path &path, std::uintmax_t &size, std::int64_t &mtime_ticks)
{
#ifndef _WIN32
    struct stat st{};
    const auto utf8 = path.u8string();
    if (::stat(utf8.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) return false;
    size = static_cast<std::uintmax_t>(st.st_size);
    mtime_ticks = static_cast<std::int64_t>(st.st_mtime);
    return true;
#else
    std::error_code ec;
    if (!fs::is_regular_file(path, ec) || ec) return false;
    size = fs::file_size(path, ec);
    if (ec) return false;
    const auto tp = fs::last_write_time(path, ec);
    mtime_ticks = ec ? 0 : static_cast<std::int64_t>(tp.time_since_epoch().count());
    return true;
#endif
}

VerificationCache load_verification_cache(const fs::path &cache_file,
                                          const std::string &expected_root)
{
    VerificationCache cache;
    std::ifstream input(cache_file, std::ios::binary);
    if (!input) return cache;
    std::string header;
    if (!std::getline(input, header)) return cache;
    if (!header.empty() && header.back() == '\r') header.pop_back();
    if (header != "Open Desktop Adventures verified 1") return cache;
    std::string root, language, exe_hash;
    if (!(input >> std::quoted(root) >> language >> exe_hash) || root != expected_root)
        return cache;
    cache.language = std::move(language);
    cache.exe_hash = std::move(exe_hash);
    std::string rel;
    CachedFileStamp stamp;
    while (input >> std::quoted(rel) >> stamp.size >> stamp.mtime_ticks)
        cache.stamps[lower_ascii(rel)] = stamp;
    return cache;
}

void save_verification_cache(const fs::path &cache_file, const std::string &root,
                             const std::string &language, const std::string &exe_hash,
                             const std::vector<std::pair<std::string, CachedFileStamp>> &entries)
{
    std::error_code ec;
    fs::create_directories(cache_file.parent_path(), ec);
    std::ofstream output(cache_file, std::ios::binary | std::ios::trunc);
    if (!output) return;
    output << "Open Desktop Adventures verified 1\n"
           << std::quoted(root) << ' ' << language << ' ' << exe_hash << '\n';
    for (const auto &entry : entries)
        output << std::quoted(entry.first) << ' ' << entry.second.size << ' '
               << entry.second.mtime_ticks << '\n';
}

Installation verify_installation(Game game, const fs::path &directory,
                                 const std::vector<Edition> &editions, const fs::path *cache_dir)
{
#ifdef __PSP__
    const char *gname = game == Game::indydesk ? "indy" : "yoda";
    oda::psp_dev::log("[verify:%s] begin\n", gname);
#endif
    if (!fs::is_directory(directory))
        throw std::runtime_error("Game folder is not a directory: " + directory.u8string());
    auto root = canonical_path(directory);
    const std::string root_str = root.u8string();
    std::unordered_map<std::string, DirIndex> dir_cache;
    auto exe_entry = resolve_file_cached(root, executable_name(game), dir_cache);
    const auto &executable = exe_entry.path;
    auto executable_bytes = ExecutableResources::read_file(executable);
#ifdef __PSP__
    oda::psp_dev::log("[verify:%s] exe read (%zu B)\n", gname, executable_bytes.size());
#endif
    std::uintmax_t exe_size = executable_bytes.size();
    std::int64_t exe_mtime = 0;
    if (exe_entry.has_stat) {
        exe_mtime = exe_entry.mtime_ticks;
    } else {
        std::uintmax_t st_size = 0;
        if (stat_regular_file(executable, st_size, exe_mtime)) exe_size = st_size;
    }

    VerificationCache cached;
    if (cache_dir)
        cached = load_verification_cache(verification_cache_file(*cache_dir, game), root_str);

    const std::string exe_key = lower_ascii(executable_name(game));
    std::string executable_hash;
    bool exe_cache_hit = false;
    if (cache_dir && !cached.exe_hash.empty() && exe_mtime != 0) {
        auto it = cached.stamps.find(exe_key);
        if (it != cached.stamps.end() && it->second.size == executable_bytes.size() &&
            it->second.mtime_ticks == exe_mtime) {
            executable_hash = cached.exe_hash;
            exe_cache_hit = true;
        }
    }
    if (!exe_cache_hit) executable_hash = sha256_bytes(executable_bytes);
#ifdef __PSP__
    oda::psp_dev::log("[verify:%s] exe hash %s\n", gname, exe_cache_hit ? "(cached)" : "(sha256)");
#endif
    auto find_edition = [&](const std::string &hash) -> const Edition * {
        const Edition *found = nullptr;
        for (const auto &edition : editions) {
            if (edition.game != game) continue;
            for (const auto &file : edition.files) {
                if (lower_ascii(file.path) == exe_key && file.sha256 == hash) {
                    if (found)
                        throw std::runtime_error(
                            "Ambiguous executable edition in original-file manifest");
                    found = &edition;
                }
            }
        }
        return found;
    };
    const Edition *match = find_edition(executable_hash);
    if (!match && exe_cache_hit) {
        exe_cache_hit = false;
        executable_hash = sha256_bytes(executable_bytes);
        match = find_edition(executable_hash);
    }
    if (!match)
        throw std::runtime_error("Unknown executable revision: " + executable.u8string() +
                                 "\nSHA-256: " + executable_hash +
                                 "\nOnly catalogued original editions are accepted.");

    const bool cache_valid =
        cached.language == match->language && cached.exe_hash == executable_hash;
    const auto &cached_stamps = cache_valid ? cached.stamps
                                            : std::unordered_map<std::string, CachedFileStamp>{};
    bool cache_dirty = !cache_valid || cached_stamps.empty() || !exe_cache_hit;
    std::vector<std::pair<std::string, CachedFileStamp>> verified_stamps;
    if (cache_dir) verified_stamps.reserve(match->files.size());
#ifdef __PSP__
    int cache_hits = 0, cache_misses = 0;
#endif

    for (const auto &file : match->files) {
        const std::string key = lower_ascii(file.path);
        const bool is_executable = key == exe_key;
        DirEntry entry = is_executable ? exe_entry
                                       : resolve_file_cached(root, file.path, dir_cache, false);
        const auto &path = entry.path;
        std::uintmax_t actual_size = 0;
        std::int64_t mtime = 0;
        if (is_executable) {
            actual_size = exe_size;
            mtime = exe_mtime;
        } else if (entry.has_stat) {
            if (!entry.is_reg)
                throw std::runtime_error("Required asset is not a regular file: " +
                                         path.u8string());
            actual_size = entry.size;
            mtime = entry.mtime_ticks;
        } else if (!stat_regular_file(path, actual_size, mtime)) {
            throw std::runtime_error("Required asset is not a regular file: " + path.u8string());
        }

        bool cache_hit = false;
        if (cache_dir && !is_executable && actual_size == file.size && mtime != 0) {
            auto it = cached_stamps.find(key);
            if (it != cached_stamps.end() && it->second.size == actual_size &&
                it->second.mtime_ticks == mtime)
                cache_hit = true;
        }
#ifdef __PSP__
        if (!is_executable) {
            if (cache_hit) ++cache_hits; else ++cache_misses;
        }
#endif
        if (!cache_hit) {
            auto actual_hash = is_executable ? executable_hash : sha256_file(path);
            if (actual_size != file.size || actual_hash != file.sha256)
                throw std::runtime_error(
                    "Original file mismatch: " + path.u8string() +
                    "\nExpected SHA-256: " + file.sha256 + "\nActual SHA-256:   " + actual_hash +
                    "\nRestore the matching original edition; mixed or modified files are not supported.");
            if (!is_executable) cache_dirty = true;
        }
        if (cache_dir) verified_stamps.push_back({key, {actual_size, mtime}});
    }
    if (cache_dir && cache_dirty)
        save_verification_cache(verification_cache_file(*cache_dir, game), root_str,
                                match->language, executable_hash, verified_stamps);
#ifdef __PSP__
    oda::psp_dev::log("[verify:%s] files checked (hits=%d misses=%d)\n", gname, cache_hits, cache_misses);
#endif
    auto parsed = ExecutableResources::parse(executable_bytes);
#ifdef __PSP__
    oda::psp_dev::log("[verify:%s] exe resources parsed\n", gname);
#endif
    return {game,       match->language,     root,
            executable, match->files.size(), std::move(parsed)};
}

} // namespace oda
