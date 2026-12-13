#include "installations.h"
#include "pad_bindings.h"
#include "sdl_host.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <atomic>
#include <thread>
#include <vector>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include <mfxfonts.h>
#include <mfxpad.h>
#include <mfxplat.h>
#include <microfx.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "TILE.H"
#include "ZENTITY.H"
#include "mfxwnd.h"
#ifndef ODA_LANGUAGE_INDY
#include "CONVERSE.H"
#endif
#include "DIFFDLG.H"
#include "SPEEDDLG.H"
#include "WORLDDLG.H"
#include "WORLD.H"
#include "SCROLL.H"
#include "game_layout.h"
#include "winhelp.h"
#ifdef ODA_LANGUAGE_INDY
#include "GAME.H"
#include "RESOURCE.H"
#else
#include "DESKCPP.H"
#include "ANIM.H"
#endif

namespace
{
#ifndef ODA_LANGUAGE_INDY
using namespace oda::yoda;
#else
#define ODA_CONTROLLER_INDY
#endif
#include "controller_ui.inl"

void check(bool value, const std::string &message)
{
    if (!value) throw std::runtime_error(message);
}

void drain_input()
{
    // SDL3 ends a poll cycle at a sentinel, so events pushed after an earlier cycle can need a
    // second poll; stop only after two empty polls in a row.
    for (int i = 0, idle = 0; i < 2048; ++i) {
        MSG message{};
        if (MfxGetPostedMsg(&message)) {
            DispatchMessage(&message);
            idle = 0;
        } else if (MfxPumpPlatformEvent()) {
            idle = 0;
        } else if (++idle == 2) {
            return;
        }
    }
    throw std::runtime_error("SDL input did not drain");
}

void queue_key(SDL_Keycode code, bool down, bool repeat = false)
{
    SDL_Event event{};
#if ODA_SDL_VERSION == 2
    event.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    event.key.keysym.sym = code;
#else
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.key = code;
#endif
    event.key.repeat = repeat;
    check(SDL_PushEvent(&event) == 1, "cannot queue SDL keyboard event");
}

void key(SDL_Keycode code, bool down)
{
    queue_key(code, down);
    drain_input();
}

void pointer(UINT message, int x, int y)
{
    SDL_Event event{};
#if ODA_SDL_VERSION == 2
    event.type = message == WM_MOUSEMOVE     ? SDL_MOUSEMOTION
                 : message == WM_LBUTTONDOWN ? SDL_MOUSEBUTTONDOWN
                                             : SDL_MOUSEBUTTONUP;
#else
    event.type = message == WM_MOUSEMOVE     ? SDL_EVENT_MOUSE_MOTION
                 : message == WM_LBUTTONDOWN ? SDL_EVENT_MOUSE_BUTTON_DOWN
                                             : SDL_EVENT_MOUSE_BUTTON_UP;
#endif
    if (message == WM_MOUSEMOVE) {
        event.motion.x = x * 2;
        event.motion.y = (y + MFX_MENUBAR_H) * 2;
    } else {
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = x * 2;
        event.button.y = (y + MFX_MENUBAR_H) * 2;
    }
    check(SDL_PushEvent(&event) == 1, "cannot queue SDL pointer event");
    drain_input();
}

#if ODA_SDL_VERSION == 2
using PadButton = SDL_GameControllerButton;
constexpr PadButton pad_up = SDL_CONTROLLER_BUTTON_DPAD_UP,
                    pad_down = SDL_CONTROLLER_BUTTON_DPAD_DOWN,
                    pad_left = SDL_CONTROLLER_BUTTON_DPAD_LEFT,
                    pad_right = SDL_CONTROLLER_BUTTON_DPAD_RIGHT, pad_a = SDL_CONTROLLER_BUTTON_A,
                    pad_rb = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
                    pad_lb = SDL_CONTROLLER_BUTTON_LEFTSHOULDER, pad_b = SDL_CONTROLLER_BUTTON_B,
                    pad_x = SDL_CONTROLLER_BUTTON_X, pad_y = SDL_CONTROLLER_BUTTON_Y,
                    pad_start = SDL_CONTROLLER_BUTTON_START;
#else
using PadButton = SDL_GamepadButton;
constexpr PadButton pad_up = SDL_GAMEPAD_BUTTON_DPAD_UP, pad_down = SDL_GAMEPAD_BUTTON_DPAD_DOWN,
                    pad_left = SDL_GAMEPAD_BUTTON_DPAD_LEFT,
                    pad_right = SDL_GAMEPAD_BUTTON_DPAD_RIGHT, pad_a = SDL_GAMEPAD_BUTTON_SOUTH,
                    pad_rb = SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
                    pad_lb = SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, pad_b = SDL_GAMEPAD_BUTTON_EAST,
                    pad_x = SDL_GAMEPAD_BUTTON_WEST, pad_y = SDL_GAMEPAD_BUTTON_NORTH,
                    pad_start = SDL_GAMEPAD_BUTTON_START;
#endif

void queue_pad(PadButton button, bool down, SDL_JoystickID device = static_cast<SDL_JoystickID>(-1))
{
    SDL_Event event{};
#if ODA_SDL_VERSION == 2
    event.type = down ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP;
    event.cbutton.button = static_cast<Uint8>(button);
    event.cbutton.which = device;
#else
    event.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
    event.gbutton.button = static_cast<Uint8>(button);
    event.gbutton.which = device;
#endif
    check(SDL_PushEvent(&event) == 1, "cannot queue SDL gamepad button event");
}

void queue_stick(bool horizontal, int value, bool right = false)
{
    SDL_Event event{};
#if ODA_SDL_VERSION == 2
    event.type = SDL_CONTROLLERAXISMOTION;
    event.caxis.axis = right
                           ? (horizontal ? SDL_CONTROLLER_AXIS_RIGHTX : SDL_CONTROLLER_AXIS_RIGHTY)
                           : (horizontal ? SDL_CONTROLLER_AXIS_LEFTX : SDL_CONTROLLER_AXIS_LEFTY);
    event.caxis.value = static_cast<Sint16>(value);
    event.caxis.which = -1;
#else
    event.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
    event.gaxis.axis = right ? (horizontal ? SDL_GAMEPAD_AXIS_RIGHTX : SDL_GAMEPAD_AXIS_RIGHTY)
                             : (horizontal ? SDL_GAMEPAD_AXIS_LEFTX : SDL_GAMEPAD_AXIS_LEFTY);
    event.gaxis.value = static_cast<Sint16>(value);
#endif
    check(SDL_PushEvent(&event) == 1, "cannot queue SDL gamepad axis event");
}

void queue_trigger(bool right, bool down)
{
    SDL_Event event{};
#if ODA_SDL_VERSION == 2
    event.type = SDL_CONTROLLERAXISMOTION;
    event.caxis.axis = right ? SDL_CONTROLLER_AXIS_TRIGGERRIGHT : SDL_CONTROLLER_AXIS_TRIGGERLEFT;
    event.caxis.value = down ? 32767 : 0;
    event.caxis.which = -1;
#else
    event.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
    event.gaxis.axis = right ? SDL_GAMEPAD_AXIS_RIGHT_TRIGGER : SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
    event.gaxis.value = down ? 32767 : 0;
#endif
    check(SDL_PushEvent(&event) == 1, "cannot queue SDL gamepad trigger event");
}

void press(PadButton button)
{
    queue_pad(button, true);
    queue_pad(button, false);
    drain_input();
}

// ODA_TEST_CAPTURE=prefix saves the presented frame, controller overlay included.
void capture(CDeskcppView *view, const char *name)
{
    const char *prefix = getenv("ODA_TEST_CAPTURE");
    if (!prefix) return;
    MFXDIB screen{};
    check(MfxGetDCDib(::GetDC(view->m_hWnd), &screen) != 0, "capture framebuffer");
    std::vector<BYTE> pixels(screen.pBits, screen.pBits + MfxDIBPitch(&screen) * screen.nHeight);
    MFXDIB copy = screen;
    copy.pBits = pixels.data();
    controller_ui::draw(&copy, 0);
    MfxWriteMFXDIBToBMP(&copy, (std::string(prefix) + name + ".bmp").c_str());
}

bool console = false;
bool completed = false;
class Driver : public CWnd
{
  public:
    CDeskcppView *view = nullptr;
    CDialog *dialog = nullptr;
    int dialogStep = 0;
    int dialogTabs = 0;
    CScrollBar *slider = nullptr;
    int minimum = 0, maximum = 0;
    bool pad = false;
    int padStart = 0;
    // Console menu driver: navigate to Sound, or close without running a command.
    static constexpr UINT soundCommand = 0x8000; // ID_OPTIONS_SOUND in both games
    enum class Menu { off, select_sound, close, expect_disabled } menu = Menu::off;
    int menuSteps = 0;
    bool menuSeen = false, menuSaveDisabled = false;
    int menuHeartbeats = 0;
    void menu_step()
    {
        check(++menuSteps < 60, "console pause menu driver stalled");
        auto *focus = CWnd::FromHandle(g_mfxFocus);
        check(g_mfxModalDepth == 1 && focus && MfxIsWnd(g_mfxFocus),
              "console pause menu must be a focused modal");
        check(menuHeartbeats == 0, "opening the console menu freezes gameplay heartbeat timers");
        if (!menuSeen) {
            check(!focus->GetParent()->GetDlgItem(ID_OPTIONS_PAUSE) &&
                      !focus->GetParent()->GetDlgItem(ID_WINDOW_HIDEME),
                  "console menu omits redundant Pause and minimize commands");
            const auto &row = g_mfxFocus->rc;
            const HWND above = MfxWndFromPoint({(row.left + row.right) / 2, row.top - 8});
            for (int top = 0; top < MfxMenuTopCount(); ++top)
                check(!above || !above->text || CString(above->text) != MfxMenuTopText(top),
                      "console menu has no category heading above its command rows");
            // Game cursors (here the inventory selection) must not draw over the pause menu.
            controller_ui::state.selection = 0;
            MFXDIB screen{};
            check(MfxGetDCDib(MfxScreenDC(), &screen) != 0, "menu framebuffer");
            const int pitch = MfxDIBPitch(&screen);
            std::vector<BYTE> before(screen.pBits, screen.pBits + pitch * screen.nHeight);
            std::vector<BYTE> pixels = before;
            MFXDIB copy = screen;
            copy.pBits = pixels.data();
            controller_ui::draw(&copy, 0);
            controller_ui::state.selection = -1;
            check(pixels == before, "no controller cursor or hint is drawn over the pause menu");
        }
        menuSeen = true;
        if (menu == Menu::expect_disabled || menu == Menu::close) {
            if (menu == Menu::expect_disabled) {
                auto *save = focus->GetParent()->GetDlgItem(ID_FILE_SAVE);
                menuSaveDisabled = save && !save->IsWindowEnabled();
            }
            queue_pad(pad_b, true);
            queue_pad(pad_b, false);
            menu = Menu::off;
            return;
        }
        if (g_mfxFocus->nId == soundCommand) {
            queue_pad(pad_a, true);
            queue_pad(pad_a, false);
            menu = Menu::off;
            return;
        }
        auto *sound = focus->GetParent()->GetDlgItem(soundCommand);
        check(sound, "original Sound command exists in the console menu");
        const auto &target = sound->m_hWnd->rc;
        const auto button = g_mfxFocus->rc.left != target.left ? pad_right
                            : g_mfxFocus->rc.top > target.top  ? pad_up
                                                               : pad_down;
        queue_pad(button, true);
        queue_pad(button, false);
    }

