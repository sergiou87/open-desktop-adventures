#include "picker_app.h"
#include "installations.h"
#include "headless_picker.h"

#include <array>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <afxwin.h>
#include <mfxfonts.h>
#include <mfxpad.h>
#include "mfxwnd.h"
#include "game_layout.h"
#include <mfxruntime.h>

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void move(int x, int y)
{
    MFXPLATEVENT event{};
    event.nType = MFXPLAT_EV_MOUSEMOVE;
    event.x = x;
    event.y = y + MFX_MENUBAR_H;
    oda::test::queue_platform_event(event);
}

void quit()
{
    MFXPLATEVENT event{};
    event.nType = MFXPLAT_EV_KEYDOWN;
    event.nVk = VK_ESCAPE;
    oda::test::queue_platform_event(event);
}

void check_title()
{
    CString title;
    check(AfxGetApp() && AfxGetApp()->m_pMainWnd, "picker main window");
    // The native window title comes from the application name, not the logical frame text.
    check(std::string(AfxGetApp()->m_pszAppName) == "Open Desktop Adventures",
          "picker native window must use the port project title");
    check(title.LoadString(0xE000) && title == "Open Desktop Adventures",
          "picker title resource must use the same project name");
}

void check_layout()
{
    check_title();
    MFXDIB screen{};
    check(MfxGetDCDib(MfxScreenDC(), &screen) && screen.nWidth == 525 && screen.nHeight == 314,
          "picker must match both games' shared client size");
    for (int inset = 0; inset < 3; ++inset)
        check(GetPixel(MfxScreenDC(), 20, inset) == GetSysColor(COLOR_BTNHIGHLIGHT) &&
                  GetPixel(MfxScreenDC(), inset, 100) == GetSysColor(COLOR_BTNHIGHLIGHT) &&
                  GetPixel(MfxScreenDC(), 20, 313 - inset) == GetSysColor(COLOR_BTNSHADOW) &&
                  GetPixel(MfxScreenDC(), 524 - inset, 100) == GetSysColor(COLOR_BTNSHADOW),
              "picker must render the same outer client bevel as both games");
}

struct Wave {
    std::string name;
};
std::vector<std::unique_ptr<Wave>> waves;
std::array<Wave *, MFXSND_CHANNELS> channels{};
bool midiPlaying = false;
int midiStarts = 0, musicStops = 0, waveMusicStarts = 0, effectStarts = 0;
int midiToken;

struct MusicProbe {
    DWORD started = GetTickCount(), switched = 0;
    int step = 0;
    bool frameReady = false;
    void poll()
    {
        check(GetTickCount() - started < 12000, "picker music script stalled");
        switch (step) {
        case 0:
            if (!frameReady) break;
            check_layout();
            move(180, 160);
            ++step;
            break;
        case 1:
            if (!waveMusicStarts) break;
            check(channels[15] && !midiPlaying, "Yoda fanfare must use its dedicated WAV channel");
            switched = GetTickCount();
            move(120, 160);
            ++step;
            break;
        case 2:
            if (GetTickCount() - switched < 150) break;
            check(channels[15] && musicStops == 0,
                  "brief hover over another game must not stop music before its hover delay");
            move(180, 160);
            switched = GetTickCount();
            ++step;
            break;
        case 3:
            if (GetTickCount() - switched < 600) break;
            check(channels[15] && musicStops == 0 && waveMusicStarts == 1,
                  "returning before the hover delay must keep its current fanfare playing");
            move(120, 160);
            ++step;
            break;
        case 4:
            if (!midiStarts) break;
            check(midiPlaying && !channels[15] && musicStops == 1,
                  "settled hover must replace the old fanfare once, without overlapping music");
            move(180, 160);
            switched = GetTickCount();
            ++step;
            break;
        case 5:
            if (GetTickCount() - switched < 600) break;
            check(!midiPlaying && channels[15] && musicStops == 2 && waveMusicStarts == 2,
                  "returning to Yoda after the hover delay must replace Indy's music immediately");
            move(120, 160);
            ++step;
            break;
        case 6:
            if (midiStarts < 2) break;
            check(midiPlaying && !channels[15] && musicStops == 3,
                  "returning to Indy must also replace recently played Yoda music");
            move(180, 160);
            switched = GetTickCount();
            ++step;
            break;
        case 7:
            if (GetTickCount() - switched < 150) break;
            check(midiPlaying && musicStops == 3 && waveMusicStarts == 2,
                  "briefly crossing Yoda must not interrupt Indy's music");
            move(120, 160);
            switched = GetTickCount();
            ++step;
            break;
        case 8:
            if (GetTickCount() - switched < 2800) break;
            check(midiPlaying && midiStarts == 2 && musicStops == 3,
                  "returning to currently playing Indy must not restart its fanfare");
            move(180, 160);
            switched = GetTickCount();
            ++step;
            break;
        case 9:
            if (GetTickCount() - switched < 600) break;
            check(!midiPlaying && channels[15] && waveMusicStarts == 3 && musicStops == 4,
                  "switching after Indy's estimated duration must still stop its MIDI playback");
            quit();
            ++step;
            break;
        }
        Sleep(5);
    }
};
MusicProbe *musicProbe = nullptr;

