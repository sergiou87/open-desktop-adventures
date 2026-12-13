#include "display_config.h"
#include "handheld_detect.h"
#include "mfxdisplay_helper.h"
#include <mfxplat.h>

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace
{

int g_failures = 0;

void check(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << "\n";
        ++g_failures;
    }
}

void testViewportMath()
{
    // Fullscreen always fills the output.
    {
        auto vp = MfxComputeViewport(1920, 1080, 400, 300, MFXPLAT_SCALING_FULLSCREEN);
        check(vp.x == 0 && vp.y == 0 && vp.w == 1920 && vp.h == 1080, "fullscreen fills output");
    }
    // Integer scaling uses largest integer multiple and centers.
    {
        auto vp = MfxComputeViewport(1920, 1080, 400, 300, MFXPLAT_SCALING_INTEGER);
        // 1920/400 = 4, 1080/300 = 3 -> factor 3 -> 1200x900 centered at (360, 90)
        check(vp.w == 1200 && vp.h == 900 && vp.x == 360 && vp.y == 90, "integer 3x centered");
    }
    // Integer falls back to aspect-fit when output is smaller than frame.
    {
        auto vp = MfxComputeViewport(320, 200, 400, 300, MFXPLAT_SCALING_INTEGER);
        check(vp.h == 200 && vp.w == 267 && vp.y == 0, "integer fallback fits smaller output");
    }
    // Normal (aspect fit) preserves aspect ratio without clipping.
    {
        auto vp = MfxComputeViewport(1920, 1080, 400, 300, MFXPLAT_SCALING_ASPECT_FIT);
        check(vp.h == 1080 && vp.w == 1440 && vp.x == 240 && vp.y == 0, "aspect fit 4:3 in 16:9");
    }
    // Zoom (aspect fill) preserves aspect ratio and fills screen (negative offset on overflow
    // axis).
    {
        auto vp = MfxComputeViewport(1920, 1080, 400, 300, MFXPLAT_SCALING_ASPECT_FILL);
        check(vp.w == 1920 && vp.h == 1440 && vp.x == 0 && vp.y == -180,
              "aspect fill crops top/bottom");
    }
    // 4:3 aspect correct uses 4:3 for 640x480 and 1.2x vertical pixel aspect otherwise.
    {
        auto vp640 = MfxComputeViewport(1920, 1080, 640, 480, MFXPLAT_SCALING_ASPECT_CORRECT);
        check(vp640.w == 1440 && vp640.h == 1080, "4:3 for 640x480");
        auto vp320 = MfxComputeViewport(1920, 1080, 320, 200, MFXPLAT_SCALING_ASPECT_CORRECT);
        check(vp320.w == 1440 && vp320.h == 1080, "4:3 for 320x200 (1.2x pixel aspect)");
    }
    // Pointer mapping inverts viewport accurately.
    {
        auto vp = MfxComputeViewport(1920, 1080, 400, 300, MFXPLAT_SCALING_ASPECT_FIT);
        int gx = 0, gy = 0;
        MfxMapViewportPoint(240.0f, 0.0f, vp, 400, 300, &gx, &gy);
        check(gx == 0 && gy == 0, "top-left maps to (0,0)");
        MfxMapViewportPoint(240.0f + 720.0f, 540.0f, vp, 400, 300, &gx, &gy);
        check(gx == 200 && gy == 150, "center maps to (200,150)");
    }
}

void testFpsCounter()
{
    MfxFpsCounter counter;
    check(counter.update(1000) == 0, "first frame sets window start");
    for (int i = 1; i < 29; ++i)
        counter.update(1000 + static_cast<uint64_t>(i * 16));
    const unsigned fps = counter.update(1500);
    check(fps == 60, "30 frames in 500ms averages to 60 FPS");
    counter.reset();
    check(counter.displayValue == 0, "reset clears display value");
}

