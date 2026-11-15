#include "installations.h"
#include "sdl_host.h"

#include <atomic>
#include <iostream>
#include <stdexcept>
#include <thread>

#include <afxwin.h>
#include <mfxfonts.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "SPEECH.H"
#include "game_layout.h"
#include "ZENTITY.H"
#include "mfxwnd.h"

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void pointer(UINT message, int x, int y)
{
    SDL_Event event{};
    if (message == WM_MOUSEMOVE) {
#if ODA_SDL_VERSION == 3
        event.type = SDL_EVENT_MOUSE_MOTION;
#else
        event.type = SDL_MOUSEMOTION;
#endif
        event.motion.x = x * 2;
        event.motion.y = (y + MFX_MENUBAR_H) * 2;
    } else {
#if ODA_SDL_VERSION == 3
        event.type =
            message == WM_LBUTTONDOWN ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
#else
        event.type = message == WM_LBUTTONDOWN ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
#endif
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = x * 2;
        event.button.y = (y + MFX_MENUBAR_H) * 2;
    }
    check(SDL_PushEvent(&event) == 1, "cannot queue real SDL speech pointer input");
}

void click(CWnd &control)
{
    RECT bounds{};
    control.GetWindowRect(&bounds);
    for (UINT message : {WM_LBUTTONDOWN, WM_LBUTTONUP})
        pointer(message, (bounds.left + bounds.right) / 2, (bounds.top + bounds.bottom) / 2);
}

struct EscapeDeadline {
    std::atomic<bool> done{false};
    std::thread worker;
    EscapeDeadline()
        : worker([this] {
              for (int step = 0; step < 300 && !done.load(); ++step)
                  SDL_Delay(10);
              if (done.load()) return;
              SDL_Event event{};
#if ODA_SDL_VERSION == 3
              event.type = SDL_EVENT_KEY_DOWN;
              event.key.key = SDLK_ESCAPE;
#else
              event.type = SDL_KEYDOWN;
              event.key.keysym.sym = SDLK_ESCAPE;
#endif
              if (SDL_PushEvent(&event) != 1)
                  std::cerr << "Cannot queue speech timeout escape: " << SDL_GetError() << '\n';
          })
    {
    }
    ~EscapeDeadline()
    {
        done = true;
        worker.join();
    }
};