std::vector<COLORREF> selection_pixels()
{
    std::vector<COLORREF> pixels;
    const auto &items = oda::layout::inventory;
    for (const RECT &rect :
         {RECT{items.left, items.top, items.right, items.top + 64}, RECT{382, 250, 435, 287}})
        for (int y = rect.top; y < rect.bottom; ++y)
            for (int x = rect.left; x < rect.right; ++x)
                pixels.push_back(GetPixel(MfxScreenDC(), x, y));
    return pixels;
}

struct ArrowProbe {
    DWORD started = GetTickCount(), hovered = 0;
    bool clickRight;
    bool frameReady = false;
    int step = 0;
    std::vector<COLORREF> neutral;
    explicit ArrowProbe(bool right) : clickRight(right) {}
    void poll()
    {
        check(GetTickCount() - started < 8000, "picker arrow script stalled");
        switch (step) {
        case 0:
            if (!frameReady) break;
            check_layout();
            neutral = selection_pixels();
            hovered = GetTickCount();
            move(325, 267);
            ++step;
            break;
        case 1:
            if (GetTickCount() - hovered < 650) break;
            check(selection_pixels() == neutral && midiStarts == 0 && waveMusicStarts == 0,
                  "hovering the left locator arrow must not highlight Indy or start his music");
            hovered = GetTickCount();
            move(355, 267);
            ++step;
            break;
        case 2:
            if (GetTickCount() - hovered < 650) break;
            check(selection_pixels() == neutral && midiStarts == 0 && waveMusicStarts == 0,
                  "hovering the right locator arrow must not highlight Yoda or start its music");
            for (int type : {MFXPLAT_EV_LDOWN, MFXPLAT_EV_LUP}) {
                MFXPLATEVENT event{};
                event.nType = type;
                event.x = clickRight ? 355 : 325;
                event.y = 267 + MFX_MENUBAR_H;
                oda::test::queue_platform_event(event);
            }
            ++step;
            break;
        }
        Sleep(5);
    }
};
ArrowProbe *arrowProbe = nullptr;

void pad(int button)
{
    for (int type : {MFXPLAT_EV_PADDOWN, MFXPLAT_EV_PADUP}) {
        MFXPLATEVENT event{};
        event.nType = type;
        event.nVk = button;
        oda::test::queue_platform_event(event);
    }
}

void key(UINT vk)
{
    for (int type : {MFXPLAT_EV_KEYDOWN, MFXPLAT_EV_KEYUP}) {
        MFXPLATEVENT event{};
        event.nType = type;
        event.nVk = vk;
        oda::test::queue_platform_event(event);
    }
}

