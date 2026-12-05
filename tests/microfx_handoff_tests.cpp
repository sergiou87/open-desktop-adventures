// Two microfx applications in one process (the game picker, then a game): the first hands its
// window off, the second must take over that same window, resized, with fresh USER state.
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <afxwin.h>
#include <microfx.h>
#include "mfxwnd.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace
{

struct Probe {
    int width;
    int height;
    unsigned handoff_fade_ms; // 0 = do not hand the window off
    int ticks = 0;
    SDL_WindowID window = 0;
    int window_width = 0;
    int window_height = 0;
    bool fading_at_start = false;
    DWORD seed_at_start = 0;
    DWORD run_started = 0;
    DWORD first_tick_after = 0;
    bool startup_frame_presented = false;
    bool inject_focus = false;
    bool lose_focus_before_handoff = false;
    bool hand_off_on_exit = false;
    bool view_active = false;
    bool custom_cursor_applied = false;
    bool active_at_first_tick = false;
    bool cursor_chosen = false;
};

Probe *g_probe = nullptr;

void check(bool value, const std::string &message)
{
    if (!value) throw std::runtime_error(message);
}

class Doc : public CDocument
{
    DECLARE_DYNCREATE(Doc)
};
IMPLEMENT_DYNCREATE(Doc, CDocument)

class Frame : public CFrameWnd
{
    DECLARE_DYNCREATE(Frame)

  protected:
    BOOL PreCreateWindow(CREATESTRUCT &cs)
    {
        BOOL result = CFrameWnd::PreCreateWindow(cs);
        cs.cx = g_probe->width;
        cs.cy = g_probe->height;
        return result;
    }
    DECLARE_MESSAGE_MAP()
};
IMPLEMENT_DYNCREATE(Frame, CFrameWnd)
BEGIN_MESSAGE_MAP(Frame, CFrameWnd)
    ON_WM_CREATE()
    ON_WM_ACTIVATE()
END_MESSAGE_MAP()

class View : public CView
{
    DECLARE_DYNCREATE(View)

  public:
    void OnDraw(CDC *dc)
    {
        RECT client{};
        GetClientRect(&client);
        CBrush red(RGB(255, 0, 0));
        dc->FillRect(&client, &red);
    }
    void OnInitialUpdate()
    {
        g_probe->seed_at_start = MfxGetRandomState();
        rand();
        rand();
        SetTimer(1, 10, nullptr);
    }
    void OnActivateView(BOOL active, CView *, CView *) override
    {
        g_probe->view_active = active != FALSE;
    }

  protected:
    afx_msg BOOL OnSetCursor(CWnd *, UINT, UINT)
    {
        // Both games gate all custom cursor choices on OnActivateView.
        if (g_probe->view_active) {
            g_probe->cursor_chosen = true;
            ::SetCursor(nullptr);
        }
        return TRUE;
    }
    afx_msg void OnTimer(UINT)
    {
        if (++g_probe->ticks == 1) {
            g_probe->active_at_first_tick = g_probe->view_active;
            g_probe->first_tick_after = GetTickCount() - g_probe->run_started;
            g_probe->fading_at_start = !MfxPresentFadeDone();
            int count = 0;
            SDL_Window **windows = SDL_GetWindows(&count);
            if (windows && count == 1) {
                g_probe->window = SDL_GetWindowID(windows[0]);
                SDL_GetWindowSize(windows[0], &g_probe->window_width, &g_probe->window_height);
                auto *surface = SDL_GetWindowSurface(windows[0]);
                Uint8 r{}, g{}, b{}, a{};
                g_probe->startup_frame_presented =
                    surface &&
                    SDL_ReadSurfacePixel(surface, surface->w / 2, surface->h / 2, &r, &g, &b, &a) &&
                    r == 255 && g == 0 && b == 0;
            }
            SDL_free(windows);
            if (g_probe->inject_focus) {
                SDL_Event focus{};
                focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
                focus.window.windowID = g_probe->window;
                check(SDL_PushEvent(&focus), "initial native focus event");
            }
            SDL_Event motion{};
            motion.type = SDL_EVENT_MOUSE_MOTION;
            motion.motion.windowID = g_probe->window;
            motion.motion.x = 40;
            motion.motion.y = 80;
            check(SDL_PushEvent(&motion), "cursor motion after application startup");
        }
        if (g_probe->ticks == 2) {
            g_probe->custom_cursor_applied =
                g_probe->cursor_chosen && g_mfxCursorEverSet && !g_mfxCursor;
            if (g_probe->lose_focus_before_handoff) {
                SDL_Event focus{};
                focus.type = SDL_EVENT_WINDOW_FOCUS_LOST;
                focus.window.windowID = g_probe->window;
                check(SDL_PushEvent(&focus), "native focus loss before handoff");
            }
        }
        // Stand in for the game's first iris frame erasing the splash.
        RECT client{};
        GetClientRect(&client);
        CBrush black(RGB(0, 0, 0));
        GetDC()->FillRect(&client, &black);
        if (g_probe->ticks == 3) {
            if (g_probe->handoff_fade_ms) MfxHandOffWindow(g_probe->handoff_fade_ms);
            ::PostQuitMessage(0);
        }
    }
    DECLARE_MESSAGE_MAP()
};
IMPLEMENT_DYNCREATE(View, CView)
BEGIN_MESSAGE_MAP(View, CView)
    ON_WM_TIMER()
    ON_WM_SETCURSOR()
END_MESSAGE_MAP()

class App : public CWinApp
{
  public:
    App() : CWinApp("Handoff") {}
    BOOL InitInstance()
    {
        AddDocTemplate(new CSingleDocTemplate(2, RUNTIME_CLASS(Doc), RUNTIME_CLASS(Frame),
                                              RUNTIME_CLASS(View)));
        OnFileNew();
        return TRUE;
    }
};

void run(Probe &probe)
{
    g_probe = &probe;
    App app;
    check(app.InitInstance() != FALSE, "application initialization");
    // Indy paints and loads its data before Run, leaving an overdue heartbeat.
    app.m_pMainWnd->UpdateWindow();
    auto *view = static_cast<CFrameWnd *>(app.m_pMainWnd)->GetActiveView();
    RECT overlay{probe.width / 3, probe.height / 3, probe.width * 2 / 3, probe.height * 2 / 3};
    CBrush loading(RGB(255, 255, 255));
    view->GetDC()->FillRect(&overlay, &loading);
    SDL_Delay(50);
    check(view->PostMessage(WM_TIMER, 1), "queued bootstrap timer");
    if (probe.hand_off_on_exit) MfxHandOffWindowOnExit(0);
    probe.run_started = GetTickCount();
    check(app.Run() == 0, "application run");
    app.ExitInstance();
    check(!MfxRootWnd(), "the session must not leave a root window behind");
}

int window_count()
{
    int count = 0;
    SDL_free(SDL_GetWindows(&count));
    return count;
}

int run_tests(int, char **)
{
    try {
        check(SDL_Init(SDL_INIT_VIDEO), std::string("SDL initialization: ") + SDL_GetError());
        Probe launcher{200, 100, 1000};
        launcher.inject_focus = true;
        run(launcher);
        check(launcher.ticks >= 3 && launcher.window, "the first application ran");
        check(
            launcher.startup_frame_presented,
            "direct launch must clear loading UI and present the complete image before its timer");
        check(launcher.first_tick_after >= 10,
              "a bootstrap-overdue timer must start a fresh interval after the first frame");
        check(window_count() == 1, "a handed-off window must survive its application");

        Probe game{160, 120, 0};
        game.hand_off_on_exit = true;
        game.lose_focus_before_handoff = true;
        run(game);
        check(game.ticks >= 3, "the next application needs fresh quit/timer state");
        check(game.window == launcher.window, "the next application must reuse the window");
        check(game.window_width == 160 * 2 && game.window_height == (120 + 19) * 2,
              "the reused window must take the next application's size");
        check(!game.fading_at_start && game.first_tick_after >= launcher.handoff_fade_ms + 10,
              "the next application's timers must wait for fade-in and their original interval");
        check(game.startup_frame_presented,
              "handoff must present the complete, fully bright startup image before its timer");
        check(game.seed_at_start == 1, "the next application must see a fresh CRT seed");
        check(game.active_at_first_tick && game.custom_cursor_applied,
              "a focused retained window must activate the new view and apply its custom cursor");
        check(window_count() == 1,
              "MfxHandOffWindowOnExit must retain the window on normal exit");

        Probe unfocused{160, 120, 0};
        run(unfocused);
        check(unfocused.window == launcher.window,
              "the returning application must reuse the exit-handed-off window");
        check(!unfocused.view_active && !unfocused.custom_cursor_applied,
              "handoff must not activate a new view after native focus was lost");
        check(window_count() == 0, "a normal exit closes the window");
        SDL_Quit();
        std::cout << "microfx window handoff passed\n";
        return 0;
    } catch (const std::exception &error) {
        MfxReleaseHandedOffWindow();
        SDL_Quit();
        std::cerr << error.what() << '\n';
        return 1;
    }
}

} // namespace

int main(int argc, char **argv) { return SDL_RunApp(argc, argv, run_tests, nullptr); }
