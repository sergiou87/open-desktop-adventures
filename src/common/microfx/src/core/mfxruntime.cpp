#include <mfxruntime.h>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <stdexcept>

namespace
{
namespace fs = std::filesystem;
struct Paths {
    fs::path assets, state, module, profile;
    oda::Language language;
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

fs::path existing_case(fs::path path)
{
    auto current = path.root_path();
    for (const auto &component : path.relative_path()) {
        std::error_code error;
        if (!fs::is_directory(current.empty() ? fs::path(".") : current, error)) return path;
        fs::path found;
        for (fs::directory_iterator it(current.empty() ? fs::path(".") : current, error), end;
             it != end && !error; it.increment(error)) {
            if (fold(it->path().filename().u8string()) != fold(component.u8string())) continue;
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
    result->assets = std::filesystem::canonical(assets);
    result->state = std::filesystem::weakly_canonical(std::filesystem::absolute(state));
    if (within(result->assets, result->state) || within(result->state, result->assets))
        throw std::runtime_error("Original assets and writable state folders must not overlap");
    auto module = std::filesystem::u8path(module_name);
    if (module.empty() || module.filename() != module || module == "." || module == "..")
        throw std::invalid_argument("Invalid game module name");
    std::filesystem::create_directories(result->state);
    result->state = std::filesystem::canonical(result->state);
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
    if (path.is_relative()) {
        for (const auto &part : path)
            if (part == "..") return denied(path);
        const bool saved_world = fold(path.extension().u8string()) == ".wld";
        const auto root = write || saved_world ? paths->state : paths->assets;
        path = root / path;
    }
    path = path.lexically_normal();
    auto resolved = std::filesystem::weakly_canonical(existing_case(path));
    if (write && within(paths->assets, resolved)) return denied(resolved);
    if (!write && within(paths->assets, path) && !within(paths->assets, resolved))
        return denied(resolved);
    return existing_case(path);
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