// Console UI: the picker shares the 640x360 menu-less layout, Start opens the pause menu built
// from its own menu, and the D-pad plus A choose a game.
struct ConsoleProbe {
    DWORD started = GetTickCount();
    bool frameReady = false;
    int step = 0;
    int style = MFXGLYPH_XBOX;
    bool spanish = false;
    bool checkedEscape = false;
    std::array<bool, 4> hintStyles{};
    void check_hints(const MFXDIB &frame)
    {
        MFXDIB underlying{};
        check(MfxGetDCDib(MfxScreenDC(), &underlying), "picker hint underlying framebuffer");
        const auto &layout = oda::layout::console_layout;
        const int left = layout.play.left - ODA_UI_PLAY_BEVEL;
        const int top = layout.play.bottom + ODA_UI_PLAY_BEVEL + 3;
        const int right = layout.scrollbar.right + ODA_UI_PANEL_BEVEL;
        const int width = right - left, height = 20;
        std::vector<BYTE> pixels(width * height);
        MFXDIB expected = frame;
        expected.pPal = underlying.pPal;
        expected.pBits = pixels.data();
        expected.nWidth = expected.nPitch = width;
        expected.nHeight = height;
        const MFXHINT hints[] = {{"+", spanish ? "Juego" : "Game", "Arrows"},
                                 {"A", spanish ? "Jugar" : "Play", "Enter"},
                                 {"Start", spanish ? "Men\xFA" : "Menu", "Esc"}};
        MfxDrawHintStrip(&expected, 0, 0, 0, width, height, hints, 3);
        bool changed = false;
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x) {
                const int offset = (top + y) * MfxDIBPitch(&frame) + left + x;
                check(frame.pBits[offset] == pixels[y * width + x],
                      "console picker must present device-aware navigation/play/menu glyph hints");
                changed |= frame.pBits[offset] !=
                           underlying.pBits[(top + y) * MfxDIBPitch(&underlying) + left + x];
            }
        check(changed, "picker hints must be composited without changing scene pixels");
        hintStyles[MfxInputGlyphStyle()] = true;
    }
    void check_selected(int selected)
    {
        MfxSetDirty();
        MfxPaintIfDirty();
        const auto &items = oda::layout::current().inventory;
        for (int row = 0; row < 2; ++row)
            check(GetPixel(MfxScreenDC(), items.left + ODA_UI_ICON_SIZE + 5,
                           items.top + row * ODA_UI_INVENTORY_ROW_HEIGHT) ==
                      GetSysColor(row == selected ? COLOR_BTNSHADOW : COLOR_BTNHIGHLIGHT),
                  "vertical picker navigation must highlight the correct game");
    }
    void poll()
    {
        check(GetTickCount() - started < 8000, "console picker script stalled");
        switch (step) {
        case 0: {
            if (!frameReady) break;
            check_title();
            MFXDIB screen{};
            const auto &layout = oda::layout::console_layout;
            check(MfxGetDCDib(MfxScreenDC(), &screen) && screen.nWidth == layout.client_width &&
                      screen.nHeight == layout.client_height && MFX_MENUBAR_H == 0,
                  "console picker must use the games' console layout without a menu bar");
            check(GetPixel(MfxScreenDC(), layout.client_width - 1, 100) ==
                          GetSysColor(COLOR_BTNSHADOW) &&
                      GetPixel(MfxScreenDC(), layout.play.left - ODA_UI_PLAY_BEVEL,
                               layout.play.top + 20) == GetSysColor(COLOR_BTNSHADOW),
                  "console picker must draw its frame around the console playfield");
            if (!hintStyles[style]) break;
            if (style < MFXGLYPH_PLAYSTATION) {
                MfxSetInputGlyphStyle(++style);
                break;
            }
            pad(MFXPAD_START);
            ++step;
            break;
        }
        case 1:
            if (!g_mfxModalDepth) break;
            check(MfxIsWnd(g_mfxFocus) && g_mfxFocus->nId,
                  "Start and Escape open the picker's pause menu");
            if (checkedEscape)
                key(VK_ESCAPE);
            else
                pad(MFXPAD_B);
            ++step;
            break;
        case 2:
            if (g_mfxModalDepth) break;
            if (!checkedEscape) {
                checkedEscape = true;
                key(VK_ESCAPE);
                step = 1;
                break;
            }
            pad(MFXPAD_UP);
            ++step;
            break;
        case 3:
            check_selected(0);
            key(VK_DOWN);
            ++step;
            break;
        case 4:
            check_selected(1);
            key(VK_UP);
            ++step;
            break;
        case 5:
            check_selected(0);
            pad(MFXPAD_DOWN);
            ++step;
            break;
        case 6:
            check_selected(1);
            pad(MFXPAD_RIGHT);
            pad(MFXPAD_A);
            ++step;
            break;
        }
        Sleep(5);
    }
};
ConsoleProbe *consoleProbe = nullptr;
} // namespace

