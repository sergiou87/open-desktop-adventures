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
#include <cstdlib>
#include <initializer_list>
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
    bool editing = false;
    std::optional<Game> playing;
    std::optional<FixedGameDirectories> fixed;
    CButton choose[2], clear[2], start, cancel;
    CFont regular, bold;
#ifdef __PSP__
    CFont largeRegular, largeBold;
#endif

    static RECT setup_bounds()
    {
#ifdef __PSP__
        return {0, 0, ODA_UI_PSP_SETUP_WIDTH, ODA_UI_PSP_SETUP_HEIGHT};
#else
        return layout::current().client;
#endif
    }

    static int setup_padding()
    {
#ifdef __PSP__
        return ODA_UI_PSP_SETUP_PADDING;
#else
        return ODA_UI_SETUP_PADDING;
#endif
    }

    static int setup_intro_top()
    {
#ifdef __PSP__
        return ODA_UI_PSP_SETUP_INTRO_TOP;
#else
        return ODA_UI_SETUP_INTRO_TOP;
#endif
    }

    static int setup_first_row()
    {
#ifdef __PSP__
        return ODA_UI_PSP_SETUP_FIRST_ROW;
#else
        return ODA_UI_SETUP_FIRST_ROW;
#endif
    }

    static int setup_row_height()
    {
#ifdef __PSP__
        return ODA_UI_PSP_SETUP_ROW_HEIGHT;
#else
        return ODA_UI_SETUP_ROW_HEIGHT;
#endif
    }

    static int setup_card_height()
    {
#ifdef __PSP__
        return ODA_UI_PSP_SETUP_CARD_HEIGHT;
#else
        return ODA_UI_SETUP_CARD_HEIGHT;
#endif
    }

    static int setup_footer_height()
    {
#ifdef __PSP__
        return ODA_UI_PSP_SETUP_FOOTER_HEIGHT;
#else
        return ODA_UI_SETUP_FOOTER_HEIGHT;
#endif
    }

    SetupView(GameSetup &value, const std::filesystem::path &file, const std::string &message,
              bool &result, std::optional<FixedGameDirectories> fixedDirs = std::nullopt)
        : setup(value), configuration(file), notice(message), accepted(result),
          fixed(std::move(fixedDirs))
    {
    }

    const std::string &fixed_path(int index) const
    {
        return index ? fixed->yodesk : fixed->indydesk;
    }

    void initialize()
    {
        if (!regular.Attach(
                ::CreateFontA(-8, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif")) ||
            !bold.Attach(::CreateFontA(-8, 0, 0, 0, 700, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif")))
            throw std::runtime_error("Cannot create setup fonts");
#ifdef __PSP__
        if (!largeRegular.Attach(
                ::CreateFontA(16, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif")) ||
            !largeBold.Attach(
                ::CreateFontA(16, 0, 0, 0, 700, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif")))
            throw std::runtime_error("Cannot create PSP setup fonts");
#endif
        const auto bounds = setup_bounds();
        const int padding = setup_padding();
        if (!fixed) {
            const int right = bounds.right - padding - ODA_UI_SETUP_CARD_INSET;
            const int left = right - ODA_UI_SETUP_BUTTON_WIDTH;
            for (int i = 0; i < 2; ++i) {
                const int top = card_top(i) + ODA_UI_SETUP_CARD_INSET + 2;
                const int second = top + ODA_UI_SETUP_BUTTON_HEIGHT + 8;
                if (!choose[i].Create(choose_label(i), WS_VISIBLE | WS_CHILD | WS_TABSTOP,
                                      RECT{left, top, right, top + ODA_UI_SETUP_BUTTON_HEIGHT},
                                      this, i ? choose_yoda : choose_indy) ||
                    !clear[i].Create("Remove", WS_VISIBLE | WS_CHILD | WS_TABSTOP,
                                     RECT{left, second, right, second + ODA_UI_SETUP_BUTTON_HEIGHT},
                                     this, i ? clear_yoda : clear_indy))
                    throw std::runtime_error("Cannot create setup folder controls");
                choose[i].EnableWindow(MfxPlatCanSelectFolder());
                choose[i].SendMessage(WM_SETFONT, (WPARAM)(HFONT)regular, FALSE);
                clear[i].SendMessage(WM_SETFONT, (WPARAM)(HFONT)regular, FALSE);
            }
        }
        const int top = footer_top();
        const int exitLeft = bounds.right - padding - 80;
        const bool showStart = !fixed || setup.can_start();
        if (showStart) {
            if (!start.Create(editing ? "&Save" : "&Play",
                              WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_DEFPUSHBUTTON,
                              RECT{exitLeft - 8 - ODA_UI_SETUP_BUTTON_WIDTH, top, exitLeft - 8,
                                   top + ODA_UI_SETUP_BUTTON_HEIGHT},
                              this, start_game))
                throw std::runtime_error("Cannot create setup Start control");
            start.SendMessage(WM_SETFONT, (WPARAM)(HFONT)regular, FALSE);
        }
        if (!cancel.Create(editing ? "&Cancel" : "E&xit",
                           WS_VISIBLE | WS_CHILD | WS_TABSTOP | (showStart ? 0 : BS_DEFPUSHBUTTON),
                           RECT{exitLeft, top, bounds.right - padding,
                                top + ODA_UI_SETUP_BUTTON_HEIGHT},
                           this, IDCANCEL))
            throw std::runtime_error("Cannot create setup Exit control");
        cancel.SendMessage(WM_SETFONT, (WPARAM)(HFONT)regular, FALSE);
        refresh();
    }

    static const char *choose_label(int index, bool selected = false)
    {
        if (index) return selected ? "Change &Yoda..." : "Choose &Yoda...";
        return selected ? "Change &Indy..." : "Choose &Indy...";
    }

    static int footer_top()
    {
        const int footerHeight = setup_footer_height();
        return setup_bounds().bottom - MfxConsoleFooterHeight() - footerHeight +
               (footerHeight - ODA_UI_SETUP_BUTTON_HEIGHT) / 2;
    }

    // Taller layouts (console) spread the cards evenly over the space above the footer.
    static int card_top(int index)
    {
        const int firstRow = setup_first_row();
        const int rowHeight = setup_row_height();
        const int cardHeight = setup_card_height();
        const int extra = std::max(0, footer_top() - 12 - firstRow - rowHeight - cardHeight);
        return firstRow + extra / 3 + index * (rowHeight + extra / 3);
    }

    void refresh()
    {
        if (start.m_hWnd) start.EnableWindow(setup.can_start());
        if (!fixed) {
            for (int i = 0; i < 2; ++i) {
                const bool selected = setup.sources[i].directory.has_value();
                choose[i].SetWindowText(choose_label(i, selected));
                choose[i].EnableWindow(!locked(i) && MfxPlatCanSelectFolder());
                clear[i].EnableWindow(selected && !locked(i));
            }
        }
        MfxSetDirty();
    }

    bool locked(std::size_t index) const { return playing == setup.sources[index].game; }

    static int width_of(HDC dc, const std::string &value)
    {
        SIZE size{};
        ::GetTextExtentPoint32A(dc, value.c_str(), int(value.size()), &size);
        return size.cx;
    }

    // Long folder paths keep both ends: the drive/home prefix and the game folder name.
    static std::string fit(HDC dc, std::string value, int width, bool middle = false)
    {
        if (width_of(dc, value) <= width) return value;
        auto clip = [&](std::size_t count) {
            if (!middle) return value.substr(0, count) + "...";
            const auto tail = std::min(value.size(), count - count / 3);
            return value.substr(0, count - tail) + "..." + value.substr(value.size() - tail);
        };
        std::size_t first = 0, last = value.size();
        while (first < last) {
            const auto count = first + (last - first + 1) / 2;
            if (width_of(dc, clip(count)) <= width)
                first = count;
            else
                last = count - 1;
        }
        return clip(first);
    }

    static void text(HDC dc, int x, int y, const std::string &value, int width, bool middle = false)
    {
        const auto shown = fit(dc, value, width, middle);
        ::TextOutA(dc, x, y, shown.c_str(), int(shown.size()));
    }

    static std::string friendly_path(const std::filesystem::path &path)
    {
        auto value = path.u8string();
#ifdef _WIN32
        const char *home = std::getenv("USERPROFILE");
#else
        const char *home = std::getenv("HOME");
#endif
        if (!home || !*home) return value;
        std::string prefix = home;
        while (prefix.size() > 1 && (prefix.back() == '/' || prefix.back() == '\\'))
            prefix.pop_back();
        if (value == prefix) return "~";
        if (value.size() > prefix.size() && value.compare(0, prefix.size(), prefix) == 0 &&
            (value[prefix.size()] == '/' || value[prefix.size()] == '\\'))
            return "~" + value.substr(prefix.size());
        return value;
    }

    static void fill(HDC dc, const RECT &rect, COLORREF color)
    {
        CBrush brush(color);
        ::FillRect(dc, &rect, brush);
    }

    static void line(HDC dc, COLORREF color, std::initializer_list<POINT> points, int dy = 0)
    {
        CPen pen(PS_SOLID, 1, color);
        const auto old = ::SelectObject(dc, pen);
        auto point = points.begin();
        ::MoveToEx(dc, point->x, point->y + dy, nullptr);
        for (++point; point != points.end(); ++point)
            ::LineTo(dc, point->x, point->y + dy);
        ::SelectObject(dc, old);
    }

    static void disc(HDC dc, int x, int y, int size, COLORREF outline, COLORREF inside)
    {
        CBrush brush(inside);
        CPen pen(PS_SOLID, 1, outline);
        const auto oldBrush = ::SelectObject(dc, brush);
        const auto oldPen = ::SelectObject(dc, pen);
        ::RoundRect(dc, x, y, x + size, y + size, size, size);
        ::SelectObject(dc, oldPen);
        ::SelectObject(dc, oldBrush);
    }

    // A recessed white card with a status-colored accent stripe.
    static void card(HDC dc, const RECT &rect, COLORREF accent)
    {
        fill(dc, rect, RGB(255, 255, 255));
        line(dc, ::GetSysColor(COLOR_BTNSHADOW),
             {{rect.left, rect.bottom - 1}, {rect.left, rect.top}, {rect.right - 1, rect.top}});
        line(dc, ::GetSysColor(COLOR_BTNHIGHLIGHT),
             {{rect.right - 1, rect.top},
              {rect.right - 1, rect.bottom - 1},
              {rect.left, rect.bottom - 1}});
        fill(dc, RECT{rect.left + 1, rect.top + 1, rect.left + 5, rect.bottom - 1}, accent);
    }

    // A round status icon: check (ready), exclamation mark (problem) or empty ring (optional).
    static void status_icon(HDC dc, int x, int y, int state, COLORREF color)
    {
        const COLORREF white = RGB(255, 255, 255);
        disc(dc, x, y, 16, color, state ? color : white);
        if (!state) disc(dc, x + 1, y + 1, 14, color, white);
        for (int dy = 0; dy < 2 && state == 1; ++dy)
            line(dc, white, {{x + 4, y + 7}, {x + 7, y + 10}, {x + 12, y + 5}}, dy);
        if (state == 2) {
            fill(dc, RECT{x + 7, y + 3, x + 9, y + 10}, white);
            fill(dc, RECT{x + 7, y + 11, x + 9, y + 13}, white);
        }
    }

    void OnDraw(CDC *drawing) override
    {
        HDC dc = drawing->m_hDC;
        const RECT bounds = setup_bounds();
        const int padding = setup_padding();
        const int left = padding, right = bounds.right - padding;
        const int width = right - left;
        const COLORREF green = RGB(0, 120, 56), red = RGB(184, 28, 28), gray = RGB(112, 112, 112);
        MfxTouchHold();
        const auto color = ::SetTextColor(dc, RGB(0, 0, 0));
        const auto mode = ::SetBkMode(dc, TRANSPARENT);
        const int panelHints =
            fixed ? (setup.can_start() ? (MFX_HINT_MOVE | MFX_HINT_SELECT | MFX_HINT_BACK)
                                       : MFX_HINT_BACK)
                  : (MFX_HINT_MOVE | MFX_HINT_SELECT | MFX_HINT_BACK);
        const char *primaryHint = fixed ? (setup.can_start() ? "Select" : nullptr) : "Choose";
#ifdef __PSP__
        CFont &headingFont = largeBold;
        CFont &pathFont = largeRegular;
        const int titleDy = 6, statusDy = 26, pathDy = 43, introGap = 15, iconDy = 8;
#else
        CFont &headingFont = bold;
        CFont &pathFont = regular;
        const int titleDy = 12, statusDy = 30, pathDy = 50, introGap = 16, iconDy = 11;
#endif
        MfxDrawConsolePanel(dc, bounds,
                            editing ? "Game folders" : "Welcome to Open Desktop Adventures",
                            headingFont, 23, regular, panelHints, primaryHint,
                            editing ? "Cancel" : "Exit");
        const auto font = ::SelectObject(dc, regular);
        const int intro = setup_intro_top();
        const int firstRow = setup_first_row();
        const int cardHeight = setup_card_height();
        if (notice.empty()) {
            ::SetTextColor(dc, RGB(0, 0, 0));
            text(dc, left, intro,
                 fixed     ? "Copy your original game files to the folders below."
                 : editing ? "Choose or change your original game folders."
                           : "Show us where your original games are installed.",
                 width);
            ::SetTextColor(dc, RGB(72, 72, 72));
            text(
                dc, left, intro + introGap,
                fixed ? "One game is enough to play. English and Spanish editions work."
                : playing
                    ? "The game you are playing is locked until you exit. Other folders can be changed."
                : editing
                    ? "Changes apply when you save. Keep at least one game ready to play."
                    : "One game is enough to play; you can add the other later. English and Spanish editions work.",
                width);
        } else {
            const RECT banner{left, intro - 2, right, firstRow - 5};
            card(dc, banner, red);
            status_icon(dc, left + 14, (banner.top + banner.bottom) / 2 - 8, 2, red);
            ::SetTextColor(dc, red);
            ::SelectObject(dc, bold);
            text(dc, left + 38, banner.top + 3, "Some game data needs your attention", width - 46);
            ::SelectObject(dc, regular);
            ::SetTextColor(dc, RGB(0, 0, 0));
            text(dc, left + 38, banner.top + 17, notice, width - 46);
        }
        static const char *const titles[] = {"Indiana Jones and his Desktop Adventures",
                                             "Star Wars: Yoda Stories"};
        static const char *const expected[] = {"Look for the folder with DESKADV.EXE",
                                               "Look for the folder with YODESK.EXE"};
        static const char *const expectedExe[] = {"DESKADV.EXE", "YODESK.EXE"};
        for (int i = 0; i < 2; ++i) {
            const auto &source = setup.sources[i];
            const int state = source.installation ? 1 : source.error.empty() ? 0 : 2;
            const COLORREF color = state == 1 ? green : state == 2 ? red : gray;
            const int top = card_top(i);
            card(dc, RECT{left, top, right, top + cardHeight}, color);
            const int x = left + 14, textLeft = x + 24;
            const int textRight =
                fixed ? (right - ODA_UI_SETUP_CARD_INSET)
                      : (right - ODA_UI_SETUP_CARD_INSET - ODA_UI_SETUP_BUTTON_WIDTH - 12);
            status_icon(dc, x, top + iconDy, state, color);
            ::SetTextColor(dc, RGB(0, 0, 0));
            ::SelectObject(dc, headingFont);
            text(dc, textLeft, top + titleDy, titles[i], textRight - textLeft);
            ::SelectObject(dc, regular);
            ::SetTextColor(dc, color);
            const std::string status =
                locked(i)    ? "Currently playing - folder locked"
                : state == 1 ? std::string("Ready to play - ") +
                                   (source.installation->language == "es" ? "Spanish" : "English") +
                                   " edition"
                : state == 2 ? "This folder does not contain a supported edition"
                : fixed      ? "Not found"
                             : "Optional - not added yet";
            text(dc, textLeft, top + statusDy, status, textRight - textLeft);
            ::SelectObject(dc, pathFont);
            ::SetTextColor(dc, (source.directory || fixed) ? RGB(48, 48, 48) : gray);
            const std::string pathLine =
                fixed ? (state == 0 ? std::string("Copy ") + expectedExe[i] + " and game data to " +
                                          fixed_path(i)
                                    : fixed_path(i))
                      : (source.directory ? friendly_path(*source.directory) : expected[i]);
            text(dc, textLeft, top + pathDy, pathLine, textRight - textLeft, true);
        }
        ::SelectObject(dc, regular);
        const int ready = int(setup.installations().size());
        ::SetTextColor(dc, ready ? green : RGB(64, 64, 64));
        const char *hint = ready == 2   ? "Both games are ready."
                           : ready == 1 ? "1 game ready."
                           : fixed      ? "Copy at least one game, then restart."
                           : MfxPlatCanSelectFolder()
                               ? "Add at least one game to play."
                               : "Start with --indydesk or --yodesk to add a game.";
        TEXTMETRIC metrics{};
        ::GetTextMetricsA(dc, &metrics);
        const int hintWidth = (fixed && !setup.can_start())
                                  ? (width - 92)
                                  : (width - ODA_UI_SETUP_BUTTON_WIDTH - 100);
        text(dc, left, footer_top() + (ODA_UI_SETUP_BUTTON_HEIGHT - metrics.tmHeight) / 2, hint,
             hintWidth);
        ::SelectObject(dc, font);
        ::SetTextColor(dc, color);
        ::SetBkMode(dc, mode);
        MfxTouchRelease(dc);
    }

    void browse(std::size_t index)
    {
        if (locked(index)) return;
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
        if (locked(0)) return;
        setup.clear(0);
        notice.clear();
        refresh();
    }
    void OnClearYoda()
    {
        if (locked(1)) return;
        setup.clear(1);
        notice.clear();
        refresh();
    }
    void OnStart()
    {
        if (!setup.can_start()) return; // Mirrors the disabled Start control.
        if (!fixed) {
            try {
                save_game_paths(configuration, setup.verified_paths());
            } catch (const std::exception &error) {
                std::fprintf(stderr, "desktop-adventures: %s\n", error.what());
                AfxMessageBox(error.what(), MB_ICONSTOP);
                return;
            }
        }
        accepted = done = true;
    }
    void OnCancel() { done = true; }
    void OnSetup()
    {
        ::SetFocus(MfxFirstTabStop(m_hWnd));
        const UINT defaultId = (fixed && !setup.can_start()) ? IDCANCEL : start_game;
        while (!done) {
            MSG message{};
            if (!GetMessageA(&message, nullptr, 0, 0)) break;
            if (!MfxDialogKey(m_hWnd, &message, defaultId, IDCANCEL)) DispatchMessageA(&message);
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
                    const std::string &notice, std::optional<FixedGameDirectories> fixed)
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
    auto view =
        std::make_unique<SetupView>(setup, configuration, notice, accepted, std::move(fixed));
    const RECT bounds = SetupView::setup_bounds();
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

bool edit_game_setup(GameSetup &setup, const std::filesystem::path &configuration,
                     std::optional<Game> playing)
{
    if (!MfxRootWnd()) throw std::runtime_error("Game folders requires an active window");
    struct Modal {
        HWND focus = g_mfxFocus;
        Modal()
        {
            ::ReleaseCapture();
            ++g_mfxModalDepth;
        }
        ~Modal()
        {
            --g_mfxModalDepth;
            if (MfxIsWnd(focus)) ::SetFocus(focus);
            MfxSetDirty();
            MfxPaintIfDirty();
            MfxRefreshPointer();
        }
    } modal;
    GameSetup draft = setup;
    bool accepted = false;
    SetupView view(draft, configuration, {}, accepted);
    view.editing = true;
    view.playing = playing;
    if (!view.Create(nullptr, "Game folders", WS_CHILD | WS_VISIBLE, layout::current().client,
                     AfxGetMainWnd(), 0))
        throw std::runtime_error("Cannot create game folders window");
    view.initialize();
    ::SetFocus(MfxFirstTabStop(view.m_hWnd));
    MfxSetDirty();
    MfxPaintIfDirty();
    while (!view.done) {
        MSG message{};
        if (!GetMessageA(&message, nullptr, 0, 0)) break;
        auto owner = message.hwnd;
        while (MfxIsWnd(owner) && owner != view.m_hWnd)
            owner = owner->hParent;
        if (owner != view.m_hWnd) continue;
        if (MfxDialogKey(view.m_hWnd, &message, start_game, IDCANCEL)) continue;
        if (message.hwnd == view.m_hWnd && message.message == WM_COMMAND) {
            // Handle only this dialog's commands, never route them through the running game.
            switch (LOWORD(message.wParam)) {
            case choose_indy: view.OnChooseIndy(); break;
            case choose_yoda: view.OnChooseYoda(); break;
            case clear_indy: view.OnClearIndy(); break;
            case clear_yoda: view.OnClearYoda(); break;
            case start_game: view.OnStart(); break;
            case IDCANCEL: view.OnCancel(); break;
            }
        } else {
            DispatchMessageA(&message);
        }
    }
    view.DestroyWindow();
    if (accepted) setup.sources = std::move(draft.sources);
    return accepted;
}
} // namespace oda