class Speech : public CSpeechDlg
{
  public:
    int upClicks = 0, downClicks = 0;
    explicit Speech(CDeskcppView *view) : CSpeechDlg(view) {}
    BOOL OnInitDialog() override
    {
        const auto result = CSpeechDlg::OnInitDialog();
        // The bubble keeps its original playfield-relative placement in every UI layout.
        RECT window{}, client{};
        GetWindowRect(&window);
        GetClientRect(&client);
        const auto &play = static_cast<CDeskcppView *>(GetParent())->GetDocument()->playRect;
        const int lift = m_nLines == 1 ? -8 : m_nLines <= 3 ? 0 : 8;
        const int border = ::GetSystemMetrics(SM_CXBORDER);
        check(window.left - play.left ==
                      m_nAnchorX - client.right / 2 + 16 + border - ODA_UI_PLAY_LEFT &&
                  window.top - play.top == m_nAnchorY - m_nHeight + lift + border - ODA_UI_PLAY_TOP,
              "speech bubble must keep its original position relative to the playfield");
        if (m_nLines > 5) {
            click(m_btnDown);
            click(m_btnUp);
        }
        for (int i = 0; i < m_nLines - 5; ++i)
            click(m_btnDown);
        click(m_btnOK);
        return result;
    }
    void OnUpClick()
    {
        CSpeechDlg::OnUp();
        ++upClicks;
        check(m_nTopLine == 0, "real SDL Up click must return speech to its first line");
    }
    void OnDownClick()
    {
        CSpeechDlg::OnDown();
        ++downClicks;
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Speech, CSpeechDlg)
    ON_BN_CLICKED(0x73, OnUpClick)
    ON_BN_CLICKED(0x72, OnDownClick)
END_MESSAGE_MAP()

int completed = 0;
class Driver : public CWnd
{
  public:
    CDeskcppView *view = nullptr;
    DWORD townStarted = 0, speechSeen = 0, closedAt = 0;
    int conversations = 0;
    POINT npc{}, closePoint{};
    bool townCompleted = false;
    void OnSpeech()
    {
        auto *document = view->GetDocument();
        const auto mode = document->mode;
        document->mode = GAME_MODE_DIALOG;
        for (bool captured : {false, true}) {
            for (int lines : {1, 5, 8}) {
                Speech speech(view);
                speech.m_nAnchorX = speech.m_nAnchorY = 140;
                for (int line = 0; line < lines; ++line) {
                    if (line) speech.m_strText += "\n";
                    speech.m_strText += "Speech line.";
                }
                EscapeDeadline deadline;
                if (captured) ::SetCapture(view->m_hWnd);
                check(speech.DoModal() == IDOK,
                      "original modal speech did not respond to real SDL button input");
                check(!g_mfxCapture &&
                          (lines <= 5 || (speech.upClicks == 1 && speech.downClicks == lines - 4 &&
                                          speech.m_nTopLine == lines - 5)),
                      "speech arrows and close must complete without retaining mouse capture");
                ++completed;
            }
        }
        document->mode = mode;
        check(document->resetWorld(0x1234, 0), "speech world startup");
        for (int tick = 0; tick < 11; ++tick)
            view->OnTimer(view->m_nTimer);
        // Approach the seeded town's tutorial NPC from the empty tile below it.
        check(document->mode == GAME_MODE_IDLE && document->activeZone->cell(9, 10, 1) == -1 &&
                  document->activeZone->cell(9, 9, 1) == 447,
              "original town tutorial NPC and adjacent standing tile");
        document->actorX = 9 * TILE_PIXEL_SIZE;
        document->actorY = 10 * TILE_PIXEL_SIZE;
        document->redrawZone();
        document->updateViewport();
        document->redrawActor();
        view->present(nullptr);
        npc = {9 * TILE_PIXEL_SIZE - document->viewport.left + document->playRect.left + 16,
               9 * TILE_PIXEL_SIZE - document->viewport.top + document->playRect.top + 16};
        townStarted = GetTickCount();
        check(SetTimer(2, 20, nullptr) == 2, "town conversation driver timer");
        pointer(WM_MOUSEMOVE, npc.x, npc.y);
        pointer(WM_LBUTTONDOWN, npc.x, npc.y);
    }
    void OnTimer(UINT)
    {
        const auto now = GetTickCount();
        check(now - townStarted < 5000, "town conversation did not return to idle");
        CSpeechDlg *speech = nullptr;
        for (HWND window = g_mfxFocus; MfxIsWnd(window); window = window->hParent) {
            speech = dynamic_cast<CSpeechDlg *>(window->pWnd);
            if (speech) break;
        }
        if (speech) {
            check(!closedAt, "closing town speech must not immediately start another conversation");
            if (!speechSeen) {
                speechSeen = now;
                ++conversations;
                pointer(WM_LBUTTONUP, npc.x, npc.y);
            }
            if (now - speechSeen < 300) return;
            for (int line = speech->m_nTopLine; line < speech->m_nLines - 5; ++line)
                click(speech->m_btnDown);
            RECT bounds{};
            speech->m_btnOK.GetWindowRect(&bounds);
            closePoint = {(bounds.left + bounds.right) / 2, (bounds.top + bounds.bottom) / 2};
            click(speech->m_btnOK);
            closedAt = now;
            return;
        }
        if (!closedAt || now - closedAt < 500) return;
        check(conversations == 1 && !view->steer && view->GetDocument()->mode == GAME_MODE_IDLE &&
                  view->m_mouse.x == closePoint.x && view->m_mouse.y == closePoint.y,
              "closing speech must update exposed-view input and leave original gameplay idle");
        townCompleted = true;
        KillTimer(2);
        PostQuitMessage(0);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Driver, CWnd)
    ON_COMMAND(0x9fff, OnSpeech)
    ON_WM_TIMER()
END_MESSAGE_MAP()

int run(int argc, char **argv)
{
    try {
        check(argc == 3 || (argc == 4 && std::string(argv[3]) == "console"),
              "Usage: indy_speech_sdl_tests ORIGINAL_FOLDER STATE_FOLDER [console]");
        oda::set_ui_mode(argc == 4 ? oda::UiMode::console : oda::UiMode::desktop);
        auto installation =
            oda::verify_installation(oda::Game::indydesk, std::filesystem::u8path(argv[1]));
        MfxRuntimeScope files(installation.directory, std::filesystem::u8path(argv[2]),
                              "DESKADV.EXE");
        MfxResourceScope resources(std::move(installation.resources));
        MfxInitializeFonts();
        CDeskcppApp app;
        struct Lifetime {
            CWinApp &app;
            ~Lifetime() { app.ExitInstance(); }
        } lifetime{app};
        check(app.InitInstance(), "original Indy startup");
        app.m_pMainWnd->UpdateWindow();
        auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd);
        auto *view = static_cast<CDeskcppView *>(frame->GetActiveView());
        Driver driver;
        driver.view = view;
        const RECT bounds{};
        check(driver.Create(nullptr, nullptr, WS_CHILD, bounds, view, 0x9ffe),
              "speech driver window");
        check(driver.PostMessage(WM_COMMAND, 0x9fff), "speech driver command");
        const auto result = app.Run();
        check(completed == 6 && driver.townCompleted,
              "original speech did not complete real SDL input and town conversation cases");
        std::cout << "Original modal speech accepts SDL clicks with and without game capture\n";
        return result;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
} // namespace

int main(int argc, char **argv)
{
    const auto result = oda::sdl::run_app(argc, argv, run);
    SDL_Quit();
    return result;
}