    void open_menu(Menu mode, bool keyboard)
    {
        menu = mode;
        menuSteps = 0;
        menuSeen = false;
        menuHeartbeats = 0;
        check(SetTimer(0x1d1d, 1, nullptr) == 0x1d1d, "gameplay heartbeat probe timer");
        check(SetTimer(2, 10, nullptr) == 2, "console menu driver timer");
        if (keyboard) {
            queue_key(SDLK_ESCAPE, true);
            queue_key(SDLK_ESCAPE, false);
        } else {
            queue_pad(pad_start, true);
            queue_pad(pad_start, false);
        }
        drain_input();
        KillTimer(2);
        KillTimer(0x1d1d);
        check(menuSeen && menu == Menu::off && g_mfxModalDepth == 0,
              "console pause menu must open and close");
    }

    // Button glyphs: a symmetric circle (one letter) or pill, label centered on its ink.
    void check_glyphs()
    {
        const int previousStyle = MfxInputGlyphStyle();
        MfxSetInputGlyphStyle(MFXGLYPH_XBOX);
        MFXDIB screen{};
        check(MfxGetDCDib(MfxScreenDC(), &screen) != 0, "glyph palette");
        const int width = 120, height = 20;
        std::vector<BYTE> pixels(width * height, 0);
        MFXDIB strip = screen;
        strip.nWidth = width;
        strip.nHeight = height;
        strip.nPitch = width;
        strip.pBits = pixels.data();
        auto color = [&](int x, int y) {
            const auto &entry = screen.pPal[pixels[y * width + x]];
            return RGB(entry.rgbRed, entry.rgbGreen, entry.rgbBlue);
        };
        for (const char *button : {"A", "B", "X", "Y", "LB RB", "Start", "Backspace"}) {
            MfxSetInputGlyphStyle(std::string(button) == "Backspace" ? MFXGLYPH_KEYBOARD
                                                                     : MFXGLYPH_XBOX);
            std::fill(pixels.begin(), pixels.end(), 0);
            const MFXHINT hint{button, "x", std::string(button) == "Backspace" ? button : nullptr};
            MfxDrawHintStrip(&strip, 0, 0, 0, width, height, &hint, 1);
            const COLORREF face = color(0, 0);
            int left = width, right = -1, top = height, bottom = -1;
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x)
                    if (color(x, y) == RGB(0, 0, 0) && x < left + 40) {
                        left = std::min(left, x);
                        right = std::max(right, x);
                        top = std::min(top, y);
                        bottom = std::max(bottom, y);
                    }
            // The label "x" also inks black: keep only the glyph's own rim columns.
            int rimRight = left;
            for (int x = left; x < width; ++x) {
                bool any = false;
                for (int y = top; y <= bottom; ++y)
                    any |= color(x, y) != face;
                if (!any) break;
                rimRight = x;
            }
            right = rimRight;
            const std::string name = button;
            if (name.size() == 1)
                check(right - left == bottom - top, name + " glyph must be a circle");
            int inkLeft = width, inkRight = -1, inkTop = height, inkBottom = -1;
            for (int y = top; y <= bottom; ++y)
                for (int x = left; x <= right; ++x) {
                    const bool rim = color(x, y) == RGB(0, 0, 0);
                    const bool mirrored = color(right - (x - left), y) == RGB(0, 0, 0);
                    const bool flipped = color(x, bottom - (y - top)) == RGB(0, 0, 0);
                    check(rim == mirrored && rim == flipped, name + " glyph rim must be symmetric");
                    if (color(x, y) == RGB(255, 255, 255)) {
                        inkLeft = std::min(inkLeft, x);
                        inkRight = std::max(inkRight, x);
                        inkTop = std::min(inkTop, y);
                        inkBottom = std::max(inkBottom, y);
                    }
                }
            check(inkRight >= 0, name + " glyph label must be drawn");
            if (name == "Backspace") {
                int advance = 0, expectedLeft = width, expectedRight = -1;
                for (const auto character : name) {
                    const auto &glyph = MfxGetFontGlyph(13, true, character);
                    for (int gy = 0; gy < glyph.height; ++gy)
                        for (int gx = 0; gx < glyph.width; ++gx)
                            if (glyph.mask[gy * glyph.width + gx]) {
                                expectedLeft = std::min(expectedLeft, advance + glyph.left + gx);
                                expectedRight = std::max(expectedRight, advance + glyph.left + gx);
                            }
                    advance += glyph.advance;
                }
                check(inkRight - inkLeft >= expectedRight - expectedLeft,
                      "long keycap must preserve every letter inside its border: " +
                          std::to_string(inkRight - inkLeft + 1) + " vs " +
                          std::to_string(expectedRight - expectedLeft + 1) + ", border width " +
                          std::to_string(right - left + 1));
            }
            check(inkLeft - left == right - inkRight && inkTop - top == bottom - inkBottom,
                  name + " glyph label must be centered");
        }
        std::vector<std::vector<BYTE>> rendered;
        const MFXHINT hint{"A", "Confirm"};
        for (int style :
             {MFXGLYPH_XBOX, MFXGLYPH_KEYBOARD, MFXGLYPH_NINTENDO, MFXGLYPH_PLAYSTATION}) {
            MfxSetInputGlyphStyle(style);
            MfxDrawHintStrip(&strip, 0, 0, 0, width, height, &hint, 1);
            for (const auto &other : rendered)
                check(other != pixels,
                      "each input family must render its own glyph, not a stale cache");
            rendered.push_back(pixels);
        }
        for (int style = MFXGLYPH_PLAYSTATION; style >= MFXGLYPH_XBOX; --style) {
            MfxSetInputGlyphStyle(style);
            MfxDrawHintStrip(&strip, 0, 0, 0, width, height, &hint, 1);
            check(pixels == rendered[style], "alternating cached glyph families preserve pixels");
        }
        MfxSetInputGlyphStyle(MFXGLYPH_PLAYSTATION);
        const MFXHINT fixedKey{"A", "Confirm", nullptr, MFXGLYPH_KEYBOARD};
        MfxDrawHintStrip(&strip, 0, 0, 0, width, height, &fixedKey, 1);
        check(pixels == rendered[MFXGLYPH_KEYBOARD] && MfxInputGlyphStyle() == MFXGLYPH_PLAYSTATION,
              "explicit keyboard references use keycaps without changing active controller");
        for (const int family : {MFXGLYPH_XBOX, MFXGLYPH_NINTENDO, MFXGLYPH_PLAYSTATION}) {
            MfxSetInputGlyphStyle(family);
            const char *names[] = {family == MFXGLYPH_XBOX       ? "LT"
                                   : family == MFXGLYPH_NINTENDO ? "ZL"
                                                                 : "L2",
                                   family == MFXGLYPH_XBOX       ? "RT"
                                   : family == MFXGLYPH_NINTENDO ? "ZR"
                                                                 : "R2"};
            for (int i = 0; i < 2; ++i) {
                const MFXHINT trigger{i ? "RT" : "LT", "Click"};
                MfxDrawHintStrip(&strip, 0, 0, 0, width, height, &trigger, 1);
                const auto actual = pixels;
                const MFXHINT named{names[i], "Click"};
                MfxDrawHintStrip(&strip, 0, 0, 0, width, height, &named, 1);
                check(actual == pixels, "trigger glyph follows controller family");
            }
        }
        std::vector<std::vector<BYTE>> mouse;
        for (const char *button : {"MouseLeft", "MouseRight", "Wheel"}) {
            const MFXHINT hint{button, ""};
            MfxDrawHintStrip(&strip, 0, 0, 0, width, height, &hint, 1);
            for (const auto &other : mouse)
                check(other != pixels, "mouse glyph identifies its button or wheel");
            mouse.push_back(pixels);
        }
        MfxSetInputGlyphStyle(MFXGLYPH_XBOX);
        MfxDrawHintStrip(&strip, 0, 0, 0, width, height, &hint, 1);
        const auto reference = pixels;
        strip.nWidth = width - 3;
        for (const auto offset :
             {std::array<int, 3>{-7, -5, 3}, {7, 4, -2}, {width, 0, 0}, {0, height, 0}}) {
            std::fill(pixels.begin(), pixels.end(), 0xa5);
            MfxDrawHintStrip(&strip, offset[2], offset[0], offset[1], offset[0] + width,
                             offset[1] + height, &hint, 1);
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x) {
                    const int sx = x - offset[0], sy = y - offset[1] - offset[2];
                    const BYTE expected =
                        x < strip.nWidth && sx >= 0 && sx < width && sy >= 0 && sy < height
                            ? reference[sy * width + sx]
                            : 0xa5;
                    check(pixels[y * width + x] == expected,
                          "cached strip copies clip both axes and preserve row padding");
                }
        }
        MfxSetInputGlyphStyle(previousStyle);
    }

    void check_input_families()
    {
#if ODA_SDL_VERSION == 3 || SDL_VERSION_ATLEAST(2, 24, 0)
        struct Device {
            Uint16 vendor, product;
            int style;
        };
        for (const auto device : {Device{0x054c, 0x05c4, MFXGLYPH_PLAYSTATION},
                                  Device{0x057e, 0x2009, MFXGLYPH_NINTENDO}, Device {
                                      0x045e,
                                      0x028e,
                                      MFXGLYPH_XBOX
                                  }}) {
            SDL_VirtualJoystickDesc desc{};
#if ODA_SDL_VERSION == 2
            desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
            desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
#else
            SDL_INIT_INTERFACE(&desc);
            desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
#endif
            desc.naxes = 6;
            desc.nbuttons = 16;
            desc.vendor_id = device.vendor;
            desc.product_id = device.product;
            desc.name = "Glyph regression controller";
#if ODA_SDL_VERSION == 2
            const int index = SDL_JoystickAttachVirtualEx(&desc);
            check(index >= 0, "attach virtual controller");
            auto *controller = SDL_GameControllerOpen(index);
            check(controller, "open virtual controller");
            const auto id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller));
#else
            const auto id = SDL_AttachVirtualJoystick(&desc);
            check(id != 0, "attach virtual controller");
            auto *controller = SDL_OpenGamepad(id);
            check(controller, "open virtual controller");
#endif
            queue_key(SDLK_F2, true);
            queue_key(SDLK_F2, false);
            drain_input();
            check(MfxInputGlyphStyle() == MFXGLYPH_KEYBOARD, "keyboard press selects keycaps");
            queue_pad(pad_rb, true, id);
            queue_pad(pad_rb, false, id);
            drain_input();
#if ODA_SDL_VERSION == 2
            // SDL2 identifies virtual devices as VIRTUAL regardless of their vendor/product.
            const int expected = MFXGLYPH_XBOX;
#else
            const int expected = device.style;
#endif
            check(MfxInputGlyphStyle() == expected,
                  "SDL device identity selects the originating controller's glyph family");
            check(MfxPlatControllerGlyphStyle() == expected,
                  "controller reference detects the connected controller family");
            queue_key(SDLK_F2, true, true);
            drain_input();
            check(MfxInputGlyphStyle() == expected,
                  "held keyboard auto-repeat cannot steal the controller glyphs");
            queue_key(SDLK_F12, true);
            drain_input();
            queue_pad(pad_rb, false, id);
            drain_input();
            check(MfxInputGlyphStyle() == MFXGLYPH_KEYBOARD, "button release cannot change glyphs");
            check(MfxPlatControllerGlyphStyle() == expected,
                  "keyboard use must not change connected-controller reference glyphs");
#if ODA_SDL_VERSION == 3
            auto poll_pad = [&](PadButton button) {
                queue_pad(button, true, id);
                queue_pad(button, false, id);
                int padDown = -1;
                for (int i = 0; i < 64; ++i) {
                    MFXPLATEVENT ev{};
                    if (!MfxPlatPollEvent(&ev)) break;
                    if (ev.nType == MFXPLAT_EV_PADDOWN) padDown = ev.nVk;
                }
                return padDown;
            };
            const bool nintendo = (expected == MFXGLYPH_NINTENDO);
            check(poll_pad(pad_b) == (nintendo ? MFXPAD_A : MFXPAD_B),
                  "physical East button maps to A (confirm) on Nintendo and B otherwise");
            check(poll_pad(pad_a) == (nintendo ? MFXPAD_B : MFXPAD_A),
                  "physical South button maps to B (cancel) on Nintendo and A otherwise");
