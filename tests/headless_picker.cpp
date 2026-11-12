#include "headless_picker.h"

#include <cstring>
#include <stdexcept>

#include <mfxplat.h>

namespace oda::test
{
std::filesystem::path pickerPath;
bool pickerOpen = false;
int pickerStatus = MFXPLAT_FILE_DIALOG_SELECTED;
int pickerCalls = 0;
const char *pickerExtension = "WLD";
} // namespace oda::test

extern "C" {
int MfxPlatInit(const char *, int, int, int) { return 0; }
void MfxPlatShutdown() {}
int MfxPlatPollEvent(MFXPLATEVENT *) { return 0; }
void MfxPlatPresent(const MFXDIB *, int, int) {}
void MfxPlatSetCursor(int, const MFXIMG *, const void *, int, int) {}
void MfxPlatDelay(unsigned) {}
void MfxPlatMinimize() {}
int MfxPlatShowFileDialog(int open, const char *directory, const char *extension, const char *,
                          char *output, int capacity)
{
    using namespace oda::test;
    if (pickerPath.empty() || bool(open) != pickerOpen ||
        !std::filesystem::equivalent(std::filesystem::u8path(directory),
                                     pickerPath.parent_path()) ||
        std::strcmp(extension, pickerExtension))
        throw std::runtime_error(
            "file picker must receive the original request in isolated user storage");
    ++pickerCalls;
    if (pickerStatus != MFXPLAT_FILE_DIALOG_SELECTED) return pickerStatus;
    const auto path = pickerPath.u8string();
    if (!output || capacity <= 0 || path.size() >= static_cast<std::size_t>(capacity))
        throw std::runtime_error("selected test path exceeds picker buffer");
    std::memcpy(output, path.c_str(), path.size() + 1);
    return MFXPLAT_FILE_DIALOG_SELECTED;
}
}
