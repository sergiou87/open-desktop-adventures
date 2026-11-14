#pragma once

#include <cstdint>

namespace oda
{
enum class Language { english, spanish };

constexpr std::uint16_t resource_language(Language language)
{
    return language == Language::spanish ? 0x040a : 0x0409;
}
} // namespace oda
