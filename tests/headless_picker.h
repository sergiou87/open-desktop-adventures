#pragma once

#include <filesystem>
#include <mfxplat.h>

namespace oda::test
{
extern std::filesystem::path pickerPath;
extern bool pickerOpen;
extern int pickerStatus;
extern int pickerCalls;
extern const char *pickerExtension;
extern bool interactivePlatform;
extern void (*platformIdleProbe)(); // optional checkpoint when scripted input has drained
extern void (*platformPresentProbe)(const MFXDIB *); // optional presented-frame checkpoint
extern int (*platformFolderDialog)(const char *, char *, int);
void queue_platform_event(const MFXPLATEVENT &event);
void dispatch_platform_events();
} // namespace oda::test