#endif
#if ODA_SDL_VERSION == 2
            SDL_GameControllerClose(controller);
            check(SDL_JoystickDetachVirtual(index) == 0, "detach virtual controller");
#else
            SDL_CloseGamepad(controller);
            check(SDL_DetachVirtualJoystick(id), "detach virtual controller");
#endif
            drain_input();
        }
#endif
#if ODA_SDL_VERSION == 3
        int connected = 0;
        auto *ids = SDL_GetGamepads(&connected);
        check(ids != nullptr, "enumerate connected controllers");
        SDL_free(ids);
#else
        const int connected = SDL_NumJoysticks();
#endif
        if (!connected)
            check(MfxPlatControllerGlyphStyle() == MFXGLYPH_XBOX,
                  "controller reference defaults to Xbox without connected controllers");
        press(pad_rb); // unknown device id
        check(MfxInputGlyphStyle() == MFXGLYPH_XBOX, "unknown controller uses Xbox glyphs");
        controller_ui::state = {};
    }
    void check_touch_as_mouse()
    {
        auto push_finger = [](Uint32 type, SDL_FingerID finger, float x, float y) {
            SDL_Event event{};
            event.type = type;
#if ODA_SDL_VERSION == 2
            event.tfinger.touchId = 0;
            event.tfinger.fingerId = finger;
#else
            event.tfinger.touchID = 1;
            event.tfinger.fingerID = finger;
#endif
            event.tfinger.x = x;
            event.tfinger.y = y;
            check(SDL_PushEvent(&event) == 1, "cannot queue SDL touch event");
        };
        auto poll_one = []() {
            MFXPLATEVENT ev{};
            MfxPlatPollEvent(&ev);
            return ev;
        };
#if ODA_SDL_VERSION == 2
        constexpr Uint32 fingerDown = SDL_FINGERDOWN;
        constexpr Uint32 fingerMotion = SDL_FINGERMOTION;
        constexpr Uint32 fingerUp = SDL_FINGERUP;
#else
        constexpr Uint32 fingerDown = SDL_EVENT_FINGER_DOWN;
        constexpr Uint32 fingerMotion = SDL_EVENT_FINGER_MOTION;
        constexpr Uint32 fingerUp = SDL_EVENT_FINGER_UP;
#endif
        push_finger(fingerDown, 1, 0.25f, 0.25f);
        auto ev = poll_one();
        check(ev.nType == MFXPLAT_EV_LDOWN, "primary finger down maps to left button down");
        const int downX = ev.x, downY = ev.y;

        push_finger(fingerDown, 2, 0.75f, 0.75f);
        check(poll_one().nType == MFXPLAT_EV_NONE,
              "secondary finger down must not hijack an active touch drag");

        push_finger(fingerMotion, 1, 0.50f, 0.50f);
        ev = poll_one();
        check(ev.nType == MFXPLAT_EV_MOUSEMOVE && ev.x > downX && ev.y > downY,
              "primary finger motion maps to mouse drag");

        push_finger(fingerUp, 2, 0.75f, 0.75f);
        check(poll_one().nType == MFXPLAT_EV_NONE,
              "secondary finger up must not end primary touch drag");

        push_finger(fingerUp, 1, 0.50f, 0.50f);
        ev = poll_one();
        check(ev.nType == MFXPLAT_EV_LUP && ev.x > downX && ev.y > downY,
              "primary finger up maps to left button up");

        SDL_Event synth{};
#if ODA_SDL_VERSION == 2
        synth.type = SDL_MOUSEBUTTONDOWN;
        synth.button.which = SDL_TOUCH_MOUSEID;
        synth.button.button = SDL_BUTTON_LEFT;
#else
        synth.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        synth.button.which = SDL_TOUCH_MOUSEID;
        synth.button.button = SDL_BUTTON_LEFT;
#endif
        check(SDL_PushEvent(&synth) == 1, "cannot queue synthesized touch mouse event");
        check(poll_one().nType == MFXPLAT_EV_NONE,
              "SDL touch-synthesized mouse events must be ignored to prevent double clicks");
    }
    void check_console_menu()
    {
        check_glyphs();
        auto *document = view->GetDocument();
        view->SetFocus();
        const auto sound = document->soundEnabled;
        open_menu(Menu::select_sound, false);
        check(document->soundEnabled == !sound && document->mode == GAME_MODE_IDLE,
              "Start menu runs the original Sound command without changing gameplay mode");
        open_menu(Menu::select_sound, true);
        check(document->soundEnabled == sound && document->mode == GAME_MODE_IDLE,
              "Escape menu preserves command navigation without a category heading");
        open_menu(Menu::close, false);
        check(document->mode == GAME_MODE_IDLE, "closing the menu leaves gameplay unpaused");
        document->mode = GAME_MODE_DRAGGING;
        open_menu(Menu::expect_disabled, false);
        check(menuSaveDisabled && document->mode == GAME_MODE_DRAGGING,
              "console menu keeps the original Save command's disabled state");
        document->mode = GAME_MODE_IDLE;
    }

    // Console save slots: a scripted list of pad presses per modal, run from the driver timer.
    std::vector<std::vector<PadButton>> slotScript;
    size_t slotStep = 0;
    void slot_step()
    {
        check(slotStep < slotScript.size(), "console slot driver stalled");
        for (const auto button : slotScript[slotStep]) {
            queue_pad(button, true);
            queue_pad(button, false);
        }
        ++slotStep;
    }
    CString run_slots(bool open, std::vector<std::vector<PadButton>> script, int &result)
    {
        slotScript = std::move(script);
        slotStep = 0;
        check(SetTimer(3, 10, nullptr) == 3, "console slot driver timer");
        CFileDialog files(open, "wld", open ? "*.wld" : "savegame",
                          OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, nullptr, view);
        result = files.DoModal();
        KillTimer(3);
        check(slotStep == slotScript.size(), "console slot script must complete");
        return files.GetPathName();
    }

    void check_console_slots()
    {
        const auto state = MfxStateDirectory();
        for (int i = 1; i <= 10; ++i) {
            char name[32];
            snprintf(name, sizeof name, "slot%02d.wld", i);
            std::filesystem::remove(state / name);
        }
        int result = 0;
        // No saves yet: Save starts on slot 1; two downs choose slot 3.
        auto path = run_slots(false, {{pad_down, pad_down, pad_a}}, result);
        check(result == IDOK && std::filesystem::u8path((const char *)path) == state / "slot03.wld",
              "console Save World chooses a numbered slot in the state folder");
        {
            std::ofstream(state / "slot03.wld") << "saved";
        }
        // Load: only slot 3 is enabled, so focus starts there.
        path = run_slots(true, {{pad_a}}, result);
        check(result == IDOK && std::filesystem::u8path((const char *)path) == state / "slot03.wld",
              "console Load World starts on the newest saved slot");
        path = run_slots(true, {{pad_down, pad_up, pad_b}}, result);
        check(result == IDCANCEL, "B cancels the console slot list");
        // Saving over slot 3 asks first: B answers No and returns to the list, B then cancels.
        path = run_slots(false, {{pad_a}, {pad_b}, {pad_b}}, result);
        check(result == IDCANCEL, "declining to overwrite keeps the existing slot");
        path = run_slots(false, {{pad_a}, {pad_a}}, result);
        check(result == IDOK && std::filesystem::u8path((const char *)path) == state / "slot03.wld",
              "accepting the overwrite prompt saves to the occupied slot");
        std::filesystem::remove(state / "slot03.wld");
    }

    int helpStep = 0, helpPreviewTopic = 1;
    std::string helpInitial, helpLinkTitle, helpSidebarText;
    int helpSidebarRow = 0;
    bool helpControls = false;
    void check_help_text(std::string text, int x, int y, COLORREF background, int maxWidth = 1000)
    {
        CFont font;
        CBitmap bitmap;
        CDC dc;
        check(
            font.Attach(::CreateFontA(-8, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif")) &&
                dc.CreateCompatibleDC(nullptr),
            "native GUI font reference");
        ::SelectObject(dc.m_hDC, font.m_hObject);
        SIZE size{};
        check(::GetTextExtentPoint32A(dc.m_hDC, text.c_str(), int(text.size()), &size),
              "native GUI reference size");
        while (size.cx > maxWidth && !text.empty()) {
            text.pop_back();
            ::GetTextExtentPoint32A(dc.m_hDC, text.c_str(), int(text.size()), &size);
        }
        struct {
            BITMAPINFOHEADER header;
            RGBQUAD colors[256];
        } info{};
        info.header.biSize = sizeof(BITMAPINFOHEADER);
        info.header.biWidth = size.cx + 2;
        info.header.biHeight = -size.cy;
        info.header.biPlanes = 1;
        info.header.biBitCount = 8;
        info.header.biClrUsed = 256;
        MFXDIB screen{};
        check(MfxGetDCDib(MfxScreenDC(), &screen), "help font framebuffer");
        std::copy_n(screen.pPal, 256, info.colors);
        void *bits = nullptr;
        check(bitmap.Attach(::CreateDIBSection(dc.m_hDC, reinterpret_cast<BITMAPINFO *>(&info),
                                               DIB_RGB_COLORS, &bits, nullptr, 0)),
              "help font reference bitmap");
        ::SelectObject(dc.m_hDC, bitmap.m_hObject);
        const RECT bounds{0, 0, size.cx + 2, size.cy};
        CBrush brush(background);
        ::FillRect(dc.m_hDC, &bounds, brush);
        ::SetBkMode(dc.m_hDC, TRANSPARENT);
        ::SetTextColor(dc.m_hDC, RGB(0, 0, 0));
        ::TextOutA(dc.m_hDC, 0, 0, text.c_str(), int(text.size()));
        for (int row = 0; row < size.cy; ++row)
            for (int column = 0; column < size.cx + 2; ++column)
                check(::GetPixel(MfxScreenDC(), x + column, y + row) ==
                          ::GetPixel(dc.m_hDC, column, row),
                      "Help text must use native GUI pixels, not the enlarged font strike");
    }
    void check_help_footer()
    {
        const int previous = MfxInputGlyphStyle();
        for (const int style : {MFXGLYPH_KEYBOARD, MFXGLYPH_XBOX}) {
            MfxSetInputGlyphStyle(style);
            MfxPaintIfDirty();
            MFXDIB screen{};
            check(MfxGetDCDib(MfxScreenDC(), &screen), "Help footer framebuffer");
            const auto r = g_mfxFocus->rc;
            const int left = r.left + 5, top = r.bottom - 23;
            const int width = r.right - 5 - left, height = 20;
            const COLORREF background = ::GetSysColor(COLOR_3DFACE);
            BYTE face = 0;
            bool found = false;
            for (int i = 0; i < 256; ++i)
                if (RGB(screen.pPal[i].rgbRed, screen.pPal[i].rgbGreen, screen.pPal[i].rgbBlue) ==
                    background) {
                    face = BYTE(i);
                    found = true;
                    break;
                }
            check(found, "Help footer background color");
            std::vector<BYTE> pixels(width * height, face);
            MFXDIB expected = screen;
            expected.nWidth = expected.nPitch = width;
            expected.nHeight = height;
            expected.pBits = pixels.data();
            if (console) {
                const MFXHINT hints[] = {{"+", MfxIsSpanish() ? "Mover" : "Move"},
                                         {"A", MfxIsSpanish() ? "Abrir" : "Open"},
                                         {"B", MfxIsSpanish() ? "Volver" : "Back"},
                                         {"LB RB", MfxIsSpanish() ? "Enlace" : "Link"}};
                MfxDrawHintStrip(&expected, 0, 0, 0, width, height, hints, 4);
            }
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x) {
                    const auto actual =
                        screen.pPal[screen.pBits[(top + y) * MfxDIBPitch(&screen) + left + x]];
                    const auto reference = screen.pPal[pixels[y * width + x]];
                    check(actual.rgbRed == reference.rgbRed &&
                              actual.rgbGreen == reference.rgbGreen &&
                              actual.rgbBlue == reference.rgbBlue,
                          "Help and Controls hints must use glyphs only in console mode");
                }
        }
        MfxSetInputGlyphStyle(previous);
        MfxPaintIfDirty();
    }

    void check_help_focus(bool topics)
    {
        MfxPaintIfDirty();
        const auto rc = g_mfxFocus->rc;
        const int left = rc.left + ODA_UI_HELP_PADDING;
        const int top = rc.top + ODA_UI_HELP_BODY_TOP;
        bool topicFrame = false;
        for (int y = top; y < rc.bottom - ODA_UI_HELP_FOOTER_HEIGHT; ++y)
            topicFrame |= ::GetPixel(MfxScreenDC(), left, y) == RGB(255, 255, 0);
        check(topicFrame == topics, "only the active Help pane has the topic focus frame");
        check(::GetPixel(MfxScreenDC(), left + ODA_UI_HELP_INDEX_WIDTH + ODA_UI_HELP_PADDING,
                         top) == (topics ? RGB(255, 255, 255) : RGB(255, 255, 0)),
              "content focus must remain visible even without a selected hyperlink");
    }

    void check_help_scrolling()
    {
        const HWND help = g_mfxFocus;
        const RECT original = help->rc;
        const std::string title = help->text;
        auto paint = [&] {
            MfxSetDirty();
            MfxPaintIfDirty();
        };
        auto capture = [&](const char *name) {
            if (const char *prefix = getenv("ODA_TEST_CAPTURE"))
                check(MfxWriteDibBMP(MfxScreenDC(), (std::string(prefix) + name + ".bmp").c_str()),
                      "capture Help scrolling");
        };
        auto key = [&](UINT vk) {
            ::SendMessageA(help, WM_KEYDOWN, vk, 0);
            paint();
        };
        auto track = [&] {
            return RECT{help->rc.right - ODA_UI_HELP_PADDING - ODA_UI_HELP_SCROLLBAR_WIDTH,
                        help->rc.top + ODA_UI_HELP_BODY_TOP, help->rc.right - ODA_UI_HELP_PADDING,
                        help->rc.bottom - ODA_UI_HELP_FOOTER_HEIGHT};
        };
        auto noBar = [&] {
            const auto bar = track();
            for (int y = bar.top + ODA_UI_HELP_CONTENT_BORDER;
                 y < bar.bottom - ODA_UI_HELP_CONTENT_BORDER; ++y)
                check(::GetPixel(MfxScreenDC(), (bar.left + bar.right) / 2, y) ==
                          RGB(255, 255, 255),
                      "short Help topics must not reserve or draw a scrollbar");
        };
        auto thumb = [&] {
            const auto bar = track();
            std::pair<int, int> ends{-1, -1};
            for (int y = bar.top; y < bar.bottom; ++y)
                if (::GetPixel(MfxScreenDC(), (bar.left + bar.right) / 2, y) ==
                    ::GetSysColor(COLOR_BTNSHADOW)) {
                    if (ends.first < 0) ends.first = y;
                    ends.second = y;
                }
            check(ends.first >= 0, "overflowing Help content must show a scroll thumb");
            return ends;
        };
        auto resize = [&](int height) {
            check(::MoveWindow(help, original.left, original.top, original.right - original.left,
                               height, FALSE),
                  "resize Help viewport");
            paint();
        };
        key(VK_RIGHT);
        check_help_focus(false);
        noBar();
        resize(130);
        const auto first = thumb();
        capture("help-scroll-top");
        check(first.first == track().top && first.second < track().bottom - 1,
              "scroll thumb starts at the top and represents the visible fraction");
        resize(150);
        const auto larger = thumb();
        check(larger.second - larger.first > first.second - first.first,
              "scroll thumb must grow with the viewport, not use a fixed size");
        resize(130);
        key(VK_DOWN);
        capture("help-scroll-middle");
        check(thumb().first > first.first, "Down scrolls the focused page and advances its thumb");
        for (int i = 0; i < 32 && thumb().second != track().bottom - 1; ++i)
            key(VK_NEXT);
        check(thumb().second == track().bottom - 1, "Page Down reaches the topic's actual end");
        const auto bottom = thumb();
        capture("help-scroll-bottom");
        paint();
        check(thumb() == bottom, "reflow and repeated paints must preserve bottom scroll position");
        const auto bar = track();
        const int x = (bar.left + bar.right) / 2;
        pointer(WM_LBUTTONDOWN, bar.left, (bottom.first + bottom.second) / 2);
        drain_input();
        check(g_mfxCapture == help, "Help scroll thumb captures its drag");
        pointer(WM_MOUSEMOVE, x, bar.top - 10);
        pointer(WM_LBUTTONUP, x, bar.top - 10);
        drain_input();
        paint();
        check(!g_mfxCapture && thumb().first == bar.top,
              "dragging the Help thumb reaches the top and releases capture");
        pointer(WM_LBUTTONDOWN, x, bar.bottom - 2);
        pointer(WM_LBUTTONUP, x, bar.bottom - 2);
        drain_input();
        paint();
        check(thumb().first > bar.top && title == help->text,
              "scrollbar track clicks page through content without changing topics");
        resize(original.bottom - original.top);
        capture("help-scroll-fit");
        noBar();
        check_help_focus(false);
    }

    void help_step()
    {
        check(helpStep < 10, "help viewer did not close");
        check(MfxIsWnd(g_mfxFocus) && g_mfxModalDepth == 1 && g_mfxFocus != view->m_hWnd,
              "help viewer owns modal input");
        auto tap = [](SDL_Keycode key) {
            queue_key(key, true);
            queue_key(key, false);
        };
        auto capturePage = [&](const char *name) {
            MfxPaintIfDirty();
            if (const char *prefix = getenv("ODA_TEST_CAPTURE"))
                check(MfxWriteDibBMP(MfxScreenDC(),
                                     (std::string(prefix) + name + ".bmp").c_str()) != 0,
                      "capture Controls glyph page");
        };
        const int step = helpStep++;
        switch (!helpControls && step >= 4 ? 8 : step) {
        case 0:
            helpInitial = g_mfxFocus->text ? g_mfxFocus->text : "";
            check(!helpInitial.empty(), "help viewer has its manual title");
            check_help_footer();
            check(GetPixel(MfxScreenDC(),
                           g_mfxFocus->rc.left + ODA_UI_HELP_PADDING + ODA_UI_HELP_INDEX_WIDTH +
                               ODA_UI_HELP_PADDING + ODA_UI_HELP_CONTENT_BORDER + 1,
                           g_mfxFocus->rc.top + ODA_UI_HELP_BODY_TOP + ODA_UI_HELP_CONTENT_BORDER +
                               1) == RGB(255, 255, 255),
                  "help page must actually be painted over the game");
            MfxPaintIfDirty();
            check_help_text(helpSidebarText, g_mfxFocus->rc.left + ODA_UI_HELP_PADDING + 3,
                            g_mfxFocus->rc.top + ODA_UI_HELP_BODY_TOP +
                                helpSidebarRow * ODA_UI_HELP_TOPIC_ROW_HEIGHT + 1,
                            ::GetSysColor(COLOR_3DFACE), ODA_UI_HELP_INDEX_WIDTH - 6);
            if (helpControls) {
                MfxPaintIfDirty();
                const int left = g_mfxFocus->rc.left + ODA_UI_HELP_PADDING +
                                 ODA_UI_HELP_INDEX_WIDTH + ODA_UI_HELP_PADDING +
                                 ODA_UI_HELP_CONTENT_BORDER + ODA_UI_HELP_TEXT_INSET;
                const int top =
                    g_mfxFocus->rc.top + ODA_UI_HELP_BODY_TOP + ODA_UI_HELP_CONTENT_BORDER + 2;
                const SIZE glyph = MfxInputGlyphSize("", "Arrows", MFXGLYPH_KEYBOARD);
                const int line = std::max(ODA_UI_HELP_LINE_HEIGHT, int(glyph.cy) + 2);
                check_help_text(MfxIsSpanish() ? ": andar." : ": walk.", left + glyph.cx,
                                g_mfxFocus->rc.top + ODA_UI_HELP_BODY_TOP +
                                    ODA_UI_HELP_CONTENT_BORDER +
                                    (line - 2 - MfxGetFontMetrics(13, false).height) / 2,
                                RGB(255, 255, 255));
                for (int x = left; x < left + 12; ++x)
                    check(GetPixel(MfxScreenDC(), x, top) == RGB(0, 0, 0),
                          "Keyboard reference must paint a keycap, not plain key names");
                capturePage("controls-keyboard");
                tap(SDLK_PAGEDOWN);
                drain_input();
                capturePage("controls-keyboard-bottom");
                tap(SDLK_HOME);
                drain_input();
                queue_pad(pad_down, true);
                drain_input();
                queue_pad(pad_down, false);
                SDL_Delay(450); // release arrives while the viewer is busy painting
            } else {
                for (int i = 0; i < helpPreviewTopic; ++i)
                    tap(SDLK_DOWN);
            }
            break;
        case 1:
            check(g_mfxFocus->text && helpInitial != g_mfxFocus->text,
                  "help topic list responds to keyboard navigation");
            if (helpControls)
                check(std::string(g_mfxFocus->text) ==
                          helpInitial + " - " + (MfxIsSpanish() ? "Mando" : "Game controller"),
                      "one controller tap selects Game controller without skipping to Inventory");
            MfxPaintIfDirty();
            if (helpControls && getenv("ODA_TEST_HELP_BENCHMARK")) {
                constexpr int frames = 10;
                for (const bool full : {false, true}) {
                    const auto started = std::chrono::steady_clock::now();
                    for (int i = 0; i < frames; ++i) {
                        if (full) {
                            MfxSetDirty();
                            MfxPaintIfDirty();
                        } else {
                            ::SendMessageA(g_mfxFocus, WM_PAINT, 0, 0);
                        }
                    }
                    const auto elapsed = std::chrono::steady_clock::now() - started;
                    std::cout << "Controls " << (full ? "full redraw" : "panel paint") << ": "
                              << std::chrono::duration<double, std::milli>(elapsed).count() / frames
                              << " ms/frame\n";
                }
            }
            if (const char *prefix = getenv("ODA_TEST_CAPTURE")) {
                const std::string file =
                    std::string(prefix) + (helpControls ? "controls.bmp" : "manual.bmp");
                check(MfxWriteDibBMP(MfxScreenDC(), file.c_str()) != 0,
                      "capture original manual viewer");
            }
            if (helpControls) {
                const int style = MfxInputGlyphStyle();
                auto pagePixels = [&] {
                    MfxPaintIfDirty();
                    MFXDIB frame{};
                    check(MfxGetDCDib(MfxScreenDC(), &frame), "controller reference framebuffer");
                    const auto rc = g_mfxFocus->rc;
                    const int left = rc.left + ODA_UI_HELP_PADDING + ODA_UI_HELP_INDEX_WIDTH +
                                     ODA_UI_HELP_PADDING;
                    std::vector<BYTE> pixels;
                    for (int y = rc.top + ODA_UI_HELP_BODY_TOP;
                         y < rc.bottom - ODA_UI_HELP_FOOTER_HEIGHT; ++y)
                        pixels.insert(pixels.end(), frame.pBits + y * MfxDIBPitch(&frame) + left,
                                      frame.pBits + y * MfxDIBPitch(&frame) + rc.right -
                                          ODA_UI_HELP_PADDING);
                    return pixels;
                };
                const auto reference = pagePixels();
                for (const int family :
                     {MFXGLYPH_KEYBOARD, MFXGLYPH_PLAYSTATION, MFXGLYPH_NINTENDO, MFXGLYPH_XBOX}) {
                    MfxSetInputGlyphStyle(family);
                    check(pagePixels() == reference,
                          "Game controller reference stays controller-only across input changes");
                    capturePage(("controls-input-" + std::to_string(family)).c_str());
                }
                MfxSetInputGlyphStyle(style);
            }
            check_help_focus(true);
            tap(SDLK_RIGHT);
            drain_input();
            check_help_focus(false);
            capturePage(helpControls ? "controls-content-focus" : "manual-content-focus");
            queue_pad(pad_left, true);
            queue_pad(pad_left, false);
            drain_input();
            check_help_focus(true);
            queue_pad(pad_right, true);
            queue_pad(pad_right, false);
            drain_input();
            check_help_focus(false);
            tap(SDLK_PAGEDOWN);
            {
                SDL_Event event{};
#if ODA_SDL_VERSION == 2
                event.type = SDL_MOUSEWHEEL;
#else
                event.type = SDL_EVENT_MOUSE_WHEEL;
#endif
                event.wheel.y = -1;
                check(SDL_PushEvent(&event) == 1, "queue help mouse-wheel input");
            }
            tap(SDLK_HOME);
            break;
        case 2:
            // Indy contains original inline hyperlinks; Yoda uses its separate topic index.
            if (!helpLinkTitle.empty()) {
                tap(SDLK_TAB);
                tap(SDLK_RETURN);
            } else {
                queue_pad(pad_down, true);
                queue_pad(pad_down, false);
            }
            break;
        case 3:
            if (!helpLinkTitle.empty()) {
                check(g_mfxFocus->text &&
                          std::string(g_mfxFocus->text).find(helpLinkTitle) != std::string::npos,
                      "Enter follows an original internal manual hyperlink: expected " +
                          helpLinkTitle + ", got " + (g_mfxFocus->text ? g_mfxFocus->text : ""));
                MfxPaintIfDirty();
                for (const auto vk : {VK_HOME, VK_TAB, VK_RETURN})
                    ::SendMessageA(g_mfxFocus, WM_KEYDOWN, vk, 0);
                check(g_mfxFocus->text &&
                          std::string(g_mfxFocus->text).find(helpLinkTitle) != std::string::npos,
                      "rapid topic/link navigation must not use the previous page's link layout");
            }
            queue_pad(pad_b, true);
            queue_pad(pad_b, false);
            break;
        case 4:
            if (helpControls) {
                tap(SDLK_DOWN);
                break;
            }
            [[fallthrough]];
        default:
            if (!console) {
                const int x = g_mfxFocus->rc.right - 13, y = g_mfxFocus->rc.top + 12;
                pointer(WM_LBUTTONDOWN, x, y);
                pointer(WM_LBUTTONUP, x, y);
            } else {
                tap(SDLK_ESCAPE);
            }
            break;
        case 5:
            check(helpControls, "unexpected manual navigation phase");
            capturePage("controls-inventory");
            tap(SDLK_DOWN);
            break;
        case 6:
            capturePage("controls-menus");
            check_help_scrolling();
            tap(SDLK_PAGEDOWN);
            break;
        case 7:
            capturePage("controls-menus-bottom");
            tap(SDLK_ESCAPE);
            break;
        }
    }

    void check_help()
    {
        auto path = MfxModulePath();
        path.replace_extension(".HLP");
        path = MfxResolvePath(path.u8string(), false);
        if (!std::filesystem::is_regular_file(path)) {
            std::cout << "Original manual absent; optional viewer checks skipped\n";
            return;
        }
        const auto manual = oda::help::Manual::load(path);
        const auto mode = view->GetDocument()->mode;
        const auto focus = g_mfxFocus;
        for (const bool reference : {false, true}) {
            helpStep = 0;
            helpControls = reference;
            helpLinkTitle.clear();
            helpPreviewTopic = 1;
            if (reference) {
                helpSidebarRow = 3;
                helpSidebarText = MfxIsSpanish() ? "Menus y ayuda" : "Menus and help";
            } else {
                const auto root = MfxRootWnd()->rc;
                const int rows = (root.bottom - root.top - 2 * ODA_UI_HELP_MARGIN_Y -
                                  ODA_UI_HELP_BODY_TOP - ODA_UI_HELP_FOOTER_HEIGHT) /
                                 ODA_UI_HELP_TOPIC_ROW_HEIGHT;
                const int first = std::max(0, int(manual.contents) - rows + 1);
                helpSidebarRow = int(manual.contents) == first ? 1 : 0;
                helpSidebarText = manual.topics[first + helpSidebarRow].title;
            }
            if (!reference) {
                for (std::size_t i = 1; i < manual.topics.size(); ++i) {
                    bool image = false;
                    for (const auto &run : manual.topics[i].runs)
                        image |= run.image >= 0;
                    if (image) {
                        helpPreviewTopic = int(i);
                        break;
                    }
                }
                for (const auto &run : manual.topics[manual.contents].runs)
                    if (run.link >= 0) {
                        helpLinkTitle = manual.topics[run.link].title;
                        break;
                    }
            }
            check(SetTimer(4, 200, nullptr) == 4, "help driver timer");
            const UINT usingId = MfxModulePath().stem() == "DESKADV" ? 0xE143 : ID_HELP_USING;
            view->SendMessage(WM_COMMAND, reference ? usingId : ID_HELP_INDEX);
            KillTimer(4);
            drain_input();
            check(helpStep >= 4 && helpStep < 10 && g_mfxModalDepth == 0 && g_mfxFocus == focus,
                  "manual and Controls close cleanly and restore game focus");
            check(view->GetDocument()->mode == mode,
                  "opening help never changes original gameplay mode");
        }
        bool controls = false;
        for (int top = 0; top < MfxMenuTopCount(); ++top)
            for (int item = 0; item < MfxMenuItemCount(top); ++item)
                if (MfxMenuItemCommand(top, item) == ID_HELP_USING) {
                    controls = true;
                    check(MfxStripMnemonic(MfxMenuItemText(top, item)) ==
                              (MfxIsSpanish() ? "Controles" : "Controls"),
                          "Using Help is replaced by the port Controls reference");
                }
        check(controls, "game help menu includes Controls");
    }
    void OnTimer(UINT id)
    {
        if (id == 4) return help_step();
        if (id == 0x1d1d) {
            ++menuHeartbeats;
            return;
        }
        if (id == 2) return menu_step();
        if (id == 3) return slot_step();
        if (pad) return pad_step();
        check(dialog && dialogStep < 4, "keyboard dialog driver stalled");
        switch (dialogStep++) {
        case 0:
            slider = dynamic_cast<CScrollBar *>(CWnd::FromHandle(g_mfxFocus));
            if (!slider || slider->GetParent() != dialog) {
                check(++dialogTabs <= 8, "Tab must reach original dialog slider");
                --dialogStep;
                queue_key(SDLK_TAB, true);
                queue_key(SDLK_TAB, false);
                return;
            }
            slider->GetScrollRange(&minimum, &maximum);
            queue_key(SDLK_END, true);
            queue_key(SDLK_END, false);
            break;
        case 1:
            check(slider->GetScrollPos() == maximum, "End reaches original slider maximum");
            queue_key(SDLK_HOME, true);
            queue_key(SDLK_HOME, false);
            queue_key(SDLK_RIGHT, true);
            queue_key(SDLK_RIGHT, false);
            break;
        case 2:
            check(slider->GetScrollPos() == minimum + 1,
                  "Home and Right update original slider value");
            queue_key(SDLK_RETURN, true);
            queue_key(SDLK_RETURN, false);
            break;
        default: throw std::runtime_error("Enter did not accept original options dialog");
        }
    }

    // The standard controller dialog mapping: RB = Tab, D-pad = arrows, A = Enter.
    void pad_step()
    {
        check(dialog && dialogStep < 3, "gamepad dialog driver stalled");
        if (console && dialogStep == 0 && !dialogTabs) {
            auto *ok = dialog->GetDlgItem(IDOK);
            auto *cancel = dialog->GetDlgItem(IDCANCEL);
            check(ok && cancel && !ok->IsWindowVisible() && !cancel->IsWindowVisible(),
                  "console dialogs replace OK/Cancel buttons with controller actions");
            auto *focus = dynamic_cast<CScrollBar *>(CWnd::FromHandle(g_mfxFocus));
            check(focus && focus->GetParent() == dialog,
                  "console dialogs start on the slider so the D-pad works at once");
            check(GetPixel(MfxScreenDC(), focus->m_hWnd->rc.left, focus->m_hWnd->rc.top) ==
                      RGB(255, 255, 0),
                  "the focused console slider shows the yellow focus frame");
        }
        switch (dialogStep++) {
        case 0:
            slider = dynamic_cast<CScrollBar *>(CWnd::FromHandle(g_mfxFocus));
            if (!slider || slider->GetParent() != dialog) {
                check(++dialogTabs <= 8, "RB must reach original dialog slider");
                --dialogStep;
                queue_pad(pad_rb, true);
                queue_pad(pad_rb, false);
                return;
            }
            slider->GetScrollRange(&minimum, &maximum);
            padStart = slider->GetScrollPos();
            check(padStart < maximum, "gamepad dialog fixture must be able to increase");
            queue_pad(pad_right, true);
            queue_pad(pad_right, false);
            break;
        case 1:
            check(slider->GetScrollPos() == padStart + 1, "D-pad right updates original slider");
            queue_pad(pad_a, true);
            queue_pad(pad_a, false);
            break;
        default: throw std::runtime_error("A did not accept original options dialog");
        }
    }

    template <class Dialog> void check_dialog(Dialog &options, bool usePad = false)
    {
        pad = usePad;
        dialog = &options;
        dialogStep = 0;
        dialogTabs = 0;
        view->SetFocus();
        const auto focus = g_mfxFocus;
        check(SetTimer(1, 10, nullptr) == 1, "options keyboard driver timer");
        check(options.DoModal() == IDOK && dialogStep == (pad ? 2 : 3),
              "original options dialog accepts keyboard navigation and Enter");
        KillTimer(1);
        check(g_mfxFocus == focus, "options dialog restores original game focus");
        dialog = nullptr;
        drain_input();
    }

    void check_controller_layer(Tile *weapon)
    {
        auto *document = view->GetDocument();
        const int count = document->inventory.GetSize();
        check(count > INVENTORY_VISIBLE_ITEMS, "controller fixture needs a scrolling inventory");
        int weaponIndex = -1;
        for (int i = 0; i < count; ++i)
            if (static_cast<InventoryEntry *>(document->inventory[i])->tile == weapon)
                weaponIndex = i;
        check(weaponIndex >= 0, "controller weapon fixture");

        {
            // The console hint strip lives in the overlay only, under the playfield and HUD.
            MFXDIB screen{};
            check(MfxGetDCDib(::GetDC(view->m_hWnd), &screen) != 0, "hint framebuffer");
            const int pitch = MfxDIBPitch(&screen);
            std::vector<BYTE> before(screen.pBits, screen.pBits + pitch * screen.nHeight);
            std::vector<BYTE> pixels = before;
            MFXDIB copy = screen;
            copy.pBits = pixels.data();
            controller_ui::draw(&copy, 0);
            const int row = document->playRect.bottom + ODA_UI_PLAY_BEVEL + 13;
            bool changed = false;
            for (int x = 0; x < screen.nWidth && row < screen.nHeight; ++x)
                changed |= pixels[row * pitch + x] != before[row * pitch + x];
            check(changed == console, "controller hints are drawn only on the console UI");
            check(std::equal(before.begin(), before.end(), screen.pBits),
                  "controller hints never draw into the game's own screen");
        }
        // A mouse-picked item must transfer to the same target/cancel controls as a
        // controller-picked item. No manual SetFocus is allowed during the handoff.
        const auto mouse_lift = [&] {
            const int row = weaponIndex - controller_ui::scroll_position(view);
            check(row >= 0 && row < INVENTORY_VISIBLE_ITEMS, "visible mixed-input weapon fixture");
            const int x = document->itemsBox.left + 16;
            const int y = document->itemsBox.top + row * TILE_PIXEL_SIZE + 16;
            pointer(WM_MOUSEMOVE, x, y);
            pointer(WM_LBUTTONDOWN, x, y);
            pointer(WM_LBUTTONUP, x, y);
            check(view->bDrag && document->mode == GAME_MODE_DRAGGING &&
                      !controller_ui::state.dragging,
                  "mouse click starts an original inventory drag without a controller target");
        };
        mouse_lift();
        press(pad_left);
        check(controller_ui::state.dragging, "controller takes over mouse-picked item targeting");
        press(pad_b);
        check(!view->bDrag && document->mode == GAME_MODE_IDLE,
              "controller B cancels a mouse-picked inventory item");
        if (console) {
            mouse_lift();
            key(SDLK_LEFT, true);
            key(SDLK_LEFT, false);
            check(controller_ui::state.dragging, "keyboard takes over mouse-picked item targeting");
            key(SDLK_ESCAPE, true);
            key(SDLK_ESCAPE, false);
            check(!view->bDrag && document->mode == GAME_MODE_IDLE,
                  "Escape cancels a mouse-picked item without opening the pause menu");
        }

        // LB/RB select rows and scroll the original scrollbar to keep them visible.
        press(pad_lb);
        check(controller_ui::state.selection == 0, "LB starts the inventory selection");
        for (int i = 0; i < count + 2; ++i)
            press(pad_rb);
        check(controller_ui::state.selection == count - 1 &&
                  view->m_pScrollBar->m_position == count - INVENTORY_VISIBLE_ITEMS,
              "RB reaches the last item through original scrollbar lines");
        while (controller_ui::state.selection > weaponIndex)
            press(pad_lb);
        capture(view, "selection");
        check(view->m_pScrollBar->m_position <= weaponIndex &&
                  weaponIndex < view->m_pScrollBar->m_position + INVENTORY_VISIBLE_ITEMS,
              "LB scrolls back to the selected weapon");

        // X lifts it through the original click; B abandons the drag the original way.
        press(pad_x);
        check(document->mode == GAME_MODE_DRAGGING && view->bDrag == 1 && view->pDrag == weapon,
              "X must lift the selected item through the original inventory click");
        press(pad_b);
        check(document->mode == GAME_MODE_IDLE && view->bDrag == 0,
              "B must cancel the controller drag through the original pointer rule");

        // The target cursor walks past the playfield's right edge to the weapon slot.
#ifdef ODA_LANGUAGE_INDY
        document->animation = nullptr;
#else
        document->weapon = nullptr;
#endif
        press(pad_x);
        check(document->mode == GAME_MODE_DRAGGING, "X lifts the weapon again");
        for (int i = 0; i < 10 && controller_ui::state.target != controller_ui::Target::weapon; ++i)
            press(pad_right);
        check(controller_ui::state.target == controller_ui::Target::weapon,
              "D-pad right reaches the weapon slot");
        capture(view, "weapon-target");
        press(pad_right);
        check(controller_ui::state.target == controller_ui::Target::status,
              "D-pad right then reaches the health slot");
        press(pad_left);
        press(pad_a);
        check(document->mode == GAME_MODE_IDLE && view->bDrag == 0, "A drops the dragged item");
#ifdef ODA_LANGUAGE_INDY
        check(document->animation &&
                  document->animation->slots[ANIMATION_SLOT_WEAPON_TILE] == TILE_ID_MACHETE,
              "A on the weapon slot equips through Indy's original drop handler");
#else
        check(document->weapon &&
                  document->weapon->slots[ANIMATION_SLOT_WEAPON_TILE] == TILE_ID_BLASTER,
              "A on the weapon slot equips through Yoda's original drop handler");
#endif

        // Right stick attacks in N/S/W/E (no diagonals) via original right-click; RT still clicks.
        const RECT &scroll = document->scrollRc;
        view->atkDx = view->atkDy = 0;
        queue_stick(true, 32767, true);
        drain_input();
        check(document->mode == GAME_MODE_ATTACKING && view->atkDx == 1 && view->atkDy == 0,
              "right stick East must trigger an East attack via original right-click");
        queue_stick(true, 0, true);
        drain_input();
        document->mode = GAME_MODE_IDLE;
        view->atkDx = view->atkDy = 0;

        // Diagonal right-stick deflection must pick the dominant cardinal axis (no diagonals).
        queue_stick(true, 15000, true);
        queue_stick(false, -24000, true);
        drain_input();
        check(document->mode == GAME_MODE_ATTACKING && view->atkDx == 0 && view->atkDy == -1,
              "diagonal right stick must resolve to dominant cardinal North attack");
        queue_stick(true, 0, true);
        queue_stick(false, 0, true);
        drain_input();
        document->mode = GAME_MODE_IDLE;

        pointer(WM_MOUSEMOVE, scroll.left + 8, scroll.bottom - 3);
        view->m_pScrollBar->SetScrollPos(0);
        view->m_pScrollBar->m_position = 0;
        queue_trigger(true, true);
        queue_trigger(true, false);
        drain_input();
        check(view->m_pScrollBar->m_position == 1, "RT clicks the original scrollbar arrow");

        if (console) {
            auto os_cursor_visible = []() {
#if ODA_SDL_VERSION == 2
                return SDL_ShowCursor(SDL_QUERY) == SDL_ENABLE;
#else
                return SDL_CursorVisible();
#endif
            };
            ::SetCursor(::LoadCursor(nullptr, IDC_ARROW));
            drain_input();
            check(!os_cursor_visible(),
                  "console mode must keep the mouse cursor hidden on every platform");
        }

        // The overview gets a sector cursor; B closes it the way an outside click does.
#ifdef ODA_LANGUAGE_INDY
        constexpr int mapId = TILE_ID_MAP;
#else
        constexpr int mapId = TILE_ID_LOCATOR;
#endif
        if (static_cast<InventoryEntry *>(document->inventory[0])->tile !=
            document->resources[mapId])
            view->activateTile(static_cast<Tile *>(document->resources[mapId]));
        check(static_cast<InventoryEntry *>(document->inventory[0])->tile ==
                  document->resources[mapId],
              "fixture world starts with its map item first");
        document->mode = GAME_MODE_IDLE;
        press(pad_y);
#ifndef ODA_LANGUAGE_INDY
        view->m_bLKeyLatched = FALSE;
#endif
        check(controller_ui::in_overview(document), "Y opens the original overview");
        press(pad_left);
        check(controller_ui::state.overview &&
                  controller_ui::state.mapColumn ==
                      std::max(0, controller_ui::document_map_column(document) - 1),
              "the overview cursor starts at the current sector");
        press(pad_b);
        check(document->mode == GAME_MODE_IDLE, "B closes the overview");
        int column = -1, row = -1;
        for (int y = 0; y <= WORLD_GRID_LAST && column < 0; ++y)
            for (int x = 0; x <= WORLD_GRID_LAST && column < 0; ++x)
                if (!document->worldCells[y][x].visited) {
                    column = x;
                    row = y;
                }
        check(column >= 0, "fixture world has an unvisited sector");
        press(pad_y);
#ifndef ODA_LANGUAGE_INDY
        view->m_bLKeyLatched = FALSE;
#endif
        check(controller_ui::in_overview(document), "Y reopens the original overview");
        press(pad_up);
        press(pad_down);
        while (controller_ui::state.mapColumn != column)
            press(controller_ui::state.mapColumn < column ? pad_right : pad_left);
        while (controller_ui::state.mapRow != row)
            press(controller_ui::state.mapRow < row ? pad_down : pad_up);
        capture(view, "map-cursor");
        press(pad_a);
        check(document->mode == GAME_MODE_IDLE,
              "A on an unvisited sector reaches the original sector click");
        controller_ui::state.selection = -1;
        if (console) {
            const auto tap = [](SDL_Keycode code) {
                key(code, true);
                key(code, false);
            };
            tap(static_cast<SDL_Keycode>('q'));
            int selectedWeapon = -1;
            for (int i = 0; i < document->inventory.GetSize(); ++i)
                if (static_cast<InventoryEntry *>(document->inventory[i])->tile == weapon)
                    selectedWeapon = i;
            check(selectedWeapon >= 0, "keyboard inventory fixture");
            for (int i = 0; i < selectedWeapon; ++i)
                tap(static_cast<SDL_Keycode>('e'));
            check(controller_ui::state.selection == selectedWeapon,
                  "Q/E select the inventory item shown in keyboard hints without modifiers");
            if (selectedWeapon > 0) {
                tap(static_cast<SDL_Keycode>('q'));
                check(controller_ui::state.selection == selectedWeapon - 1,
                      "Q selects the previous inventory item");
                tap(static_cast<SDL_Keycode>('e'));
                check(controller_ui::state.selection == selectedWeapon,
                      "E selects the next inventory item");
            }
            tap(static_cast<SDL_Keycode>('i'));
            check(view->bDrag && document->mode == GAME_MODE_DRAGGING,
                  "I uses the selected inventory item");
            const int column = controller_ui::state.column;
            tap(SDLK_LEFT);
            check(controller_ui::state.column == std::max(0, column - 1),
                  "keyboard arrows move the item target, not the hero");
            tap(SDLK_ESCAPE);
            check(!view->bDrag && document->mode == GAME_MODE_IDLE,
                  "Escape cancels item targeting instead of opening the pause menu");
            for (const auto style :
                 {MFXGLYPH_KEYBOARD, MFXGLYPH_NINTENDO, MFXGLYPH_PLAYSTATION, MFXGLYPH_XBOX}) {
                MfxSetInputGlyphStyle(style);
                const std::string name = "glyph-family-" + std::to_string(style);
                capture(view, name.c_str());
            }
            controller_ui::state.selection = -1;
        }
    }

    void check_mouse_capture()
    {
        // Restart mouse walking before any heartbeat: walkF temporarily exceeds its animation
        // range. Windows suppresses WM_SETCURSOR under capture until the timer wraps it.
        auto *document = view->GetDocument();
        document->actorX = document->actorY = 10 * TILE_PIXEL_SIZE;
        document->mode = GAME_MODE_IDLE;
        document->updateViewport();
        view->kbCtl = view->steer = view->m_bBusy = view->inMov = 0;
        view->curOn = 1;
        const int aimX = document->playRect.left + 200, aimY = document->playRect.top + 144;
        pointer(WM_MOUSEMOVE, aimX, aimY);
        view->walkF = 0;
        for (int click = 0; click < 6; ++click) {
            pointer(WM_LBUTTONDOWN, aimX, aimY);
            check(g_mfxCapture == view->m_hWnd && document->mode == GAME_MODE_WALKING,
                  "mouse walking captures input");
            pointer(WM_MOUSEMOVE, aimX + 1, aimY);
            check(view->walkF == click + 1,
                  "captured motion leaves the original walk counter alone");
            if (click < 5) pointer(WM_LBUTTONUP, aimX, aimY);
        }
        view->SendMessage(WM_TIMER, view->m_nTimer);
        check(view->walkF == 0, "original walking heartbeat wraps the transient frame counter");
        pointer(WM_LBUTTONUP, aimX, aimY);
        const auto click_scrollbar = [&] {
            const auto &scroll = document->scrollRc;
            pointer(WM_MOUSEMOVE, scroll.left + 8, scroll.bottom - 3);
            pointer(WM_LBUTTONDOWN, scroll.left + 8, scroll.bottom - 3);
            pointer(WM_LBUTTONUP, scroll.left + 8, scroll.bottom - 3);
        };
        click_scrollbar();
        queue_pad(pad_right, true);
        drain_input();
        const int beforeController = document->actorX;
        view->SendMessage(WM_TIMER, view->m_nTimer);
        queue_pad(pad_right, false);
        drain_input();
        check(!g_mfxCapture && document->actorX == beforeController + TILE_PIXEL_SIZE,
              "controller movement resumes after mouse walking and a scrollbar click");
        click_scrollbar();
        key(SDLK_LEFT, true);
        const int beforeKeyboard = document->actorX;
        view->SendMessage(WM_TIMER, view->m_nTimer);
        key(SDLK_LEFT, false);
        check(document->actorX == beforeKeyboard - TILE_PIXEL_SIZE,
              "keyboard movement resumes after a scrollbar click");
    }

    void check_controller_speech()
    {
#ifndef ODA_LANGUAGE_INDY
        auto *document = view->GetDocument();
        const auto mode = document->mode;
        const auto x = document->actorX, y = document->actorY;
        struct SpeechCase {
            int lines;
            PadButton close;
            bool walking = false;
        };
        const SpeechCase cases[] = {{2, pad_a},     {3, pad_b},       {4, pad_a},
                                    {5, pad_b},     {8, pad_a},       {8, pad_b},
                                    {8, pad_start}, {8, pad_a, true}, { 8, pad_b, true }};
        for (const auto speech : cases) {
            static bool primedShortSpeech;
            primedShortSpeech = false;
            MfxSetPresentOverlay([](MFXDIB *frame, int offset) {
                auto *active = controller_ui::active_view();
                auto *bubble = active ? active->m_pSpeechDlg : nullptr;
                if (!primedShortSpeech && bubble && active->m_edit.IsWindowVisible() &&
                    !bubble->m_bScrollable) {
                    // The original leaves this field unset for short speech. Model a possible
                    // reused-stack value explicitly instead of depending on undefined bytes.
                    bubble->m_nBottomLine = 0;
                    primedShortSpeech = true;
                }
                controller_ui::draw(frame, offset);
            });
            struct RestoreOverlay {
                ~RestoreOverlay() { MfxSetPresentOverlay(controller_ui::draw); }
            } restoreOverlay;
            std::atomic<bool> done{false}, timeout{false}, inputFailed{false};
            std::thread input([&] {
                auto wait = [&](int ms) {
                    for (int elapsed = 0; elapsed < ms && !done; elapsed += 10)
                        SDL_Delay(10);
                    return !done.load();
                };
                auto send = [&](PadButton button, bool down) {
                    try {
                        queue_pad(button, down);
                    } catch (const std::exception &) {
                        inputFailed = true;
                    }
                };
                auto tap = [&](PadButton button) {
                    send(button, true);
                    send(button, false);
                };
                if (!wait(200)) return;
                if (speech.walking) {
                    send(pad_up, false);
                    if (!wait(150)) return;
                    send(speech.close, true);
                    if (wait(500)) send(speech.close, false);
                } else {
                    tap(pad_down);
                    if (!wait(150)) return;
                    tap(pad_down);
                    if (!wait(150)) return;
                    tap(pad_up);
                    if (!wait(150)) return;
                    tap(speech.close);
                }
                if (!wait(1000)) return;
                timeout = true;
                try {
                    queue_key(SDLK_ESCAPE, true);
                    queue_key(SDLK_ESCAPE, false);
                } catch (const std::exception &) {
                    inputFailed = true;
                }
            });
            struct Join {
                std::atomic<bool> &done;
                std::thread &thread;
                ~Join()
                {
                    done = true;
                    if (thread.joinable()) thread.join();
                }
            } join{done, input};
            if (speech.walking) {
                queue_pad(pad_up, true);
                for (int i = 0; i < 32 && view->m_nMoveKey != VK_UP; ++i) {
                    MSG message{};
                    if (MfxGetPostedMsg(&message))
                        DispatchMessageA(&message);
                    else
                        MfxPumpPlatformEvent();
                }
                check(document->mode == GAME_MODE_WALKING && view->m_nMoveKey == VK_UP,
                      "controller approach must start walking before speech");
            }
            view->m_state760 = 0;
            CString text;
            for (int line = 0; line < speech.lines; ++line) {
                if (line) text += "\n";
                text += "Speech line.";
            }
            check(view->showConversation(text, document->actorX, document->actorY, FALSE),
                  "original Yoda conversation runs");
            done = true;
            input.join();
            check(speech.lines > 5 || primedShortSpeech,
                  "short speech regression must cover the original unset scroll field");
            check(
                !inputFailed && !timeout,
                "Yoda speech must close with controller confirm/cancel/Start, not timeout Escape");
            check(
                view->m_edit.m_mfxFirstLine == (speech.lines > 5 && !speech.walking ? 1 : 0),
                "controller arrows scroll long Yoda speech, never fitting two-to-five-line bubbles");
            drain_input();
            if (speech.walking) {
                check(document->mode == GAME_MODE_IDLE && !(g_mfxKeyState[VK_UP] & 0x80),
                      "direction released inside speech must stop restored gameplay walking "
                      "before confirm is released or another heartbeat runs");
                queue_pad(speech.close, false);
                drain_input();
            }
            check(!MfxPadDialogContext() && !g_mfxModalDepth && !view->m_bBusy &&
                      !view->m_pSpeechDlg && !MfxMenuActive() && document->mode == mode &&
                      document->actorX == x && document->actorY == y && !g_mfxCapture,
                  "Yoda speech must restore gameplay without movement or opening the pause menu");
        }
#endif
    }

#ifndef ODA_LANGUAGE_INDY
    void check_load_during_speech()
    {
        constexpr UINT loadWorld = 0x800A;
        auto *doc = view->GetDocument();
        const auto path = MfxStateDirectory() / "slot01.wld";
        std::filesystem::remove(path);
        struct RemoveSave {
            const std::filesystem::path &path;
            ~RemoveSave() { std::filesystem::remove(path); }
        } removeSave{path};

        doc->mode = GAME_MODE_IDLE;
        slotScript = {{ pad_a }};
        slotStep = 0;
        check(SetTimer(3, 10, nullptr) == 3, "save slot driver timer");
        view->SendMessage(WM_COMMAND, ID_FILE_SAVE);
        KillTimer(3);
        check(slotStep == 1 && std::filesystem::exists(path), "write a real Yoda saved world");

        const auto savedSeed = doc->seed;
        ++doc->seed;
        g_strOpenWld = path.u8string().c_str();
        g_bOpenWld = TRUE;
        check(view->PostMessage(WM_COMMAND, loadWorld), "queue load for active conversation");
        queue_key(SDLK_ESCAPE, true);
        queue_key(SDLK_ESCAPE, false);
        view->m_state760 = 0;
        check(view->showConversation("Hello there.", doc->actorX, doc->actorY, FALSE),
              "Yoda speech can still be dismissed after a load attempt");
        check(doc->seed != savedSeed && g_bOpenWld,
              "load must not replace the world inside the speech loop");
        check(!view->m_pSpeechDlg && !view->m_edit.IsWindowVisible() &&
                  !view->m_button1.IsWindowVisible() && !view->m_button2.IsWindowVisible() &&
                  !view->m_button3.IsWindowVisible(),
              "closing speech removes all of its controls");
        drain_input();

        view->SendMessage(WM_COMMAND, loadWorld);
        check(doc->seed == savedSeed && doc->mode == GAME_MODE_WORLD_START && !g_bOpenWld,
              "the same saved world loads once speech closes");
    }
#endif

    void OnCheck()
    {
        // Physical controllers connected to the developer's machine must not inject stick
        // noise into this deterministic fixture. Explicit SDL_PushEvent inputs still work.
#if ODA_SDL_VERSION == 3
        SDL_SetGamepadEventsEnabled(false);
#else
        SDL_SetEventFilter(
            [](void *, SDL_Event *event) -> int {
                return event->type != SDL_CONTROLLERAXISMOTION || event->caxis.which == -1;
            },
            nullptr);
#endif
        check_input_families();
        check_touch_as_mouse();
        auto *document = view->GetDocument();
        check(document->resetWorld(0x1234, 0), "fixed-seed world generation");
        for (int tick = 0; document->mode != GAME_MODE_IDLE && tick < 64; ++tick)
            view->SendMessage(WM_TIMER, view->m_nTimer);
        check(document->mode == GAME_MODE_IDLE, "world entry must complete");
        view->KillTimer(view->m_nTimer);
        drain_input();
        check_controller_speech();
        CDifficultyDlg difficulty(view);
        difficulty.m_nDifficulty = 50;
        check_dialog(difficulty);
        check(difficulty.m_nDifficulty == minimum + 1,
              "original difficulty DDX preserves keyboard value");
        CSpeedDlg speed(view);
        speed.m_nSpeed = 45;
        check_dialog(speed);
        check(speed.m_nSpeed == minimum + 1, "original speed DDX preserves keyboard value");
        CWorldSizeDlg world(view);
        world.m_nWorldSize = 2;
        check_dialog(world);
        check(world.m_nWorldSize == minimum + 1,
              "original world-size DDX preserves keyboard value");
        CDifficultyDlg padDifficulty(view);
        padDifficulty.m_nDifficulty = 50;
        check_dialog(padDifficulty, true);
        check(padDifficulty.m_nDifficulty == padStart + 1,
              "original difficulty DDX preserves gamepad value");
        check_help();
#ifdef ODA_LANGUAGE_INDY
        constexpr int weaponId = TILE_ID_MACHETE;
        constexpr int healingId = TILE_ID_FIRST_AID_KIT;
#else
        constexpr int weaponId = TILE_ID_BLASTER;
        constexpr int healingId = TILE_ID_REBEL_FIRST_AID_KIT;
#endif
        for (int i = 0; i < 8; ++i)
            view->activateTile(static_cast<Tile *>(document->resources[healingId]));
        auto *weapon = static_cast<Tile *>(document->resources[weaponId]);
        view->activateTile(weapon);
        const auto &scroll = document->scrollRc;
        pointer(WM_MOUSEMOVE, scroll.left + 8, scroll.bottom - 3);
        pointer(WM_LBUTTONDOWN, scroll.left + 8, scroll.bottom - 3);
        pointer(WM_LBUTTONUP, scroll.left + 8, scroll.bottom - 3);
        check(view->m_pScrollBar->m_position == 1,
              "moved inventory scrollbar arrow must scroll through real SDL hit testing");
        check(g_mfxFocus == view->m_hWnd,
              "clicking the gameplay scrollbar must retain keyboard/controller focus on the view");
        view->m_pScrollBar->SetScrollPos(0);
        view->m_pScrollBar->m_position = 0;
        view->drawInformation(nullptr);
        int weaponRow = -1;
        for (int i = 0; i < document->inventory.GetSize(); ++i)
            if (static_cast<InventoryEntry *>(document->inventory[i])->tile == weapon)
                weaponRow = i;
        check(weaponRow >= 0 && weaponRow < 7, "visible inventory weapon fixture");
        const int rowY = document->itemsBox.top + weaponRow * TILE_PIXEL_SIZE + 16;
        pointer(WM_MOUSEMOVE, document->itemsBox.right - 4, rowY);
        pointer(WM_LBUTTONDOWN, document->itemsBox.right - 4, rowY);
        pointer(WM_LBUTTONUP, document->itemsBox.right - 4, rowY);
        check(view->pDrag == weapon && document->mode == GAME_MODE_DRAGGING,
              "full widened inventory name cell must lift the selected item");
        const int weaponX = (document->weaponRect.left + document->weaponRect.right) / 2;
        const int weaponY = (document->weaponRect.top + document->weaponRect.bottom) / 2;
        pointer(WM_MOUSEMOVE, weaponX, weaponY);
        pointer(WM_LBUTTONDOWN, weaponX, weaponY);
        pointer(WM_LBUTTONUP, weaponX, weaponY);
#ifdef ODA_LANGUAGE_INDY
        check(document->animation &&
                  document->animation->slots[ANIMATION_SLOT_WEAPON_TILE] == weaponId,
              "Indy's original weapon drop handler must retain its own lower-panel target");
#else
        check(document->weapon && document->weapon->slots[ANIMATION_SLOT_WEAPON_TILE] == weaponId,
              "Yoda's original weapon drop handler must retain its own lower-panel target");
#endif
        check(g_mfxFocus == view->m_hWnd,
              "inventory mouse interactions must leave gameplay input focused");
        Zone arena(ZONE_MAX_SIZE, ZONE_MAX_SIZE);
        int floor = -1;
        for (int i = 0; i < document->resources.GetSize(); ++i) {
            auto *tile = static_cast<Tile *>(document->resources[i]);
            if ((tile->flags & (TILE_FLAG_FLOOR | TILE_FLAG_FLOOR_NO_NPC)) == TILE_FLAG_FLOOR) {
                floor = i;
                break;
            }
        }
        check(floor >= 0, "walkable original floor tile");
        for (int y = 0; y < arena.height; ++y)
            for (int x = 0; x < arena.width; ++x)
                arena.setCell(x, y, 0, floor);
        auto *originalZone = document->activeZone;
        struct RestoreZone {
            CDeskcppDoc &document;
            Zone *zone;
            ~RestoreZone() { document.activeZone = zone; }
        } restoreZone{*document, originalZone};
        document->activeZone = &arena;
        document->actorGuard = document->hideHero = 0;
        struct Direction {
            SDL_Keycode code;
            int x, y;
        };
        const std::array<Direction, 16> directions{{
            {SDLK_UP, 0, -1},
            {SDLK_RIGHT, 1, 0},
            {SDLK_DOWN, 0, 1},
            {SDLK_LEFT, -1, 0},
            {SDLK_HOME, -1, -1},
            {SDLK_PAGEUP, 1, -1},
            {SDLK_END, -1, 1},
            {SDLK_PAGEDOWN, 1, 1},
            {SDLK_KP_6, 1, 0},
            {SDLK_KP_2, 0, 1},
            {SDLK_KP_4, -1, 0},
            {SDLK_KP_8, 0, -1},
            {SDLK_KP_7, -1, -1},
            {SDLK_KP_9, 1, -1},
            {SDLK_KP_1, -1, 1},
            {SDLK_KP_3, 1, 1},
        }};
        const auto walk = [&](const std::string &name, int x, int y, auto press, auto release) {
            document->actorX = document->actorY = 10 * TILE_PIXEL_SIZE;
            document->mode = GAME_MODE_IDLE;
            document->updateViewport();
            view->steer = 0;
            view->m_bBusy = 0;
            const int startX = document->actorX, startY = document->actorY;
#ifdef ODA_LANGUAGE_INDY
            const auto noEvents = view->noEvt;
#endif
            press();
            drain_input();
            for (int tick = 1; tick <= 2; ++tick) {
                view->SendMessage(WM_TIMER, view->m_nTimer);
                const int actualX = document->actorX - startX, actualY = document->actorY - startY;
                check(actualX == x * TILE_PIXEL_SIZE * tick &&
                          actualY == y * TILE_PIXEL_SIZE * tick,
                      name + " tick " + std::to_string(tick) + " moved " + std::to_string(actualX) +
                          "," + std::to_string(actualY) + " instead of " +
                          std::to_string(x * TILE_PIXEL_SIZE * tick) + "," +
                          std::to_string(y * TILE_PIXEL_SIZE * tick));
            }
#ifdef ODA_LANGUAGE_INDY
            check(view->noEvt == noEvents, "consuming direction key must not overwrite noEvt");
#endif
            release();
            drain_input();
            check(document->mode == GAME_MODE_IDLE && !view->kbCtl,
                  name + " release must return keyboard movement to idle");
            const int releasedX = document->actorX, releasedY = document->actorY;
            view->SendMessage(WM_TIMER, view->m_nTimer);
            check(document->actorX == releasedX && document->actorY == releasedY,
                  "releasing " + name + " must stop walking; " +
                      "position=" + std::to_string(document->actorX) + "," +
                      std::to_string(document->actorY) + " expected=" + std::to_string(releasedX) +
                      "," + std::to_string(releasedY) + " mode=" + std::to_string(document->mode) +
                      " keyboard=" + std::to_string(view->kbCtl));
        };
        for (const auto &direction : directions)
            walk(
                "SDL key " + std::to_string(direction.code), direction.x, direction.y,
                [&] { queue_key(direction.code, true); },
                [&] { queue_key(direction.code, false); });
        struct PadDirection {
            std::array<PadButton, 2> buttons;
            int count, x, y;
        };
        const std::array<PadDirection, 8> padDirections{{
            {{pad_up}, 1, 0, -1},
            {{pad_right}, 1, 1, 0},
            {{pad_down}, 1, 0, 1},
            {{pad_left}, 1, -1, 0},
            {{pad_up, pad_left}, 2, -1, -1},
            {{pad_up, pad_right}, 2, 1, -1},
            {{pad_down, pad_left}, 2, -1, 1},
            {{pad_down, pad_right}, 2, 1, 1},
        }};
        for (const auto &direction : padDirections)
            walk(
                "D-pad " + std::to_string(direction.x) + "," + std::to_string(direction.y),
                direction.x, direction.y,
                [&] {
                    for (int i = 0; i < direction.count; ++i)
                        queue_pad(direction.buttons[i], true);
                },
                [&] {
                    for (int i = 0; i < direction.count; ++i)
                        queue_pad(direction.buttons[i], false);
                });
        walk(
            "left stick down-right", 1, 1,
            [&] {
                queue_stick(true, 30000);
                queue_stick(false, 30000);
            },
            [&] {
                queue_stick(true, 0);
                queue_stick(false, 0);
            });
#ifdef ODA_LANGUAGE_INDY
        constexpr int paused = GAME_MODE_SUSPENDED;
#else
        constexpr int paused = GAME_MODE_PAUSED;
#endif
        document->mode = GAME_MODE_IDLE;
        if (console) {
            check_console_menu();
            check_console_slots();
            document->mode = GAME_MODE_IDLE;
            check_controller_layer(weapon);
            check_mouse_capture();
#ifndef ODA_LANGUAGE_INDY
            check_load_during_speech();
#endif
            completed = true;
            PostQuitMessage(0);
            return;
        }
        queue_pad(pad_start, true);
        queue_pad(pad_start, false);
        drain_input();
        check(document->mode == paused, "Start must run the original Pause command");
        queue_pad(pad_start, true);
        queue_pad(pad_start, false);
        drain_input();
        check(document->mode == GAME_MODE_IDLE, "Start must resume through original Pause");
        document->mode = GAME_MODE_DRAGGING;
        queue_pad(pad_start, true);
        queue_pad(pad_start, false);
        drain_input();
        check(document->mode == GAME_MODE_DRAGGING,
              "Start must respect the original Pause command's disabled state");
        document->mode = GAME_MODE_IDLE;
        check_controller_layer(weapon);
        check_mouse_capture();
        completed = true;
        PostQuitMessage(0);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Driver, CWnd)
    ON_COMMAND(0x9ffe, OnCheck)
    ON_WM_TIMER()
END_MESSAGE_MAP()

int run(int argc, char **argv)
{
    try {
        check(argc == 3 || (argc == 4 && std::string(argv[3]) == "console"),
              "Usage: keyboard_sdl_tests ORIGINAL_FOLDER STATE_FOLDER [console]");
        console = argc == 4;
        oda::set_ui_mode(console ? oda::UiMode::console : oda::UiMode::desktop);
#ifdef ODA_LANGUAGE_INDY
        constexpr auto game = oda::Game::indydesk;
        constexpr const char *module = "DESKADV.EXE";
#else
        constexpr auto game = oda::Game::yodesk;
        constexpr const char *module = "YODESK.EXE";
#endif
        auto installation = oda::verify_installation(game, std::filesystem::u8path(argv[1]));
        const auto language = oda::installation_language(installation);
        MfxRuntimeScope files(installation.directory, std::filesystem::u8path(argv[2]), module,
                              language);
        MfxResourceScope resources(std::move(installation.resources),
                                   oda::resource_language(language));
        MfxInitializeFonts();
#ifdef ODA_LANGUAGE_INDY
        oda::bind_pad_controls('M', ID_OPTIONS_PAUSE, ID_WINDOW_HIDEME);
#else
        oda::bind_pad_controls('L', ID_OPTIONS_PAUSE, ID_WINDOW_HIDEME);
#endif
        CDeskcppApp app;
        controller_ui::state = {};
        struct Lifetime {
            CWinApp &app;
            ~Lifetime() { app.ExitInstance(); }
        } lifetime{app};
        check(app.InitInstance(), "original game initialization");
        app.m_pMainWnd->UpdateWindow();
        auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd);
        Driver driver;
        driver.view = static_cast<CDeskcppView *>(frame->GetActiveView());
        const auto &layout =
            oda::layout::for_mode(console ? oda::UiMode::console : oda::UiMode::desktop);
        const auto *document = driver.view->GetDocument();
        const auto same = [](const RECT &a, const RECT &b) {
            return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
        };
        RECT client{};
        ::GetClientRect(frame->m_hWnd, &client);
        check(client.right == layout.client_width && client.bottom == layout.client_height,
              "frame client must match the selected UI layout");
        check(MFX_MENUBAR_H == (console ? 0 : ODA_UI_MENU_HEIGHT),
              "only the desktop UI has a menu bar");
        check(same(document->playRect, layout.play) && same(document->itemsBox, layout.inventory) &&
                  same(document->scrollRc, layout.scrollbar),
              "document must use the selected UI layout");
#ifdef ODA_LANGUAGE_INDY
        check(same(document->weaponRect, layout.indy_weapon) &&
                  same(document->statusRc, layout.indy_status) &&
                  same(document->mapBoxRc, layout.indy_locator),
              "Indy lower panel must use the selected UI layout");
#else
        check(same(document->weaponRect, layout.yoda_weapon) &&
                  same(document->chargeBounds, layout.yoda_charge) &&
                  same(document->statusRc, layout.yoda_status) &&
                  same(document->mapBoxRc, layout.yoda_locator),
              "Yoda lower panel must use the selected UI layout");
#endif
        const RECT bounds{};
        check(driver.Create(nullptr, nullptr, WS_CHILD, bounds, driver.view, 0x9ffd),
              "keyboard test driver");
        check(driver.PostMessage(WM_COMMAND, 0x9ffe), "keyboard test command");
        controller_ui::install();
        const int result = app.Run();
        check(completed, "SDL keyboard checks did not complete");
        oda::set_ui_mode(oda::UiMode::desktop);
        std::cout << "All SDL keyboard and gamepad checks passed ("
                  << (console ? "console" : "desktop") << " UI)\n";
        return result;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv)
{
    const int result = oda::sdl::run_app(argc, argv, run);
    SDL_Quit();
    return result;
}
