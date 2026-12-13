#pragma once

#include "handheld_detect.h"
#include <mfxplat.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

struct MfxViewport {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

inline const char *MfxDisplayWindowModeName(int mode)
{
    switch (mode) {
    case MFXPLAT_WINDOW_BORDERLESS: return "Borderless";
    case MFXPLAT_WINDOW_FULLSCREEN: return "Fullscreen";
    case MFXPLAT_WINDOW_WINDOWED: return "Windowed";
    default: return "Borderless";
    }
}

inline const char *MfxDisplayScalingModeName(int mode)
{
    switch (mode) {
    case MFXPLAT_SCALING_INTEGER: return "Integer";
    case MFXPLAT_SCALING_ASPECT_FIT: return "Normal";
    case MFXPLAT_SCALING_ASPECT_CORRECT: return "4:3";
    case MFXPLAT_SCALING_ASPECT_FILL: return "Zoom";
    case MFXPLAT_SCALING_FULLSCREEN: return "Fullscreen";
    default: return "Normal";
    }
}

inline int MfxDisplaySupportsWindowMode()
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__) || defined(__ANDROID__) ||        \
    defined(__EMSCRIPTEN__)
    return 0;
#else
    return 1;
#endif
}

inline int MfxDisplayDefaultWindowMode()
{
    return (MfxDisplaySupportsWindowMode() && !oda::is_handheld()) ? MFXPLAT_WINDOW_WINDOWED
                                                                   : MFXPLAT_WINDOW_BORDERLESS;
}

// Computes the presentation rectangle inside an output of size (outW, outH) for a frame of
// size (frameW, frameH), matching Open Death Rally's platform_video_update_viewport() logic.
inline MfxViewport MfxComputeViewport(int outW, int outH, int frameW, int frameH, int scalingMode)
{
    MfxViewport vp{0, 0, outW, outH};
    if (outW <= 0 || outH <= 0 || frameW <= 0 || frameH <= 0) return vp;

    if (scalingMode == MFXPLAT_SCALING_FULLSCREEN) return vp;

    if (scalingMode == MFXPLAT_SCALING_INTEGER) {
        const int factorX = outW / frameW;
        const int factorY = outH / frameH;
        const int factor = factorX < factorY ? factorX : factorY;
        if (factor >= 1) {
            vp.w = frameW * factor;
            vp.h = frameH * factor;
            vp.x = (outW - vp.w) / 2;
            vp.y = (outH - vp.h) / 2;
            return vp;
        }
    }

    float textureAspect;
    if (scalingMode == MFXPLAT_SCALING_ASPECT_CORRECT) {
        textureAspect = (frameW == 640 && frameH == 480)
                            ? (4.0f / 3.0f)
                            : (static_cast<float>(frameW) / (static_cast<float>(frameH) * 1.2f));
    } else {
        textureAspect = static_cast<float>(frameW) / static_cast<float>(frameH);
    }
    const float screenAspect = static_cast<float>(outW) / static_cast<float>(outH);
    bool preserveWidth = (textureAspect > screenAspect);
    if (scalingMode == MFXPLAT_SCALING_ASPECT_FILL) preserveWidth = !preserveWidth;

    if (preserveWidth) {
        vp.w = outW;
        vp.h = static_cast<int>(static_cast<float>(outW) / textureAspect + 0.5f);
        vp.x = 0;
        vp.y = (outH - vp.h) / 2;
    } else {
        vp.h = outH;
        vp.w = static_cast<int>(static_cast<float>(outH) * textureAspect + 0.5f);
        vp.x = (outW - vp.w) / 2;
        vp.y = 0;
    }
    return vp;
}

// Below 2x non-integer scaling (e.g. Vita 960x544 at ~1.5x or PSP 480x272 at ~0.75x),
// nearest-neighbor drops or unevenly doubles 1px bitmap font strokes.
inline bool MfxDisplayNeedsLinearFilter(int frameW, int frameH, const MfxViewport &vp)
{
    if (frameW <= 0 || frameH <= 0 || vp.w <= 0 || vp.h <= 0) return false;
    if ((vp.w % frameW == 0) && (vp.h % frameH == 0)) return false;
    return vp.w < frameW * 2 || vp.h < frameH * 2;
}

