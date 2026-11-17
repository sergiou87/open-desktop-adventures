#include "setup_app.h"
#include "headless_picker.h"
#include "resource_fixtures.h"
#include "game_layout.h"
#include "mfxwnd.h"
#include <mfxfonts.h>
#include <mfxpad.h>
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
bool ready = false, repair = false, cancelled = false, saveFailure = false, unavailable = false;
bool controllerNavigation = false;

CWnd *control(UINT id)
{
    auto *frame = static_cast<CFrameWnd *>(AfxGetMainWnd());
    check(frame && frame->GetActiveView(), "setup frame/view");
    auto *result = frame->GetActiveView()->GetDlgItem(id);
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
void drive()
{
    if (!ready || !MfxPadDialogContext()) return;
    check(step < 16, "setup script stalled");
    if (cancelled) {
        if (unavailable)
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
    for (const int scenario : {0, 1, 2, 3, 4}) {
        step = 0;
        ready = false;
        repair = scenario == 1;
        cancelled = scenario == 2 || scenario == 4;
        saveFailure = scenario == 3;
        unavailable = scenario == 4;
        controllerNavigation = false;
        oda::test::platformFolderDialog = unavailable ? nullptr : folderDialog;
        const auto file = temporary.path / ("config-" + std::to_string(scenario)) / "games.cfg";
        if (scenario == 2) oda::save_game_paths(file, {indy, yoda});
        oda::GameSetup setup(repair        ? oda::GamePaths{invalid, yoda}
                             : saveFailure ? oda::GamePaths{{}, yoda}
                                           : oda::GamePaths{},
                             editions);
        if (saveFailure) fs::create_directories(file);
        model = &setup;
        const bool accepted = oda::run_game_setup(
            setup, file,
            repair ? "A game folder is invalid. Choose another folder or remove it." : "");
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
