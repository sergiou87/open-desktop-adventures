#include "installations.h"
#include "headless_picker.h"
#include "replay_checkpoints.h"

#include <iostream>
#include <algorithm>
#include <array>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include <afxwin.h>
#include <microfx.h>
#include <mfxfonts.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include <mfxplat.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "SPEECH.H"
#include "WORLD.H"
#include "ZENTITY.H"
#include "RESOURCE.H"
#include "GAME.H"
#include "mfxwnd.h"

namespace
{
void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}
struct ApplicationLifetime {
    CWinApp &app;
    ~ApplicationLifetime() { app.ExitInstance(); }
};

using oda::test::pickerCalls;
using oda::test::pickerOpen;
using oda::test::pickerPath;
using oda::test::pickerStatus;

class FileDialogProbe : public CFileDialog
{
  public:
    using CFileDialog::CFileDialog;
    int creations = 0;
    BOOL Create(LPCSTR name, LPCSTR caption, DWORD style, const RECT &rectangle, CWnd *parent,
                UINT id, CCreateContext *context) override
    {
        ++creations;
        return CWnd::Create(name, caption, style, rectangle, parent, id, context);
    }
};

using Bytes = std::vector<unsigned char>;
Bytes read_save(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary);
    check(input.is_open(), "original save handler did not create the selected file");
    return Bytes(std::istreambuf_iterator<char>(input), {});
}

void click_control(CWnd &control)
{
    RECT bounds{};
    control.GetWindowRect(&bounds);
    for (int type : {MFXPLAT_EV_MOUSEMOVE, MFXPLAT_EV_LDOWN, MFXPLAT_EV_LUP}) {
        MFXPLATEVENT event{};
        event.nType = type;
        event.x = (bounds.left + bounds.right) / 2;
        event.y = (bounds.top + bounds.bottom) / 2 + MFX_MENUBAR_H;
        oda::test::queue_platform_event(event);
    }
    MFXPLATEVENT later{};
    later.nType = MFXPLAT_EV_MOUSEMOVE;
    later.x = 480;
    later.y = 300 + MFX_MENUBAR_H;
    oda::test::queue_platform_event(later);
    oda::test::dispatch_platform_events();
}

unsigned read_word(const Bytes &bytes, std::size_t offset)
{
    return bytes.at(offset) | (unsigned(bytes.at(offset + 1)) << 8);
}

void speech_reference(CDeskcppView &view, const std::filesystem::path &state)
{
    view.RedrawWindow();
    CSpeechDlg speech(&view);
    // Visible text from the supplied Win3.1 reference, followed by synthetic continuation.
    speech.m_strText = "Wondering about the best way to walk around?\n\n"
                       "Here's what I recommend...\n"
                       "Further test line.\nNext test line.\nLast test line.";
    speech.m_nAnchorX = 95;
    speech.m_nAnchorY = 180;
    check(speech.Create(CSpeechDlg::IDD, &view), "Windows 3.1 speech reference creation");
    auto *edit = static_cast<CEdit *>(speech.GetDlgItem(0x70));
    const std::array<const char *, 5> visible{"Wondering about the best", "way to walk around?", "",
                                              "Here's what I", "recommend..."};
    for (std::size_t line = 0; line < visible.size(); ++line) {
        const CString text((LPCSTR)edit->m_mfxText + edit->m_mfxLineStart[line],
                           edit->m_mfxLineLen[line]);
        check(text == visible[line], "speech wrapping must match the Windows 3.1 screenshot");
    }
    RECT dialog{}, text{}, button{};
    speech.GetWindowRect(&dialog);
    edit->GetWindowRect(&text);
    speech.m_btnOK.GetWindowRect(&button);
    check(dialog.right - dialog.left - 20 == 190 && dialog.right - 10 - button.right == 5 &&
              text.bottom - (dialog.top + 16) == 71,
          "speech body width/height and right padding must match the Windows 3.1 reference");
    MfxPaintChildren();
    check(MfxWriteDibBMP(::GetDC(view.m_hWnd),
                         (state / "speech-win31-reference.bmp").u8string().c_str()),
          "cannot capture Windows 3.1 speech reference");
    check(speech.DestroyWindow(), "Windows 3.1 speech reference teardown");
}

