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
END_MESSAGE_MAP()

class View : public CView
{
    DECLARE_DYNCREATE(View)

  public:
    void OnDraw(CDC *) {}
    void OnInitialUpdate()
    {
        g_probe->seed_at_start = MfxGetRandomState();
        rand();
        rand();
        SetTimer(1, 10, nullptr);
    }

  protected:
    afx_msg void OnTimer(UINT)
    {
        if (++g_probe->ticks == 1) {
            g_probe->fading_at_start = !MfxPresentFadeDone();
            int count = 0;
            SDL_Window **windows = SDL_GetWindows(&count);
            if (windows && count == 1) {
                g_probe->window = SDL_GetWindowID(windows[0]);
                SDL_GetWindowSize(windows[0], &g_probe->window_width, &g_probe->window_height);
            }
            SDL_free(windows);
        }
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
        run(launcher);
        check(launcher.ticks >= 3 && launcher.window, "the first application ran");
        check(window_count() == 1, "a handed-off window must survive its application");

        Probe game{160, 120, 0};
        run(game);
        check(game.ticks >= 3, "the next application needs fresh quit/timer state");
        check(game.window == launcher.window, "the next application must reuse the window");
        check(game.window_width == 160 * 2 && game.window_height == (120 + 19) * 2,
              "the reused window must take the next application's size");
        check(game.fading_at_start, "the next application must fade in");
        check(game.seed_at_start == 1, "the next application must see a fresh CRT seed");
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
