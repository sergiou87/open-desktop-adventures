// Shared by the SDL backends: folds one or more controllers' D-pads, left sticks and analog
// triggers into neutral MFXPAD_* button transitions (mfxplat.h). Every input comes from event
// payloads, so synthesized SDL events behave exactly like a real device.
#pragma once

#include <mfxplat.h>

enum {
    MFXPAD_AXIS_LEFTX,
    MFXPAD_AXIS_LEFTY,
    MFXPAD_AXIS_LT,
    MFXPAD_AXIS_RT,
    MFXPAD_AXIS_RIGHTX,
    MFXPAD_AXIS_RIGHTY
};

struct MfxPadFold {
    int glyphStyle = MFXGLYPH_DEFAULT;
    // Hysteresis keeps a stick resting near the threshold from chattering.
    static constexpr int kPress = 16000, kRelease = 12000;
    bool dpad[4] = {}; // up, down, left, right
    int axis[6] = {};
    bool held[MFXPAD_COUNT] = {};
    MFXPLATEVENT queue[32];
    int head = 0, tail = 0;

    void push(int button, bool down)
    {
        if (held[button] == down) return;
        held[button] = down;
        int next = (tail + 1) % 32;
        if (next == head) return;
        queue[tail] = {};
        queue[tail].nType = down ? MFXPLAT_EV_PADDOWN : MFXPLAT_EV_PADUP;
        queue[tail].nVk = button;
        queue[tail].nChar = glyphStyle;
        tail = next;
    }
    bool pop(MFXPLATEVENT *event)
    {
        if (head == tail) return false;
        *event = queue[head];
        head = (head + 1) % 32;
        return true;
    }
    static bool beyond(int value, int sign, bool held)
    {
        return value * sign > (held ? kRelease : kPress);
    }
    void refresh()
    {
        const int dx = axis[MFXPAD_AXIS_LEFTX], dy = axis[MFXPAD_AXIS_LEFTY];
        push(MFXPAD_UP, dpad[0] || beyond(dy, -1, held[MFXPAD_UP]));
        push(MFXPAD_DOWN, dpad[1] || beyond(dy, 1, held[MFXPAD_DOWN]));
        push(MFXPAD_LEFT, dpad[2] || beyond(dx, -1, held[MFXPAD_LEFT]));
        push(MFXPAD_RIGHT, dpad[3] || beyond(dx, 1, held[MFXPAD_RIGHT]));
        push(MFXPAD_LT, beyond(axis[MFXPAD_AXIS_LT], 1, held[MFXPAD_LT]));
        push(MFXPAD_RT, beyond(axis[MFXPAD_AXIS_RT], 1, held[MFXPAD_RT]));
    }
    void button(int pad, bool down)
    {
        if (pad >= MFXPAD_UP && pad <= MFXPAD_RIGHT) {
            dpad[pad - MFXPAD_UP] = down;
            refresh();
        } else if (pad >= 0 && pad < MFXPAD_COUNT) {
            push(pad, down);
        }
    }
    void motion(int which, int value)
    {
        if (which >= MFXPAD_AXIS_RIGHTX) {
            // Clamp tiny idle stick jitter well below mfxpad's 6000 deadzone to 0 so
            // resting handheld sticks don't spam PADAXIS events every frame.
            if (value > -4000 && value < 4000) value = 0;
            if (axis[which] == value) return;
            axis[which] = value;
            int next = (tail + 1) % 32;
            if (next == head) return;
            queue[tail] = {};
            queue[tail].nType = MFXPLAT_EV_PADAXIS;
            queue[tail].nVk = which - MFXPAD_AXIS_RIGHTX;
            queue[tail].nChar = glyphStyle;
            queue[tail].x = value;
            tail = next;
            return;
        }
        axis[which] = value;
        refresh();
    }
    // A removed controller must not leave a button or direction held.
    void release_all()
    {
        for (bool &d : dpad)
            d = false;
        for (int &a : axis)
            a = 0;
        for (int b = 0; b < MFXPAD_COUNT; ++b)
            push(b, false);
    }
};
