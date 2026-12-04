#include "setup_app.h"
#include "headless_picker.h"
#include "resource_fixtures.h"
#include "game_layout.h"
#include "mfxwnd.h"
#include <mfxfonts.h>
#include <mfxpad.h>
#include <mfxruntime.h>
#include <mfxresources.h>
#include <microfx.h>

#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>

namespace
{
namespace fs = std::filesystem;
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
struct TemporaryDirectory {
    fs::path path = fs::temp_directory_path() /
                    ("oda-setup-" +
                     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) +
                     "-" + std::to_string(std::random_device{}()));
    TemporaryDirectory() { check(fs::create_directory(path), "create unique setup fixture"); }
    ~TemporaryDirectory()
    {
        std::error_code error;
        fs::remove_all(path, error);
        if (error) std::cerr << "Cannot clean setup fixture: " << error.message() << '\n';
    }
};

enum : UINT { choose_indy = 0x7201, clear_indy, choose_yoda, clear_yoda, start_game };
oda::GameSetup *model;
fs::path indy, yoda, invalid, nextFolder;
int folderStatus = MFXPLAT_FILE_DIALOG_SELECTED;
int step = 0;
bool ready = false, repair = false, cancelled = false, saveFailure = false, unavailable = false,
     fixedConsole = false;
bool controllerNavigation = false;
CWnd *editor = nullptr;
int editScenario = -1;
std::optional<oda::Game> playing;