extern "C" {
int MfxSndPlatOpen() { return 1; }
void MfxSndPlatClose() { channels.fill(nullptr); }
void *MfxSndPlatLoadWave(const char *path)
{
    auto wave = std::make_unique<Wave>();
    wave->name = std::filesystem::u8path(path).filename().u8string();
    auto *result = wave.get();
    waves.push_back(std::move(wave));
    return result;
}
void MfxSndPlatFreeWave(void *) {}
int MfxSndPlatPlay(void *wave, int channel)
{
    // Effects finish before the next scripted event. Keep the fanfare active so any
    // premature explicit stop is observable independently of real audio hardware.
    if (channel < 0) channel = 0;
    if (channel == 15) {
        channels[channel] = static_cast<Wave *>(wave);
        ++waveMusicStarts;
    } else {
        ++effectStarts;
    }
    return channel;
}
void MfxSndPlatHalt(int channel)
{
    if (channel < 0) {
        channels.fill(nullptr);
    } else {
        if (channel == 15 && channels[channel]) ++musicStops;
        channels[channel] = nullptr;
    }
}
void *MfxSndPlatMusicLoad(const char *) { return &midiToken; }
void MfxSndPlatMusicFree(void *) {}
int MfxSndPlatMusicPlay(void *)
{
    midiPlaying = true;
    ++midiStarts;
    return 0;
}
void MfxSndPlatMusicHalt()
{
    if (midiPlaying) ++musicStops;
    midiPlaying = false;
}
}

