#include "installations.h"
#include "headless_picker.h"

#include <iostream>
#include <stdexcept>
#include <vector>

#include <afxwin.h>
#include <mfxfonts.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include "DESKCPP.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "CONVERSE.H"
#include "RESOURCE.H"
#include "mfxwnd.h"

namespace
{
using namespace oda::yoda;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

void pointer(int type, int x, int y)
{
    MFXPLATEVENT event{};
    event.nType = type;
    event.x = x;
    event.y = y + MFX_MENUBAR_H;
    oda::test::queue_platform_event(event);
}

void button_pointer(CButton &button, int type)
{
    RECT bounds{};
    button.GetWindowRect(&bounds);
    pointer(type, (bounds.left + bounds.right) / 2, (bounds.top + bounds.bottom) / 2);
}

void key(int vk)
{
    for (int type : {MFXPLAT_EV_KEYDOWN, MFXPLAT_EV_KEYUP}) {
        MFXPLATEVENT event{};
        event.nType = type;
        event.nVk = vk;
        oda::test::queue_platform_event(event);
    }
}

std::vector<COLORREF> button_pixels(CButton &button)
{
    RECT bounds{};
    button.GetWindowRect(&bounds);
    std::vector<COLORREF> pixels;
    for (int y = bounds.top; y < bounds.bottom; ++y)
        for (int x = bounds.left; x < bounds.right; ++x)
            pixels.push_back(::GetPixel(MfxScreenDC(), x, y));
    return pixels;
}

class Driver;
Driver *driver = nullptr;

class Driver : public CWnd
{
  public:
    CDeskcppView *view = nullptr;
    int step = 0, heldPolls = 0, completed = 0;
    bool scrolling = false, keyboard = false, keyboardWhilePressed = false;
    std::vector<COLORREF> unpressed;

    void Probe()
    {
        auto *speech = view->m_pSpeechDlg;
        auto &close = view->m_button1;
        check(speech && close.IsWindowVisible() && !view->m_bConversationDone,
              "speech must stay visible until its close button is released");
        if (keyboard) {
            step = 5;
            key(VK_RETURN);
            return;
        }
        switch (step) {
        case 0:
            if (scrolling) {
                check(!close.IsWindowEnabled(), "long speech initially disables close");
                button_pointer(close, MFXPLAT_EV_LDOWN);
                button_pointer(close, MFXPLAT_EV_LUP);
            }
            ++step;
            break;
        case 1:
            if (scrolling) {
                check(!close.GetState() && !view->m_bConversationDone,
                      "disabled close must not press or dismiss speech");
                for (int line = 5; line < speech->m_nLineCount; ++line)
                    key(VK_DOWN);
            }
            ++step;
            break;
        case 2:
            check(close.IsWindowEnabled(), "close enables after the last line");
            unpressed = button_pixels(close);
            check(MfxWriteDibBMP(MfxScreenDC(),
                                 (MfxStateDirectory() / "speech-up.bmp").u8string().c_str()),
                  "cannot capture unpressed speech");
            button_pointer(close, MFXPLAT_EV_LDOWN);
            ++step;
            break;
        case 3:
            check((close.GetState() & BST_PUSHED) && g_mfxCapture == close.m_hWnd &&
                      button_pixels(close) != unpressed,
                  "held close must retain capture and display its original down bitmap");
            if (++heldPolls < 4) return;
            check(MfxWriteDibBMP(MfxScreenDC(),
                                 (MfxStateDirectory() / "speech-down.bmp").u8string().c_str()),
                  "cannot capture pressed speech");
            if (keyboardWhilePressed) {
                step = 6;
                key(VK_ESCAPE);
                return;
            }
            pointer(MFXPLAT_EV_MOUSEMOVE, 3, 3);
            pointer(MFXPLAT_EV_LUP, 3, 3);
            ++step;
            break;
        case 4:
            check(!close.GetState() && !g_mfxCapture,
                  "release outside close must cancel its click without dismissing speech");
            button_pointer(close, MFXPLAT_EV_LDOWN);
            ++step;
            break;
        case 5:
            check(close.GetState() & BST_PUSHED, "second close press must be visible");
            button_pointer(close, MFXPLAT_EV_LUP);
            ++step;
            break;
        default: throw std::runtime_error("speech did not close on button release");
        }
    }

    void OnSpeech()
    {
        view->KillTimer(view->m_nTimer);
        oda::test::platformIdleProbe = [] { driver->Probe(); };
        for (int scenario = 0; scenario < 4; ++scenario) {
            step = heldPolls = 0;
            scrolling = scenario == 1;
            keyboard = scenario == 2;
            keyboardWhilePressed = scenario == 3;
            view->m_state760 = 0;
            CString text("Speech line.");
            if (scrolling)
                for (int line = 1; line < 8; ++line)
                    text += "\nSpeech line.";
            check(view->showConversation(text, 160, 160, FALSE), "Yoda speech failed");
            check(step == (keyboard ? 5 : 6) && !g_mfxCapture && !view->m_button1.IsWindowVisible(),
                  "speech closed early or left button capture behind");
            ++completed;
        }
        oda::test::platformIdleProbe = nullptr;
        PostQuitMessage(0);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(Driver, CWnd)
    ON_COMMAND(0x9fff, OnSpeech)
END_MESSAGE_MAP()

} // namespace

int main(int argc, char **argv)
{
    try {
        check(argc == 3, "Usage: yoda_speech_input_tests ORIGINAL_FOLDER STATE_FOLDER");
        auto installation =
            oda::verify_installation(oda::Game::yodesk, std::filesystem::u8path(argv[1]));
        MfxRuntimeScope files(installation.directory, std::filesystem::u8path(argv[2]),
                              "YODESK.EXE");
        MfxResourceScope resources(std::move(installation.resources));
        MfxInitializeFonts();
        CDeskcppApp app;
        struct Lifetime {
            CWinApp &app;
            ~Lifetime() { app.ExitInstance(); }
        } lifetime{app};
        check(app.InitInstance(), "original Yoda startup");
        app.m_pMainWnd->UpdateWindow();
        auto *view =
            static_cast<CDeskcppView *>(static_cast<CFrameWnd *>(app.m_pMainWnd)->GetActiveView());
        view->GetDocument()->selectInitialZone();
        check(view->GetDocument()->activeZone, "speech requires the loaded startup zone");
        Driver instance;
        instance.view = view;
        driver = &instance;
        check(instance.Create(nullptr, nullptr, WS_CHILD, RECT{}, view, 0x9ffe),
              "speech driver window");
        oda::test::interactivePlatform = true;
        check(instance.PostMessage(WM_COMMAND, 0x9fff), "speech driver command");
        check(app.Run() == 0 && instance.completed == 4, "Yoda speech cases did not complete");
        std::cout << "Yoda speech press, release, cancellation, scrolling and keyboard passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