CWnd *control(UINT id)
{
    auto *frame = static_cast<CFrameWnd *>(AfxGetMainWnd());
    check(frame && frame->GetActiveView(), "setup frame/view");
    auto *result = (editor ? editor : frame->GetActiveView())->GetDlgItem(id);
    check(result != nullptr, "setup control exists");
    return result;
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
void pad(int button)
{
    for (int type : {MFXPLAT_EV_PADDOWN, MFXPLAT_EV_PADUP}) {
        MFXPLATEVENT event{};
        event.nType = type;
        event.nVk = button;
        oda::test::queue_platform_event(event);
    }
}
void click(UINT id)
{
    RECT rect{};
    control(id)->GetWindowRect(&rect);
    for (int type : {MFXPLAT_EV_LDOWN, MFXPLAT_EV_LUP}) {
        MFXPLATEVENT event{};
        event.nType = type;
        event.x = (rect.left + rect.right) / 2;
        event.y = (rect.top + rect.bottom) / 2 + MFX_MENUBAR_H;
        oda::test::queue_platform_event(event);
    }
}
void choose(UINT id, const fs::path &directory)
{
    nextFolder = directory;
    folderStatus = MFXPLAT_FILE_DIALOG_SELECTED;
    click(id);
}
void snapshot(const char *name)
{
    MfxPaintIfDirty();
    if (const char *prefix = getenv("ODA_TEST_CAPTURE")) {
        const auto path = std::string(prefix) + name + ".bmp";
        check(MfxWriteDibBMP(MfxScreenDC(), path.c_str()), "setup capture");
    }
}

void drive_editor()
{
    if (!ready) return;
    check(step < 12, "folder editor script stalled");
    if (step == 0) {
        ++step;
        bool found = false;
        for (int top = 0; top < MfxMenuTopCount(); ++top)
            for (int i = 0; i < MfxMenuItemCount(top); ++i)
                if (MfxMenuItemCommand(top, i) == MFX_ID_GAME_FOLDERS) {
                    check(MfxMenuTopText(top) == "Options",
                          "Game folders belongs in Options, not File");
                    check(i == 0, "Game folders is first in Options");
                    found = true;
                }
        check(found, "Game folders is present in Options");
        check(MfxMenuItemCount(0) == 1 && MfxMenuItemCommand(0, 0) == 0x1234,
              "File menu stays unchanged");
        if (editScenario >= 2)
            check(MfxMenuTopCount() == 3 && MfxMenuItemCount(1) == 4 &&
                      MfxMenuItemCommand(1, 1) == MFX_ID_DISPLAY_OPTIONS &&
                      MfxMenuItemCommand(1, 2) == 0 && MfxMenuItemText(1, 2).IsEmpty() &&
                      MfxMenuItemText(1, 3) == "Unused option" &&
                      MfxMenuItemText(2, 0) == "Unused help",
                  "separator precedes original Options entries and preserves following Help");
        else
            check(MfxMenuItemCount(1) == 2 && MfxMenuItemCommand(1, 1) == MFX_ID_DISPLAY_OPTIONS,
                  "launcher Options has Game folders and Display options without a separator");
        CCmdUI state;
        state.m_nID = MFX_ID_GAME_FOLDERS;
        check(MfxQueryCmdUI(&state) && state.m_bEnabled,
              "Game folders command is enabled without an engine handler");
        if (oda::console_ui())
            key(VK_ESCAPE);
        else
            ::PostMessageA(MfxRootWnd(), WM_COMMAND, MFX_ID_GAME_FOLDERS, 0);
        return;
    }
    if (!editor) {
        // The console menu selects its first enabled entry (our generated folders command).
        key(VK_RETURN);
        return;
    }
    const int locked = playing == oda::Game::yodesk ? 1 : 0;
    const UINT lockedChoose = locked ? choose_yoda : choose_indy;
    const UINT lockedRemove = locked ? clear_yoda : clear_indy;
    const UINT otherRemove = locked ? clear_indy : clear_yoda;
    const UINT otherChoose = locked ? choose_indy : choose_yoda;
    switch (step++) {
    case 1:
        check(g_mfxModalDepth == 1, "folder editor owns modal input");
        if (playing) {
            check(!control(lockedChoose)->IsWindowEnabled() &&
                      !control(lockedRemove)->IsWindowEnabled(),
                  "currently playing folder cannot be changed or removed");
            ::PostMessageA(editor->m_hWnd, WM_COMMAND, lockedChoose, 0);
            ::PostMessageA(editor->m_hWnd, WM_COMMAND, lockedRemove, 0);
        } else {
            check(control(choose_indy)->IsWindowEnabled() &&
                      control(choose_yoda)->IsWindowEnabled(),
                  "launcher allows changing either game");
        }
        snapshot(playing ? "folders-locked" : "folders-launcher");
        click(otherRemove);
        break;
    case 2:
        check(model->sources[0].installation && model->sources[1].installation,
              "editing works on a copy until Save");
        if (editScenario == 3) {
            choose(otherChoose, invalid);
        } else if (editScenario == 2) {
            pad(MFXPAD_B);
        } else {
            control(start_game)->SetFocus();
            pad(MFXPAD_A);
        }
        break;
    case 3:
        check(g_mfxModalDepth == 2, "invalid edited path opens a nested error dialog");
        key(VK_RETURN);
        break;
    default: key(VK_ESCAPE); break;
    }
}
void drive()
{
    if (editScenario >= 0) {
        drive_editor();
        return;
    }
    if (!ready || !MfxPadDialogContext()) return;
    check(step < 16, "setup script stalled");
    if (cancelled) {
        if (fixedConsole) {
            auto *frame = static_cast<CFrameWnd *>(AfxGetMainWnd());
            auto *view = frame ? frame->GetActiveView() : nullptr;
            check(view != nullptr, "fixed console setup view");
            check(!view->GetDlgItem(choose_indy) && !view->GetDlgItem(clear_indy) &&
                      !view->GetDlgItem(choose_yoda) && !view->GetDlgItem(clear_yoda) &&
                      !view->GetDlgItem(start_game),
                  "fixed console setup omits choose/remove/start controls when no game is found");
            check(control(IDCANCEL)->IsWindowEnabled(), "fixed console setup keeps Exit enabled");
        } else if (unavailable)
            check(!control(choose_indy)->IsWindowEnabled() &&
                      !control(choose_yoda)->IsWindowEnabled(),
                  "unsupported folder pickers leave explicit CLI instructions, not active buttons");
        key(VK_ESCAPE);
        ++step;
        return;
    }
    if (saveFailure) {
        switch (step++) {
        case 0:
            check(control(start_game)->IsWindowEnabled(), "valid game enables Start before save");
            click(start_game);
            break;
        case 1:
            check(g_mfxModalDepth == 1, "failed config save must show an error, not launch");
            key(VK_RETURN);
            break;
        default: key(VK_ESCAPE); break;
        }
        return;
    }
    if (repair) {
        if (!step++) {
            check(model->can_start() && !model->sources[0].error.empty(),
                  "repair screen keeps a valid second game while showing an invalid path");
            snapshot("repair");
            click(clear_indy);
        } else {
            check(model->can_start() && !model->sources[0].directory,
                  "clearing an invalid source preserves the valid game");
            click(start_game);
        }
        return;
    }
    switch (step++) {
    case 0: {
        MFXDIB frame{};
        const auto &layout = oda::layout::current();
        check(MfxGetDCDib(MfxScreenDC(), &frame) && frame.nWidth == layout.client_width &&
                  frame.nHeight == layout.client_height,
              "asset-free setup must use the active game window dimensions");
        check(!control(start_game)->IsWindowEnabled(), "Start is disabled without verified games");
        snapshot("empty");
        control(choose_indy)->SetFocus();
        key(VK_TAB);
        break;
    }
    case 1:
        check(g_mfxFocus == control(choose_yoda)->m_hWnd,
              "keyboard/controller navigation skips disabled controls and reaches the next game");
        if (!controllerNavigation) {
            controllerNavigation = true;
            control(choose_indy)->SetFocus();
            pad(MFXPAD_DOWN);
            --step;
            break;
        }
        folderStatus = MFXPLAT_FILE_DIALOG_CANCELLED;
        click(choose_yoda);
        break;
    case 2:
        check(!model->can_start() && !model->sources[1].directory,
              "cancelled native folder picker does not change setup");
        choose(choose_indy, invalid);
        break;
    case 3:
        check(g_mfxModalDepth == 1 && !model->sources[0].error.empty(),
              "invalid selected data must show an error dialog immediately");
        key(VK_RETURN);
        break;
    case 4:
        check(!control(start_game)->IsWindowEnabled(), "failed verification must not enable Start");
        choose(choose_indy, indy);
        break;
    case 5:
        check(model->sources[0].installation && control(start_game)->IsWindowEnabled(),
              "successful selection is immediately verified and enables Start");
        snapshot("one-game");
        choose(choose_yoda, yoda);
        break;
    case 6:
        check(model->sources[0].installation && model->sources[1].installation,
              "both games can be verified in the same setup screen");
        snapshot("both-games");
        click(clear_indy);
        break;
    case 7:
        check(!model->sources[0].installation && model->sources[1].installation &&
                  control(start_game)->IsWindowEnabled(),
              "a single remaining game keeps Start enabled");
        choose(choose_indy, indy);
        break;
    case 8:
        check(model->sources[0].installation && model->sources[1].installation,
              "cleared game can be selected again");
        control(start_game)->SetFocus();
        pad(MFXPAD_A);
        break;
    }
}

class EditorHostView : public CView
{
    void OnDraw(CDC *) override {}
};

void test_editor(const fs::path &file, const std::vector<oda::Edition> &editions)
{
    // A tiny host menu. The real engines and picker receive the same injected entry.
    oda::Resource menu{{4}, {2}, 0x0409, {0, 0, 0, 0}};
    auto word = [&](unsigned value) {
        menu.data.push_back(value & 255);
        menu.data.push_back(value >> 8);
    };
    auto label = [&](const std::u16string &text) {
        for (auto c : text)
            word(c);
        word(0);
    };
    word(0x90);
    label(u"&File");
    word(0x80);
    word(0x1234); // Unhandled: disabled, so the generated entry is first selectable.
    label(u"Unused");
    const auto withoutOptions = menu;
    menu.data[4] = 0x10; // File is no longer the final popup.
    word(0x10);
    label(u"&Options");
    word(0x80);
    word(0x1234);
    label(u"Unused option");
    word(0x90);
    label(u"&Help");
    word(0x80);
    word(0x1234);
    label(u"Unused help");
    auto resources = oda::ExecutableResources::from_entries(oda::ExecutableResources::Format::pe,
                                                            {std::move(menu)});
    const auto minimalResources = oda::ExecutableResources::from_entries(
        oda::ExecutableResources::Format::pe, {withoutOptions});
    for (int scenario = 0; scenario < 4; ++scenario) {
        oda::test::platformIdleProbe = drive;
        editScenario = scenario;
        playing = scenario == 0   ? std::optional<oda::Game>{}
                  : scenario == 1 ? oda::Game::yodesk
                                  : oda::Game::indydesk;
        oda::GameSetup setup({indy, yoda}, editions);
        model = &setup;
        oda::save_game_paths(file, setup.verified_paths());
        const auto initial = oda::load_game_paths(file);
        step = 0;
        ready = false;
        bool accepted = false, returned = false;
        MfxResourceScope resourceScope(scenario < 2 ? minimalResources : resources);
        CWinApp app("Folder editor host");
        auto *frame = new CFrameWnd;
        auto *view = new EditorHostView;
        const auto bounds = oda::layout::current().client;
        check(frame->Create(nullptr, "Host", WS_VISIBLE, bounds, nullptr, 1) &&
                  view->Create(nullptr, "Host", WS_VISIBLE | WS_CHILD, bounds, frame,
                               AFX_IDW_PANE_FIRST),
              "create folder editor host");
        app.m_pMainWnd = frame;
        frame->SetActiveView(view, FALSE);
        view->SetFocus();
        MfxSetGameFoldersHandler([&] {
            oda::test::platformIdleProbe = [] {
                if (!editor && g_mfxModalDepth == 1 && MfxIsWnd(g_mfxFocus))
                    editor = g_mfxFocus->hParent->pWnd;
                drive();
            };
            const auto focused = g_mfxFocus;
            accepted = oda::edit_game_setup(setup, file, playing);
            check(g_mfxModalDepth == 0 && g_mfxFocus == focused && frame->GetActiveView() == view,
                  "folder editor restores focus, modal depth and active game view");
            editor = nullptr;
            returned = true;
            ::PostQuitMessage(0);
            return accepted;
        });
        MfxPadResetBindings();
        app.Run();
        app.ExitInstance();
        MfxSetGameFoldersHandler({});
        check(returned && accepted == (scenario < 2), "Save accepts and Cancel discards edits");
        const auto saved = oda::load_game_paths(file);
        if (accepted) {
            const bool yodaLocked = playing == oda::Game::yodesk;
            check(yodaLocked ? !saved.indydesk && saved.yodesk == initial.yodesk
                             : saved.indydesk == initial.indydesk && !saved.yodesk,
                  "Save applies other game's removal without changing the locked folder");
        } else {
            check(saved.indydesk == initial.indydesk && saved.yodesk == initial.yodesk &&
                      setup.sources[0].installation && setup.sources[1].installation,
                  "Cancel preserves saved paths and live model, including after invalid edits");
        }
        check(!MfxRootWnd() && !g_mfxModalDepth, "editor host releases all windows");
    }
    editScenario = -1;
}

void run(bool console)
{
    TemporaryDirectory temporary;
    indy = temporary.path / "Indy originals";
    yoda = temporary.path / "Yoda originals";
    invalid = temporary.path / "Wrong files";
    fs::create_directory(indy);
    fs::create_directory(yoda);
    fs::create_directory(invalid);
    const auto bytes = resource_fixture::ne(2, {1});
    std::vector<oda::Edition> editions;
    for (const auto game : {oda::Game::indydesk, oda::Game::yodesk}) {
        const auto root = game == oda::Game::indydesk ? indy : yoda;
        std::ofstream output(root / oda::executable_name(game), std::ios::binary);
        output.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
        output.close();
        editions.push_back(
            {game, "en", {{oda::executable_name(game), bytes.size(), oda::sha256_bytes(bytes)}}});
    }
    oda::set_ui_mode(console ? oda::UiMode::console : oda::UiMode::desktop);
    MfxInitializeFonts();
    oda::test::interactivePlatform = true;
    oda::test::platformFolderDialog = [](const char *, char *output, int capacity) -> int {
        if (folderStatus == MFXPLAT_FILE_DIALOG_CANCELLED) return folderStatus;
        const auto path = nextFolder.u8string();
        check(path.size() < std::size_t(capacity), "test folder fits native picker buffer");
        std::memcpy(output, path.c_str(), path.size() + 1);
        return MFXPLAT_FILE_DIALOG_SELECTED;
    };
    oda::test::platformIdleProbe = drive;
    oda::test::platformPresentProbe = [](const MFXDIB *) { ready = true; };
    const auto folderDialog = oda::test::platformFolderDialog;
    for (const int scenario : {0, 1, 2, 3, 4, 5}) {
        step = 0;
        ready = false;
        repair = scenario == 1;
        cancelled = scenario == 2 || scenario == 4 || scenario == 5;
        saveFailure = scenario == 3;
        unavailable = scenario == 4;
        fixedConsole = scenario == 5;
        controllerNavigation = false;
        oda::test::platformFolderDialog = (unavailable || fixedConsole) ? nullptr : folderDialog;
        const auto file = temporary.path / ("config-" + std::to_string(scenario)) / "games.cfg";
        if (scenario == 2) oda::save_game_paths(file, {indy, yoda});
        oda::GameSetup setup(repair        ? oda::GamePaths{invalid, yoda}
                             : saveFailure ? oda::GamePaths{{}, yoda}
                                           : oda::GamePaths{},
                             editions);
        if (saveFailure) fs::create_directories(file);
        model = &setup;
        const std::optional<oda::FixedGameDirectories> fixed =
            fixedConsole
                ? std::optional<oda::FixedGameDirectories>{{"sdmc:/indydesk", "sdmc:/yodesk"}}
                : std::nullopt;
        const bool accepted = oda::run_game_setup(
            setup, file,
            repair ? "A game folder is invalid. Choose another folder or remove it." : "", fixed);
        oda::release_setup_window();
        check(accepted == (!cancelled && !saveFailure), "setup accepts Start and cancels cleanly");
        if (saveFailure) {
            check(fs::is_directory(file) && !fs::exists(file.string() + ".tmp-0"),
                  "failed persistence preserves the existing destination and does not launch");
        } else if (cancelled) {
            if (scenario == 2) {
                const auto saved = oda::load_game_paths(file);
                check(saved.indydesk == indy && saved.yodesk == yoda,
                      "cancelled repair must preserve previously saved folders");
            } else {
                check(!fs::exists(file),
                      "cancelled first-run setup must not persist configuration");
            }
        } else {
            const auto paths = oda::load_game_paths(file);
            check(paths.yodesk == fs::canonical(yoda) &&
                      (repair ? !paths.indydesk : paths.indydesk == fs::canonical(indy)),
                  "Start saves only verified game folders");
        }
        check(!AfxGetApp() && !MfxRootWnd() && !g_mfxModalDepth,
              "setup must release its application/window/modal state before game handoff");
    }
    oda::test::platformFolderDialog = folderDialog;
    oda::test::platformIdleProbe = drive;
    test_editor(temporary.path / "editor" / "games.cfg", editions);
    oda::test::platformIdleProbe = nullptr;
    oda::test::platformPresentProbe = nullptr;
    oda::test::platformFolderDialog = nullptr;
    oda::set_ui_mode(oda::UiMode::desktop);
}
} // namespace

int main(int argc, char **argv)
{
    try {
        run(argc > 1 && std::string(argv[1]) == "console");
        std::cout << "First-run setup, validation, repair and persistence passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