int main(int argc, char **argv)
{
    try {
        check(argc == 4 || argc == 5, "Usage: picker_ui_tests INDY_FOLDER YODA_FOLDER STATE_FOLDER "
                                      "[arrows-left|arrows-right|console]");
        auto indy = oda::verify_installation(oda::Game::indydesk, std::filesystem::u8path(argv[1]));
        auto yoda = oda::verify_installation(oda::Game::yodesk, std::filesystem::u8path(argv[2]));
        oda::picker::PickerSetup setup{indy.directory, yoda.directory, &yoda.resources,
                                       std::filesystem::u8path(argv[3])};
        setup.indy_language = oda::installation_language(indy);
        setup.yoda_language = oda::installation_language(yoda);
        MfxInitializeFonts();
        oda::test::interactivePlatform = true;
        if (argc == 5 &&
            (std::string(argv[4]) == "folders" || std::string(argv[4]) == "folders-console")) {
            oda::set_ui_mode(std::string(argv[4]) == "folders-console" ? oda::UiMode::console
                                                                       : oda::UiMode::desktop);
            static int calls = 0, sent = 0;
            static bool ready = false;
            MfxSetGameFoldersHandler([&] {
                check(MfxMenuTopText(1) == "Options" && MfxMenuTopText(2) == "Help" &&
                          MfxMenuItemCount(1) == 2 &&
                          MfxMenuItemCommand(1, 0) == MFX_ID_GAME_FOLDERS &&
                          MfxMenuItemCommand(1, 1) == MFX_ID_DISPLAY_OPTIONS,
                      "launcher Game folders and Display options belong in Options before Help");
                return ++calls == 2;
            });
            // Cancel leaves the live picker intact; Save exits with a refresh request.
            oda::test::platformPresentProbe = [](const MFXDIB *) { ready = true; };
            oda::test::platformIdleProbe = [] {
                Sleep(2);
                if (ready && sent <= calls && sent < 2) {
                    ++sent;
                    ::PostMessageA(MfxRootWnd(), WM_COMMAND, MFX_ID_GAME_FOLDERS, 0);
                }
            };
            const auto choice = oda::picker::run_game_picker(setup);
            MfxSetGameFoldersHandler({});
            check(choice == oda::picker::Choice::folders_changed && calls == 2,
                  "saved folder edits request picker reload; cancellation does not exit it");
            oda::picker::release_handed_off_window();
            oda::set_ui_mode(oda::UiMode::desktop);
        } else if (argc == 5 && std::string(argv[4]) == "console") {
            oda::set_ui_mode(oda::UiMode::console);
            MfxSetInputGlyphStyle(MFXGLYPH_XBOX);
            ConsoleProbe probe;
            probe.spanish = setup.indy_language == oda::Language::spanish &&
                            setup.yoda_language == oda::Language::spanish;
            consoleProbe = &probe;
            oda::test::platformIdleProbe = [] { consoleProbe->poll(); };
            oda::test::platformPresentProbe = [](const MFXDIB *frame) {
                consoleProbe->frameReady = true;
                if (!g_mfxModalDepth && consoleProbe->step == 0) consoleProbe->check_hints(*frame);
                if (g_mfxModalDepth) {
                    MFXDIB screen{};
                    check(MfxGetDCDib(MfxScreenDC(), &screen), "picker modal framebuffer");
                    for (int y = 0; y < screen.nHeight; ++y)
                        for (int x = 0; x < screen.nWidth; ++x)
                            check(frame->pBits[y * MfxDIBPitch(frame) + x] ==
                                      screen.pBits[y * MfxDIBPitch(&screen) + x],
                                  "picker hint overlay must not cover the pause menu");
                }
            };
            const auto choice = oda::picker::run_game_picker(setup);
            oda::set_ui_mode(oda::UiMode::desktop);
            check(choice == oda::picker::Choice::yoda && probe.step == 7,
                  "keyboard/controller vertical navigation and A must choose the selected game");
            check(std::all_of(probe.hintStyles.begin(), probe.hintStyles.end(),
                              [](bool shown) { return shown; }),
                  "picker hints cover keyboard, Xbox, Nintendo and PlayStation input");
            oda::picker::release_handed_off_window();
        } else if (argc == 5) {
            const std::string mode = argv[4];
            check(mode == "arrows-left" || mode == "arrows-right", "unknown picker UI mode");
            ArrowProbe probe(mode == "arrows-right");
            arrowProbe = &probe;
            oda::test::platformIdleProbe = [] { arrowProbe->poll(); };
            oda::test::platformPresentProbe = [](const MFXDIB *) { arrowProbe->frameReady = true; };
            const auto choice = oda::picker::run_game_picker(setup);
            const auto expected =
                probe.clickRight ? oda::picker::Choice::yoda : oda::picker::Choice::indy;
            check(choice == expected && probe.step == 3,
                  "locator click must still choose the correct game after passive arrow hovering");
            oda::picker::release_handed_off_window();
        } else {
            MusicProbe probe;
            musicProbe = &probe;
            oda::test::platformIdleProbe = [] { musicProbe->poll(); };
            oda::test::platformPresentProbe = [](const MFXDIB *) { musicProbe->frameReady = true; };
            check(oda::picker::run_game_picker(setup) == oda::picker::Choice::quit &&
                      probe.step == 10,
                  "picker music scenarios must finish without launching a game");
        }
        oda::test::platformIdleProbe = nullptr;
        oda::test::platformPresentProbe = nullptr;
        std::cout << "Picker UI scenario passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
