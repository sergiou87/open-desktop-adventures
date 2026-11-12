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
#include "mfxwnd.h"

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void click(CWnd &control)
{
    RECT bounds{};
    control.GetWindowRect(&bounds);
    for (bool down : {true, false}) {
        SDL_Event event{};
#if ODA_SDL_VERSION == 3
        event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
#else
        event.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
#endif
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = ((bounds.left + bounds.right) / 2) * 2;
        event.button.y = ((bounds.top + bounds.bottom) / 2 + MFX_MENUBAR_H) * 2;
        check(SDL_PushEvent(&event) == 1, "cannot queue real SDL speech clicks");
    }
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
        PostQuitMessage(0);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Driver, CWnd)
    ON_COMMAND(0x9fff, OnSpeech)
END_MESSAGE_MAP()

int run(int argc, char **argv)
{
    try {
        check(argc == 3, "Usage: indy_speech_sdl_tests ORIGINAL_FOLDER STATE_FOLDER");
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
        check(completed == 6, "original speech did not complete all real SDL input cases");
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