void testBackendDefaultsAndPresent()
{
    check(MfxPlatGetWindowMode() == MfxPlatDefaultWindowMode(), "default window mode matches");
    check(MfxPlatGetScalingMode() == MFXPLAT_SCALING_ASPECT_FIT, "default scaling is Normal");
    check(MfxPlatGetShowFps() == 0, "default Show FPS is Off");
    check(std::strcmp(MfxPlatWindowModeName(MFXPLAT_WINDOW_WINDOWED), "Windowed") == 0,
          "Windowed name");
    check(std::strcmp(MfxPlatWindowModeName(MFXPLAT_WINDOW_BORDERLESS), "Borderless") == 0,
          "Borderless name");
    check(std::strcmp(MfxPlatWindowModeName(MFXPLAT_WINDOW_FULLSCREEN), "Fullscreen") == 0,
          "Fullscreen name");
    check(std::strcmp(MfxPlatScalingModeName(MFXPLAT_SCALING_INTEGER), "Integer") == 0,
          "Integer name");
    check(std::strcmp(MfxPlatScalingModeName(MFXPLAT_SCALING_ASPECT_FIT), "Normal") == 0,
          "Normal name");
    check(std::strcmp(MfxPlatScalingModeName(MFXPLAT_SCALING_ASPECT_CORRECT), "4:3") == 0,
          "4:3 name");
    check(std::strcmp(MfxPlatScalingModeName(MFXPLAT_SCALING_ASPECT_FILL), "Zoom") == 0,
          "Zoom name");
    check(std::strcmp(MfxPlatScalingModeName(MFXPLAT_SCALING_FULLSCREEN), "Fullscreen") == 0,
          "Fullscreen scaling name");

    if (MfxPlatInit("Display Options Test", 64, 48, 2) <= 0) {
        std::cerr << "FAIL: MfxPlatInit failed\n";
        ++g_failures;
        return;
    }

    RGBQUAD pal[256]{};
    pal[1] = {40, 120, 200, 0};
    std::vector<unsigned char> bits(64 * 48, 1);
    MFXDIB dib{64, 48, bits.data(), pal};

    MfxPlatSetShowFps(1);
    check(MfxPlatGetShowFps() == 1, "Show FPS toggles on");
    for (int mode = 0; mode < MFXPLAT_SCALING_COUNT; ++mode) {
        MfxPlatSetScalingMode(mode);
        check(MfxPlatGetScalingMode() == mode, "scaling mode roundtrip");
        MfxPlatPresent(&dib, 10, 10);
    }

    if (MfxPlatSupportsWindowMode()) {
        MfxPlatSetWindowMode(MFXPLAT_WINDOW_BORDERLESS);
        check(MfxPlatGetWindowMode() == MFXPLAT_WINDOW_BORDERLESS, "borderless mode set");
        check(MfxPlatGetFullscreen() == 1, "borderless reports fullscreen");
        MfxPlatPresent(&dib, 10, 10);

        if (MfxPlatGetResolutionCount() > 0) {
            MfxPlatSetResolutionIndex(0);
            int w = 0, h = 0;
            MfxPlatGetResolution(&w, &h);
            check(w > 0 && h > 0, "resolution returns positive dimensions");
        }
        MfxPlatSetWindowMode(MFXPLAT_WINDOW_FULLSCREEN);
        check(MfxPlatGetWindowMode() == MFXPLAT_WINDOW_FULLSCREEN, "exclusive fullscreen set");
        MfxPlatPresent(&dib, 10, 10);

        MfxPlatSetWindowMode(MFXPLAT_WINDOW_WINDOWED);
        check(MfxPlatGetWindowMode() == MFXPLAT_WINDOW_WINDOWED, "windowed restored");
        check(MfxPlatGetFullscreen() == 0, "windowed reports not fullscreen");
    }

    MfxPlatSetShowFps(0);
    check(MfxPlatGetShowFps() == 0, "Show FPS toggles off");
    MfxPlatShutdown();
}

