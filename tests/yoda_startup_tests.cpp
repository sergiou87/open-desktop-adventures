#include "installations.h"
#include "yoda_runtime.h"
#include "headless_picker.h"
#include "replay_checkpoints.h"

#include <algorithm>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <vector>

#include <afxwin.h>
#include <mfxfonts.h>
#include <mfxplat.h>
#include <mfxresources.h>
#include <mfxruntime.h>
#include "ANIM.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "TILE.H"
#include "WORLD.H"
#include "mfxwnd.h"

namespace
{
using namespace oda::yoda;
using namespace oda::test;
using Bytes = std::vector<unsigned char>;

void check(bool value, const char *message)
{
    if (!value) throw std::runtime_error(message);
}

struct ApplicationLifetime {
    CWinApp &app;
    ~ApplicationLifetime() { app.ExitInstance(); }
};

Bytes read_save(const std::filesystem::path &path)
{
    std::ifstream input(path, std::ios::binary);
    check(input.is_open(), "original Yoda save handler did not create the selected file");
    return Bytes(std::istreambuf_iterator<char>(input), {});
}

std::uint32_t read_value(const Bytes &bytes, std::size_t &offset, unsigned width)
{
    std::uint32_t value = 0;
    for (unsigned i = 0; i < width; ++i)
        value |= std::uint32_t(bytes.at(offset++)) << (i * 8);
    return value;
}

void append_value(Bytes &bytes, int value, unsigned width)
{
    for (unsigned i = 0; i < width; ++i)
        bytes.push_back(static_cast<unsigned char>(std::uint32_t(value) >> (i * 8)));
}

void append_cell(Bytes &bytes, const MapCell &cell)
{
    for (int value :
         {cell.visited, cell.objectiveComplete, cell.field20, cell.rewardComplete, cell.field2C})
        append_value(bytes, value, 4);
    for (short value : {cell.zoneId, cell.questStep, cell.requiredTileId, cell.rewardTileId,
                        cell.alternateQuestStep, cell.alternateRequiredTileId,
                        cell.alternateRewardTileId, cell.interactionTileId})
        append_value(bytes, value, 2);
    append_value(bytes, cell.type, 4);
    append_value(bytes, cell.questSource, 2);
}

Bytes city_bytes(const CDeskcppDoc &document)
{
    Bytes bytes;
    for (int row = 0; row < 2; ++row)
        for (int column = 0; column < 2; ++column)
            append_cell(bytes, document.state13240 ? document.worldCells[row + 4][column + 4]
                                                   : document.cityCells[row * 2 + column]);
    return bytes;
}

Bytes world_bytes(const CDeskcppDoc &document)
{
    Bytes bytes;
    const auto &cells = document.state13240 ? document.backupCells : document.worldCells;
    for (const auto &row : cells)
        for (const auto &cell : row)
            append_cell(bytes, cell);
    return bytes;
}

std::vector<WORD> words(const CWordArray &array)
{
    std::vector<WORD> result;
    for (int i = 0; i < array.GetSize(); ++i)
        result.push_back(array[i]);
    return result;
}

std::vector<short> inventory_ids(CDeskcppDoc &document)
{
    std::vector<short> ids;
    for (int i = 0; i < document.inventory.GetSize(); ++i)
        ids.push_back(static_cast<short>(
            document.findTile(static_cast<InventoryEntry *>(document.inventory[i])->tile)));
    return ids;
}

void enter_world(CDeskcppDoc &document, CDeskcppView &view, ReplayCheckpoints &replay)
{
    check((document.mode == GAME_MODE_WORLD_START || document.mode == GAME_MODE_ZONE_TRANSITION) &&
              view.nStep == 0,
          "Yoda world must begin the original entry sequence");
    const bool restoring = document.busy != 0;
    int ticks = 0;
    while (document.mode != GAME_MODE_IDLE && ticks < 64) {
        replay.message(view, WM_TIMER, view.m_nTimer);
        ++ticks;
    }
    check(document.mode == GAME_MODE_IDLE && !view.m_bBusy && !document.busy &&
              document.activeZone && (!restoring || ticks == 11),
          "Yoda world entry must finish through original timer handlers");
    std::cout << "Yoda world entry: " << ticks << " timer ticks.\n";
}

void save_roundtrip(CDeskcppDoc &document, CDeskcppView &view, const std::filesystem::path &state,
                    bool armed, ReplayCheckpoints &replay)
{
    replay.note(armed ? "save-abi-armed-v2" : "save-abi-unarmed-v2");
    replay.note("fixture-zone-return-coordinates=0");
    for (int i = 0; i < document.zones.GetSize(); ++i) {
        auto *zone = document.zoneAtIndex(static_cast<short>(i));
        if (zone && reinterpret_cast<std::intptr_t>(zone) != -1)
            zone->savedState[2] = zone->savedState[3] = 0;
    }
    replay.setting("world-storage", document.state13240);
    constexpr UINT loadWorldCommand = 0x800a;
    pickerCalls = 0;
    pickerOpen = false;
    pickerStatus = MFXPLAT_FILE_DIALOG_SELECTED;
    pickerExtension = "wld";
    view.activateTile(document.resourceAt(TILE_ID_LOCATOR));
    view.activateTile(document.resourceAt(TILE_ID_REBEL_FIRST_AID_KIT));
    view.activateTile(document.resourceAt(TILE_ID_REBEL_FIRST_AID_KIT));
    short weaponIndex = -1;
    if (armed) {
        auto *blaster = document.resourceAt(TILE_ID_BLASTER);
        view.activateTile(blaster);
        view.pDrag = blaster;
        view.dropItem(document.actorX, document.actorY, blaster);
        check(document.weapon, "original Yoda inventory handler must equip the blaster");
        for (int i = 0; i < document.animations.GetSize(); ++i)
            if (document.animations[i] == document.weapon) weaponIndex = static_cast<short>(i);
        check(weaponIndex >= 0, "Yoda weapon must reference the original animation table");
        document.weapon->runtimeWord = 19;
    } else {
        document.weapon = nullptr;
    }
    document.seed = -0x1234567;
    document.status = 42;
    document.band = 2;
    document.difficulty = 73;
    document.scale = 9;
    document.forceCharge = 7;
    document.blasterCharge = 19;
    document.blasterRifleCharge = 3;
    document.startSec = static_cast<LONG>(std::time(nullptr) - 45);
    document.words248.RemoveAll();
    document.words248.Add(25);
    document.words248.Add(75);
    document.activeZone->savedState[0] = -123;
    document.activeZone->savedState[3] = 456;
    document.activeZone->tiles[0][0][0] = 1;
    const auto zoneId = document.findZone(document.activeZone);
    auto &activeCell = document.worldCells[document.mapRow][document.mapColumn];
    check(activeCell.zoneId == zoneId, "Yoda player must occupy the saved map cell");
    activeCell.visited = 1;
    activeCell.field20 = 0x12345678;
    activeCell.field2C = -0x1234567;
    const auto savedCity = city_bytes(document);
    const auto savedWorld = world_bytes(document);
    const auto quests = words(document.questIds), used = words(document.usedRecs);
    const auto inventory = inventory_ids(document);
    const int actorX = document.actorX, actorY = document.actorY;
    const int column = document.mapColumn, row = document.mapRow;
    const int worldType = document.worldType, storage = document.state13240;
    const int record = document.recordIndex, finalPuzzle = document.finalPuzzleIndex;
    const std::string fixture =
        std::string(storage ? "city-" : "world-") + (armed ? "armed" : "unarmed");
    pickerPath = state / ("checked-" + fixture + ".wld");
    std::filesystem::remove(pickerPath);
    const auto saveBefore = std::time(nullptr);
    replay.message(view, WM_COMMAND, ID_FILE_SAVE);
    const auto saveAfter = std::time(nullptr);
    check(pickerCalls == 1 && document.mode == GAME_MODE_IDLE && !view.m_bBusy,
          "Yoda save must use the picker and restore gameplay mode");
    const auto saved = read_save(pickerPath);
    check(saved.size() > 9 + 12 + 4 * 42 + 100 * 42 &&
              std::equal(saved.begin(), saved.begin() + 9, "YODASAV44"),
          "Yoda save must retain the nine-byte signature and original map field widths");
    std::size_t offset = 9;
    check(read_value(saved, offset, 4) == static_cast<DWORD>(document.seed) &&
              read_value(saved, offset, 4) == static_cast<unsigned>(worldType) &&
              read_value(saved, offset, 4) == static_cast<unsigned>(storage),
          "Yoda header must retain four-byte seed, terrain and storage mode");
    for (const auto &ids : {quests, used}) {
        check(read_value(saved, offset, 2) == ids.size(), "Yoda saved quest-list count");
        for (auto id : ids)
            check(read_value(saved, offset, 2) == id, "Yoda saved quest ID");
    }
    check(savedCity.size() == 4 * 42 && savedWorld.size() == 100 * 42 &&
              offset + savedCity.size() <= saved.size() &&
              std::equal(savedCity.begin(), savedCity.end(), saved.begin() + offset),
          "Yoda city map must contain fifteen mixed Win32/short fields per cell");

    const auto tail = saved.size() - (armed ? 60 : 58);
    offset = tail - 4 - inventory.size() * 2 - 8;
    check(read_value(saved, offset, 4) == 0xffffffff &&
              read_value(saved, offset, 4) == 0xffffffff &&
              read_value(saved, offset, 4) == inventory.size(),
          "Yoda linked-zone terminator and inventory count must be four-byte values");
    for (auto id : inventory)
        check(read_value(saved, offset, 2) == static_cast<WORD>(id),
              "Yoda inventory must serialize tile IDs, not native pointers");
    check(offset == tail && read_value(saved, offset, 2) == static_cast<WORD>(zoneId) &&
              read_value(saved, offset, 4) == static_cast<unsigned>(column) &&
              read_value(saved, offset, 4) == static_cast<unsigned>(row) &&
              read_value(saved, offset, 2) == static_cast<WORD>(weaponIndex),
          "Yoda actor tail must retain short zone/weapon IDs and four-byte map coordinates");
    if (armed) check(read_value(saved, offset, 2) == 19, "Yoda equipped weapon runtime word");
    for (unsigned charge : {7, 19, 3})
        check(read_value(saved, offset, 2) == charge, "Yoda per-weapon charge word");
    for (int value : {actorX, actorY, 42, 2, 73})
        check(read_value(saved, offset, 4) == static_cast<unsigned>(value),
              "Yoda actor/status/difficulty fields must retain Win32 widths and order");
    const auto elapsedOffset = offset;
    const auto elapsed = static_cast<std::int32_t>(read_value(saved, offset, 4));
    check(elapsed >= document.startSec - saveAfter && elapsed <= document.startSec - saveBefore &&
              read_value(saved, offset, 4) == 9 && read_value(saved, offset, 2) == 2 &&
              read_value(saved, offset, 2) == 100 &&
              read_value(saved, offset, 4) == static_cast<unsigned>(record) &&
              read_value(saved, offset, 4) == static_cast<unsigned>(finalPuzzle) &&
              offset == saved.size(),
          "Yoda tail must preserve elapsed sign, scale, history summary and final quest IDs");
    replay.checkpoint(fixture.c_str(), ::GetDC(view.m_hWnd), &saved, elapsedOffset);

    pickerStatus = MFXPLAT_FILE_DIALOG_CANCELLED;
    replay.note("picker-cancelled");
    replay.message(view, WM_COMMAND, ID_FILE_SAVE);
    check(pickerCalls == 2 && document.mode == GAME_MODE_IDLE && !view.m_bBusy &&
              read_save(pickerPath) == saved,
          "cancelled Yoda save must preserve existing bytes and gameplay");
    pickerOpen = true;
    replay.message(view, WM_COMMAND, loadWorldCommand);
    check(pickerCalls == 3 && document.mode == GAME_MODE_IDLE && document.actorX == actorX &&
              document.actorY == actorY && city_bytes(document) == savedCity &&
              world_bytes(document) == savedWorld,
          "cancelled Yoda load must preserve both maps and actor state");

    pickerStatus = MFXPLAT_FILE_DIALOG_SELECTED;
    replay.note("mutate-live-state-then-load");
    document.actorX += TILE_PIXEL_SIZE;
    document.seed = 0;
    document.worldType = WORLD_TYPE_SNOW;
    document.state13240 = !storage;
    document.status = 3;
    document.band = 1;
    document.difficulty = 17;
    document.scale = 2;
    document.recordIndex = document.finalPuzzleIndex = -1;
    document.mapColumn = document.mapRow = 0;
    if (document.weapon) document.weapon->runtimeWord = 0;
    document.weapon = nullptr;
    document.forceCharge = document.blasterCharge = document.blasterRifleCharge = 0;
    document.words248.RemoveAll();
    activeCell.field20 = activeCell.field2C = 0;
    document.activeZone->savedState[0] = 0;
    document.activeZone->tiles[0][0][0] = 0;
    view.removeInventoryItem(document.resourceAt(TILE_ID_LOCATOR));
    const auto loadBefore = std::time(nullptr);
    replay.message(view, WM_COMMAND, loadWorldCommand);
    const auto loadAfter = std::time(nullptr);
    check(pickerCalls == 4 && document.mode == GAME_MODE_WORLD_START && document.busy == 1 &&
              view.nZone == zoneId && view.nStep == 0,
          "Yoda load must enter the original saved-world transition");
    check(document.seed == -0x1234567 && document.worldType == worldType &&
              document.state13240 == storage && document.actorX == actorX &&
              document.actorY == actorY && document.mapColumn == column && document.mapRow == row &&
              document.status == 42 && document.band == 2 && document.difficulty == 73 &&
              document.scale == 9 && city_bytes(document) == savedCity &&
              world_bytes(document) == savedWorld,
          "Yoda load must restore both original storage maps and actor scalars");
    check(document.forceCharge == 7 && document.blasterCharge == 19 &&
              document.blasterRifleCharge == 3 &&
              (!armed ? document.weapon == nullptr
                      : document.weapon == document.animations[weaponIndex] &&
                            document.weapon->runtimeWord == 19) &&
              inventory_ids(document) == inventory && words(document.questIds) == quests &&
              words(document.usedRecs) == used && document.recordIndex == record &&
              document.finalPuzzleIndex == finalPuzzle,
          "Yoda load must rebuild inventory, quest lists and equipped weapon state");
    check(document.startSec >= loadBefore - elapsed && document.startSec <= loadAfter - elapsed &&
              document.words248.GetSize() == 2 && document.words248[0] == 50 &&
              document.words248[1] == 50,
          "Yoda load must preserve original elapsed subtraction and averaged history");
    auto *restored = document.zoneAtIndex(static_cast<short>(zoneId));
    check(restored->savedState[0] == -123 && restored->savedState[3] == 456 &&
              restored->tiles[0][0][0] == 1,
          "Yoda load must restore visited-zone state and tile layers");
    enter_world(document, view, replay);
    check(document.activeZone == restored, "Yoda restored world must reenter the saved zone");
    pickerOpen = false;
    pickerPath = state / ("checked-" + fixture + "-resave.wld");
    std::filesystem::remove(pickerPath);
    replay.message(view, WM_COMMAND, ID_FILE_SAVE);
    check(pickerCalls == 5 && document.mode == GAME_MODE_IDLE,
          "Yoda restored world must accept another Save command");
    auto resaved = read_save(pickerPath);
    replay.checkpoint((fixture + "-resave").c_str(), ::GetDC(view.m_hWnd), &resaved, elapsedOffset);
    auto comparable = saved;
    check(resaved.size() == comparable.size(), "Yoda round trip must preserve stream length");
    std::fill_n(comparable.begin() + elapsedOffset, 4, 0);
    std::fill_n(resaved.begin() + elapsedOffset, 4, 0);
    check(resaved == comparable,
          "Yoda round-trip bytes must match apart from original elapsed-time sign reversal");

    const auto beforeFailure = read_save(pickerPath);
    pickerStatus = MFXPLAT_FILE_DIALOG_ERROR;
    replay.note("picker-error");
    replay.message(view, WM_COMMAND, ID_FILE_SAVE);
    check(pickerCalls == 6 && document.mode == GAME_MODE_IDLE && !view.m_bBusy &&
              read_save(pickerPath) == beforeFailure,
          "failed Yoda save picker must preserve gameplay and existing bytes");
    pickerOpen = true;
    replay.message(view, WM_COMMAND, loadWorldCommand);
    check(pickerCalls == 7 && document.mode == GAME_MODE_IDLE && !view.m_bBusy &&
              city_bytes(document) == savedCity && world_bytes(document) == savedWorld,
          "failed Yoda load picker must not reset either map");
    std::cout << "Yoda original save/load round-trip (" << fixture << "): " << saved.size()
              << " bytes.\n";
}

void check_gameplay(oda::Installation installation, const std::filesystem::path &state)
{
    MfxRuntimeScope files(installation.directory, state, "YODESK.EXE");
    std::ofstream output(state / "replay.txt", std::ios::binary | std::ios::trunc);
    ReplayCheckpoints replay(output);
    replay.baseline(installation);
    MfxResourceScope resources(std::move(installation.resources));
    MfxInitializeFonts();
    CDeskcppApp app;
    ApplicationLifetime lifetime{app};
    check(app.InitInstance(), "original Yoda gameplay application initialization failed");
    app.m_pMainWnd->UpdateWindow();
    auto *document = static_cast<CDeskcppDoc *>(app.m_pDocTemplate->m_pDoc);
    auto *frame = static_cast<CFrameWnd *>(app.m_pMainWnd);
    auto *view = static_cast<CDeskcppView *>(frame->GetActiveView());
    check(document && view && view->m_nInitialUpdateCount == 1,
          "Yoda gameplay check requires the original document/view graph");
    document->worldType = WORLD_TYPE_DESERT;
    document->keepTerrain = 1;
    replay.setting("difficulty", document->difficulty);
    replay.setting("world-size", document->worldSize);
    replay.setting("game-speed", document->gameSpeed);
    replay.setting("win-count", document->winCount);
    replay.setting("terrain", document->worldType);
    replay.setting("generation-seed", 0x1234);
    check(app.WriteProfileString("GameData", "Nevada0", "0") &&
              app.WriteProfileString("GameData", "Alaska0", "0") &&
              app.WriteProfileString("GameData", "Oregon0", "0"),
          "cannot establish empty Yoda replay history");
    replay.note("history-baseline Nevada0=0 Alaska0=0 Oregon0=0");
    replay.note("fixed-seed-world-entry");
    check(document->resetWorld(0x1234, 0), "original Yoda world generation failed");
    enter_world(*document, *view, replay);
    replay.checkpoint("world-entry", ::GetDC(view->m_hWnd));
    view->drawInformation(nullptr);
    check(MfxWriteDibBMP(::GetDC(view->m_hWnd), (state / "inventory.bmp").u8string().c_str()),
          "cannot capture original Yoda inventory labels");
    replay.message(*view, WM_TIMER, view->m_nTimer);
    check(document->actorAnim && document->heroFrame && document->mode == GAME_MODE_IDLE,
          "original Yoda idle tick must select the player's frame");
    const int actorX = document->actorX, actorY = document->actorY;
    replay.checkpoint("idle-player", ::GetDC(view->m_hWnd));
    replay.message(*view, WM_KEYDOWN, VK_UP, 1);
    replay.message(*view, WM_TIMER, view->m_nTimer);
    replay.message(*view, WM_KEYUP, VK_UP, 1);
    check(document->actorX == actorX && document->actorY == actorY - TILE_PIXEL_SIZE,
          "original Yoda keyboard/timer handlers must move the player one tile");
    replay.checkpoint("one-tile-move", ::GetDC(view->m_hWnd));
    save_roundtrip(*document, *view, state, false, replay);
    save_roundtrip(*document, *view, state, true, replay);
    ZoneHotspot *exit = nullptr;
    for (const auto &cell : document->cityCells) {
        auto *zone = document->zoneAtIndex(cell.zoneId);
        check(zone, "Yoda city fixture must retain each original zone");
        for (int i = 0; i < zone->objects.GetSize(); ++i) {
            auto *object = static_cast<ZoneHotspot *>(zone->objects[i]);
            if (object->type == ZOBJ_XWING_FROM_DAGOBAH && object->enabled) exit = object;
        }
    }
    replay.note("original-x-wing-exit");
    check(exit && view->useAlternateExit(exit) == 1 && document->state13240 == 0,
          "original Yoda X-Wing exit must restore the adventure-world storage");
    enter_world(*document, *view, replay);
    replay.checkpoint("adventure-entry", ::GetDC(view->m_hWnd));
    save_roundtrip(*document, *view, state, false, replay);
    save_roundtrip(*document, *view, state, true, replay);
    output.close();
}
} // namespace