void speech_layouts(CDeskcppView &view, const std::filesystem::path &state)
{
    const std::array<CPoint, 6> anchors{CPoint(16, 24),  CPoint(140, 24),  CPoint(272, 24),
                                        CPoint(16, 248), CPoint(140, 248), CPoint(272, 248)};
    for (int lines : {1, 2, 3, 4, 5, 8}) {
        for (std::size_t index = 0; index < anchors.size(); ++index) {
            view.RedrawWindow();
            CSpeechDlg speech(&view);
            for (int line = 1; line <= lines; ++line) {
                if (line > 1) speech.m_strText += "\n";
                speech.m_strText += ("Speech line " + std::to_string(line) + ".").c_str();
            }
            speech.m_nAnchorX = anchors[index].x;
            speech.m_nAnchorY = anchors[index].y;
            check(speech.Create(CSpeechDlg::IDD, &view), "speech layout fixture creation");
            auto *edit = static_cast<CEdit *>(speech.GetDlgItem(0x70));
            const bool scrolling = lines > 5;
            check(
                speech.m_nLines == lines && speech.m_nLineHeight == 16 &&
                    speech.m_btnOK.IsWindowEnabled() == !scrolling &&
                    speech.m_btnDown.IsWindowVisible() == scrolling &&
                    speech.m_btnUp.IsWindowVisible() == scrolling &&
                    speech.m_nSide == (index < 3 ? 2 : 1),
                "original speech layout must use system-font spacing and correct tail/control states");
            check(g_mfxFocus == (scrolling ? speech.m_btnDown.m_hWnd : speech.m_btnOK.m_hWnd),
                  "dialog creation must focus the first visible enabled tab-stop button");
            RECT up{}, down{}, ok{}, bounds{}, text{};
            speech.m_btnUp.GetWindowRect(&up);
            speech.m_btnDown.GetWindowRect(&down);
            speech.m_btnOK.GetWindowRect(&ok);
            speech.GetWindowRect(&bounds);
            edit->GetWindowRect(&text);
            check(ok.right - ok.left == 16 && ok.bottom - ok.top == 16,
                  "original speech bitmaps must retain their 16-pixel dimensions");
            check(bounds.right - bounds.left == 210 && bounds.right - 10 - ok.right == 5 &&
                      text.left - (bounds.left + 10) == 8 && text.right + 14 == ok.left,
                  "speech width and text/button margins must match the Windows 3.1 reference");
            if (scrolling)
                check(up.bottom <= down.top && down.bottom <= ok.top,
                      "speech scroll/accept button rectangles must not overlap");
            MfxPaintChildren();
            const auto shot =
                state / ("speech-" + std::to_string(lines) + "-" + std::to_string(index) + ".bmp");
            check(MfxWriteDibBMP(::GetDC(view.m_hWnd), shot.u8string().c_str()),
                  "cannot capture speech layout fixture");
            if (scrolling) {
                MFXPLATEVENT key{};
                key.nType = MFXPLAT_EV_KEYDOWN;
                key.nVk = VK_DOWN;
                oda::test::queue_platform_event(key);
                key.nType = MFXPLAT_EV_KEYUP;
                oda::test::queue_platform_event(key);
                oda::test::dispatch_platform_events();
                check(edit->m_mfxFirstLine == 1,
                      "initial speech button focus must allow arrow-key scrolling");
                click_control(speech.m_btnUp);
                check(edit->m_mfxFirstLine == 0, "speech scroll-up must return to the first line");
                MFXPLATEVENT press{};
                press.nType = MFXPLAT_EV_LDOWN;
                press.x = (down.left + down.right) / 2;
                press.y = (down.top + down.bottom) / 2 + MFX_MENUBAR_H;
                oda::test::queue_platform_event(press);
                oda::test::dispatch_platform_events();
                for (int step = 0; step < lines && speech.m_btnDown.IsWindowEnabled(); ++step)
                    speech.SendMessage(WM_TIMER, 1);
                check(edit->m_mfxFirstLine == lines - 5 && speech.m_nTopLine == lines - 5 &&
                          speech.m_btnOK.IsWindowEnabled() && !speech.m_btnDown.IsWindowEnabled(),
                      "held speech scroll must reach the original last page");
                press.nType = MFXPLAT_EV_LUP;
                oda::test::queue_platform_event(press);
                oda::test::dispatch_platform_events();
                check(edit->m_mfxFirstLine == speech.m_nTopLine && !g_mfxCapture,
                      "releasing a disabled repeat button must not scroll an extra line");
            }
            click_control(speech.m_btnOK);
            check(speech.m_nModalResult == IDOK && speech.DestroyWindow(),
                  "speech layout fixture must close through its original OK handler");
        }
    }
}

