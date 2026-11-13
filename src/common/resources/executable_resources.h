#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace oda
{

struct ResourceKey {
    std::uint32_t id = 0;
    std::u16string name;
    bool named = false;
};

struct Resource {
    ResourceKey type;
    ResourceKey name;
    std::uint16_t language = 0;
    std::vector<std::uint8_t> data;
};

class ExecutableResources
{
  public:
    enum class Format { ne, pe };

    // Reads data only; never loads or executes Windows code. NE UI templates are
    // normalized to Win32 layouts for microfx's existing resource consumers.
    static ExecutableResources load(const std::filesystem::path &path);
    // Allows callers to fingerprint and parse the exact same bounded snapshot.
    static std::vector<std::uint8_t> read_file(const std::filesystem::path &path);
    static ExecutableResources parse(const std::vector<std::uint8_t> &bytes);
    // Archive from entries already in Win32 layout (e.g. a launcher overlaying a game's archive).
    static ExecutableResources from_entries(Format format, std::vector<Resource> entries);

    Format format() const { return format_; }
    const std::vector<Resource> &entries() const { return entries_; }
    const Resource *find(std::uint16_t type, std::uint16_t id,
                         std::uint16_t language = 0x0409) const;
    const Resource *find(std::uint16_t type, const std::u16string &name,
                         std::uint16_t language = 0x0409) const;
    std::u16string string(std::uint16_t id, std::uint16_t language = 0x0409) const;

  private:
    Format format_ = Format::pe;
    std::vector<Resource> entries_;
};

} // namespace oda
