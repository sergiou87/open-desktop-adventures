#include "setup_app.h"
#include "game_layout.h"
#include "mfxwnd.h"
#include <afxwin.h>
#include <mfxpad.h>
#include <mfxplat.h>
#include <mfxruntime.h>
#include <mfxresources.h>
#include <microfx.h>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <stdexcept>

namespace oda
{
namespace
{
enum : UINT { run_setup = 0x7200, choose_indy, clear_indy, choose_yoda, clear_yoda, start_game };

ExecutableResources setup_resources()
{
    Resource title{{6}, {0xE000 / 16 + 1}, 0x0409, {}};
    auto word = [&](char16_t value) {
        title.data.push_back(value & 255);
        title.data.push_back(value >> 8);
    };
    const std::u16string text = u"Open Desktop Adventures";
    word(char16_t(text.size()));
    for (const auto character : text)
        word(character);
    for (int i = 1; i < 16; ++i)
        word(0);
    Resource menu{{4}, {2}, 0x0409, {0, 0, 0, 0}};
    auto menuWord = [&](char16_t value) {
        menu.data.push_back(value & 255);
        menu.data.push_back(value >> 8);
    };
    auto menuText = [&](const std::u16string &value) {
        for (const auto character : value)
            menuWord(character);
        menuWord(0);
    };
    menuWord(0x90); // Last top-level popup.
    menuText(u"&File");
    menuWord(0x80);
    menuWord(IDCANCEL);
    menuText(u"E&xit");
    return ExecutableResources::from_entries(ExecutableResources::Format::pe,
                                             {std::move(title), std::move(menu)});
}

class SetupFrame : public CFrameWnd
{
    void OnSysCommand(UINT command, LPARAM parameter)
    {
        if ((command & 0xfff0) == SC_CLOSE)
            ::PostQuitMessage(0);
        else
            CFrameWnd::OnSysCommand(command, parameter);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(SetupFrame, CFrameWnd)
    ON_WM_SYSCOMMAND()
END_MESSAGE_MAP()

class SetupView : public CView
{
  public:
    GameSetup &setup;
    std::filesystem::path configuration;
    std::string notice;
    bool &accepted;
    bool done = false;
    CButton choose[2], clear[2], start, cancel;
    CFont regular, bold;

    SetupView(GameSetup &value, const std::filesystem::path &file, const std::string &message,
              bool &result)
        : setup(value), configuration(file), notice(message), accepted(result)
    {
    }

    void initialize()
    {
        if (!regular.Attach(
                ::CreateFontA(-8, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif")) ||
            !bold.Attach(::CreateFontA(-8, 0, 0, 0, 700, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif")))
            throw std::runtime_error("Cannot create setup fonts");
        const auto bounds = layout::current().client;
        const int left = ODA_UI_SETUP_PADDING, width = ODA_UI_SETUP_BUTTON_WIDTH;
        for (int i = 0; i < 2; ++i) {
            const int top = ODA_UI_SETUP_FIRST_ROW + i * ODA_UI_SETUP_ROW_HEIGHT + 35;
            if (!choose[i].Create(i ? "Choose &Yoda folder..." : "Choose &Indy folder...",
                                  WS_VISIBLE | WS_CHILD | WS_TABSTOP,
                                  RECT{left, top, left + width, top + ODA_UI_SETUP_BUTTON_HEIGHT},
                                  this, i ? choose_yoda : choose_indy) ||
                !clear[i].Create("Clear", WS_VISIBLE | WS_CHILD | WS_TABSTOP,
                                 RECT{left + width + 8, top, left + width + 72,
                                      top + ODA_UI_SETUP_BUTTON_HEIGHT},
                                 this, i ? clear_yoda : clear_indy))
                throw std::runtime_error("Cannot create setup folder controls");
            choose[i].EnableWindow(MfxPlatCanSelectFolder());
            choose[i].SendMessage(WM_SETFONT, (WPARAM)(HFONT)regular, FALSE);
            clear[i].SendMessage(WM_SETFONT, (WPARAM)(HFONT)regular, FALSE);
        }
        const int top = bounds.bottom - ODA_UI_SETUP_FOOTER_HEIGHT;
        if (!start.Create(
                "&Start", WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_DEFPUSHBUTTON,
                RECT{bounds.right - 190, top, bounds.right - 110, top + ODA_UI_SETUP_BUTTON_HEIGHT},
                this, start_game) ||
            !cancel.Create("E&xit", WS_VISIBLE | WS_CHILD | WS_TABSTOP,
                           RECT{bounds.right - 98, top, bounds.right - ODA_UI_SETUP_PADDING,
                                top + ODA_UI_SETUP_BUTTON_HEIGHT},
                           this, IDCANCEL))
            throw std::runtime_error("Cannot create setup Start/Exit controls");
        start.SendMessage(WM_SETFONT, (WPARAM)(HFONT)regular, FALSE);
        cancel.SendMessage(WM_SETFONT, (WPARAM)(HFONT)regular, FALSE);
        refresh();
    }

    void refresh()
    {
        start.EnableWindow(setup.can_start());
        for (int i = 0; i < 2; ++i)
            clear[i].EnableWindow(setup.sources[i].directory.has_value());
        MfxSetDirty();
    }

    void text(HDC dc, int x, int y, std::string value, int width)
    {
        SIZE size{};
        ::GetTextExtentPoint32A(dc, value.c_str(), int(value.size()), &size);
        if (size.cx > width) {
            std::size_t first = 0, last = value.size();
            while (first < last) {
                const auto middle = first + (last - first + 1) / 2;
                const auto clipped = value.substr(0, middle) + "...";
                ::GetTextExtentPoint32A(dc, clipped.c_str(), int(clipped.size()), &size);
                if (size.cx <= width)
                    first = middle;
                else
                    last = middle - 1;
            }
            value.resize(first);
            value += "...";
        }
        ::TextOutA(dc, x, y, value.c_str(), int(value.size()));
    }

    void OnDraw(CDC *drawing) override
    {
        HDC dc = drawing->m_hDC;
        const RECT bounds = layout::current().client;
        const int left = ODA_UI_SETUP_PADDING, width = bounds.right - 2 * left;
        MfxTouchHold();
        MfxDrawConsolePanel(dc, bounds, "Open Desktop Adventures", bold, 23, regular, 0);
        const auto font = ::SelectObject(dc, regular);
        ::SetBkMode(dc, TRANSPARENT);
        ::SetTextColor(dc, RGB(0, 0, 0));
        text(dc, left, 36, "Original game data is required. No original games are included.",
             width);
        text(dc, left, 51,
             "Choose one or both game folders. English and Spanish editions are supported.", width);
        ::SetTextColor(dc, RGB(150, 0, 0));
        text(dc, left, 67, notice, width);
        for (int i = 0; i < 2; ++i) {
            const auto &source = setup.sources[i];
            const int top = ODA_UI_SETUP_FIRST_ROW + i * ODA_UI_SETUP_ROW_HEIGHT;
            ::SetTextColor(dc, RGB(0, 0, 0));
            ::SelectObject(dc, bold);
            text(dc, left, top,
                 i ? "Star Wars: Yoda Stories" : "Indiana Jones and his Desktop Adventures",
                 width - 125);
            ::SelectObject(dc, regular);
            std::string status =
                source.installation ? (source.installation->language == "es" ? "Verified (Spanish)"
                                                                             : "Verified (English)")
                : source.error.empty() ? "Not selected"
                                       : "Invalid folder";
            ::SetTextColor(dc, source.installation    ? RGB(0, 110, 0)
                               : source.error.empty() ? RGB(0, 0, 0)
                                                      : RGB(150, 0, 0));
            text(dc, bounds.right - 126, top, status, 110);
            if (source.installation) {
                const int x = bounds.right - 140;
                CPen check(PS_SOLID, 1, RGB(0, 110, 0));
                const auto old = ::SelectObject(dc, check);
                ::MoveToEx(dc, x, top + 7, nullptr);
                ::LineTo(dc, x + 3, top + 10);
                ::LineTo(dc, x + 10, top + 3);
                ::SelectObject(dc, old);
            }
            ::SetTextColor(dc, RGB(0, 0, 0));
            text(dc, left, top + 17,
                 source.directory ? source.directory->u8string() : "No folder selected", width);
        }
        ::SetTextColor(dc, RGB(0, 0, 0));
        const char *hint = MfxPlatCanSelectFolder()
                               ? "Select at least one valid game to start."
                               : "Use --indydesk / --yodesk to supply folders on this platform.";
        text(dc, left, bounds.bottom - ODA_UI_SETUP_FOOTER_HEIGHT - 18, hint, width);
        ::SelectObject(dc, font);
        MfxTouchRelease(dc);
    }

    void browse(std::size_t index)
    {
        std::array<char, 32768> selected{};
        const auto &source = setup.sources[index];
        const std::string directory = source.directory ? source.directory->u8string() : "";
        const int result =
            MfxPlatShowFolderDialog(directory.c_str(), selected.data(), int(selected.size()));
        if (result == MFXPLAT_FILE_DIALOG_CANCELLED) return;
        if (result != MFXPLAT_FILE_DIALOG_SELECTED) {
            const char *error =
                result == MFXPLAT_FILE_DIALOG_UNAVAILABLE
                    ? "Folder selection is unavailable. Use --indydesk or --yodesk with a game folder."
                    : "The folder dialog failed. Please try again.";
            std::fprintf(stderr, "desktop-adventures: %s\n", error);
            AfxMessageBox(error, MB_ICONSTOP);
            return;
        }
        setup.choose(index, std::filesystem::u8path(selected.data()));
        notice.clear();
        refresh();
        if (!setup.sources[index].error.empty()) {
            std::fprintf(stderr, "desktop-adventures: %s\n", setup.sources[index].error.c_str());
            AfxMessageBox(setup.sources[index].error.c_str(), MB_ICONSTOP);
        }
    }
    void OnChooseIndy() { browse(0); }
    void OnChooseYoda() { browse(1); }
    void OnClearIndy()
    {
        setup.clear(0);
        notice.clear();
        refresh();
    }
    void OnClearYoda()
    {
        setup.clear(1);
        notice.clear();
        refresh();
    }
    void OnStart()
    {
        if (!setup.can_start()) return; // Mirrors the disabled Start control.
        try {
            save_game_paths(configuration, setup.verified_paths());
        } catch (const std::exception &error) {
            std::fprintf(stderr, "desktop-adventures: %s\n", error.what());
            AfxMessageBox(error.what(), MB_ICONSTOP);
            return;
        }
        accepted = done = true;
    }
    void OnCancel() { done = true; }
    void OnSetup()
    {
        ::SetFocus(MfxFirstTabStop(m_hWnd));
        while (!done) {
            MSG message{};
            if (!GetMessageA(&message, nullptr, 0, 0)) break;
            if (!MfxDialogKey(m_hWnd, &message, start_game, IDCANCEL)) DispatchMessageA(&message);
        }
        if (accepted) MfxHandOffWindow(0);
        ::PostQuitMessage(0);
    }
    DECLARE_MESSAGE_MAP()
};
BEGIN_MESSAGE_MAP(SetupView, CView)
    ON_COMMAND(run_setup, OnSetup)
    ON_COMMAND(choose_indy, OnChooseIndy)
    ON_COMMAND(choose_yoda, OnChooseYoda)
    ON_COMMAND(clear_indy, OnClearIndy)
    ON_COMMAND(clear_yoda, OnClearYoda)
    ON_COMMAND(start_game, OnStart)
    ON_COMMAND(IDCANCEL, OnCancel)
END_MESSAGE_MAP()

class SetupApp : public CWinApp
{
  public:
    SetupApp() : CWinApp("Open Desktop Adventures") {}
};
} // namespace

bool run_game_setup(GameSetup &setup, const std::filesystem::path &configuration,
                    const std::string &notice)
{
    if (AfxGetApp()) throw std::runtime_error("Cannot start game setup inside another application");
    const auto state = configuration.parent_path();
    std::filesystem::create_directories(state);
    MfxResourceScope resources(setup_resources());
    SetupApp app;
    struct Lifetime {
        CWinApp &app;
        ~Lifetime() { app.ExitInstance(); }
    } lifetime{app};
    bool accepted = false;
    auto frame = std::make_unique<SetupFrame>();
    auto view = std::make_unique<SetupView>(setup, configuration, notice, accepted);
    const RECT bounds = layout::current().client;
    if (!frame->Create(nullptr, "Open Desktop Adventures", WS_VISIBLE | WS_SYSMENU, bounds, nullptr,
                       1) ||
        !view->Create(nullptr, nullptr, WS_CHILD | WS_VISIBLE, bounds, frame.get(),
                      AFX_IDW_PANE_FIRST))
        throw std::runtime_error("Cannot create game setup window");
    frame->SetActiveView(view.get(), FALSE);
    view->initialize();
    view->PostMessage(WM_COMMAND, run_setup);
    app.m_pMainWnd = frame.release();
    view.release(); // CWinThread::Run owns the active frame/view teardown.
    MfxPadResetBindings();
    MfxPadSetHandler(nullptr, [] { return 1; });
    app.Run();
    return accepted;
}

void release_setup_window() { MfxReleaseHandedOffWindow(); }
} // namespace oda