std::vector<SHORT> map_words(const CDeskcppDoc &document)
{
    std::vector<SHORT> words;
    for (const auto &row : document.worldCells)
        for (const auto &cell : row)
            for (auto value : {cell.visited, cell.objectiveComplete, cell.rewardComplete,
                               cell.zoneId, cell.questStep, cell.requiredTileId, cell.rewardTileId,
                               cell.interactionTileId, cell.type})
                words.push_back(value);
    return words;
}

void save_roundtrip(CDeskcppDoc &document, CDeskcppView &view, const std::filesystem::path &state,
                    bool armed, oda::test::ReplayCheckpoints &replay)
{
    replay.note(armed ? "save-abi-armed-v2" : "save-abi-unarmed-v2");
    replay.note("fixture-zone-return-coordinates=0");
    for (int i = 0; i < document.zones.GetSize(); ++i) {
        auto *zone = document.zoneAtIndex(static_cast<SHORT>(i));
        if (zone && reinterpret_cast<std::intptr_t>(zone) != -1)
            zone->savedState[2] = zone->savedState[3] = 0;
    }
    constexpr UINT loadWorldCommand = 0x800a;
    pickerCalls = 0;
    pickerOpen = false;
    pickerStatus = MFXPLAT_FILE_DIALOG_SELECTED;
    check(document.column >= 0 && document.column < WORLD_GRID_SIZE && document.row >= 0 &&
              document.row < WORLD_GRID_SIZE,
          "world entry must assign the player's map cell");
    view.activateTile(static_cast<Tile *>(document.resources[TILE_ID_MAP]));
    view.activateTile(static_cast<Tile *>(document.resources[TILE_ID_FIRST_AID_KIT]));
    SHORT weaponIndex = -1;
    if (armed) {
        auto *machete = static_cast<Tile *>(document.resources[TILE_ID_MACHETE]);
        view.activateTile(machete);
        view.pDrag = machete;
        view.dropItem(document.actorX, document.actorY, machete);
        check(document.animation, "original inventory handler must equip the machete");
        for (int i = 0; i < document.animations.GetSize(); ++i)
            if (document.animations[i] == document.animation) weaponIndex = static_cast<SHORT>(i);
        check(weaponIndex >= 0, "equipped weapon must reference the original animation table");
    } else {
        check(!document.animation, "unarmed save fixture must use the original -1 sentinel");
    }
    view.drawInformation(nullptr);
    check(MfxWriteDibBMP(
              ::GetDC(view.m_hWnd),
              (state / (armed ? "inventory-armed.bmp" : "inventory.bmp")).u8string().c_str()),
          "cannot capture original Indy inventory labels");
    const auto *weapon = document.animation;
    document.seed = -0x1234567;
    document.status = 42;
    document.band = 2;
    document.difficulty = 73;
    document.scale = 9;
    document.startSec = static_cast<LONG>(std::time(nullptr) - 45);
    document.diffHist.RemoveAll();
    document.diffHist.Add(25);
    document.diffHist.Add(75);
    document.activeZone->savedState[0] = -123;
    document.activeZone->savedState[3] = 456;
    document.activeZone->tiles[0][0][0] = 1;
    const auto zoneId = document.findZone(document.activeZone);
    const auto actorX = document.actorX, actorY = document.actorY;
    const auto savedMap = map_words(document);
    std::vector<WORD> selections;
    for (int i = 0; i < document.questIds.GetSize(); ++i)
        selections.push_back(document.questIds[i]);
    std::vector<SHORT> inventory;
    for (int i = 0; i < document.inventory.GetSize(); ++i)
        inventory.push_back(
            document.findTile(static_cast<InventoryEntry *>(document.inventory[i])->tile));
    const std::array<SHORT, 9> tailWords{static_cast<SHORT>(zoneId),
                                         document.column,
                                         document.row,
                                         weaponIndex,
                                         actorX,
                                         actorY,
                                         42,
                                         2,
                                         73};

    pickerPath = state / (armed ? "checked-armed-save.WLD" : "checked-save.WLD");
    std::filesystem::remove(pickerPath);
    const auto saveBefore = std::time(nullptr);
    replay.message(view, WM_COMMAND, ID_FILE_SAVE);
    const auto saveAfter = std::time(nullptr);
    check(pickerCalls == 1 && document.mode == GAME_MODE_IDLE && !view.m_bBusy,
          "successful save must use the picker and restore gameplay mode");
    const auto saved = read_save(pickerPath);
    check(saved.size() > 9 + 4 + 2 + 1800 + 28 &&
              std::equal(saved.begin(), saved.begin() + 9, "INDYSAV44"),
          "save must have the original nine-byte signature");
    const DWORD seed = DWORD(saved.at(9)) | (DWORD(saved.at(10)) << 8) |
                       (DWORD(saved.at(11)) << 16) | (DWORD(saved.at(12)) << 24);
    check(seed == static_cast<DWORD>(document.seed) && read_word(saved, 13) == selections.size(),
          "save header must retain a four-byte seed and two-byte selection count");
    for (std::size_t i = 0; i < selections.size(); ++i)
        check(read_word(saved, 15 + i * 2) == selections[i], "saved quest-selection word");
    const auto mapOffset = 15 + selections.size() * 2;
    for (std::size_t i = 0; i < savedMap.size(); ++i)
        check(read_word(saved, mapOffset + i * 2) == static_cast<WORD>(savedMap[i]),
              "save map must contain exactly nine Win16 words per cell");
    const auto tail = saved.size() - 28;
    for (std::size_t i = 0; i < tailWords.size(); ++i)
        check(read_word(saved, tail + i * 2) == static_cast<WORD>(tailWords[i]),
              "save actor/weapon/status fields must retain Win16 widths and order");
    const auto inventoryOffset = tail - 2 - inventory.size() * 2;
    check(read_word(saved, inventoryOffset - 4) == 0xffff &&
              read_word(saved, inventoryOffset - 2) == 0xffff &&
              read_word(saved, inventoryOffset) == inventory.size(),
          "linked zones must end with two signed -1 words before inventory");
    for (std::size_t i = 0; i < inventory.size(); ++i)
        check(read_word(saved, inventoryOffset + 2 + i * 2) == static_cast<WORD>(inventory[i]),
              "inventory must serialize tile IDs, not native pointers");
    LONG elapsed;
    std::memcpy(&elapsed, saved.data() + tail + 18, sizeof elapsed);
    check(elapsed >= document.startSec - saveAfter && elapsed <= document.startSec - saveBefore &&
              read_word(saved, tail + 22) == 9 && read_word(saved, tail + 24) == 2 &&
              read_word(saved, tail + 26) == 100,
          "save tail must preserve the original elapsed sign, scale, and sample summary");
    replay.checkpoint(armed ? "armed-save" : "unarmed-save", ::GetDC(view.m_hWnd), &saved,
                      tail + 18);

    pickerStatus = MFXPLAT_FILE_DIALOG_CANCELLED;
    replay.note("picker-cancelled");
    replay.message(view, WM_COMMAND, ID_FILE_SAVE);
    check(pickerCalls == 2 && document.mode == GAME_MODE_IDLE && !view.m_bBusy &&
              read_save(pickerPath) == saved,
          "cancelled save must not overwrite data or suspend gameplay");
    pickerOpen = true;
    replay.message(view, WM_COMMAND, loadWorldCommand);
    check(pickerCalls == 3 && document.mode == GAME_MODE_IDLE && document.actorX == actorX &&
              document.actorY == actorY,
          "cancelled load must preserve the current world");

    pickerStatus = MFXPLAT_FILE_DIALOG_SELECTED;
    replay.note("mutate-live-state-then-load");
    document.actorX = actorX + 32;
    document.animation = nullptr;
    document.status = 3;
    document.seed = 0;
    document.diffHist.RemoveAll();
    document.activeZone->savedState[0] = 0;
    document.activeZone->tiles[0][0][0] = 0;
    view.removeInventoryItem(static_cast<Tile *>(document.resources[TILE_ID_MAP]));
    const auto loadBefore = std::time(nullptr);
    replay.message(view, WM_COMMAND, loadWorldCommand);
    const auto loadAfter = std::time(nullptr);
    check(pickerCalls == 4 && document.mode == GAME_MODE_WORLD_START && document.busy == 1 &&
              view.nZone == zoneId && view.nStep == 0,
          "load must enter the original saved-world transition");
    check(document.seed == -0x1234567 && document.actorX == actorX && document.actorY == actorY &&
              document.animation == weapon && document.status == 42 && document.band == 2 &&
              document.difficulty == 73 && document.scale == 9 && map_words(document) == savedMap,
          "load must restore the saved map and actor scalars");
    check(document.startSec >= loadBefore - elapsed && document.startSec <= loadAfter - elapsed &&
              document.diffHist.GetSize() == 2 && document.diffHist[0] == 50 &&
              document.diffHist[1] == 50,
          "load must preserve original elapsed subtraction and averaged difficulty history");
    check(document.questIds.GetSize() == static_cast<int>(selections.size()) &&
              document.inventory.GetSize() == static_cast<int>(inventory.size()),
          "load must restore quest and inventory counts");
    for (std::size_t i = 0; i < selections.size(); ++i)
        check(document.questIds[static_cast<int>(i)] == selections[i], "restored quest ID");
    for (std::size_t i = 0; i < inventory.size(); ++i)
        check(document.findTile(
                  static_cast<InventoryEntry *>(document.inventory[static_cast<int>(i)])->tile) ==
                  inventory[i],
              "load must rebuild inventory entries using borrowed tile resources");
    auto *restored = document.zoneAtIndex(zoneId);
    check(restored->savedState[0] == -123 && restored->savedState[3] == 456 &&
              restored->tiles[0][0][0] == 1,
          "load must restore visited-zone state and tile layers");
    for (int step = 0; step <= 10; ++step)
        replay.message(view, WM_TIMER, view.m_nTimer);
    check(document.mode == GAME_MODE_IDLE && document.activeZone == restored && !document.busy,
          "restored world must complete its original entry sequence");
    pickerOpen = false;
    pickerPath = state / (armed ? "checked-armed-resave.WLD" : "checked-resave.WLD");
    std::filesystem::remove(pickerPath);
    replay.message(view, WM_COMMAND, ID_FILE_SAVE);
    check(pickerCalls == 5 && document.mode == GAME_MODE_IDLE,
          "restored game must accept a second save command");
    auto resaved = read_save(pickerPath);
    replay.checkpoint(armed ? "armed-resave" : "unarmed-resave", ::GetDC(view.m_hWnd), &resaved,
                      tail + 18);
    auto comparable = saved;
    check(resaved.size() == comparable.size(), "save/load round-trip must preserve stream length");
    std::fill_n(comparable.begin() + tail + 18, 4, 0);
    std::fill_n(resaved.begin() + tail + 18, 4, 0);
    check(resaved == comparable,
          "round-trip bytes must match apart from the original elapsed-time sign reversal");

    const auto beforeFailure = read_save(pickerPath);
    pickerStatus = MFXPLAT_FILE_DIALOG_ERROR;
    replay.note("picker-error");
    replay.message(view, WM_COMMAND, ID_FILE_SAVE);
    check(pickerCalls == 6 && document.mode == GAME_MODE_IDLE && !view.m_bBusy &&
              read_save(pickerPath) == beforeFailure,
          "failed native save picker must preserve the world and existing file");
    pickerOpen = true;
    replay.message(view, WM_COMMAND, loadWorldCommand);
    check(pickerCalls == 7 && document.mode == GAME_MODE_IDLE && map_words(document) == savedMap,
          "failed native load picker must not reset the world");
    if (!armed) {
        pickerOpen = false;
        FileDialogProbe failed(FALSE, "WLD", "DEFAULT.WLD");
        check(failed.DoModal() == IDCANCEL && !failed.creations,
              "native picker errors must not open the unsupported-backend fallback UI");
        pickerStatus = MFXPLAT_FILE_DIALOG_UNAVAILABLE;
        FileDialogProbe unsupported(FALSE, "WLD", "DEFAULT.WLD");
        check(unsupported.DoModal() == IDCANCEL && unsupported.creations == 1,
              "only an unavailable native picker may open the in-window fallback");
    }
    std::cout << "Indy original save/load round-trip: " << saved.size() << " bytes.\n";
}
} // namespace