void testDisplayConfigPersistence()
{
    const auto tempPath = std::filesystem::temp_directory_path() / "oda_display_options_test.cfg";
    std::error_code ec;
    std::filesystem::remove(tempPath, ec);

    // Missing file returns defaults.
    const auto defaults = oda::load_display_config(tempPath, MFXPLAT_WINDOW_WINDOWED);
    check(defaults.window_mode == MFXPLAT_WINDOW_WINDOWED, "default config window_mode");
    check(defaults.scaling_mode == MFXPLAT_SCALING_ASPECT_FIT, "default config scaling_mode");
    check(defaults.resolution_width == 0 && defaults.resolution_height == 0,
          "default config resolution 0x0");
    check(!defaults.show_fps, "default config show_fps false");
    check(!defaults.ui_mode.has_value(), "default config ui_mode unset");

    // Save + reload roundtrip.
    oda::DisplayConfig saved;
    saved.window_mode = MFXPLAT_WINDOW_FULLSCREEN;
    saved.resolution_width = 1920;
    saved.resolution_height = 1080;
    saved.scaling_mode = MFXPLAT_SCALING_ASPECT_FILL;
    saved.show_fps = true;
    saved.ui_mode = oda::UiMode::console;
    oda::save_display_config(tempPath, saved);

    const auto loaded = oda::load_display_config(tempPath, MFXPLAT_WINDOW_WINDOWED);
    check(loaded.window_mode == MFXPLAT_WINDOW_FULLSCREEN, "roundtrip window_mode");
    check(loaded.resolution_width == 1920 && loaded.resolution_height == 1080,
          "roundtrip resolution");
    check(loaded.scaling_mode == MFXPLAT_SCALING_ASPECT_FILL, "roundtrip scaling_mode");
    check(loaded.show_fps, "roundtrip show_fps");
    check(loaded.ui_mode.has_value() && *loaded.ui_mode == oda::UiMode::console,
          "roundtrip ui_mode console");

    saved.ui_mode = oda::UiMode::desktop;
    oda::save_display_config(tempPath, saved);
    const auto reloaded = oda::load_display_config(tempPath, MFXPLAT_WINDOW_WINDOWED);
    check(reloaded.ui_mode.has_value() && *reloaded.ui_mode == oda::UiMode::desktop,
          "roundtrip ui_mode desktop");

    std::filesystem::remove(tempPath, ec);
}

void setEnvVar(const char *name, const char *value)
{
#ifdef _WIN32
    _putenv_s(name, value ? value : "");
#else
    if (value)
        setenv(name, value, 1);
    else
        unsetenv(name);
#endif
}

void testHandheldDetection()
{
    check(oda::match_handheld_dmi("Valve", "Jupiter", "Jupiter"), "Steam Deck LCD DMI");
    check(oda::match_handheld_dmi("Valve", "Galileo", "Galileo"), "Steam Deck OLED DMI");
    check(oda::match_handheld_dmi("ASUSTeK COMPUTER INC.", "ROG Ally RC71L", "RC71L"),
          "ROG Ally DMI");
    check(oda::match_handheld_dmi("LENOVO", "83E1 Legion Go", "LNVNB161216"), "Legion Go DMI");
    check(oda::match_handheld_dmi("Micro-Star International Co., Ltd.", "Claw A1M", "MS-1T41"),
          "MSI Claw DMI");
    check(!oda::match_handheld_dmi("Apple Inc.", "MacBookPro18,1", "Mac-F42D88C8"),
          "Desktop/laptop DMI rejected");

    const char *prevDeck = std::getenv("SteamDeck");
    const std::string savedDeck = prevDeck ? prevDeck : "";
    const bool hadDeck = prevDeck != nullptr;

    setEnvVar("SteamDeck", "1");
    check(oda::is_handheld(), "SteamDeck=1 detected as handheld");
    check(MfxPlatDefaultWindowMode() == MFXPLAT_WINDOW_BORDERLESS,
          "handheld defaults to borderless window mode");

    if (hadDeck)
        setEnvVar("SteamDeck", savedDeck.c_str());
    else
        setEnvVar("SteamDeck", nullptr);
}

} // namespace

int main()
{
    testViewportMath();
    testFpsCounter();
    testBackendDefaultsAndPresent();
    testDisplayConfigPersistence();
    testHandheldDetection();
    return g_failures ? 1 : 0;
}
