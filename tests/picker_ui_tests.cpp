#include "picker_app.h"
#include "installations.h"
#include "headless_picker.h"

#include <array>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <afxwin.h>
#include <mfxfonts.h>
#include "mfxwnd.h"
#include "game_layout.h"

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

void check_layout()
{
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
        check(GetTickCount() - started < 8000, "picker music script stalled");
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
                  "returning to a game on cooldown must keep its current fanfare playing");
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
            check(midiPlaying && musicStops == 1 && waveMusicStarts == 1,
                  "hovering a game on cooldown must not silence another game's fanfare");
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
        check(
            argc == 4 || argc == 5,
            "Usage: picker_ui_tests INDY_FOLDER YODA_FOLDER STATE_FOLDER [arrows-left|arrows-right]");
        auto indy = oda::verify_installation(oda::Game::indydesk, std::filesystem::u8path(argv[1]));
        auto yoda = oda::verify_installation(oda::Game::yodesk, std::filesystem::u8path(argv[2]));
        oda::picker::PickerSetup setup{indy.directory, yoda.directory, &yoda.resources,
                                       std::filesystem::u8path(argv[3])};
        setup.indy_language = oda::installation_language(indy);
        setup.yoda_language = oda::installation_language(yoda);
        MfxInitializeFonts();
        oda::test::interactivePlatform = true;
        if (argc == 5) {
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
                      probe.step == 6,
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
