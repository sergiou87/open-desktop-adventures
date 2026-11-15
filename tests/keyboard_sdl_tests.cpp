#include "installations.h"
#include "sdl_host.h"

#include <array>
#include <iostream>
#include <stdexcept>

#include <afxwin.h>
#include <mfxfonts.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "TILE.H"
#include "ZENTITY.H"
#include "mfxwnd.h"
#include "DIFFDLG.H"
#include "SPEEDDLG.H"
#include "WORLDDLG.H"
#include "WORLD.H"
#include "SCROLL.H"
#include "game_layout.h"
#ifdef ODA_LANGUAGE_INDY
#include "GAME.H"
#else
#include "DESKCPP.H"
#include "ANIM.H"
#endif

namespace
{
#ifndef ODA_LANGUAGE_INDY
using namespace oda::yoda;
#endif

void check(bool value, const std::string &message)
{
    if (!value) throw std::runtime_error(message);
}

void drain_input()
{
    for (int i = 0; i < 2048; ++i) {
        MSG message{};
        if (MfxGetPostedMsg(&message))
            DispatchMessage(&message);
        else if (!MfxPumpPlatformEvent())
            return;
    }
    throw std::runtime_error("SDL input did not drain");
}

void queue_key(SDL_Keycode code, bool down)
{
    SDL_Event event{};
#if ODA_SDL_VERSION == 2
    event.type = down ? SDL_KEYDOWN : SDL_KEYUP;
    event.key.keysym.sym = code;
#else
    event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.key = code;
#endif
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
    void OnTimer(UINT)
    {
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

    template <class Dialog> void check_dialog(Dialog &options)
    {
        dialog = &options;
        dialogStep = 0;
        dialogTabs = 0;
        view->SetFocus();
        const auto focus = g_mfxFocus;
        check(SetTimer(1, 10, nullptr) == 1, "options keyboard driver timer");
        check(options.DoModal() == IDOK && dialogStep == 3,
              "original options dialog accepts keyboard navigation and Enter");
        KillTimer(1);
        check(g_mfxFocus == focus, "options dialog restores original game focus");
        dialog = nullptr;
        drain_input();
    }

    void OnCheck()
    {
        auto *document = view->GetDocument();
        check(document->resetWorld(0x1234, 0), "fixed-seed world generation");
        for (int tick = 0; document->mode != GAME_MODE_IDLE && tick < 64; ++tick)
            view->SendMessage(WM_TIMER, view->m_nTimer);
        check(document->mode == GAME_MODE_IDLE, "world entry must complete");
        view->KillTimer(view->m_nTimer);
        drain_input();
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
        const auto &scroll = oda::layout::scrollbar;
        pointer(WM_MOUSEMOVE, scroll.left + 8, scroll.bottom - 3);
        pointer(WM_LBUTTONDOWN, scroll.left + 8, scroll.bottom - 3);
        pointer(WM_LBUTTONUP, scroll.left + 8, scroll.bottom - 3);
        check(view->m_pScrollBar->m_position == 1,
              "moved inventory scrollbar arrow must scroll through real SDL hit testing");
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
        view->SetFocus();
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
        for (const auto &direction : directions) {
            document->actorX = document->actorY = 10 * TILE_PIXEL_SIZE;
            document->mode = GAME_MODE_IDLE;
            document->updateViewport();
            view->steer = 0;
            view->m_bBusy = 0;
            const int startX = document->actorX, startY = document->actorY;
#ifdef ODA_LANGUAGE_INDY
            const auto noEvents = view->noEvt;
#endif
            key(direction.code, true);
            for (int tick = 1; tick <= 2; ++tick) {
                view->SendMessage(WM_TIMER, view->m_nTimer);
                const int actualX = document->actorX - startX, actualY = document->actorY - startY;
                check(actualX == direction.x * TILE_PIXEL_SIZE * tick &&
                          actualY == direction.y * TILE_PIXEL_SIZE * tick,
                      "SDL key " + std::to_string(direction.code) + " tick " +
                          std::to_string(tick) + " moved " + std::to_string(actualX) + "," +
                          std::to_string(actualY) + " instead of " +
                          std::to_string(direction.x * TILE_PIXEL_SIZE * tick) + "," +
                          std::to_string(direction.y * TILE_PIXEL_SIZE * tick));
            }
#ifdef ODA_LANGUAGE_INDY
            check(view->noEvt == noEvents, "consuming direction key must not overwrite noEvt");
#endif
            key(direction.code, false);
            check(document->mode == GAME_MODE_IDLE && !view->kbCtl,
                  "SDL key-up must return keyboard movement to idle");
            const int releasedX = document->actorX, releasedY = document->actorY;
            view->SendMessage(WM_TIMER, view->m_nTimer);
            check(document->actorX == releasedX && document->actorY == releasedY,
                  "releasing SDL key " + std::to_string(direction.code) + " must stop walking; " +
                      "position=" + std::to_string(document->actorX) + "," +
                      std::to_string(document->actorY) + " expected=" +
                      std::to_string(releasedX) + "," + std::to_string(releasedY) +
                      " mode=" + std::to_string(document->mode) +
                      " keyboard=" + std::to_string(view->kbCtl));
        }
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
        check(argc == 3, "Usage: keyboard_sdl_tests ORIGINAL_FOLDER STATE_FOLDER");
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
        CDeskcppApp app;
        struct Lifetime {
            CWinApp &app;
            ~Lifetime() { app.ExitInstance(); }
        } lifetime{app};
        check(app.InitInstance(), "original game initialization");
        app.m_pMainWnd->UpdateWindow();
        auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd);
        Driver driver;
        driver.view = static_cast<CDeskcppView *>(frame->GetActiveView());
        const RECT bounds{};
        check(driver.Create(nullptr, nullptr, WS_CHILD, bounds, driver.view, 0x9ffd),
              "keyboard test driver");
        check(driver.PostMessage(WM_COMMAND, 0x9ffe), "keyboard test command");
        const int result = app.Run();
        check(completed, "SDL keyboard checks did not complete");
        std::cout << "All SDL cardinal, diagonal and keypad directions passed\n";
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
