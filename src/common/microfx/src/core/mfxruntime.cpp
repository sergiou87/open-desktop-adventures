#include <mfxruntime.h>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <vector>

namespace
{
namespace fs = std::filesystem;
using DirCache =
    std::unordered_map<std::string, std::unordered_map<std::string, std::vector<fs::path>>>;
struct Paths {
    fs::path assets, state, module, profile;
    oda::Language language;
    DirCache asset_dirs;
};
std::unique_ptr<Paths> paths;

std::string fold(std::string text)
{
    for (auto &ch : text)
        if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    return text;
}

bool within(const fs::path &root, const fs::path &path)
{
    auto a = root.begin(), b = path.begin();
    for (; a != root.end(); ++a, ++b)
        if (b == path.end() || fold(a->u8string()) != fold(b->u8string())) return false;
    return true;
}

std::size_t console_device_prefix_length(const std::string &raw)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    const auto colon = raw.find(":/");
    if (colon != std::string::npos && colon > 0 && raw.find('/') > colon) return colon + 2;
#else
    (void)raw;
#endif
    return 0;
}

bool is_relative_path(const fs::path &path)
{
    if (console_device_prefix_length(path.u8string()) > 0) return false;
    return path.is_relative();
}

fs::path canonical_path(const fs::path &path)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return path.lexically_normal();
#else
    return fs::canonical(path);
#endif
}

fs::path weakly_canonical_path(const fs::path &path)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return path.lexically_normal();
#else
    return fs::weakly_canonical(path);
#endif
}

fs::path absolute_path(const fs::path &path)
{
    if (!is_relative_path(path)) return path.lexically_normal();
    return fs::absolute(path);
}

fs::path existing_case(fs::path path)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    {
        std::error_code ec;
        if (fs::exists(path, ec)) return path;
    }
#endif
    fs::path current;
    fs::path remainder;
    bool cacheable = false;
    if (paths && within(paths->assets, path)) {
        current = paths->assets;
        cacheable = true;
        auto a = paths->assets.begin(), b = path.begin();
        for (; a != paths->assets.end(); ++a, ++b) {
        }
        for (; b != path.end(); ++b)
            remainder /= *b;
    } else if (paths && within(paths->state, path)) {
        current = paths->state;
        auto a = paths->state.begin(), b = path.begin();
        for (; a != paths->state.end(); ++a, ++b) {
        }
        for (; b != path.end(); ++b)
            remainder /= *b;
    } else {
        const auto raw = path.u8string();
        const auto prefixLen = console_device_prefix_length(raw);
        if (prefixLen > 0) {
            current = fs::u8path(raw.substr(0, prefixLen));
            remainder = fs::u8path(raw.substr(prefixLen));
        } else {
            current = path.root_path();
            remainder = path.relative_path();
        }
    }
    for (const auto &component : remainder) {
        if (component.empty() || component == ".") continue;
        const auto wanted = fold(component.u8string());
        if (cacheable && paths) {
            const auto dir_key = current.u8string();
            auto cache_it = paths->asset_dirs.find(dir_key);
            if (cache_it == paths->asset_dirs.end()) {
                std::error_code error;
                if (!fs::is_directory(current, error)) return path;
                std::unordered_map<std::string, std::vector<fs::path>> index;
                for (fs::directory_iterator it(current, error), end; it != end && !error;
                     it.increment(error))
                    index[fold(it->path().filename().u8string())].push_back(it->path());
                if (error) return path;
                cache_it = paths->asset_dirs.emplace(dir_key, std::move(index)).first;
            }
            auto match = cache_it->second.find(wanted);
            if (match == cache_it->second.end() || match->second.empty()) return path;
            if (match->second.size() > 1)
                throw std::runtime_error("Ambiguous game file casing: " + path.u8string());
            current = match->second.front();
            continue;
        }
        std::error_code error;
        if (!fs::is_directory(current.empty() ? fs::path(".") : current, error)) return path;
        fs::path found;
        for (fs::directory_iterator it(current.empty() ? fs::path(".") : current, error), end;
             it != end && !error; it.increment(error)) {
            if (fold(it->path().filename().u8string()) != wanted) continue;
            if (!found.empty())
                throw std::runtime_error("Ambiguous game file casing: " + path.u8string());
            found = it->path();
        }
        if (error || found.empty()) return path;
        current = found;
    }
    return current;
}

fs::path denied(const fs::path &path)
{
    fprintf(stderr, "microfx files: refused path outside allowed storage: %s\n",
            path.u8string().c_str());
    return {};
}
} // namespace

MfxRuntimeScope::MfxRuntimeScope(const std::filesystem::path &assets,
                                 const std::filesystem::path &state, const std::string &module_name,
                                 oda::Language language)
{
    if (paths) throw std::logic_error("A microfx runtime is already configured");
    if (!std::filesystem::is_directory(assets))
        throw std::runtime_error("Game asset folder is not a directory");
    auto result = std::make_unique<Paths>();
    result->language = language;
    result->assets = canonical_path(assets);
    result->state = weakly_canonical_path(absolute_path(state));
    if (within(result->assets, result->state) || within(result->state, result->assets))
        throw std::runtime_error("Original assets and writable state folders must not overlap");
    auto module = std::filesystem::u8path(module_name);
    if (module.empty() || module.filename() != module || module == "." || module == "..")
        throw std::invalid_argument("Invalid game module name");
    std::filesystem::create_directories(result->state);
    result->state = canonical_path(result->state);
    result->module = result->assets / module;
    module.replace_extension(".INI");
    result->profile = result->state / module;
    paths = std::move(result);
}

MfxRuntimeScope::~MfxRuntimeScope() { paths.reset(); }

std::filesystem::path MfxResolvePath(const std::string &value, bool write)
{
    auto normalized = value;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');
    auto path = std::filesystem::u8path(normalized);
    if (!paths) return path;
    if (path.empty()) return denied(path);
    if (is_relative_path(path)) {
        for (const auto &part : path)
            if (part == "..") return denied(path);
        const bool saved_world = fold(path.extension().u8string()) == ".wld";
        const auto root = write || saved_world ? paths->state : paths->assets;
        path = root / path;
    }
    path = path.lexically_normal();
    auto cased = existing_case(path);
    auto resolved = weakly_canonical_path(cased);
    if (write && within(paths->assets, resolved)) return denied(resolved);
    if (!write && within(paths->assets, path) && !within(paths->assets, resolved))
        return denied(resolved);
    return cased;
}

std::filesystem::path MfxModulePath() { return paths ? paths->module : std::filesystem::path{}; }
std::filesystem::path MfxProfilePath() { return paths ? paths->profile : std::filesystem::path{}; }
std::filesystem::path MfxStateDirectory() { return paths ? paths->state : std::filesystem::path{}; }
oda::Language MfxLanguage() { return paths ? paths->language : oda::Language::english; }

namespace
{
oda::UiMode active_ui_mode = oda::UiMode::desktop;
}

oda::UiMode oda::ui_mode() { return active_ui_mode; }
void oda::set_ui_mode(UiMode mode) { active_ui_mode = mode; }