int main(int argc, char **argv)
{
    try {
        if (argc != 3)
            throw std::runtime_error("Usage: oda-yodesk-check ORIGINAL_FOLDER STATE_FOLDER");
        if (AfxGetApp() || MfxRootWnd())
            throw std::runtime_error("An engine was initialized before selection");
        auto installation =
            oda::verify_installation(oda::Game::yodesk, std::filesystem::u8path(argv[1]));
        const auto state = std::filesystem::absolute(std::filesystem::u8path(argv[2]));
        const auto rejected_state = state / "unselected";
        {
            CWinApp other;
            if (oda::run_yoda(installation, rejected_state) != 1 || AfxGetApp() != &other ||
                std::filesystem::exists(rejected_state))
                throw std::runtime_error("Yoda startup stole another application's state");
        }
        if (oda::run_yoda(installation, installation.directory) != 1 || AfxGetApp() ||
            !MfxModulePath().empty())
            throw std::runtime_error("Failed startup retained engine state");
        const auto startup_state = state / "startup";
        const auto result = oda::run_yoda(installation, startup_state);
        if (!result && !std::filesystem::is_regular_file(startup_state / "YODESK.INI"))
            throw std::runtime_error("Runtime settings were not saved before scoped shutdown");
        if (!result) check_gameplay(std::move(installation), state);
        if (AfxGetApp() || MfxRootWnd() || !MfxModulePath().empty() || !MfxProfilePath().empty())
            throw std::runtime_error("Yoda runtime state survived scoped shutdown");
        if (!result && !std::filesystem::is_regular_file(state / "YODESK.INI"))
            throw std::runtime_error("Document settings were not saved before runtime teardown");
        return result;
    } catch (CException *error) {
        error->ReportError();
        delete error;
        std::cerr << "Yoda startup check failed with an MFC exception\n";
        return 1;
    } catch (const std::exception &error) {
        std::cerr << "Yoda startup check: " << error.what() << '\n';
        return 1;
    }
}
