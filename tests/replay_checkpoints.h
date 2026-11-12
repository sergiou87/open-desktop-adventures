#pragma once

#include "installations.h"
#include <microfx.h>
#include <cstdint>
#include <ostream>
#include <vector>

class CWnd;

namespace oda::test
{
class ReplayCheckpoints
{
  public:
    explicit ReplayCheckpoints(std::ostream &output);
    void baseline(const Installation &installation);
    void note(const char *text);
    void setting(const char *name, std::int64_t value);
    LRESULT message(CWnd &receiver, UINT message, WPARAM parameter = 0, LPARAM flags = 0);
    void checkpoint(const char *name, HDC dc, const std::vector<std::uint8_t> *save = nullptr,
                    std::size_t elapsed_offset = 0);

  private:
    std::ostream &output_;
};
} // namespace oda::test
