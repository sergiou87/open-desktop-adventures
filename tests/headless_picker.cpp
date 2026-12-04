#include "headless_picker.h"

#include <cstring>
#include <stdexcept>
#include <deque>

#include <mfxplat.h>
#include "mfxwnd.h"

namespace oda::test
{
std::filesystem::path pickerPath;
bool pickerOpen = false;
int pickerStatus = MFXPLAT_FILE_DIALOG_SELECTED;
int pickerCalls = 0;
const char *pickerExtension = "WLD";
bool interactivePlatform = false;
void (*platformIdleProbe)() = nullptr;
void (*platformPresentProbe)(const MFXDIB *) = nullptr;
int (*platformFolderDialog)(const char *, char *, int) = nullptr;
static int platformPolls = 0;
static std::deque<MFXPLATEVENT> platformEvents;

void queue_platform_event(const MFXPLATEVENT &event) { platformEvents.push_back(event); }

void dispatch_platform_events()
{
    for (int i = 0; i < 2048; ++i) {
        MSG message{};
        if (MfxGetPostedMsg(&message))
            DispatchMessageA(&message);
        else if (!MfxPumpPlatformEvent())
            return;
    }
    throw std::runtime_error("test platform input did not drain");
}
} // namespace oda::test

extern "C" {
int MfxPlatInit(const char *, int, int, int)
{
    oda::test::platformPolls = 0;
    return oda::test::interactivePlatform ? 1 : 0;
}
void MfxPlatShutdown() {}
int MfxPlatFitScale(int, int) { return 0; }
void MfxPlatSetFullscreen(int) {}
int MfxPlatGetFullscreen(void) { return 0; }
int MfxPlatSupportsWindowMode(void) { return 1; }
int MfxPlatDefaultWindowMode(void) { return MFXPLAT_WINDOW_WINDOWED; }
int MfxPlatGetWindowMode(void) { return MFXPLAT_WINDOW_WINDOWED; }
void MfxPlatSetWindowMode(int) {}
const char *MfxPlatWindowModeName(int) { return "Windowed"; }
int MfxPlatGetResolutionCount(void) { return 0; }
int MfxPlatGetResolutionIndex(void) { return 0; }
void MfxPlatSetResolutionIndex(int) {}
void MfxPlatGetResolution(int *w, int *h)
{
    if (w) *w = 0;
    if (h) *h = 0;
}
void MfxPlatSetResolution(int, int) {}
int MfxPlatGetScalingMode(void) { return MFXPLAT_SCALING_ASPECT_FIT; }
void MfxPlatSetScalingMode(int) {}
const char *MfxPlatScalingModeName(int) { return "Normal"; }
int MfxPlatGetShowFps(void) { return 0; }
void MfxPlatSetShowFps(int) {}
int MfxPlatCanSelectFolder(void) { return oda::test::platformFolderDialog != nullptr; }
int MfxPlatShowFolderDialog(const char *directory, char *output, int capacity)
{
    return oda::test::platformFolderDialog
               ? oda::test::platformFolderDialog(directory, output, capacity)
               : MFXPLAT_FILE_DIALOG_UNAVAILABLE;
}
int MfxPlatControllerGlyphStyle(void) { return MFXGLYPH_XBOX; }
int MfxPlatPollEvent(MFXPLATEVENT *event)
{
    auto &events = oda::test::platformEvents;
    if (oda::test::interactivePlatform && ++oda::test::platformPolls > 4096)
        throw std::runtime_error("scripted modal platform input stalled");
    if (events.empty() && oda::test::platformIdleProbe) oda::test::platformIdleProbe();
    if (events.empty()) return 0;
    *event = events.front();
    events.pop_front();
    return 1;
}
void MfxPlatPresent(const MFXDIB *frame, int, int)
{
    if (oda::test::platformPresentProbe) oda::test::platformPresentProbe(frame);
}
int MfxPlatRepresent(void) { return 0; }
int MfxPlatHasVsync(void) { return 0; }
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
