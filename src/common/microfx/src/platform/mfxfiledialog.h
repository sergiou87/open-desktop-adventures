#pragma once

#include <mfxplat.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>

inline std::string MfxFileDialogLocation(bool open, const char *directory, const char *filename)
{
    std::string location = directory && *directory ? directory : ".";
    if (location.back() != '/' && location.back() != '\\') location += '/';
    if (!open && filename && *filename) location += filename;
    return location;
}

class MfxFileDialogResult
{
  public:
    static constexpr int pending = 2;

    MfxFileDialogResult(char *output, std::size_t capacity) : output_(output), capacity_(capacity)
    {
        if (output_ && capacity_) output_[0] = 0;
    }

    void complete(const char *const *files, const char *error) noexcept
    {
        int status = MFXPLAT_FILE_DIALOG_ERROR;
        if (!files) {
            std::fprintf(stderr, "microfx: native file dialog failed: %s\n",
                         error && *error ? error : "unknown SDL error");
        } else if (!files[0]) {
            status = MFXPLAT_FILE_DIALOG_CANCELLED;
        } else if (!output_ || !capacity_) {
            std::fprintf(stderr, "microfx: native file dialog has no output buffer\n");
        } else {
            const auto length = std::strlen(files[0]);
            if (!length) {
                std::fprintf(stderr, "microfx: native file dialog returned an empty path\n");
            } else if (length >= capacity_) {
                std::fprintf(stderr,
                             "microfx: selected path exceeds file dialog buffer (%zu bytes)\n",
                             capacity_);
            } else {
                std::memcpy(output_, files[0], length + 1);
                status = MFXPLAT_FILE_DIALOG_SELECTED;
            }
        }
        state_.store(status, std::memory_order_release);
    }

    int status() const noexcept { return state_.load(std::memory_order_acquire); }

  private:
    char *output_;
    std::size_t capacity_;
    std::atomic<int> state_{pending};
};