int main(int argc, char **argv)
{
    try {
        check(argc == 3, "Usage: oda-indydesk-check ORIGINAL_FOLDER STATE_FOLDER");
        check(!AfxGetApp(), "Indy application must not activate before selection");
        auto installation =
            oda::verify_installation(oda::Game::indydesk, std::filesystem::u8path(argv[1]));
        check(installation.language == "en", "only English Indy startup is enabled");
        const auto state = std::filesystem::absolute(std::filesystem::u8path(argv[2]));
        {
            MfxRuntimeScope files(installation.directory, state, "DESKADV.EXE");
            std::ofstream output(state / "replay.txt", std::ios::binary | std::ios::trunc);
            oda::test::ReplayCheckpoints replay(output);
            replay.baseline(installation);
            MfxResourceScope resources(std::move(installation.resources));
            MfxInitializeFonts();
            CDeskcppApp app;
            ApplicationLifetime lifetime{app};
            check(app.InitInstance(), "original Indy application initialization failed");
            check(app.m_pMainWnd && app.m_pDocTemplate && app.m_pDocTemplate->m_pDoc,
                  "original SDI graph was not created");
            app.m_pMainWnd->UpdateWindow();
            auto *document = static_cast<CDeskcppDoc *>(app.m_pDocTemplate->m_pDoc);
            auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd);
            auto *view = static_cast<CDeskcppView *>(frame->GetActiveView());
            MFXDIB screen{};
            check(view && MfxGetDCDib(::GetDC(view->m_hWnd), &screen),
                  "original Indy title did not render");
            check(view->m_nInitialUpdateCount == 1,
                  "original Indy view must receive its initial update");
            Sleep(200);
            MSG heartbeat{};
            check(MfxNextDueTimer(&heartbeat) && heartbeat.hwnd == view->m_hWnd &&
                      heartbeat.wParam == view->m_nTimer,
                  "original Indy view must have a live game timer");
            std::cout << "Indy title framebuffer: " << screen.nWidth << 'x' << screen.nHeight
                      << ".\n";
            check(MfxWriteDibBMP(::GetDC(view->m_hWnd), (state / "startup.bmp").u8string().c_str()),
                  "cannot capture Indy title");
            std::cout << "Indy document: " << document->resources.GetSize() << " tiles, "
                      << document->zones.GetSize() << " zones, " << document->animations.GetSize()
                      << " animations, " << document->puzzles.GetSize() << " puzzles.\n";
            check(document->resources.GetSize() == 1144 && document->animations.GetSize() == 27 &&
                      document->puzzles.GetSize() == 157 && document->zones.GetSize() == 366,
                  "original Indy document collections do not match verified data");
            check(document->loadCount == 2,
                  "original OnDraw/loadGameData guard transitions changed");
            {
                CSpeechDlg speech(view);
                speech.m_strText =
                    "One line of speech.\nTwo lines of speech.\nThree lines of speech.\n"
                    "Four lines of speech.\nFive lines of speech.\nSix lines of speech.\n"
                    "Seven lines of speech.\nEight lines of speech.";
                speech.m_nAnchorX = speech.m_nAnchorY = 140;
                check(speech.Create(CSpeechDlg::IDD, view),
                      "original speech dialog creation failed");
                auto *edit = dynamic_cast<CEdit *>(speech.GetDlgItem(0x70));
                check(edit && edit->GetLineCount() > 5 &&
                          speech.GetDlgItem(0x71) == &speech.m_btnOK &&
                          speech.GetDlgItem(0x72) == &speech.m_btnDown &&
                          speech.GetDlgItem(0x73) == &speech.m_btnUp,
                      "original speech requires typed edits and real bitmap-button subclasses");
                click_control(speech.m_btnDown);
                check(edit->m_mfxFirstLine == 1, "original speech scroll-down handler failed");
                click_control(speech.m_btnUp);
                check(edit->m_mfxFirstLine == 0, "original speech scroll-up handler failed");
                RECT bounds{};
                speech.GetWindowRect(&bounds);
                MFXDIB dialog{};
                check(MfxGetDCDib(::GetDC(speech.m_hWnd), &dialog) &&
                          dialog.pBits ==
                              screen.pBits + bounds.top * MfxDIBPitch(&screen) + bounds.left &&
                          dialog.pPal == screen.pPal,
                      "speech painting must use its client origin and live screen palette");
                speech.UpdateWindow();
                check(MfxWriteDibBMP(::GetDC(view->m_hWnd),
                                     (state / "speech.bmp").u8string().c_str()),
                      "cannot capture original speech dialog");
                for (int line = 0; line < speech.m_nLines && speech.m_btnDown.IsWindowEnabled();
                     ++line)
                    click_control(speech.m_btnDown);
                check(speech.m_btnOK.IsWindowEnabled(),
                      "scrolling to the bottom must enable speech OK");
                click_control(speech.m_btnOK);
                check(speech.m_nModalResult == IDOK, "original speech accept handler failed");
                check(speech.DestroyWindow(), "original speech dialog teardown failed");
            }
            replay.setting("difficulty", document->difficulty);
            replay.setting("world-size", document->worldSize);
            replay.setting("game-speed", document->gameSpeed);
            replay.setting("win-count", document->winCount);
            replay.setting("generation-seed", 0x1234);
            check(app.WriteProfileString("GameData", "Wyoming0", "0") &&
                      app.WriteProfileString("GameData", "Hawaii0", "0"),
                  "cannot establish empty Indy replay history");
            replay.note("history-baseline Wyoming0=0 Hawaii0=0");
            replay.note("fixed-seed-world-entry");
            check(document->resetWorld(0x1234, 0), "original Indy world generation failed");
            replay.message(*view, WM_TIMER, view->m_nTimer);
            check(view->nStep == 1, "original Indy world-entry timer must advance the sequence");
            for (int step = 1; step <= 10; ++step)
                replay.message(*view, WM_TIMER, view->m_nTimer);
            check(document->mode == GAME_MODE_IDLE && !view->m_bBusy,
                  "original Indy world-entry sequence must reach idle gameplay");
            replay.checkpoint("world-entry", ::GetDC(view->m_hWnd));
            replay.message(*view, WM_TIMER, view->m_nTimer);
            check(document->actorAnim && document->heroFrame,
                  "original Indy world entry must retain the player animation");
            const auto actorX = document->actorX, actorY = document->actorY;
            replay.checkpoint("idle-player", ::GetDC(view->m_hWnd));
            replay.message(*view, WM_KEYDOWN, VK_DOWN, 1);
            replay.message(*view, WM_TIMER, view->m_nTimer);
            replay.message(*view, WM_KEYUP, VK_DOWN, 1);
            check(document->actorX == actorX && document->actorY == actorY + TILE_PIXEL_SIZE,
                  "original Indy keyboard/timer input must move the player");
            replay.checkpoint("one-tile-move", ::GetDC(view->m_hWnd));
            speech_reference(*view, state);
            speech_layouts(*view, state);
            std::cout << "Indy original world entry completed: " << document->inventory.GetSize()
                      << " inventory items, weapon " << (document->animation ? "equipped" : "none")
                      << ".\n";
            save_roundtrip(*document, *view, state, false, replay);
            save_roundtrip(*document, *view, state, true, replay);
            output.close();
        }
        check(!AfxGetApp() && !MfxRootWnd() && MfxModulePath().empty(),
              "Indy application/window/path state survived shutdown");
        return 0;
    } catch (CException *error) {
        error->ReportError();
        delete error;
        std::cerr << "Indy startup failed with an MFC exception\n";
        return 1;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
