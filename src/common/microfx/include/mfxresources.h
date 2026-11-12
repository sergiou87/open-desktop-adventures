#pragma once

#include <cstddef>
#include <cstdint>

namespace oda
{
class ExecutableResources;
}

// One archive per game runtime. The binding owns its data and decoded handles;
// destroy all game windows/consumers before ending its lifetime.
class MfxResourceScope
{
  public:
    explicit MfxResourceScope(oda::ExecutableResources resources, std::uint16_t language = 0x0409);
    ~MfxResourceScope();
    MfxResourceScope(const MfxResourceScope &) = delete;
    MfxResourceScope &operator=(const MfxResourceScope &) = delete;
};

struct MfxResourceSummary {
    std::size_t strings = 0;
    std::size_t icons = 0;
    std::size_t cursors = 0;
    std::size_t bitmaps = 0;
};

// Exercise MFC string/image consumers for every effective resource in the bound
// language. Throws on malformed or unsupported data; does not draw or open UI.
MfxResourceSummary MfxCheckResources();

// The bound archive's original format; false when no resource scope is active.
bool MfxUsesWin16Resources();