inline void MfxMapViewportPoint(float outX, float outY, const MfxViewport &vp, int frameW,
                                int frameH, int *px, int *py)
{
    if (vp.w <= 0 || vp.h <= 0 || frameW <= 0 || frameH <= 0) {
        *px = static_cast<int>(outX);
        *py = static_cast<int>(outY);
        return;
    }
    const float relX = (outX - static_cast<float>(vp.x)) * static_cast<float>(frameW) / vp.w;
    const float relY = (outY - static_cast<float>(vp.y)) * static_cast<float>(frameH) / vp.h;
    *px = static_cast<int>(relX < 0.0f ? relX - 1.0f : relX);
    *py = static_cast<int>(relY < 0.0f ? relY - 1.0f : relY);
}

struct MfxFpsCounter {
    uint64_t windowStartMs = 0;
    unsigned windowFrames = 0;
    unsigned displayValue = 0;

    void reset()
    {
        windowStartMs = 0;
        windowFrames = 0;
        displayValue = 0;
    }

    unsigned update(uint64_t nowMs)
    {
        if (windowStartMs == 0) {
            windowStartMs = nowMs;
            windowFrames = 1;
        } else {
            ++windowFrames;
            const uint64_t elapsed = nowMs - windowStartMs;
            if (elapsed >= 500u) {
                displayValue = static_cast<unsigned>(
                    (static_cast<uint64_t>(windowFrames) * 1000ULL + elapsed / 2ULL) / elapsed);
                windowStartMs = nowMs;
                windowFrames = 0;
            }
        }
        return displayValue;
    }
};

struct MfxFpsOverlayLayout {
    char text[16]{};
    int len = 0;
    int scale = 2;
    int padX = 4;
    int padY = 4;
    MfxViewport bg{};
};

inline MfxFpsOverlayLayout MfxLayoutFpsOverlay(unsigned fps, const MfxViewport &vp, int outH)
{
    MfxFpsOverlayLayout layout;
    layout.scale = (outH >= 900) ? 4 : (outH >= 500 ? 3 : 2);
    std::snprintf(layout.text, sizeof(layout.text), "%u FPS", fps);
    layout.len = static_cast<int>(std::strlen(layout.text));
    layout.padX = layout.scale * 2;
    layout.padY = layout.scale * 2;
    layout.bg.w = layout.len * 4 * layout.scale - layout.scale + layout.padX * 2;
    layout.bg.h = 5 * layout.scale + layout.padY * 2;
    layout.bg.x = (vp.x > 0 ? vp.x : 0) + layout.scale * 3;
    layout.bg.y = (vp.y > 0 ? vp.y : 0) + layout.scale * 3;
    return layout;
}

inline const unsigned char (&MfxFpsFont3x5())[13][5]
{
    static const unsigned char font[13][5] = {
        {7, 5, 5, 5, 7}, // 0
        {2, 6, 2, 2, 7}, // 1
        {7, 1, 7, 4, 7}, // 2
        {7, 1, 7, 1, 7}, // 3
        {5, 5, 7, 1, 1}, // 4
        {7, 4, 7, 1, 7}, // 5
        {7, 4, 7, 5, 7}, // 6
        {7, 1, 1, 2, 2}, // 7
        {7, 5, 7, 5, 7}, // 8
        {7, 5, 7, 1, 7}, // 9
        {7, 4, 6, 4, 4}, // F
        {7, 5, 7, 4, 4}, // P
        {7, 4, 7, 1, 7}  // S
    };
    return font;
}

inline int MfxFpsGlyphIndex(char ch)
{
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch == 'F') return 10;
    if (ch == 'P') return 11;
    if (ch == 'S') return 12;
    return -1;
}
