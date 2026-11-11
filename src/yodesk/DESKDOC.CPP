// Origin: fn_00414f40, fn_00414fb0, fn_00414fc0, fn_00414fd0, fn_004150a0, fn_00415230, fn_00415640, fn_00415740, fn_004158e0, fn_00416330, fn_00416350, fn_00416900, fn_00416d20, fn_00417160, fn_00417270, fn_00417340, fn_00417480, fn_00417560, fn_00417650, fn_00417800, fn_004179c0, fn_00417cb0, fn_00417e90, fn_00417ff0, fn_004181a0, fn_00418340, fn_00418560, fn_00418750, fn_00418790, fn_00418820, fn_00418880, fn_004188e0, fn_004189b0, fn_00418a00, fn_00418a20, fn_00419430, fn_00419990, fn_00419b20, fn_0041a000, fn_0041a190, fn_0041a8a0, fn_0041a950, fn_0041a9d0, fn_0041c510, fn_0041c5d0, fn_0041c690, fn_0041c6d0, fn_0041c9e0, fn_0041cf00, fn_0041cf20, fn_0041d080, fn_0041d730, fn_0041e050, fn_0041e0c0, fn_0041e200, fn_0041e280, fn_0041e300, fn_0041e380, fn_0041e3f0, fn_0041e470, fn_0041e4e0, fn_0041e540, fn_0041e660, fn_0041e800, fn_0041e9a0, fn_0041ec80, fn_0041ee70, fn_0041eeb0, fn_0041ef10, fn_0041ef40, fn_0041f0a0, fn_0041f160, fn_0041f3f0, fn_0041f440, fn_0041f460, fn_0041f4b0, fn_0041f4d0, fn_0041f5a0, fn_0041f690, fn_00420100, fn_00420110, fn_00420f60, fn_00421220, fn_004214c0, fn_004217d0, fn_00421ae0, fn_00421b40
#include <afxwin.h>
#include <afxcoll.h>
#include <afxdlgs.h>
#if !_SPANISH
// Source-form hypothesis (English, zero-credit): the MFC extensions header
// sits in the precompiled include list, in AppWizard STDAFX order before
// afxcmn.h, instead of first arriving through DESKVIEW.H. Its inline
// bodies then add no front-end volume before the deferred COMDAT flushes.
#include <afxext.h>
#endif
#include <afxcmn.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "WORLD.H"
#include "DESKDOC.H"
#include "BMPDECL.H"
#include "TILE.H"
#include "ZENTITY.H"
#include "ITEMPLAC.H"
#include "MMX.H"
#include "WORLDGEN.H"
#include "DESKCPP.H"
#include "ZACTION.H"
#include <stdio.h>
#include "MAPCELL.H"
#include "DESKVIEW.H"
#include "WORLDDLG.H"
#include "BITMAP.H"
#include "PUZZLE.H"
#include "ANIM.H"
#include <ctype.h>
#include "ZONETYPE.H"
#include "RESOURCE.H"

#define ID_OPTIONS_SOUND  0x8000
#define ID_OPTIONS_MUSIC  0x8004
#define ID_NEW_WORLD      0x8008
#define ID_LOAD_GAME      0x800A
#define ID_REPLAY_WORLD   0x800B

#define SELECT_FINAL_RECORD 9999

// ==== DESKDOC.CPP prelude

// The authorized factory uses real lifetimes; marked field reservations
// remain unresolved and zero-credit. The constructor itself stays private.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseAdjacentTile002, symbolPhaseAdjacentTile003, symbolPhaseAdjacentTile004, symbolPhaseAdjacentTile005,
    symbolPhaseAdjacentTile006, symbolPhaseAdjacentTile007, symbolPhaseReadTiles000, symbolPhaseReadTiles001,
    symbolPhaseReadTiles002, symbolPhaseReadTiles003, symbolPhaseReadTiles004, symbolPhaseReadTiles005,
    symbolPhaseReadTiles006, symbolPhaseReadTiles007, symbolPhaseReadTiles008, symbolPhaseReadTiles009,
    symbolPhaseReadTiles010, symbolPhaseReadTiles011, symbolPhaseIcon00, symbolPhaseIcon01,
    symbolPhaseIcon02, symbolPhaseIcon03, symbolPhaseIcon04, symbolPhaseIcon05,
    symbolPhaseIcon06, symbolPhaseSlots000, symbolPhaseSlots001, symbolPhaseSlots002,
    symbolPhaseSlots003, symbolPhaseSlots004, symbolPhaseSlots005, symbolPhaseSlots006,
    symbolPhaseSlots007, symbolPhaseSlots008, symbolPhaseSlots009, symbolPhaseSlots010,
    symbolPhaseSlots011, symbolPhaseSlots012, symbolPhaseSlots013, symbolPhaseSlots014,
    symbolPhaseSlots015, symbolPhaseSlots016, symbolPhaseSlots017, symbolPhaseSlots018,
    symbolPhaseSlots019, symbolPhaseSlots020, symbolPhaseSlots021, symbolPhaseSlots022,
    symbolPhaseSlots023, symbolPhaseSlots024, symbolPhaseSlots025, symbolPhaseSlots026;
#else
extern int symbolPhaseMs1adjacentTile002, symbolPhaseMs1adjacentTile003, symbolPhaseMs1adjacentTile004, symbolPhaseMs1adjacentTile005,
    symbolPhaseMs1adjacentTile006, symbolPhaseMs1adjacentTile007, symbolPhaseMs1adjacentTile008, symbolPhaseMs1adjacentTile009,
    symbolPhaseMs1adjacentTile010, symbolPhaseMs1adjacentTile011, symbolPhaseMs1adjacentTile012, symbolPhaseMs1adjacentTile013,
    symbolPhaseMs1readTiles000, symbolPhaseMs1readTiles001, symbolPhaseMs1readTiles002, symbolPhaseMs1readTiles003,
    symbolPhaseMs1readTiles004, symbolPhaseMs1readTiles005, symbolPhaseMs1mapDisplay000, symbolPhaseMs1mapDisplay001,
    symbolPhaseMs1mapDisplay002, symbolPhaseMs1mapDisplay003, symbolPhaseMs1mapDisplay004, symbolPhaseMs1mapDisplay005,
    symbolPhaseMs1mapDisplay006, symbolPhaseMs1mapDisplay007, symbolPhaseMs1mapDisplay008, symbolPhaseMs1mapDisplay009,
    symbolPhaseMs1mapDisplay010, symbolPhaseMs1mapDisplay011, symbolPhaseMs1mapDisplay012, symbolPhaseMs1mapDisplay013,
    symbolPhaseMs1mapDisplay014, symbolPhaseMs1mapDisplay015, symbolPhaseMs1mapDisplay016, symbolPhaseMs1mapDisplay017,
    symbolPhaseMs1mapDisplay018, symbolPhaseMs1mapDisplay019, symbolPhaseMs1mapDisplay020, symbolPhaseMs1mapDisplay021,
    symbolPhaseMs1mapDisplay022, symbolPhaseMs1mapDisplay023, symbolPhaseMs1mapDisplay024, symbolPhaseMs1mapDisplay025,
    symbolPhaseMs1mapDisplay026, symbolPhaseMs1mapDisplay027, symbolPhaseMs1loadResourceSlots000, symbolPhaseMs1loadResourceSlots001,
    symbolPhaseMs1loadResourceSlots002, symbolPhaseMs1loadResourceSlots003, symbolPhaseMs1loadResourceSlots004, symbolPhaseMs1loadResourceSlots005;
#endif

IMPLEMENT_DYNCREATE(CDeskcppDoc, CDocument)

BEGIN_MESSAGE_MAP(CDeskcppDoc, CDocument)
    ON_COMMAND(ID_OPTIONS_SOUND, OnOptionsSound)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_SOUND, OnUpdateOptionsSound)
    ON_COMMAND(ID_OPTIONS_MUSIC, OnOptionsMusic)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_MUSIC, OnUpdateOptionsMusic)
    ON_COMMAND(ID_NEW_WORLD, OnNewWorld)
    ON_COMMAND(ID_FILE_SAVE, OnFileSave)
    ON_COMMAND(ID_LOAD_GAME, OnLoadGame)
    ON_COMMAND(ID_REPLAY_WORLD, OnReplayWorld)
    ON_UPDATE_COMMAND_UI(ID_FILE_SAVE, OnUpdateFileSave)
    ON_UPDATE_COMMAND_UI(ID_APP_EXIT, OnUpdateAppExit)
    ON_UPDATE_COMMAND_UI(ID_WINDOW_HIDEME, OnUpdateWindowHideme)
    ON_UPDATE_COMMAND_UI(ID_NEW_WORLD, OnUpdateNewWorld)
    ON_UPDATE_COMMAND_UI(ID_LOAD_GAME, OnUpdateLoadGame)
    ON_UPDATE_COMMAND_UI(ID_REPLAY_WORLD, OnUpdateReplayWorld)
END_MESSAGE_MAP()

// ==== GRIDALGO.CPP prelude

// Shared primitive-grid algorithms; original Yoda TU identity is unknown.

// ==== DOCRENDER.CPP prelude

// ==== WORLDGEN.CPP prelude

// ==== ZENTITY.CPP prelude

enum { ZoneTileLayers = ZONE_LAYER_COUNT };
enum {
    RegionInside = 0,
    RegionTop = 2,
    RegionBottom = 3,
    RegionLeft = 4,
    RegionRight = 5,
    RegionCorner = 99
};
#if _SPANISH
inline BOOL isTileGenTag(const char *tag);
#endif

// ==== ITEMS.CPP prelude
// ---- 0x414fd0 GRIDALGO.CPP
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts adjacentTile at cumulative phase +84 (recorded whole-TU path sweep);
// 83 since ITEMPLAC.H declares the default ItemPlacement constructor (+1);
// 81 since the isTileGenTag prototype above adds two symbols;
// 77 since DESKVIEW.H declares the inline GetDocument (whole-TU sweep 0..255).
// Never referenced, emits no code or storage.
// Round te-objat-1: 77 -> 72 since DESKVIEW.H declares objectAt (five symbols).
// ZONETYPE.H now supplies one former header-reservation slot.
// RESOURCE.H supplies one more in both releases.
#if _SPANISH
extern int symbolPhaseAdjacentTile002, symbolPhaseAdjacentTile003, symbolPhaseAdjacentTile004, symbolPhaseAdjacentTile005,
    symbolPhaseAdjacentTile006, symbolPhaseAdjacentTile007;
#else
// English Ms1: 78 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1adjacentTile002, symbolPhaseMs1adjacentTile003, symbolPhaseMs1adjacentTile004, symbolPhaseMs1adjacentTile005,
    symbolPhaseMs1adjacentTile006, symbolPhaseMs1adjacentTile007, symbolPhaseMs1adjacentTile008, symbolPhaseMs1adjacentTile009,
    symbolPhaseMs1adjacentTile010, symbolPhaseMs1adjacentTile011, symbolPhaseMs1adjacentTile012, symbolPhaseMs1adjacentTile013;
#endif

int CDeskcppDoc::adjacentTile(int column, int row, const short *grid)
{
    int left = 0, right = 0, up = 0, down = 0;

    if (column > 0)
        left = 1;
    if (column < WORLD_GRID_LAST)
        right = 1;
    if (row > 0)
        up = 1;
    if (row < WORLD_GRID_LAST)
        down = 1;

    if (left && grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_GATEWAY_PATH)
        return WORLD_GRID_DIR_WEST;
    if (right && grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_GATEWAY_PATH)
        return WORLD_GRID_DIR_EAST;
    if (up && grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_GATEWAY_PATH)
        return WORLD_GRID_DIR_NORTH;
    if (down && grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_GATEWAY_PATH)
        return WORLD_GRID_DIR_SOUTH;

    return WORLD_GRID_DIR_NONE;
}
// ---- 0x4150a0 DESKDOC.CPP
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts readTiles at cumulative phase +96 (recorded whole-TU path sweep).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseReadTiles000, symbolPhaseReadTiles001, symbolPhaseReadTiles002, symbolPhaseReadTiles003,
    symbolPhaseReadTiles004, symbolPhaseReadTiles005, symbolPhaseReadTiles006, symbolPhaseReadTiles007,
    symbolPhaseReadTiles008, symbolPhaseReadTiles009, symbolPhaseReadTiles010, symbolPhaseReadTiles011;
#else
// English Ms1: 6 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1readTiles000, symbolPhaseMs1readTiles001, symbolPhaseMs1readTiles002, symbolPhaseMs1readTiles003,
    symbolPhaseMs1readTiles004, symbolPhaseMs1readTiles005;
#endif

int CDeskcppDoc::readTiles(CFile *file, LONG chunkSize)
{
    int tileIndex;
    Tile *tile = NULL;
    int tileCount = chunkSize / (sizeof(tile->flags) + sizeof(tile->pixels));
    Tile *newTile = NULL;

    resources.SetSize(tileCount);
    for (tileIndex = 0; tileIndex < tileCount; tileIndex++)
    {
        TRY
        {
            tile = new Tile;
        }
        CATCH_ALL(e)
        {
            THROW_LAST();
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
        if (tile == NULL)
            return 0;
        resources[tileIndex] = tile;
    }
    for (tileIndex = 0; tileIndex < tileCount; tileIndex++)
    {
        tile = (Tile *)resources[tileIndex];
        file->Read(&tile->flags, sizeof(tile->flags));
        file->Read(tile->pixels, sizeof(tile->pixels));
    }
    return 1;
}
// ---- 0x415230 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseIcon00, symbolPhaseIcon01, symbolPhaseIcon02, symbolPhaseIcon03,
    symbolPhaseIcon04, symbolPhaseIcon05, symbolPhaseIcon06
// English count11; the following Slots block compensates these four.
    ;
#else
// English Ms1: 28 (recorded multi-target sweep; md-model-1 moved one to loadResourceSlots; Spanish unchanged).
extern int symbolPhaseMs1mapDisplay000, symbolPhaseMs1mapDisplay001, symbolPhaseMs1mapDisplay002, symbolPhaseMs1mapDisplay003,
    symbolPhaseMs1mapDisplay004, symbolPhaseMs1mapDisplay005, symbolPhaseMs1mapDisplay006, symbolPhaseMs1mapDisplay007,
    symbolPhaseMs1mapDisplay008, symbolPhaseMs1mapDisplay009, symbolPhaseMs1mapDisplay010, symbolPhaseMs1mapDisplay011,
    symbolPhaseMs1mapDisplay012, symbolPhaseMs1mapDisplay013, symbolPhaseMs1mapDisplay014, symbolPhaseMs1mapDisplay015,
    symbolPhaseMs1mapDisplay016, symbolPhaseMs1mapDisplay017, symbolPhaseMs1mapDisplay018, symbolPhaseMs1mapDisplay019,
    symbolPhaseMs1mapDisplay020, symbolPhaseMs1mapDisplay021, symbolPhaseMs1mapDisplay022, symbolPhaseMs1mapDisplay023,
    symbolPhaseMs1mapDisplay024, symbolPhaseMs1mapDisplay025, symbolPhaseMs1mapDisplay026, symbolPhaseMs1mapDisplay027;
#endif

// Return a cached overview-icon slot, or -1 for a cell without a usable zone.
// The original 957-byte primary excludes its separate compiler switch table.
int CDeskcppDoc::mapDisplay(int column, int row, int mapMode)
{
#if !_SPANISH
    // English Ms1: 4 unused locals (recorded multi-target sweep).
    int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03;
#endif
    short zoneId = worldCells[row][column].zoneId;
    int zoneType = worldCells[row][column].type;
#if !_SPANISH
    // English source-form hypothesis (md-model-1): the case-1 loop counter is
    // a C-style function-top local (for-init assignment below).
    int i;
#endif

    switch (zoneId) {
    case ZONE_ID_CITY_SOUTHWEST:
    case ZONE_ID_CITY_NORTHWEST:
    case ZONE_ID_CITY_NORTHEAST:
    case ZONE_ID_CITY_SOUTHEAST:
        return worldCells[row][column].visited == 0 ? MAP_ICON_HIDDEN : MAP_ICON_PLAIN;
    }

    if (zoneId >= 0) {
        short questStep = worldCells[row][column].questStep;
        short rewardTileId = worldCells[row][column].rewardTileId;
        int visited = worldCells[row][column].visited;
        int objectiveComplete = worldCells[row][column].objectiveComplete;
        int rewardComplete = worldCells[row][column].rewardComplete;
        int field2C = worldCells[row][column].field2C;

        switch (zoneType) {
        default:
            return MAP_ICON_NONE;

        case ZONE_TYPE_EMPTY:
            {
                if (visited == 0 && revealMap == 0)
                    return MAP_ICON_HIDDEN;
                if (rewardTileId >= 0)
                    return rewardComplete != 0 ? MAP_ICON_QUEST_DONE : MAP_ICON_QUEST;

                Zone *zone = reinterpret_cast<Zone *>(zones[zoneId]);
                if (zone->objects.GetSize() > 0) {
#if _SPANISH
                    for (int i = 0; i < zone->objects.GetSize(); ++i) {
#else
                    for (i = 0; i < zone->objects.GetSize(); ++i) {
#endif
                        ZoneHotspot *object = (ZoneHotspot *)zone->objects.GetAt(i);
                        if (object->type == ZOBJ_MAP_TRAVEL &&
                            (revealMap != 0 || object->enabled == 1))
                            return mapMode != 0 ? MAP_ICON_TRAVEL_TARGET : MAP_ICON_TRAVEL_POINT;
                    }
                }
                return MAP_ICON_PLAIN;
            }

        case ZONE_TYPE_BLOCKADE_NORTH:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_BLOCKADE_NORTH_DONE : MAP_ICON_BLOCKADE_NORTH;

        case ZONE_TYPE_BLOCKADE_SOUTH:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_BLOCKADE_SOUTH_DONE : MAP_ICON_BLOCKADE_SOUTH;

        case ZONE_TYPE_BLOCKADE_EAST:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_BLOCKADE_EAST_DONE : MAP_ICON_BLOCKADE_EAST;

        case ZONE_TYPE_BLOCKADE_WEST:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_BLOCKADE_WEST_DONE : MAP_ICON_BLOCKADE_WEST;

        case ZONE_TYPE_GATEWAY_START:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_GATEWAY_DONE : MAP_ICON_GATEWAY;

        case ZONE_TYPE_GATEWAY_END:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return objectiveComplete != 0 ? MAP_ICON_GATEWAY_DONE : MAP_ICON_GATEWAY;

        case ZONE_TYPE_GOAL:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            return rewardComplete != 0 && field2C != 0 ? MAP_ICON_GOAL_DONE : MAP_ICON_GOAL;

        case ZONE_TYPE_TOWN:
            return MAP_ICON_TOWN;

        case ZONE_TYPE_RESERVED:
            return MAP_ICON_PLAIN;

        case ZONE_TYPE_TRADE:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            if (questStep >= 0)
                return objectiveComplete != 0 && rewardComplete != 0 ? MAP_ICON_QUEST_DONE : MAP_ICON_QUEST;
            return MAP_ICON_PLAIN;

        case ZONE_TYPE_USE:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            if (questStep >= 0)
                return objectiveComplete != 0 && rewardComplete != 0 ? MAP_ICON_QUEST_DONE : MAP_ICON_QUEST;
            return MAP_ICON_PLAIN;

        case ZONE_TYPE_FIND:
            if (visited == 0 && revealMap == 0)
                return MAP_ICON_HIDDEN;
            if (rewardTileId >= 0)
                return rewardComplete != 0 ? MAP_ICON_QUEST_DONE : MAP_ICON_QUEST;
            return MAP_ICON_PLAIN;
        }
    }
    return MAP_ICON_NONE;
}
// ---- 0x415640 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseSlots000, symbolPhaseSlots001, symbolPhaseSlots002, symbolPhaseSlots003,
    symbolPhaseSlots004, symbolPhaseSlots005, symbolPhaseSlots006, symbolPhaseSlots007,
    symbolPhaseSlots008, symbolPhaseSlots009, symbolPhaseSlots010, symbolPhaseSlots011,
    symbolPhaseSlots012, symbolPhaseSlots013, symbolPhaseSlots014, symbolPhaseSlots015,
    symbolPhaseSlots016, symbolPhaseSlots017, symbolPhaseSlots018, symbolPhaseSlots019,
    symbolPhaseSlots020, symbolPhaseSlots021, symbolPhaseSlots022, symbolPhaseSlots023,
    symbolPhaseSlots024, symbolPhaseSlots025, symbolPhaseSlots026, symbolPhaseSlots027,
    symbolPhaseSlots028, symbolPhaseSlots029, symbolPhaseSlots030, symbolPhaseSlots031,
    symbolPhaseSlots032, symbolPhaseSlots033, symbolPhaseSlots034, symbolPhaseSlots035,
    symbolPhaseSlots036, symbolPhaseSlots037, symbolPhaseSlots038, symbolPhaseSlots039,
    symbolPhaseSlots040, symbolPhaseSlots041, symbolPhaseSlots042, symbolPhaseSlots043,
    symbolPhaseSlots044, symbolPhaseSlots045, symbolPhaseSlots046, symbolPhaseSlots047,
    symbolPhaseSlots048, symbolPhaseSlots049, symbolPhaseSlots050, symbolPhaseSlots051,
    symbolPhaseSlots052, symbolPhaseSlots053, symbolPhaseSlots054, symbolPhaseSlots055,
    symbolPhaseSlots056, symbolPhaseSlots057, symbolPhaseSlots058, symbolPhaseSlots059,
    symbolPhaseSlots060, symbolPhaseSlots061, symbolPhaseSlots062, symbolPhaseSlots063,
    symbolPhaseSlots064, symbolPhaseSlots065, symbolPhaseSlots066, symbolPhaseSlots067,
    symbolPhaseSlots068, symbolPhaseSlots069, symbolPhaseSlots070, symbolPhaseSlots071,
    symbolPhaseSlots072, symbolPhaseSlots073, symbolPhaseSlots074, symbolPhaseSlots075,
    symbolPhaseSlots076, symbolPhaseSlots077, symbolPhaseSlots078, symbolPhaseSlots079,
    symbolPhaseSlots080, symbolPhaseSlots081, symbolPhaseSlots082, symbolPhaseSlots083,
    symbolPhaseSlots084, symbolPhaseSlots085, symbolPhaseSlots086, symbolPhaseSlots087,
    symbolPhaseSlots088, symbolPhaseSlots089, symbolPhaseSlots090, symbolPhaseSlots091,
    symbolPhaseSlots092, symbolPhaseSlots093, symbolPhaseSlots094, symbolPhaseSlots095,
    symbolPhaseSlots096, symbolPhaseSlots097, symbolPhaseSlots098, symbolPhaseSlots099,
    symbolPhaseSlots100, symbolPhaseSlots101, symbolPhaseSlots102, symbolPhaseSlots103,
    symbolPhaseSlots104, symbolPhaseSlots105, symbolPhaseSlots106, symbolPhaseSlots107,
    symbolPhaseSlots108, symbolPhaseSlots109, symbolPhaseSlots110, symbolPhaseSlots111,
    symbolPhaseSlots112, symbolPhaseSlots113, symbolPhaseSlots114, symbolPhaseSlots115,
    symbolPhaseSlots116, symbolPhaseSlots117, symbolPhaseSlots118, symbolPhaseSlots119,
    symbolPhaseSlots120, symbolPhaseSlots121, symbolPhaseSlots122, symbolPhaseSlots123,
    symbolPhaseSlots124, symbolPhaseSlots125, symbolPhaseSlots126, symbolPhaseSlots127,
    symbolPhaseSlots128, symbolPhaseSlots129, symbolPhaseSlots130, symbolPhaseSlots131,
    symbolPhaseSlots132, symbolPhaseSlots133, symbolPhaseSlots134, symbolPhaseSlots135,
    symbolPhaseSlots136, symbolPhaseSlots137, symbolPhaseSlots138, symbolPhaseSlots139,
    symbolPhaseSlots140, symbolPhaseSlots141, symbolPhaseSlots142, symbolPhaseSlots143,
    symbolPhaseSlots144, symbolPhaseSlots145, symbolPhaseSlots146, symbolPhaseSlots147,
    symbolPhaseSlots148, symbolPhaseSlots149, symbolPhaseSlots150, symbolPhaseSlots151,
    symbolPhaseSlots152,
    symbolPhaseLoadResourceSlots000, symbolPhaseLoadResourceSlots001, symbolPhaseLoadResourceSlots002, symbolPhaseLoadResourceSlots003,
    symbolPhaseLoadResourceSlots004, symbolPhaseLoadResourceSlots005, symbolPhaseLoadResourceSlots006
// English count160 keeps the Icon/Slots pair total at171.
    , symbolPhaseLoadResourceSlots007, symbolPhaseLoadResourceSlots008,
    symbolPhaseLoadResourceSlots009, symbolPhaseLoadResourceSlots010
    ;
#else
// English Ms1: 139 (recorded multi-target sweep plus one from md-model-1; Spanish unchanged).
extern int symbolPhaseMs1loadResourceSlots000, symbolPhaseMs1loadResourceSlots001, symbolPhaseMs1loadResourceSlots002, symbolPhaseMs1loadResourceSlots003,
    symbolPhaseMs1loadResourceSlots004, symbolPhaseMs1loadResourceSlots005, symbolPhaseMs1loadResourceSlots006, symbolPhaseMs1loadResourceSlots007,
    symbolPhaseMs1loadResourceSlots008, symbolPhaseMs1loadResourceSlots009, symbolPhaseMs1loadResourceSlots010, symbolPhaseMs1loadResourceSlots011,
    symbolPhaseMs1loadResourceSlots012, symbolPhaseMs1loadResourceSlots013, symbolPhaseMs1loadResourceSlots014, symbolPhaseMs1loadResourceSlots015,
    symbolPhaseMs1loadResourceSlots016, symbolPhaseMs1loadResourceSlots017, symbolPhaseMs1loadResourceSlots018, symbolPhaseMs1loadResourceSlots019,
    symbolPhaseMs1loadResourceSlots020, symbolPhaseMs1loadResourceSlots021, symbolPhaseMs1loadResourceSlots022, symbolPhaseMs1loadResourceSlots023,
    symbolPhaseMs1loadResourceSlots024, symbolPhaseMs1loadResourceSlots025, symbolPhaseMs1loadResourceSlots026, symbolPhaseMs1loadResourceSlots027,
    symbolPhaseMs1loadResourceSlots028, symbolPhaseMs1loadResourceSlots029, symbolPhaseMs1loadResourceSlots030, symbolPhaseMs1loadResourceSlots031,
    symbolPhaseMs1loadResourceSlots032, symbolPhaseMs1loadResourceSlots033, symbolPhaseMs1loadResourceSlots034, symbolPhaseMs1loadResourceSlots035,
    symbolPhaseMs1loadResourceSlots036, symbolPhaseMs1loadResourceSlots037, symbolPhaseMs1loadResourceSlots038, symbolPhaseMs1loadResourceSlots039,
    symbolPhaseMs1loadResourceSlots040, symbolPhaseMs1loadResourceSlots041, symbolPhaseMs1loadResourceSlots042, symbolPhaseMs1loadResourceSlots043,
    symbolPhaseMs1loadResourceSlots044, symbolPhaseMs1loadResourceSlots045, symbolPhaseMs1loadResourceSlots046, symbolPhaseMs1loadResourceSlots047,
    symbolPhaseMs1loadResourceSlots048, symbolPhaseMs1loadResourceSlots049, symbolPhaseMs1loadResourceSlots050, symbolPhaseMs1loadResourceSlots051,
    symbolPhaseMs1loadResourceSlots052, symbolPhaseMs1loadResourceSlots053, symbolPhaseMs1loadResourceSlots054, symbolPhaseMs1loadResourceSlots055,
    symbolPhaseMs1loadResourceSlots056, symbolPhaseMs1loadResourceSlots057, symbolPhaseMs1loadResourceSlots058, symbolPhaseMs1loadResourceSlots059,
    symbolPhaseMs1loadResourceSlots060, symbolPhaseMs1loadResourceSlots061, symbolPhaseMs1loadResourceSlots062, symbolPhaseMs1loadResourceSlots063,
    symbolPhaseMs1loadResourceSlots064, symbolPhaseMs1loadResourceSlots065, symbolPhaseMs1loadResourceSlots066, symbolPhaseMs1loadResourceSlots067,
    symbolPhaseMs1loadResourceSlots068, symbolPhaseMs1loadResourceSlots069, symbolPhaseMs1loadResourceSlots070, symbolPhaseMs1loadResourceSlots071,
    symbolPhaseMs1loadResourceSlots072, symbolPhaseMs1loadResourceSlots073, symbolPhaseMs1loadResourceSlots074, symbolPhaseMs1loadResourceSlots075,
    symbolPhaseMs1loadResourceSlots076, symbolPhaseMs1loadResourceSlots077, symbolPhaseMs1loadResourceSlots078, symbolPhaseMs1loadResourceSlots079,
    symbolPhaseMs1loadResourceSlots080, symbolPhaseMs1loadResourceSlots081, symbolPhaseMs1loadResourceSlots082, symbolPhaseMs1loadResourceSlots083,
    symbolPhaseMs1loadResourceSlots084, symbolPhaseMs1loadResourceSlots085, symbolPhaseMs1loadResourceSlots086, symbolPhaseMs1loadResourceSlots087,
    symbolPhaseMs1loadResourceSlots088, symbolPhaseMs1loadResourceSlots089, symbolPhaseMs1loadResourceSlots090, symbolPhaseMs1loadResourceSlots091,
    symbolPhaseMs1loadResourceSlots092, symbolPhaseMs1loadResourceSlots093, symbolPhaseMs1loadResourceSlots094, symbolPhaseMs1loadResourceSlots095,
    symbolPhaseMs1loadResourceSlots096, symbolPhaseMs1loadResourceSlots097, symbolPhaseMs1loadResourceSlots098, symbolPhaseMs1loadResourceSlots099,
    symbolPhaseMs1loadResourceSlots100, symbolPhaseMs1loadResourceSlots101, symbolPhaseMs1loadResourceSlots102, symbolPhaseMs1loadResourceSlots103,
    symbolPhaseMs1loadResourceSlots104, symbolPhaseMs1loadResourceSlots105, symbolPhaseMs1loadResourceSlots106, symbolPhaseMs1loadResourceSlots107,
    symbolPhaseMs1loadResourceSlots108, symbolPhaseMs1loadResourceSlots109, symbolPhaseMs1loadResourceSlots110, symbolPhaseMs1loadResourceSlots111,
    symbolPhaseMs1loadResourceSlots112, symbolPhaseMs1loadResourceSlots113, symbolPhaseMs1loadResourceSlots114, symbolPhaseMs1loadResourceSlots115,
    symbolPhaseMs1loadResourceSlots116, symbolPhaseMs1loadResourceSlots117, symbolPhaseMs1loadResourceSlots118, symbolPhaseMs1loadResourceSlots119,
    symbolPhaseMs1loadResourceSlots120, symbolPhaseMs1loadResourceSlots121, symbolPhaseMs1loadResourceSlots122, symbolPhaseMs1loadResourceSlots123,
    symbolPhaseMs1loadResourceSlots124, symbolPhaseMs1loadResourceSlots125, symbolPhaseMs1loadResourceSlots126, symbolPhaseMs1loadResourceSlots127,
    symbolPhaseMs1loadResourceSlots128, symbolPhaseMs1loadResourceSlots129, symbolPhaseMs1loadResourceSlots130, symbolPhaseMs1loadResourceSlots131,
    symbolPhaseMs1loadResourceSlots132, symbolPhaseMs1loadResourceSlots133, symbolPhaseMs1loadResourceSlots134, symbolPhaseMs1loadResourceSlots135,
    symbolPhaseMs1loadResourceSlots136, symbolPhaseMs1loadResourceSlots137,
    // md-model-1: one moved here from mapDisplay's before block.
    symbolPhaseMs1loadResourceSlots138;
#endif

void CDeskcppDoc::loadResourceSlots()
{
    overviewSprites[MAP_ICON_PLAIN] = resources[TILE_ID_MAP_PLAIN];
    overviewSprites[MAP_ICON_TOWN] = resources[TILE_ID_MAP_TOWN];
    overviewSprites[MAP_ICON_QUEST] = resources[TILE_ID_MAP_QUEST];
    overviewSprites[MAP_ICON_QUEST_DONE] = resources[TILE_ID_MAP_QUEST_DONE];
    overviewSprites[MAP_ICON_GATEWAY] = resources[TILE_ID_MAP_GATEWAY];
    overviewSprites[MAP_ICON_GATEWAY_DONE] = resources[TILE_ID_MAP_GATEWAY_DONE];
    overviewSprites[MAP_ICON_BLOCKADE_NORTH] = resources[TILE_ID_MAP_BLOCKADE_NORTH];
    overviewSprites[MAP_ICON_BLOCKADE_SOUTH] = resources[TILE_ID_MAP_BLOCKADE_SOUTH];
    overviewSprites[MAP_ICON_BLOCKADE_WEST] = resources[TILE_ID_MAP_BLOCKADE_WEST];
    overviewSprites[MAP_ICON_BLOCKADE_EAST] = resources[TILE_ID_MAP_BLOCKADE_EAST];
    overviewSprites[MAP_ICON_BLOCKADE_NORTH_DONE] = resources[TILE_ID_MAP_BLOCKADE_NORTH_DONE];
    overviewSprites[MAP_ICON_BLOCKADE_SOUTH_DONE] = resources[TILE_ID_MAP_BLOCKADE_SOUTH_DONE];
    overviewSprites[MAP_ICON_BLOCKADE_WEST_DONE] = resources[TILE_ID_MAP_BLOCKADE_WEST_DONE];
    overviewSprites[MAP_ICON_BLOCKADE_EAST_DONE] = resources[TILE_ID_MAP_BLOCKADE_EAST_DONE];
    overviewSprites[MAP_ICON_GOAL_DONE] = resources[TILE_ID_MAP_GOAL_DONE];
    overviewSprites[MAP_ICON_PLAYER] = resources[TILE_ID_MAP_PLAYER];
    overviewSprites[MAP_ICON_GOAL] = resources[TILE_ID_MAP_GOAL];
    overviewSprites[MAP_ICON_HIDDEN] = resources[TILE_ID_MAP_HIDDEN];
    overviewSprites[MAP_ICON_TRAVEL_TARGET] = resources[TILE_ID_MAP_TRAVEL_TARGET];
    overviewSprites[MAP_ICON_TRAVEL_POINT] = resources[TILE_ID_MAP_TRAVEL_POINT];
}
// ---- 0x415740 DOCRENDER.CPP
void CDeskcppDoc::redrawActor()
{
    if (actorGuard != 0 || !bitmap || !activeZone || !actorAnim || !heroFrame)
        return;

    int pixelX = actorX;
    int pixelY = actorY;
    short column = actorX / TILE_PIXEL_SIZE;
    short row = actorY / TILE_PIXEL_SIZE;
    short tileId;
    Tile *tile;

    tileId = activeZone->cell(column, row, 0);
    if (tileId >= 0)
    {
        tile = (Tile *)resources[tileId];
        bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
    }

    tileId = activeZone->cell(column, row, 1);
    if (tileId >= 0)
    {
        tile = (Tile *)resources[tileId];
        if (tile->flags & TILE_FLAG_TRANSPARENT)
            bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
        else
            bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
    }

    if (!hideHero)
        bitmap->copyTransparent(heroFrame->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);

    tileId = activeZone->cell(column, row, 2);
    if (tileId >= 0)
    {
        tile = (Tile *)resources[tileId];
        if (tile->flags & TILE_FLAG_TRANSPARENT)
            bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
        else
            bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
    }
}
// ---- 0x4158e0 DESKDOC.CPP

// User-authorized original palette data: VA0x457298, file348312, 1024 bytes.
// SHA256 b166df2c48677f40ea548acda1930bfc6522eeb6cedbe76f037287c4f166d941.
// RGBQUAD components are blue, green, red, reserved; zero body/function credit.
RGBQUAD gamePalette[DIB_COLOR_COUNT] = {
    {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0xFF, 0xFF, 0x8B, 0x00}, {0xC3, 0xCF, 0x4B, 0x00},
    {0x8B, 0xA3, 0x1B, 0x00}, {0x57, 0x77, 0x00, 0x00}, {0x8B, 0xA3, 0x1B, 0x00}, {0xC3, 0xCF, 0x4B, 0x00},
    {0xFB, 0xFB, 0xFB, 0x00}, {0xEB, 0xE7, 0xE7, 0x00}, {0xDB, 0xD3, 0xD3, 0x00}, {0xCB, 0xC3, 0xC3, 0x00},
    {0xBB, 0xB3, 0xB3, 0x00}, {0xAB, 0xA3, 0xA3, 0x00}, {0x9B, 0x8F, 0x8F, 0x00}, {0x8B, 0x7F, 0x7F, 0x00},
    {0x7B, 0x6F, 0x6F, 0x00}, {0x67, 0x5B, 0x5B, 0x00}, {0x57, 0x4B, 0x4B, 0x00}, {0x47, 0x3B, 0x3B, 0x00},
    {0x33, 0x2B, 0x2B, 0x00}, {0x23, 0x1B, 0x1B, 0x00}, {0x13, 0x0F, 0x0F, 0x00}, {0x00, 0x00, 0x00, 0x00},
    {0x00, 0xC7, 0x43, 0x00}, {0x00, 0xB7, 0x43, 0x00}, {0x00, 0xAB, 0x3F, 0x00}, {0x00, 0x9F, 0x3F, 0x00},
    {0x00, 0x93, 0x3F, 0x00}, {0x00, 0x87, 0x3B, 0x00}, {0x00, 0x7B, 0x37, 0x00}, {0x00, 0x6F, 0x33, 0x00},
    {0x00, 0x63, 0x33, 0x00}, {0x00, 0x53, 0x2B, 0x00}, {0x00, 0x47, 0x27, 0x00}, {0x00, 0x3B, 0x23, 0x00},
    {0x00, 0x2F, 0x1B, 0x00}, {0x00, 0x23, 0x13, 0x00}, {0x00, 0x17, 0x0F, 0x00}, {0x00, 0x0B, 0x07, 0x00},
    {0x4B, 0x7B, 0xBB, 0x00}, {0x43, 0x73, 0xB3, 0x00}, {0x43, 0x6B, 0xAB, 0x00}, {0x3B, 0x63, 0xA3, 0x00},
    {0x3B, 0x63, 0x9B, 0x00}, {0x33, 0x5B, 0x93, 0x00}, {0x33, 0x5B, 0x8B, 0x00}, {0x2B, 0x53, 0x83, 0x00},
    {0x2B, 0x4B, 0x73, 0x00}, {0x23, 0x4B, 0x6B, 0x00}, {0x23, 0x43, 0x5F, 0x00}, {0x1B, 0x3B, 0x53, 0x00},
    {0x1B, 0x37, 0x47, 0x00}, {0x1B, 0x33, 0x43, 0x00}, {0x13, 0x2B, 0x3B, 0x00}, {0x0B, 0x23, 0x2B, 0x00},
    {0xD7, 0xFF, 0xFF, 0x00}, {0xBB, 0xEF, 0xEF, 0x00}, {0xA3, 0xDF, 0xDF, 0x00}, {0x8B, 0xCF, 0xCF, 0x00},
    {0x77, 0xC3, 0xC3, 0x00}, {0x63, 0xB3, 0xB3, 0x00}, {0x53, 0xA3, 0xA3, 0x00}, {0x43, 0x93, 0x93, 0x00},
    {0x33, 0x87, 0x87, 0x00}, {0x27, 0x77, 0x77, 0x00}, {0x1B, 0x67, 0x67, 0x00}, {0x13, 0x5B, 0x5B, 0x00},
    {0x0B, 0x4B, 0x4B, 0x00}, {0x07, 0x3B, 0x3B, 0x00}, {0x00, 0x2B, 0x2B, 0x00}, {0x00, 0x1F, 0x1F, 0x00},
    {0xDB, 0xEB, 0xFB, 0x00}, {0xD3, 0xE3, 0xFB, 0x00}, {0xC3, 0xDB, 0xFB, 0x00}, {0xBB, 0xD3, 0xFB, 0x00},
    {0xB3, 0xCB, 0xFB, 0x00}, {0xA3, 0xC3, 0xFB, 0x00}, {0x9B, 0xBB, 0xFB, 0x00}, {0x8F, 0xB7, 0xFB, 0x00},
    {0x83, 0xB3, 0xF7, 0x00}, {0x73, 0xA7, 0xFB, 0x00}, {0x63, 0x9B, 0xFB, 0x00}, {0x5B, 0x93, 0xF3, 0x00},
    {0x5B, 0x8B, 0xEB, 0x00}, {0x53, 0x8B, 0xDB, 0x00}, {0x53, 0x83, 0xD3, 0x00}, {0x4B, 0x7B, 0xCB, 0x00},
    {0x9B, 0xC7, 0xFF, 0x00}, {0x8F, 0xB7, 0xF7, 0x00}, {0x87, 0xB3, 0xEF, 0x00}, {0x7F, 0xA7, 0xF3, 0x00},
    {0x73, 0x9F, 0xEF, 0x00}, {0x53, 0x83, 0xCF, 0x00}, {0x3B, 0x6B, 0xB3, 0x00}, {0x2F, 0x5B, 0xA3, 0x00},
    {0x23, 0x4F, 0x93, 0x00}, {0x1B, 0x43, 0x83, 0x00}, {0x13, 0x3B, 0x77, 0x00}, {0x0B, 0x2F, 0x67, 0x00},
    {0x07, 0x27, 0x57, 0x00}, {0x00, 0x1B, 0x47, 0x00}, {0x00, 0x13, 0x37, 0x00}, {0x00, 0x0F, 0x2B, 0x00},
    {0xFB, 0xFB, 0xE7, 0x00}, {0xF3, 0xF3, 0xD3, 0x00}, {0xEB, 0xE7, 0xC7, 0x00}, {0xE3, 0xDF, 0xB7, 0x00},
    {0xDB, 0xD7, 0xA7, 0x00}, {0xD3, 0xCF, 0x97, 0x00}, {0xCB, 0xC7, 0x8B, 0x00}, {0xC3, 0xBB, 0x7F, 0x00},
    {0xBB, 0xB3, 0x73, 0x00}, {0xAF, 0xA7, 0x63, 0x00}, {0x9B, 0x93, 0x47, 0x00}, {0x87, 0x7B, 0x33, 0x00},
    {0x6F, 0x67, 0x1F, 0x00}, {0x5B, 0x53, 0x0F, 0x00}, {0x47, 0x43, 0x00, 0x00}, {0x37, 0x33, 0x00, 0x00},
    {0xFF, 0xF7, 0xF7, 0x00}, {0xEF, 0xDF, 0xDF, 0x00}, {0xDF, 0xC7, 0xC7, 0x00}, {0xCF, 0xB3, 0xB3, 0x00},
    {0xBF, 0x9F, 0x9F, 0x00}, {0xB3, 0x8B, 0x8B, 0x00}, {0xA3, 0x7B, 0x7B, 0x00}, {0x93, 0x6B, 0x6B, 0x00},
    {0x83, 0x57, 0x57, 0x00}, {0x73, 0x4B, 0x4B, 0x00}, {0x67, 0x3B, 0x3B, 0x00}, {0x57, 0x2F, 0x2F, 0x00},
    {0x47, 0x27, 0x27, 0x00}, {0x37, 0x1B, 0x1B, 0x00}, {0x27, 0x13, 0x13, 0x00}, {0x1B, 0x0B, 0x0B, 0x00},
    {0xF7, 0xB3, 0x37, 0x00}, {0xE7, 0x93, 0x07, 0x00}, {0xFB, 0x53, 0x0B, 0x00}, {0xFB, 0x00, 0x00, 0x00},
    {0xCB, 0x00, 0x00, 0x00}, {0x9F, 0x00, 0x00, 0x00}, {0x6F, 0x00, 0x00, 0x00}, {0x43, 0x00, 0x00, 0x00},
    {0xBF, 0xBB, 0xFB, 0x00}, {0x8F, 0x8B, 0xFB, 0x00}, {0x5F, 0x5B, 0xFB, 0x00}, {0x93, 0xBB, 0xFF, 0x00},
    {0x5F, 0x97, 0xF7, 0x00}, {0x3B, 0x7B, 0xEF, 0x00}, {0x23, 0x63, 0xC3, 0x00}, {0x13, 0x53, 0xB3, 0x00},
    {0x00, 0x00, 0xFF, 0x00}, {0x00, 0x00, 0xEF, 0x00}, {0x00, 0x00, 0xE3, 0x00}, {0x00, 0x00, 0xD3, 0x00},
    {0x00, 0x00, 0xC3, 0x00}, {0x00, 0x00, 0xB7, 0x00}, {0x00, 0x00, 0xA7, 0x00}, {0x00, 0x00, 0x9B, 0x00},
    {0x00, 0x00, 0x8B, 0x00}, {0x00, 0x00, 0x7F, 0x00}, {0x00, 0x00, 0x6F, 0x00}, {0x00, 0x00, 0x63, 0x00},
    {0x00, 0x00, 0x53, 0x00}, {0x00, 0x00, 0x47, 0x00}, {0x00, 0x00, 0x37, 0x00}, {0x00, 0x00, 0x2B, 0x00},
    {0x00, 0xFF, 0xFF, 0x00}, {0x00, 0xE3, 0xF7, 0x00}, {0x00, 0xCF, 0xF3, 0x00}, {0x00, 0xB7, 0xEF, 0x00},
    {0x00, 0xA3, 0xEB, 0x00}, {0x00, 0x8B, 0xE7, 0x00}, {0x00, 0x77, 0xDF, 0x00}, {0x00, 0x63, 0xDB, 0x00},
    {0x00, 0x4F, 0xD7, 0x00}, {0x00, 0x3F, 0xD3, 0x00}, {0x00, 0x2F, 0xCF, 0x00}, {0x97, 0xFF, 0xFF, 0x00},
    {0x83, 0xDF, 0xEF, 0x00}, {0x73, 0xC3, 0xDF, 0x00}, {0x5F, 0xA7, 0xCF, 0x00}, {0x53, 0x8B, 0xC3, 0x00},
    {0x2B, 0x2B, 0x00, 0x00}, {0x23, 0x23, 0x00, 0x00}, {0x1B, 0x1B, 0x00, 0x00}, {0x13, 0x13, 0x00, 0x00},
    {0xFF, 0x0B, 0x00, 0x00}, {0xFF, 0x00, 0x4B, 0x00}, {0xFF, 0x00, 0xA3, 0x00}, {0xFF, 0x00, 0xFF, 0x00},
    {0x00, 0xFF, 0x00, 0x00}, {0x00, 0x4B, 0x00, 0x00}, {0xFF, 0xFF, 0x00, 0x00}, {0xFF, 0x33, 0x2F, 0x00},
    {0x00, 0x00, 0xFF, 0x00}, {0x00, 0x1F, 0x97, 0x00}, {0xDF, 0x00, 0xFF, 0x00}, {0x73, 0x00, 0x77, 0x00},
    {0x6B, 0x7B, 0xC3, 0x00}, {0x57, 0x57, 0xAB, 0x00}, {0x57, 0x47, 0x93, 0x00}, {0x53, 0x37, 0x7F, 0x00},
    {0x4F, 0x27, 0x67, 0x00}, {0x47, 0x1B, 0x4F, 0x00}, {0x3B, 0x13, 0x3B, 0x00}, {0x27, 0x77, 0x77, 0x00},
    {0x23, 0x73, 0x73, 0x00}, {0x1F, 0x6F, 0x6F, 0x00}, {0x1B, 0x6B, 0x6B, 0x00}, {0x1B, 0x67, 0x67, 0x00},
    {0x1B, 0x6B, 0x6B, 0x00}, {0x1F, 0x6F, 0x6F, 0x00}, {0x23, 0x73, 0x73, 0x00}, {0x27, 0x77, 0x77, 0x00},
    {0xFF, 0xFF, 0xEF, 0x00}, {0xF7, 0xF7, 0xDB, 0x00}, {0xF3, 0xEF, 0xCB, 0x00}, {0xEF, 0xEB, 0xBB, 0x00},
    {0xF3, 0xEF, 0xCB, 0x00}, {0xE7, 0x93, 0x07, 0x00}, {0xE7, 0x97, 0x0F, 0x00}, {0xEB, 0x9F, 0x17, 0x00},
    {0xEF, 0xA3, 0x23, 0x00}, {0xF3, 0xAB, 0x2B, 0x00}, {0xF7, 0xB3, 0x37, 0x00}, {0xEF, 0xA7, 0x27, 0x00},
    {0xEB, 0x9F, 0x1B, 0x00}, {0xE7, 0x97, 0x0F, 0x00}, {0x0B, 0xCB, 0xFB, 0x00}, {0x0B, 0xA3, 0xFB, 0x00},
    {0x0B, 0x73, 0xFB, 0x00}, {0x0B, 0x4B, 0xFB, 0x00}, {0x0B, 0x23, 0xFB, 0x00}, {0x0B, 0x73, 0xFB, 0x00},
    {0x00, 0x13, 0x93, 0x00}, {0x00, 0x0B, 0xD3, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x00, 0x00}, {0xFF, 0xFF, 0xFF, 0x00}
};

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseSlots027, symbolPhaseSlots028, symbolPhaseSlots029, symbolPhaseSlots030,
    symbolPhaseSlots031, symbolPhaseSlots032, symbolPhaseSlots033, symbolPhaseSlots034,
    symbolPhaseSlots035, symbolPhaseSlots036, symbolPhaseSlots037, symbolPhaseSlots038,
    symbolPhaseSlots039, symbolPhaseSlots040, symbolPhaseSlots041, symbolPhaseSlots042,
    symbolPhaseSlots043;
#else
extern int symbolPhaseMs1loadResourceSlots006, symbolPhaseMs1loadResourceSlots007, symbolPhaseMs1loadResourceSlots008, symbolPhaseMs1loadResourceSlots009,
    symbolPhaseMs1loadResourceSlots010, symbolPhaseMs1loadResourceSlots011, symbolPhaseMs1loadResourceSlots012, symbolPhaseMs1loadResourceSlots013,
    symbolPhaseMs1loadResourceSlots014, symbolPhaseMs1loadResourceSlots015, symbolPhaseMs1loadResourceSlots016, symbolPhaseMs1loadResourceSlots017,
    symbolPhaseMs1loadResourceSlots018, symbolPhaseMs1loadResourceSlots019, symbolPhaseMs1loadResourceSlots020, symbolPhaseMs1loadResourceSlots021,
    symbolPhaseMs1loadResourceSlots022;
#endif

// Native probe: 2631 bytes as original, but VA0x4155e0 versus0x4158e0;
// source-first only: placement, instruction scheduling and relocations differ.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts CDeskcppDoc at cumulative phase +116 (recorded whole-TU path sweep).
// Never referenced, emits no code or storage.
extern int symbolPhaseCDeskcppDoc000, symbolPhaseCDeskcppDoc001, symbolPhaseCDeskcppDoc002, symbolPhaseCDeskcppDoc003,
    symbolPhaseCDeskcppDoc004, symbolPhaseCDeskcppDoc005, symbolPhaseCDeskcppDoc006, symbolPhaseCDeskcppDoc007,
    symbolPhaseCDeskcppDoc008;

CDeskcppDoc::CDeskcppDoc()
{
    g_pDoc = this;
    revealMap = 0;
    busy = 0;
    noPrompt = 0;
    result = 0;
    musicEnabled = 1;
    endState = 0;
    soundEnabled = 1;
    scoreDifficulty = difficulty = 50;
    winCount = 0;
    lastScore = highScore = 0;
    lossCount = 0;
    gameSpeed = 140;
    worldSize = 2;
    worldType = WORLD_TYPE_DESERT;
    questPick = -1;
    m_state11844 = 0;
    m_state13220 = -1;
    keepTerrain = 0;
    m_state13236 = -1;

    CWinApp *app = AfxGetApp();
    if (app != NULL) {
        soundEnabled = app->GetProfileInt("OPTIONS", "PlaySound", 1);
        musicEnabled = app->GetProfileInt("OPTIONS", "PlayMusic", 1);
        scoreDifficulty = difficulty =
            app->GetProfileInt("OPTIONS", "Difficulty", 50);
        gameSpeed = app->GetProfileInt("OPTIONS", "GameSpeed", 140);
        winCount = app->GetProfileInt("OPTIONS", "Count", 0);
        highScore = app->GetProfileInt("OPTIONS", "HScore", 0);
        lastScore = app->GetProfileInt("OPTIONS", "LScore", 0);
        lossCount = app->GetProfileInt("OPTIONS", "LCount", 0);
        worldSize = app->GetProfileInt("OPTIONS", "WorldSize", 2);
        worldType = app->GetProfileInt("OPTIONS", "Terrain", WORLD_TYPE_DESERT);
        if (gameSpeed < 95)
            gameSpeed = 95;
        if (gameSpeed > 185)
            gameSpeed = 185;
        mciMode = ((CDeskcppApp *)app)->m_mci;
    }

    if (winCount != 5 && winCount != 10 && winCount != 15) {
        switch (worldType) {
        case WORLD_TYPE_DESERT:
            if (rand() % 2 == 0)
                worldType = WORLD_TYPE_FOREST;
            else
                worldType = WORLD_TYPE_SNOW;
            break;
        case WORLD_TYPE_SNOW:
            if (rand() % 2)
                worldType = WORLD_TYPE_DESERT;
            else
                worldType = WORLD_TYPE_FOREST;
            break;
        case WORLD_TYPE_FOREST:
            if (rand() % 2)
                worldType = WORLD_TYPE_SNOW;
            else
                worldType = WORLD_TYPE_DESERT;
            break;
        }
    } else {
        switch (worldType) {
        case WORLD_TYPE_DESERT:
            worldType = WORLD_TYPE_FOREST;
            break;
        case WORLD_TYPE_SNOW:
            if (rand() % 2)
                worldType = WORLD_TYPE_DESERT;
            else
                worldType = WORLD_TYPE_FOREST;
            break;
        case WORLD_TYPE_FOREST:
            worldType = WORLD_TYPE_DESERT;
            break;
        }
    }
    app = AfxGetApp();
    if (app != NULL)
        app->WriteProfileInt("OPTIONS", "Terrain", worldType);

    playRect.left = 8;
    playRect.top = 7;
    playRect.right = 296;
    playRect.bottom = 295;
    itemsBox.left = 307;
    itemsBox.right = 489;
    itemsBox.top = 6;
    itemsBox.bottom = 230;
    scrollRc.left = 496;
    scrollRc.right = 512;
    scrollRc.top = 6;
    scrollRc.bottom = 230;
    weaponRect.left = 400;
    weaponRect.right = 432;
    weaponRect.top = 252;
    weaponRect.bottom = 284;
    chargeBounds.left = 384;
    chargeBounds.right = 393;
    chargeBounds.top = 252;
    chargeBounds.bottom = 284;
    statusRc.left = 457;
    statusRc.right = 490;
    statusRc.top = 251;
    statusRc.bottom = 284;
    mapBoxRc.left = 321;
    mapBoxRc.top = 246;
    mapBoxRc.right = 361;
    mapBoxRc.bottom = 286;
    viewport.left = viewport.top = 0;
    viewport.right = viewport.bottom = VIEWPORT_SIZE;
    actorX = 256;
    actorY = 192;
    band = status = 1;
    unusedMoveStateA = unusedMoveStateB = 0;
    heroFrame = NULL;
    weapon = NULL;
    startupBitmapLoadStarted = loadCount = actorGuard = 0;
    scrollDY = scrollX = 0;
    unusedStateB = unusedStateA = 0;
    hideHero = 0;
    mapColumn = mapRow = 0;
    resetTmp = -1;
    selectedResource = NULL;
    colors = gamePalette;
    palette = new CPalette;
    bitmap = NULL;
    activeZone = NULL;
    zoneIdx = 0;
    zoneNum = 0;
    actorAnim = NULL;
    cycleEnabled = 0;
    logicalPaletteVersion = 0x300;
    palNumEntries = sizeof(palEntries) / sizeof(palEntries[0]);
    lightsaberCharge = 0;
    starterLightsaberCharge = 0;
    forceCharge = 0;
    blasterCharge = 0;
    blasterRifleCharge = 0;
    legacyWeaponCharge1 = 0;
    legacyWeaponCharge2 = 0;

    int haveInstallPath = 0;
    CString registryKey =
        "SOFTWARE\\LucasArts Entertainment Company\\Yoda Stories\\1.0";
    HKEY key;
    BYTE installPath[260];
    char drivePath[MAX_PATH];
    DWORD pathSize = sizeof(installPath);
    // Original leaves the opened registry handle unclosed, including query failure.
    if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, registryKey, 0, KEY_READ, &key) == ERROR_SUCCESS &&
        RegQueryValueEx(key, "Install Path", NULL, NULL, installPath, &pathSize) == ERROR_SUCCESS) {
        dataDirectory = (const char *)installPath;
        haveInstallPath = 1;
    }
    int foundDrive = 0;
    if (!haveInstallPath) {
        lstrcpy(drivePath, "A:\\");
        int drivesTried = 0;
        do {
            if (GetDriveType(drivePath) == DRIVE_FIXED)
                ++foundDrive;
            else {
                ++drivesTried;
                if (drivesTried > 26) {
                    strcpy(drivePath, "\0");
                    ++foundDrive;
                } else
                    ++drivePath[0];
            }
        } while (!foundDrive);
        if (lstrlen(drivePath) >= 0)
            lstrcat(drivePath, "YODA");
        dataDirectory = drivePath;
    }
}
// ---- 0x416350 DESKDOC.CPP
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseSlots044, symbolPhaseSlots045, symbolPhaseSlots046;
#else
extern int symbolPhaseMs1loadResourceSlots023, symbolPhaseMs1loadResourceSlots024, symbolPhaseMs1loadResourceSlots025;
#endif

CDeskcppDoc::~CDeskcppDoc()
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused local for an
    // unknown original local declaration; never referenced, emits no code.
#if _SPANISH
    int symbolPhaseLocal0;
#else
    // English Ms1: 0 unused locals (recorded multi-target sweep).

#endif
    CWinApp *app = AfxGetApp();
    if (app != NULL) {
        app->WriteProfileInt("OPTIONS", "PlaySound", soundEnabled);
        app->WriteProfileInt("OPTIONS", "PlayMusic", musicEnabled);
        app->WriteProfileInt("OPTIONS", "Difficulty", difficulty);
        app->WriteProfileInt("OPTIONS", "GameSpeed", gameSpeed);
        app->WriteProfileInt("OPTIONS", "WorldSize", worldSize);
        app->WriteProfileInt("OPTIONS", "Count", winCount);
        app->WriteProfileInt("OPTIONS", "HScore", highScore);
        app->WriteProfileInt("OPTIONS", "LScore", lastScore);
        app->WriteProfileInt("OPTIONS", "LCount", lossCount);
        app->WriteProfileInt("OPTIONS", "Terrain", worldType);
    }

    int index, count;
    count = inventory.GetSize();
    for (index = 0; index < count; index++) {
        CObject *object = inventory[index];
        if (object != NULL)
            delete object;
    }
    inventory.RemoveAll();
    count = resources.GetSize();
    for (index = 0; index < count; index++) {
        CObject *object = resources[index];
        if (object != NULL)
            delete object;
    }
    resources.RemoveAll();
    count = zones.GetSize();
    for (index = 0; index < count; index++) {
        CObject *object = zones[index];
        if (object != (CObject *)-1)
            delete object;
    }
    zones.RemoveAll();
    count = animations.GetSize();
    for (index = 0; index < count; index++) {
        CObject *object = animations[index];
        if (object != NULL)
            delete object;
    }
    animations.RemoveAll();
    count = puzzles.GetSize();
    for (index = 0; index < count; index++) {
        CObject *object = puzzles[index];
        if (object != NULL)
            delete object;
    }
    puzzles.RemoveAll();
    count = objects.GetSize();
    for (index = 0; index < count; index++) {
        CObject *object = objects[index];
        if (object != NULL)
            delete object;
    }
    objects.RemoveAll();
    count = itemLedger.GetSize();
    for (index = 0; index < count; index++) {
        CObject *object = itemLedger[index];
        if (object != NULL)
            delete object;
    }
    itemLedger.RemoveAll();
    questIds.RemoveAll();
    usedRecs.RemoveAll();
    excludedZones.RemoveAll();
    delete palette;
    delete bitmap;
}
// ---- 0x416900 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseSlots047, symbolPhaseSlots048, symbolPhaseSlots049, symbolPhaseSlots050,
    symbolPhaseSlots051, symbolPhaseSlots052, symbolPhaseSlots053, symbolPhaseSlots054,
    symbolPhaseSlots055, symbolPhaseSlots056, symbolPhaseSlots057, symbolPhaseSlots058,
    symbolPhaseSlots059, symbolPhaseSlots060, symbolPhaseSlots061, symbolPhaseSlots062,
    symbolPhaseSlots063, symbolPhaseSlots064, symbolPhaseSlots065, symbolPhaseSlots066,
    symbolPhaseSlots067, symbolPhaseSlots068, symbolPhaseSlots069, symbolPhaseSlots070,
    symbolPhaseSlots071, symbolPhaseSlots072, symbolPhaseSlots073, symbolPhaseSlots074,
    symbolPhaseSlots075, symbolPhaseSlots076, symbolPhaseSlots077, symbolPhaseSlots078,
    symbolPhaseSlots079;
#else
extern int symbolPhaseMs1loadResourceSlots026, symbolPhaseMs1loadResourceSlots027, symbolPhaseMs1loadResourceSlots028, symbolPhaseMs1loadResourceSlots029,
    symbolPhaseMs1loadResourceSlots030, symbolPhaseMs1loadResourceSlots031, symbolPhaseMs1loadResourceSlots032, symbolPhaseMs1loadResourceSlots033,
    symbolPhaseMs1loadResourceSlots034, symbolPhaseMs1loadResourceSlots035, symbolPhaseMs1loadResourceSlots036, symbolPhaseMs1loadResourceSlots037,
    symbolPhaseMs1loadResourceSlots038, symbolPhaseMs1loadResourceSlots039, symbolPhaseMs1loadResourceSlots040, symbolPhaseMs1loadResourceSlots041,
    symbolPhaseMs1loadResourceSlots042, symbolPhaseMs1loadResourceSlots043, symbolPhaseMs1loadResourceSlots044, symbolPhaseMs1loadResourceSlots045,
    symbolPhaseMs1loadResourceSlots046, symbolPhaseMs1loadResourceSlots047, symbolPhaseMs1loadResourceSlots048, symbolPhaseMs1loadResourceSlots049,
    symbolPhaseMs1loadResourceSlots050, symbolPhaseMs1loadResourceSlots051, symbolPhaseMs1loadResourceSlots052, symbolPhaseMs1loadResourceSlots053,
    symbolPhaseMs1loadResourceSlots054, symbolPhaseMs1loadResourceSlots055, symbolPhaseMs1loadResourceSlots056, symbolPhaseMs1loadResourceSlots057,
    symbolPhaseMs1loadResourceSlots058;
#endif

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts OnOpenDocument at cumulative phase +138 (recorded whole-TU path sweep);
// 9 (was 22) after the destructor's per-loop locals and phase local (+13).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseOnOpenDocument000, symbolPhaseOnOpenDocument001, symbolPhaseOnOpenDocument002, symbolPhaseOnOpenDocument003,
    symbolPhaseOnOpenDocument004, symbolPhaseOnOpenDocument005, symbolPhaseOnOpenDocument006, symbolPhaseOnOpenDocument007,
    symbolPhaseOnOpenDocument008;
#else
// English Ms1: 10 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1OnOpenDocument000, symbolPhaseMs1OnOpenDocument001, symbolPhaseMs1OnOpenDocument002, symbolPhaseMs1OnOpenDocument003,
    symbolPhaseMs1OnOpenDocument004, symbolPhaseMs1OnOpenDocument005, symbolPhaseMs1OnOpenDocument006, symbolPhaseMs1OnOpenDocument007,
    symbolPhaseMs1OnOpenDocument008, symbolPhaseMs1OnOpenDocument009;
#endif

BOOL CDeskcppDoc::OnOpenDocument(LPCTSTR pathName)
{
    // Original calls the virtual modified getter here and ignores its result.
    IsModified();
    CFile file;
    CFileException fileException;
    if (!file.Open(pathName, CFile::modeRead | CFile::shareDenyWrite, &fileException)) {
        ReportSaveLoadException(pathName, &fileException, FALSE, 0xF101);
        return FALSE;
    }
    DeleteContents();
    SetModifiedFlag();
    CArchive loadArchive(&file, CArchive::load | CArchive::bNoFlushOnDelete);
    loadArchive.m_pDocument = this;
    loadArchive.m_bForceFlat = FALSE;
    TRY
    {
        BeginWaitCursor();
        Serialize(loadArchive);
        loadArchive.Close();
        file.Close();
    }
    CATCH_ALL(e)
    {
        file.Abort();
        DeleteContents();
        EndWaitCursor();
        TRY
        {
            ReportSaveLoadException(pathName, e, FALSE, 0xF101);
        }
        END_TRY
        return FALSE;
    }
    END_CATCH_ALL
    EndWaitCursor();
    SetModifiedFlag(FALSE);
    return TRUE;
}
// ---- 0x416d20 DESKDOC.CPP

#if !_SPANISH
// Front-end volume stand-in (user-approved 2026-11-03, zero-credit; see
// AGENTS.md). Stands in for unknown unreferenced original code: with
// afxext.h precompiled, its front-end volume flushes the CException
// destructors after OnNewDocument, the CFileException deleting destructor
// after hasLinkedRewardTile and ~CFileException after getUseId, as in the
// original, keeping every later flush. Recorded sweep at ten statements
// per line: 294..304 place every DOCSER flush (291..293 leave the deleting
// destructor after getUseId, 305..350 put ~CFileException after
// hasLinkedRewardTile, 230 and below delay the CException pair); 299
// originally selected. The recovered size header and world-grid vocabulary
// replace some of this volume; 289 retains every original deferred flush.
// Its two declared symbols are compensated in the block below.
// Never referenced; emits no code, data or symbols.
static void symbolVolumeOpenDocument()
{
    1; 2; 3; 4; 5; 6; 7; 8; 9; 10;
    11; 12; 13; 14; 15; 16; 17; 18; 19; 20;
    21; 22; 23; 24; 25; 26; 27; 28; 29; 30;
    31; 32; 33; 34; 35; 36; 37; 38; 39; 40;
    41; 42; 43; 44; 45; 46; 47; 48; 49; 50;
    51; 52; 53; 54; 55; 56; 57; 58; 59; 60;
    61; 62; 63; 64; 65; 66; 67; 68; 69; 70;
    71; 72; 73; 74; 75; 76; 77; 78; 79; 80;
    81; 82; 83; 84; 85; 86; 87; 88; 89; 90;
    91; 92; 93; 94; 95; 96; 97; 98; 99; 100;
    101; 102; 103; 104; 105; 106; 107; 108; 109; 110;
    111; 112; 113; 114; 115; 116; 117; 118; 119; 120;
    121; 122; 123; 124; 125; 126; 127; 128; 129; 130;
    131; 132; 133; 134; 135; 136; 137; 138; 139; 140;
    141; 142; 143; 144; 145; 146; 147; 148; 149; 150;
    151; 152; 153; 154; 155; 156; 157; 158; 159; 160;
    161; 162; 163; 164; 165; 166; 167; 168; 169; 170;
    171; 172; 173; 174; 175; 176; 177; 178; 179; 180;
    181; 182; 183; 184; 185; 186; 187; 188; 189; 190;
    191; 192; 193; 194; 195; 196; 197; 198; 199; 200;
    201; 202; 203; 204; 205; 206; 207; 208; 209; 210;
    211; 212; 213; 214; 215; 216; 217; 218; 219; 220;
    221; 222; 223; 224; 225; 226; 227; 228; 229; 230;
    231; 232; 233; 234; 235; 236; 237; 238; 239; 240;
    241; 242; 243; 244; 245; 246; 247; 248; 249; 250;
    251; 252; 253; 254; 255; 256; 257; 258; 259; 260;
    261; 262; 263; 264; 265; 266; 267; 268; 269; 270;
    271; 272; 273; 274; 275; 276; 277; 278; 279; 280;
    281; 282; 283; 284; 285; 286; 287; 288; 289;
}
#endif

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Spanish puts OnNewDocument at cumulative phase +153 now that ??_GCPalette is
// deferred after it (recorded k=0..255 and local-grid sweeps, pch-1).
// English before/local16/0; Spanish15/1. Total16 stays fixed. English
// keeps 14 here: symbolVolumeOpenDocument declares the other two.
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseOnNewDocument000, symbolPhaseOnNewDocument001, symbolPhaseOnNewDocument002, symbolPhaseOnNewDocument003,
    symbolPhaseOnNewDocument004, symbolPhaseOnNewDocument005, symbolPhaseOnNewDocument006, symbolPhaseOnNewDocument007,
    symbolPhaseOnNewDocument008, symbolPhaseOnNewDocument009, symbolPhaseOnNewDocument010, symbolPhaseOnNewDocument011,
    symbolPhaseOnNewDocument012, symbolPhaseOnNewDocument013, symbolPhaseOnNewDocument014;
#else
// English Ms1: 13 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1OnNewDocument000, symbolPhaseMs1OnNewDocument001, symbolPhaseMs1OnNewDocument002, symbolPhaseMs1OnNewDocument003,
    symbolPhaseMs1OnNewDocument004, symbolPhaseMs1OnNewDocument005, symbolPhaseMs1OnNewDocument006, symbolPhaseMs1OnNewDocument007,
    symbolPhaseMs1OnNewDocument008, symbolPhaseMs1OnNewDocument009, symbolPhaseMs1OnNewDocument010, symbolPhaseMs1OnNewDocument011,
    symbolPhaseMs1OnNewDocument012;
#endif

// Primary932 omits original unreachable catch code and compiler continuations.
// Actual whole native extent/placement remains measured, not extra source credit.
BOOL CDeskcppDoc::OnNewDocument()
{
#if !_SPANISH
    // English Ms1: 2 unused locals (recorded multi-target sweep).
    int symbolPhaseLocal00, symbolPhaseLocal01;
#endif
#if _SPANISH
    int symbolPhaseLocal0; // symbol-phase local (zero-credit; see AGENTS.md)
#endif
    int reportedColorCount = -1;
    if (!CDocument::OnNewDocument())
        return FALSE;

    int mapRow, index;
    for (mapRow = 0; mapRow < WORLD_GRID_SIZE; mapRow++)
        for (index = 0; index < WORLD_GRID_SIZE; index++)
            worldZones[mapRow][index] = NULL;

    HDC hdc = ::GetDC(NULL);
    int bitsPerPixel = ::GetDeviceCaps(hdc, BITSPIXEL);
    cycleEnabled = 1;
    int paletteIndex;
    int systemColorCount = ::GetDeviceCaps(hdc, NUMCOLORS);
    if (systemColorCount > 20) {
        reportedColorCount = systemColorCount;
        systemColorCount = 20;
    }
    ::GetSystemPaletteEntries(hdc, 0, DIB_COLOR_COUNT, palEntries);
    systemColorCount /= 2;

    if (reportedColorCount < 0) {
        for (paletteIndex = 0; paletteIndex < systemColorCount; paletteIndex++) {
            palEntries[paletteIndex].peFlags = 0;
            colors[paletteIndex].rgbRed = palEntries[paletteIndex].peRed;
            colors[paletteIndex].rgbGreen = palEntries[paletteIndex].peGreen;
            colors[paletteIndex].rgbBlue = palEntries[paletteIndex].peBlue;
        }
    } else {
        // Original repeatedly clears entry zero, not each reserved entry.
        for (paletteIndex = 0; paletteIndex < systemColorCount; paletteIndex++)
            palEntries[0].peFlags = 0;
        colors[0].rgbRed = colors[0].rgbGreen = colors[0].rgbBlue =
            palEntries[0].peRed = palEntries[0].peGreen = palEntries[0].peBlue = 0;

        COLORREF systemColor = ::GetSysColor(COLOR_BTNFACE);
        colors[1].rgbRed = palEntries[1].peRed = GetRValue(systemColor);
        colors[1].rgbGreen = palEntries[1].peGreen = GetGValue(systemColor);
        colors[1].rgbBlue = palEntries[1].peBlue = GetBValue(systemColor);
        systemColor = ::GetSysColor(COLOR_BTNSHADOW);
        colors[2].rgbRed = palEntries[2].peRed = GetRValue(systemColor);
        colors[2].rgbGreen = palEntries[2].peGreen = GetGValue(systemColor);
        colors[2].rgbBlue = palEntries[2].peBlue = GetBValue(systemColor);
        systemColor = ::GetSysColor(COLOR_BTNHIGHLIGHT);
        colors[3].rgbRed = palEntries[3].peRed = GetRValue(systemColor);
        colors[3].rgbGreen = palEntries[3].peGreen = GetGValue(systemColor);
        colors[3].rgbBlue = palEntries[3].peBlue = GetBValue(systemColor);
        colors[255].rgbRed = colors[255].rgbGreen = colors[255].rgbBlue =
            palEntries[255].peRed = palEntries[255].peGreen = palEntries[255].peBlue = 0xFF;
    }

    int gameColorLimit = DIB_COLOR_COUNT - systemColorCount;
    for (; paletteIndex < gameColorLimit; paletteIndex++) {
        palEntries[paletteIndex].peRed = colors[paletteIndex].rgbRed;
        palEntries[paletteIndex].peGreen = colors[paletteIndex].rgbGreen;
        palEntries[paletteIndex].peBlue = colors[paletteIndex].rgbBlue;
        palEntries[paletteIndex].peFlags = PC_RESERVED;
    }
    for (paletteIndex = DIB_COLOR_COUNT - systemColorCount; paletteIndex < DIB_COLOR_COUNT; paletteIndex++)
        palEntries[paletteIndex].peFlags = 0;

    palette->CreatePalette((LPLOGPALETTE)&logicalPaletteVersion);
    if (bitmap == NULL) {
        TRY
        {
            bitmap = new GameBitmapSurface(ZONE_BITMAP_SIZE, ZONE_BITMAP_SIZE);
        }
        CATCH_ALL(e)
        {
            THROW_LAST();
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
    }
    if (bitmap != NULL)
        bitmap->setColors(0, DIB_COLOR_COUNT, colors);
    bitmap->clear();
    for (index = 0; index < MAP_ICON_BASE_COUNT; index++)
        overviewSprites[index] = NULL;
    ::ReleaseDC(NULL, hdc);
    startupBitmapLoadStarted = 0;
    return TRUE;
}
// ---- 0x417160 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts hasRequiredTile at its recorded phase (whole-TU k 0..63 sweep with
// the separate reqIds loop variable: exact only at k=32, period-64 response).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseHasRequiredTile000, symbolPhaseHasRequiredTile001, symbolPhaseHasRequiredTile002, symbolPhaseHasRequiredTile003,
    symbolPhaseHasRequiredTile004, symbolPhaseHasRequiredTile005, symbolPhaseHasRequiredTile006, symbolPhaseHasRequiredTile007,
    symbolPhaseHasRequiredTile008, symbolPhaseHasRequiredTile009, symbolPhaseHasRequiredTile010, symbolPhaseHasRequiredTile011,
    symbolPhaseHasRequiredTile012, symbolPhaseHasRequiredTile013, symbolPhaseHasRequiredTile014, symbolPhaseHasRequiredTile015,
    symbolPhaseHasRequiredTile016, symbolPhaseHasRequiredTile017, symbolPhaseHasRequiredTile018, symbolPhaseHasRequiredTile019,
    symbolPhaseHasRequiredTile020, symbolPhaseHasRequiredTile021, symbolPhaseHasRequiredTile022, symbolPhaseHasRequiredTile023,
    symbolPhaseHasRequiredTile024, symbolPhaseHasRequiredTile025, symbolPhaseHasRequiredTile026, symbolPhaseHasRequiredTile027,
    symbolPhaseHasRequiredTile028, symbolPhaseHasRequiredTile029, symbolPhaseHasRequiredTile030, symbolPhaseHasRequiredTile031;
#else
// English Ms1: 25 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1hasRequiredTile000, symbolPhaseMs1hasRequiredTile001, symbolPhaseMs1hasRequiredTile002, symbolPhaseMs1hasRequiredTile003,
    symbolPhaseMs1hasRequiredTile004, symbolPhaseMs1hasRequiredTile005, symbolPhaseMs1hasRequiredTile006, symbolPhaseMs1hasRequiredTile007,
    symbolPhaseMs1hasRequiredTile008, symbolPhaseMs1hasRequiredTile009, symbolPhaseMs1hasRequiredTile010, symbolPhaseMs1hasRequiredTile011,
    symbolPhaseMs1hasRequiredTile012, symbolPhaseMs1hasRequiredTile013, symbolPhaseMs1hasRequiredTile014, symbolPhaseMs1hasRequiredTile015,
    symbolPhaseMs1hasRequiredTile016, symbolPhaseMs1hasRequiredTile017, symbolPhaseMs1hasRequiredTile018, symbolPhaseMs1hasRequiredTile019,
    symbolPhaseMs1hasRequiredTile020, symbolPhaseMs1hasRequiredTile021, symbolPhaseMs1hasRequiredTile022, symbolPhaseMs1hasRequiredTile023,
    symbolPhaseMs1hasRequiredTile024;
#endif

int CDeskcppDoc::hasRequiredTile(short zoneIndex, short id, int useOutput)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
#if _SPANISH
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2, symbolPhaseLocal3, symbolPhaseLocal4;
#else
    // English Ms1: 1 unused locals (recorded multi-target sweep).
int symbolPhaseLocal00;
#endif
#if _SPANISH
    int i;
    Zone *zone;
    int idCount;
#else
    // English source-form hypothesis: loop count precedes its index.
    Zone *zone;
    int idCount;
    int i;
#endif
    int result = 0;
    int index;
#if !_SPANISH
    // C-style declaration; the getter remains at its original execution point.
    int objectCount;
#endif
    zone = zoneAtIndex(zoneIndex);
    if (zone == NULL)
        return 0;

    if (useOutput) {
        idCount = zone->outIds.GetSize();
        for (index = 0; index < idCount; ++index) {
            if ((short)zone->outIds[index] == id) {
                result = 1;
                break;
            }
        }
    } else {
        idCount = zone->reqIds.GetSize();
        for (i = 0; i < idCount; ++i) {
            if ((short)zone->reqIds[i] == id) {
                result = 1;
                break;
            }
        }
    }
    if (result == 0) {
#if _SPANISH
        int objectCount = zone->objects.GetSize();
#else
        objectCount = zone->objects.GetSize();
#endif
        for (index = 0; index < objectCount; ++index) {
            ZoneHotspot *object;
            object = (ZoneHotspot *)zone->objects[index];
            if (object != NULL && object->type == ZOBJ_DOOR_IN) {
                if (object->param >= 0)
                    result = hasRequiredTile(object->param, id, useOutput);
                if (result == 1)
                    break;
            }
        }
    }
    return result;
}
// ---- 0x417270 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts hasLinkedRewardTile at its recorded phase (E 0..63 x K 0..2 sweep;
// with one stand-in local, exact at E=22 while getUseId keeps its phase;
// re-swept 0..95 after hasRequiredTile's block, round d4-1: exact at
// E=7/25/42/76, 7 chosen so getUseId/containsTargetTile can be re-phased
// with the cumulative TU count after findReqId unchanged).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseHasLinkedRewardTile000, symbolPhaseHasLinkedRewardTile001, symbolPhaseHasLinkedRewardTile002, symbolPhaseHasLinkedRewardTile003,
    symbolPhaseHasLinkedRewardTile004, symbolPhaseHasLinkedRewardTile005, symbolPhaseHasLinkedRewardTile006;
#else
// English Ms1: 20 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1hasLinkedRewardTile000, symbolPhaseMs1hasLinkedRewardTile001, symbolPhaseMs1hasLinkedRewardTile002, symbolPhaseMs1hasLinkedRewardTile003,
    symbolPhaseMs1hasLinkedRewardTile004, symbolPhaseMs1hasLinkedRewardTile005, symbolPhaseMs1hasLinkedRewardTile006, symbolPhaseMs1hasLinkedRewardTile007,
    symbolPhaseMs1hasLinkedRewardTile008, symbolPhaseMs1hasLinkedRewardTile009, symbolPhaseMs1hasLinkedRewardTile010, symbolPhaseMs1hasLinkedRewardTile011,
    symbolPhaseMs1hasLinkedRewardTile012, symbolPhaseMs1hasLinkedRewardTile013, symbolPhaseMs1hasLinkedRewardTile014, symbolPhaseMs1hasLinkedRewardTile015,
    symbolPhaseMs1hasLinkedRewardTile016, symbolPhaseMs1hasLinkedRewardTile017, symbolPhaseMs1hasLinkedRewardTile018, symbolPhaseMs1hasLinkedRewardTile019;
#endif

int CDeskcppDoc::hasLinkedRewardTile(short zoneIndex, short id)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
#if _SPANISH
    int symbolPhaseLocal0;
#else
    // English Ms1: 2 unused locals (recorded multi-target sweep).
int symbolPhaseLocal00, symbolPhaseLocal01;
#endif
    int result = 0;
    Zone *zone;
    int idCount;
    int index;
    zone = zoneAtIndex(zoneIndex);
    if (zone == NULL)
        return 0;
    idCount = zone->useIds.GetSize();
    for (index = 0; index < idCount; ++index) {
        if ((short)zone->useIds[index] == id) {
            result = 1;
            break;
        }
    }
    if (result == 0) {
        int objectCount = zone->objects.GetSize();
        for (int i = 0; i < objectCount; ++i) {
            ZoneHotspot *object;
            object = (ZoneHotspot *)zone->objects[i];
            if (object != NULL && object->type == ZOBJ_DOOR_IN) {
                if (object->param >= 0)
                    result = hasLinkedRewardTile(object->param, id);
                if (result == 1)
                    break;
            }
        }
    }
    return result;
}
// ---- 0x417340 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Restores getUseId's phase after the hasRequiredTile/reward-tile blocks (sweep
// 0..63, round d4-1: exact at 9-13, 15, 17-26, 41-45, 47-49, 51-58; 9 lets
// containsTargetTile keep its cumulative phase without its own block).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseGetUseId000, symbolPhaseGetUseId001, symbolPhaseGetUseId002, symbolPhaseGetUseId003,
    symbolPhaseGetUseId004, symbolPhaseGetUseId005, symbolPhaseGetUseId006, symbolPhaseGetUseId007,
    symbolPhaseGetUseId008;
#else
// English Ms1: 4 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1getUseId000, symbolPhaseMs1getUseId001, symbolPhaseMs1getUseId002, symbolPhaseMs1getUseId003;
#endif

int CDeskcppDoc::getUseId(short zoneIndex)
{
#if !_SPANISH
    // English Ms1: 1 unused locals (recorded multi-target sweep).
    int symbolPhaseLocal00;
#endif
    int result = -1;
    Zone *zone = zoneAtIndex(zoneIndex);
    int idCount;
    int idIndex;
    int id;
    int candidateCount;
    int objectIndex;
    int objectCount;
    ZoneHotspot *object;
    short linkedZoneIndex;
    if (zone == NULL)
        return -1;

    idCount = zone->auxiliaryIds.GetSize();
    if (idCount > 0) {
        CWordArray candidates;
        for (idIndex = 0; idIndex < idCount; ++idIndex) {
            id = zone->auxiliaryIds[idIndex];
            if (!containsObjectId(id))
                candidates.Add((WORD)id);
        }
        candidateCount = candidates.GetSize();
        if (candidateCount <= 0)
            result = -1;
        else
            result = candidates.GetAt(rand() % candidateCount);
    }

    if (result < 0) {
        objectCount = zone->objects.GetSize();
        for (objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            object = (ZoneHotspot *)zone->objects[objectIndex];
            if (object != NULL && object->type == ZOBJ_DOOR_IN) {
                linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = getUseId(linkedZoneIndex);
                if (result >= 0)
                    break;
            }
        }
    }
    return result;
}
// ---- 0x417480 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English Ms1: 2 (recorded multi-target sweep plus one from f0-model-1).
// Never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs1containsTargetTile000, symbolPhaseMs1containsTargetTile001;
#endif

int CDeskcppDoc::containsTargetTile(short zoneIndex, short id)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
#if _SPANISH
    int symbolPhaseLocal0;
#else
    // English Ms1: 10 unused locals (recorded multi-target sweep; f0-model-1
    // takes six, with findReqId's before block giving seven).
int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04, symbolPhaseLocal05, symbolPhaseLocal06, symbolPhaseLocal07, symbolPhaseLocal08, symbolPhaseLocal09;
#endif
    int result = 0;
    Zone *zone = zoneAtIndex(zoneIndex);
#if !_SPANISH
    // English source-form hypothesis (f0-model-1): C-style opening counter.
    int objectCount;
#endif
    if (zone == NULL)
        return 0;
    int idCount = zone->auxiliaryIds.GetSize();
    if (id == -1) {
        if (idCount > 0)
            return 1;
        return 0;
    } else {
        for (int index = 0; index < idCount; index++) {
            if ((short)zone->auxiliaryIds[index] == id) {
                result = 1;
                break;
            }
        }
        if (result == 0) {
#if _SPANISH
            int objectCount = zone->objects.GetSize();
#else
            objectCount = zone->objects.GetSize();
#endif
            for (int objectIndex = 0; objectIndex < objectCount; objectIndex++) {
                ZoneHotspot *object = (ZoneHotspot *)zone->objects[objectIndex];
                if (object != NULL && object->type == ZOBJ_DOOR_IN) {
                    if (object->param >= 0)
                        result = containsTargetTile(object->param, id);
                    if (result == 1)
                        break;
                }
            }
        }
    }
    return result;
}
// ---- 0x417560 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts findReqId at cumulative phase +237 (whole-TU sweep k 0..63 x in-body 0..31;
// 32 -> 25 with an 8-local in-body stand-in keeps later functions at their phase).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseFindReqId000, symbolPhaseFindReqId001, symbolPhaseFindReqId002, symbolPhaseFindReqId003,
    symbolPhaseFindReqId004, symbolPhaseFindReqId005, symbolPhaseFindReqId006, symbolPhaseFindReqId007,
    symbolPhaseFindReqId008, symbolPhaseFindReqId009, symbolPhaseFindReqId010, symbolPhaseFindReqId011,
    symbolPhaseFindReqId012, symbolPhaseFindReqId013, symbolPhaseFindReqId014, symbolPhaseFindReqId015,
    symbolPhaseFindReqId016, symbolPhaseFindReqId017, symbolPhaseFindReqId018, symbolPhaseFindReqId019,
    symbolPhaseFindReqId020, symbolPhaseFindReqId021, symbolPhaseFindReqId022, symbolPhaseFindReqId023,
    symbolPhaseFindReqId024;
#else
// English Ms1: 14 (recorded multi-target sweep; f0-model-1 moved seven into
// containsTargetTile; Spanish unchanged).
extern int symbolPhaseMs1findReqId000, symbolPhaseMs1findReqId001, symbolPhaseMs1findReqId002, symbolPhaseMs1findReqId003,
    symbolPhaseMs1findReqId004, symbolPhaseMs1findReqId005, symbolPhaseMs1findReqId006, symbolPhaseMs1findReqId007,
    symbolPhaseMs1findReqId008, symbolPhaseMs1findReqId009, symbolPhaseMs1findReqId010, symbolPhaseMs1findReqId011,
    symbolPhaseMs1findReqId012, symbolPhaseMs1findReqId013;
#endif

int CDeskcppDoc::findReqId(short zoneIndex, short id, int useOutput)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2, symbolPhaseLocal3,
        symbolPhaseLocal4, symbolPhaseLocal5, symbolPhaseLocal6, symbolPhaseLocal7;
    int idCount;
    int idIndex;
#if !_SPANISH
    // Source-form hypothesis: one candidate shared by the two exclusive searches.
    short candidateId;
#endif
    int result = -1;
    Zone *zone = zoneAtIndex(zoneIndex);
#if !_SPANISH
    // English source-form hypothesis (fl-model-1): the object scan's counter
    // is a C-style function-top local.
    int objectCount;
#endif
    if (zone == NULL)
        return -1;

    if (useOutput) {
        idCount = zone->outIds.GetSize();
        for (idIndex = 0; idIndex < idCount; ++idIndex) {
#if _SPANISH
            short candidateId = (short)zone->outIds[idIndex];
#else
            candidateId = (short)zone->outIds[idIndex];
#endif
            if (candidateId == id) {
                result = candidateId;
                break;
            }
        }
    } else {
        idCount = zone->reqIds.GetSize();
        for (idIndex = 0; idIndex < idCount; ++idIndex) {
#if _SPANISH
            short candidateId = (short)zone->reqIds[idIndex];
#else
            candidateId = (short)zone->reqIds[idIndex];
#endif
            if (candidateId == id) {
                result = candidateId;
                break;
            }
        }
    }
    if (result < 0) {
#if _SPANISH
        int objectIndex;
        int objectCount;
#else
        int objectIndex;
#endif
        ZoneHotspot *object;
        short linkedZoneIndex;
        objectCount = zone->objects.GetSize();
        for (objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            object = (ZoneHotspot *)zone->objects[objectIndex];
            if (object != NULL && object->type == ZOBJ_DOOR_IN) {
                linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = findReqId(linkedZoneIndex, id, useOutput);
                if (result >= 0)
                    break;
            }
        }
    }
    return result;
}
// ---- 0x417650 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts setAward at cumulative phase +258 (recorded whole-TU path sweep;
// 14 -> 13 compensates findReqId's net +1 phase change).
// Never referenced, emits no code or storage.
extern int symbolPhaseSetAward000, symbolPhaseSetAward001, symbolPhaseSetAward002, symbolPhaseSetAward003,
    symbolPhaseSetAward004, symbolPhaseSetAward005, symbolPhaseSetAward006, symbolPhaseSetAward007
#if _SPANISH
    , symbolPhaseSetAward008, symbolPhaseSetAward009, symbolPhaseSetAward010, symbolPhaseSetAward011,
    symbolPhaseSetAward012
#else
    , symbolPhaseSetAward013
#endif
    ;

int CDeskcppDoc::setAward(short zoneIndex, short id)
{
#if !_SPANISH
    // Unknown original locals, zero credit; unused, no code or storage.
    // English before/local9/5 compensates the preceding shared-candidate declaration.
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2,
        symbolPhaseLocal3, symbolPhaseLocal4;
#endif
    int idCount;
    int result = -1;
    CWordArray candidates;
    Zone *zone = zoneAtIndex(zoneIndex);
    int index;
    int objectIndex;
    short matchedId;
    int objectCount;
    short linkedZoneIndex;
    ZoneHotspot *object;
    if (zone == NULL)
        return -1;

    idCount = zone->useIds.GetSize();
    for (index = 0; index < idCount; ++index) {
        matchedId = (short)zone->useIds.GetAt(index);
        if (matchedId == id) {
            objectCount = zone->objects.GetSize();
            candidates.RemoveAll();
            objectIndex = 0;
            if (objectCount > 0) {
                do {
                    object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
                    if (object->type == ZOBJ_QUEST_ITEM)
                        candidates.Add((WORD)objectIndex);
                    ++objectIndex;
                } while (objectIndex < objectCount);
            }
            if (candidates.GetSize() > 0) {
                object = (ZoneHotspot *)zone->objects.GetAt(
                    candidates.GetAt(rand() % candidates.GetSize()));
                if (object != NULL && object->type == ZOBJ_QUEST_ITEM) {
                    result = matchedId;
                    object->param = matchedId;
                    object->enabled = 1;
                }
            }
            if (result >= 0)
                break;
        }
    }
    if (result == -1) {
        objectCount = zone->objects.GetSize();
        for (index = 0; index < objectCount; ++index) {
            object = (ZoneHotspot *)zone->objects.GetAt(index);
            if (object != NULL && object->type == ZOBJ_DOOR_IN) {
                linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = setAward(linkedZoneIndex, id);
                if (result >= 0)
                    break;
            }
        }
    }
    return result;
}
// ---- 0x417800 WORLDGEN.CPP

// Native generation size/placement debt is retained source-first, without padding.
// DOC_THIS preserves native compiler context; see BUILD.md.

int CDeskcppDoc::setUseId(short zoneIndex, short id)
{
    ZoneHotspot *object;
    int result = -1;
    Zone *zone;
    int index;
#if _SPANISH
    int objectIndex;
    short matchedId;
    int objectCount;
#else
    // English source-order hypothesis: the object count precedes its iterator.
    int objectCount;
    int objectIndex;
    short matchedId;
#endif
    int idCount;
    short linkedZoneIndex;
    CWordArray candidates;
    zone = DOC_THIS->zoneAtIndex(zoneIndex);
    if (zone == NULL)
        return -1;

    idCount = zone->auxiliaryIds.GetSize();
    for (index = 0; index < idCount; ++index) {
        matchedId = (short)zone->auxiliaryIds.GetAt(index);
        if (matchedId == id) {
            objectCount = zone->objects.GetSize();
            candidates.RemoveAll();
            objectIndex = 0;
            if (objectCount > 0) {
                do {
                    object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
                    if (object->type == ZOBJ_QUEST_NPC)
                        candidates.Add((WORD)objectIndex);
                    ++objectIndex;
                } while (objectIndex < objectCount);
            }
            if (candidates.GetSize() > 0) {
                object = (ZoneHotspot *)zone->objects.GetAt(
                    candidates.GetAt(rand() % candidates.GetSize()));
                if (object != NULL && object->type == ZOBJ_QUEST_NPC) {
                    result = matchedId;
                    object->param = matchedId;
                    object->enabled = 1;
                    DOC_THIS->useTileId = matchedId;
                }
            }
            if (result >= 0)
                break;
        }
    }
    if (result == -1) {
        objectCount = zone->objects.GetSize();
        for (index = 0; index < objectCount; ++index) {
            object = (ZoneHotspot *)zone->objects.GetAt(index);
            if (object != NULL && object->type == ZOBJ_DOOR_IN) {
                linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = setUseId(linkedZoneIndex, id);
                if (result >= 0)
                    break;
            }
        }
    }
    return result;
}
// ---- 0x4179c0 WORLDGEN.CPP

#if !_SPANISH
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Round ct-edge-1: the recorded +25 witness restores setupGoalZone.
// The following family carries +32 until shuffleRecords; total unchanged.
// Never referenced, emits no code or storage.
extern int symbolPhaseGoalZoneContext00, symbolPhaseGoalZoneContext01, symbolPhaseGoalZoneContext02, symbolPhaseGoalZoneContext03,
    symbolPhaseGoalZoneContext04, symbolPhaseGoalZoneContext05, symbolPhaseGoalZoneContext06, symbolPhaseGoalZoneContext07,
    symbolPhaseGoalZoneContext08, symbolPhaseGoalZoneContext09, symbolPhaseGoalZoneContext10, symbolPhaseGoalZoneContext11,
    symbolPhaseGoalZoneContext12, symbolPhaseGoalZoneContext13, symbolPhaseGoalZoneContext14, symbolPhaseGoalZoneContext15,
    symbolPhaseGoalZoneContext16, symbolPhaseGoalZoneContext17, symbolPhaseGoalZoneContext18, symbolPhaseGoalZoneContext19,
    symbolPhaseGoalZoneContext20, symbolPhaseGoalZoneContext21, symbolPhaseGoalZoneContext22, symbolPhaseGoalZoneContext23,
    symbolPhaseGoalZoneContext24;
#endif

int CDeskcppDoc::setupGoalZone(short zoneIndex, short selectionIndex,
    short outputIndex, short auxiliary, short unused)
{
    Zone *zone;
    short requiredId;
    short outputId;
    short nextId;
    short secondNextId;
    int hasInteractionTile;
    int candidateId;
    int hasRequiredTile;
    int hasRewardTile;
    int chosenRequiredTileId;
    int chosenRewardTileId;
    int chosenAlternateRequiredTileId;
    int chosenAlternateRewardTileId;

    zone = (Zone *)DOC_THIS->zones.GetAt(zoneIndex);
    if (zone == NULL)
        return 0;
    if (zone->type != ZONE_TYPE_GOAL)
        return 0;

    requiredId = ((Puzzle *)DOC_THIS->puzzles.GetAt(
        (short)DOC_THIS->questIds[selectionIndex]))->id;
    outputId = ((Puzzle *)DOC_THIS->puzzles.GetAt(
        (short)DOC_THIS->usedRecs[outputIndex]))->id;
    nextId = ((Puzzle *)DOC_THIS->puzzles.GetAt(
        (short)DOC_THIS->questIds[selectionIndex + 1]))->id;
    secondNextId = ((Puzzle *)DOC_THIS->puzzles.GetAt(
        (short)DOC_THIS->questIds[selectionIndex + 1]))->secondId;

    if (!DOC_THIS->zoneAvailable(zoneIndex))
        return 0;

    hasInteractionTile = 0;
    candidateId = DOC_THIS->getUseId(zoneIndex);
    if (candidateId >= 0)
        hasInteractionTile = DOC_THIS->containsTargetTile(zoneIndex,
            (short)candidateId);

    hasRequiredTile = DOC_THIS->hasRequiredTile(zoneIndex, requiredId, 0);
    DOC_THIS->hasRequiredTile(zoneIndex, outputId, 1);
    hasRewardTile = DOC_THIS->hasLinkedRewardTile(zoneIndex, nextId);
    DOC_THIS->hasLinkedRewardTile(zoneIndex, secondNextId);
    if (!hasRequiredTile || !hasRewardTile)
        return 0;

    if (hasInteractionTile) {
        if (setUseId(zoneIndex, (short)candidateId) >= 0) {
            DOC_THIS->useTileId = candidateId;
            DOC_THIS->awardTile = nextId;
            DOC_THIS->alternateAwardTile = secondNextId;
            DOC_THIS->reqTileId = requiredId;
            DOC_THIS->alternateReqTileId = outputId;
            DOC_THIS->selectionIndex = selectionIndex;
            DOC_THIS->outputIndex = outputIndex;
            DOC_THIS->collectLinkedObjects(zoneIndex);
            return 1;
        }
        return 0;
    }

    chosenRequiredTileId = DOC_THIS->findReqId(zoneIndex, requiredId, 0);
    chosenRewardTileId = DOC_THIS->setAward(zoneIndex, nextId);
    if (chosenRequiredTileId >= 0 && chosenRewardTileId >= 0) {
        DOC_THIS->addId(requiredId, (short)auxiliary);
        DOC_THIS->addId(nextId, (short)auxiliary);
    }
    chosenAlternateRequiredTileId = DOC_THIS->findReqId(zoneIndex, outputId, 1);
    chosenAlternateRewardTileId = DOC_THIS->setAward(zoneIndex, secondNextId);
    if (chosenAlternateRequiredTileId >= 0 && chosenAlternateRewardTileId >= 0) {
        DOC_THIS->addId(outputId, (short)auxiliary);
        DOC_THIS->addId(secondNextId, (short)auxiliary);
    }

    if (chosenRequiredTileId >= 0 && chosenRewardTileId >= 0 &&
            chosenAlternateRequiredTileId >= 0 && chosenAlternateRewardTileId >= 0) {
        DOC_THIS->useTileId = -1;
        DOC_THIS->awardTile = nextId;
        DOC_THIS->reqTileId = requiredId;
        DOC_THIS->selectionIndex = selectionIndex;
        DOC_THIS->alternateAwardTile = secondNextId;
        DOC_THIS->alternateReqTileId = outputId;
        DOC_THIS->outputIndex = outputIndex;
        DOC_THIS->collectLinkedObjects(zoneIndex);
        return 1;
    }

    DOC_THIS->removeInventoryId(requiredId);
    DOC_THIS->removeInventoryId(nextId);
    DOC_THIS->removeInventoryId(outputId);
    DOC_THIS->removeInventoryId(secondNextId);
    return 0;
}
// ---- 0x417cb0 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English ct-edge-1: 11 (Ms1 4 plus 7 completes the preceding +25 to +32).
// Never referenced,
// emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs1configureUseZone000, symbolPhaseMs1configureUseZone001, symbolPhaseMs1configureUseZone002, symbolPhaseMs1configureUseZone003,
    symbolPhaseMs1configureUseZone004, symbolPhaseMs1configureUseZone005, symbolPhaseMs1configureUseZone006, symbolPhaseMs1configureUseZone007,
    symbolPhaseMs1configureUseZone008, symbolPhaseMs1configureUseZone009, symbolPhaseMs1configureUseZone010;
#endif

int CDeskcppDoc::configureUseZone(short zoneIndex, short selectionIndex,
    short auxiliary, short useQuestList)
{
    Zone *zone;
    Puzzle *requiredRecord;
    Puzzle *nextRecord;
    int index;
    short requiredIndex;
    short nextIndex;
    short requiredId;
    short optionalId;
    int requiredPresent;
    int optionalPresent;

    if (zoneIndex < 0)
        return 0;
    zone = (Zone *)DOC_THIS->zones.GetAt(zoneIndex);
    if (zone == NULL)
        return 0;
    if (zone->type != ZONE_TYPE_USE)
        return 0;
    if (!DOC_THIS->zoneAvailable(zoneIndex))
        return 0;

    if (useQuestList)
        requiredIndex = (short)DOC_THIS->questIds[selectionIndex];
    else
        requiredIndex = (short)DOC_THIS->usedRecs[selectionIndex];

    if (useQuestList) {
        if (selectionIndex < DOC_THIS->questIds.GetSize() - 1)
            nextIndex = (short)DOC_THIS->questIds[selectionIndex + 1];
        else
            nextIndex = -1;
    } else {
        if (selectionIndex < DOC_THIS->usedRecs.GetSize() - 1)
            nextIndex = (short)DOC_THIS->usedRecs[selectionIndex + 1];
        else
            nextIndex = -1;
    }

    requiredRecord = (Puzzle *)DOC_THIS->puzzles.GetAt(requiredIndex);
    if (requiredRecord == NULL)
        return 0;
    if (nextIndex >= 0) {
        nextRecord = (Puzzle *)DOC_THIS->puzzles.GetAt(nextIndex);
        if (nextRecord == NULL)
            return 0;
    }
    requiredId = requiredRecord->id;
    optionalId = -1;
    if (nextIndex >= 0)
        optionalId = nextRecord->id;

    index = DOC_THIS->getUseId(zoneIndex);
    if (index < 0)
        return 0;
    optionalPresent = 1;
    requiredPresent = DOC_THIS->hasRequiredTile(
        zoneIndex, requiredId, 0);
    if (optionalId >= 0)
        optionalPresent = DOC_THIS->hasLinkedRewardTile(
            zoneIndex, optionalId);

    if (!requiredPresent || !optionalPresent)
        return 0;
    if (setUseId(zoneIndex, (short)index) >= 0) {
        DOC_THIS->useTileId = index;
        DOC_THIS->awardTile = optionalId;
        DOC_THIS->reqTileId = requiredId;
        DOC_THIS->selectionIndex = selectionIndex;
        DOC_THIS->addId((short)index, auxiliary);
        DOC_THIS->collectLinkedObjects(zoneIndex);
        return 1;
    }
    return 0;
}
// ---- 0x417e90 WORLDGEN.CPP

#if !_SPANISH
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English: sixteen here plus five opening locals retain the original21 total.
// TU total and all phases from containsObjectId onward stay unchanged.
// Never referenced, emits no code or storage.
// English Ms1: 18 (round ali-indy-1 model-guided search; 14 before it).
extern int symbolPhaseMs1assignRequiredTile000, symbolPhaseMs1assignRequiredTile001, symbolPhaseMs1assignRequiredTile002, symbolPhaseMs1assignRequiredTile003,
    symbolPhaseMs1assignRequiredTile004, symbolPhaseMs1assignRequiredTile005, symbolPhaseMs1assignRequiredTile006, symbolPhaseMs1assignRequiredTile007,
    symbolPhaseMs1assignRequiredTile008, symbolPhaseMs1assignRequiredTile009, symbolPhaseMs1assignRequiredTile010, symbolPhaseMs1assignRequiredTile011,
    symbolPhaseMs1assignRequiredTile012, symbolPhaseMs1assignRequiredTile013, symbolPhaseMs1assignRequiredTile014, symbolPhaseMs1assignRequiredTile015,
    symbolPhaseMs1assignRequiredTile016, symbolPhaseMs1assignRequiredTile017;
#endif

int CDeskcppDoc::assignRequiredTile(short zoneIndex, int recordIndex,
    short auxiliary, short id, int useOutput)
{
#if !_SPANISH
    // Zero-credit unused local stand-ins (round ali-indy-1: 2, with 18
    // externs before the function and setAwardId's context; TU total
    // unchanged).
    int symbolPhaseLocalLinkedItem00, symbolPhaseLocalLinkedItem01;
#endif
#if _SPANISH
    int result = 0;
    int idFound = 0;
    Zone *zone;
    ZoneHotspot *object;
    int objectIndex;
#else
    // English source-form hypothesis (ali-model-1, ali-indy-1): C-style
    // function-top declarations with Indy's separate id-loop counter and
    // linked-object pointer; order chosen by the traced allocator model.
    ZoneHotspot *object;
    ZoneHotspot *linkedObject;
    int idFound = 0;
    int idIndex;
    int objectIndex;
    int idCount;
    int objectCount;
    Zone *zone;
    int result = 0;
#endif

    if (zoneIndex < 0)
        return 0;
    zone = (Zone *)DOC_THIS->zones.GetAt(zoneIndex);
    if (useOutput) {
#if _SPANISH
        int idCount = zone->outIds.GetSize();
        for (objectIndex = 0; objectIndex < idCount; ++objectIndex) {
            if (zone->outIds.GetAt(objectIndex) == (WORD)id) {
#else
        idCount = zone->outIds.GetSize();
        for (idIndex = 0; idIndex < idCount; ++idIndex) {
            if (zone->outIds.GetAt(idIndex) == (WORD)id) {
#endif
                idFound = 1;
                break;
            }
        }
    } else {
#if _SPANISH
        int idCount = zone->reqIds.GetSize();
        for (objectIndex = 0; objectIndex < idCount; ++objectIndex) {
            if (zone->reqIds.GetAt(objectIndex) == (WORD)id) {
#else
        idCount = zone->reqIds.GetSize();
        for (idIndex = 0; idIndex < idCount; ++idIndex) {
            if (zone->reqIds.GetAt(idIndex) == (WORD)id) {
#endif
                idFound = 1;
                break;
            }
        }
    }
    if (idFound) {
#if _SPANISH
        int objectCount = zone->objects.GetSize();
#else
        objectCount = zone->objects.GetSize();
#endif
        for (objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
            if (object->type == ZOBJ_ITEM_LOCK) {
                DOC_THIS->addId(id, auxiliary);
                if (useOutput)
                    DOC_THIS->alternateReqTileId = id;
                else
                    DOC_THIS->reqTileId = id;
                object->param = id;
                object->enabled = 1;
                result = 1;
                break;
            }
        }
    }
    if (result == 0) {
#if _SPANISH
        int objectCount = zone->objects.GetSize();
        for (objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
            if (object->type == ZOBJ_DOOR_IN) {
                result = assignRequiredTile(object->param, recordIndex,
                    auxiliary, id, useOutput);
#else
        objectCount = zone->objects.GetSize();
        for (objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            linkedObject = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
            if (linkedObject->type == ZOBJ_DOOR_IN) {
                result = assignRequiredTile(linkedObject->param, recordIndex,
                    auxiliary, id, useOutput);
#endif
                if (result == 1)
                    break;
            }
        }
    }
    return result;
}
// ---- 0x417ff0 WORLDGEN.CPP

int CDeskcppDoc::setAwardId(short zoneIndex, short recordIndex,
    short auxiliary, short id)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
    // English uses five, borrowing four from setupTradeZone (round
    // ali-indy-1: its former two-name context block and one local here move
    // into assignRequiredTile's genuine locals and context).
    int symbolPhaseLocal0, symbolPhaseLocal1
#if !_SPANISH
        , symbolPhaseLocal2, symbolPhaseLocal3, symbolPhaseLocal4
#endif
        ;
    int result = 0;
    int candidateFound;
    int idFound;
    int idIndex;
    int objectIndex;
    int count;
    Zone *zone;
    ZoneHotspot *object;

    candidateFound = idFound = 0;
    if (zoneIndex < 0)
        return 0;
    zone = (Zone *)DOC_THIS->zones.GetAt(zoneIndex);
    count = zone->useIds.GetSize();
    for (idIndex = 0; idIndex < count; ++idIndex) {
        if ((short)zone->useIds.GetAt(idIndex) == id) {
            idFound = 1;
            break;
        }
    }
    if (idFound) {
        count = zone->objects.GetSize();
        CWordArray candidates;
        candidates.RemoveAll();
        objectIndex = 0;
        if (count > 0) {
            do {
                if (((ZoneHotspot *)zone->objects.GetAt(objectIndex))->type == ZOBJ_QUEST_ITEM) {
                    candidateFound = 1;
                    candidates.Add((WORD)objectIndex);
                }
                ++objectIndex;
            } while (objectIndex < count);
        }
        if (candidateFound) {
            count = candidates.GetSize();
            object = (ZoneHotspot *)zone->objects.GetAt(
                candidates.GetAt(rand() % count));
            DOC_THIS->addId(id, (short)auxiliary);
            DOC_THIS->awardTile = id;
            object->param = id;
            object->enabled = 1;
            result = 1;
        }
    }
    if (result == 0) {
        count = zone->objects.GetSize();
        for (objectIndex = 0; objectIndex < count; ++objectIndex) {
            object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
            if (object->type == ZOBJ_DOOR_IN) {
                result = setAwardId(object->param, recordIndex, auxiliary, id);
                if (result == 1)
                    break;
            }
        }
    }
    return result;
}
// ---- 0x4181a0 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts setupTradeZone at cumulative phase +268 (recorded whole-TU path sweep).
// English ct-edge-1: two externs after six locals and two preceding externs;
// Spanish retains eight after two locals.
// Never referenced, emits no code or storage.
extern int symbolPhaseSetupTradeZone000, symbolPhaseSetupTradeZone001
#if _SPANISH
    , symbolPhaseSetupTradeZone002, symbolPhaseSetupTradeZone003,
    symbolPhaseSetupTradeZone004, symbolPhaseSetupTradeZone005, symbolPhaseSetupTradeZone006, symbolPhaseSetupTradeZone007
#endif
    ;

int CDeskcppDoc::setupTradeZone(short zoneIndex, short selectionIndex,
    short auxiliary, short useQuestList)
{
    Zone *zone;
    int requiredIndex;
    int nextIndex;
    short requiredId = -1;
    short optionalId = -1;
    int result;

    if (zoneIndex < 0)
        return 0;
    zone = (Zone *)DOC_THIS->zones.GetAt(zoneIndex);
    if (zone == NULL)
        return 0;
    if (zone->type != ZONE_TYPE_TRADE)
        return 0;
    if (zone->auxiliaryIds.GetSize() > 0)
        return 0;

    if (useQuestList) {
        requiredIndex = (int)DOC_THIS->questIds[selectionIndex];
        if (requiredIndex >= 0)
            requiredId = ((Puzzle *)DOC_THIS->puzzles.GetAt(
                requiredIndex))->id;
        // The original inclusive bound can read one entry past the list.
        if (selectionIndex <= DOC_THIS->questIds.GetSize() - 1) {
            nextIndex = (int)DOC_THIS->questIds[selectionIndex + 1];
            if (nextIndex >= 0)
                optionalId = ((Puzzle *)DOC_THIS->puzzles.GetAt(
                    nextIndex))->id;
        }
    } else {
        requiredIndex = (int)DOC_THIS->usedRecs[selectionIndex];
        if (requiredIndex >= 0)
            requiredId = ((Puzzle *)DOC_THIS->puzzles.GetAt(
                requiredIndex))->id;
        if (selectionIndex <= DOC_THIS->usedRecs.GetSize() - 1) {
            nextIndex = (int)DOC_THIS->usedRecs[selectionIndex + 1];
            if (nextIndex >= 0)
                optionalId = ((Puzzle *)DOC_THIS->puzzles.GetAt(
                    nextIndex))->id;
        }
    }

    DOC_THIS->addId(requiredId, (short)auxiliary);
    DOC_THIS->addId(optionalId, (short)auxiliary);
    if (!DOC_THIS->zoneAvailable(zoneIndex)) {
        // Original rollback removes the required ID twice.
        DOC_THIS->removeInventoryId(requiredId);
        DOC_THIS->removeInventoryId(requiredId);
        return 0;
    }
    result = assignRequiredTile(zoneIndex, requiredIndex, auxiliary, requiredId, 0)
        ? setAwardId(zoneIndex, (short)requiredIndex, auxiliary, optionalId) != 0 : 0;
    if (result) {
        DOC_THIS->selectionIndex = selectionIndex;
        DOC_THIS->collectLinkedObjects(zoneIndex);
    }
    return result;
}
// ---- 0x418340 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English Ms1: 8 (recorded multi-target sweep plus five from pzc-model-1).
// Never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs1placeZoneChain000, symbolPhaseMs1placeZoneChain001, symbolPhaseMs1placeZoneChain002, symbolPhaseMs1placeZoneChain003,
    symbolPhaseMs1placeZoneChain004, symbolPhaseMs1placeZoneChain005, symbolPhaseMs1placeZoneChain006, symbolPhaseMs1placeZoneChain007;
#endif

int CDeskcppDoc::placeZoneChain(short zoneIndex, short tileId, short auxiliary)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
#if _SPANISH
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2, symbolPhaseLocal3,
        symbolPhaseLocal4, symbolPhaseLocal5, symbolPhaseLocal6, symbolPhaseLocal7,
        symbolPhaseLocal8, symbolPhaseLocal9, symbolPhaseLocal10, symbolPhaseLocal11;
#else
    // English: its former single unused local moved to the before block
    // (pzc-model-1).
#endif
    int result = 0;
#if _SPANISH
    int index;
    int objectIndex;
    int count;
    Zone *zone;
    ZoneHotspot *object;
#else
    // English source-order hypothesis (pzc-model-1): order chosen by the traced
    // allocator model and the record-chunk operand lattice.
    Zone *zone;
    int objectIndex;
    int index;
    int count;
    ZoneHotspot *object;
#endif
    int idFound = 0;

    if (zoneIndex < 0)
        return 0;
    if (DOC_THIS->zoneAvailable(zoneIndex)) {
        zone = (Zone *)DOC_THIS->zones.GetAt(zoneIndex);
        if (zone == NULL)
            return 0;
        if (zone->reqIds.GetSize() > 0 || zone->auxiliaryIds.GetSize() > 0)
            return 0;

        int useCount = zone->useIds.GetSize();
        int useIndex;
        for (useIndex = 0; useIndex < useCount; ++useIndex) {
            if ((short)zone->useIds.GetAt(useIndex) == tileId) {
                idFound = 1;
                break;
            }
        }
        if (idFound) {
            CWordArray candidates;
            candidates.RemoveAll();
            Tile *tile = (Tile *)DOC_THIS->resources.GetAt(
                (short)tileId);
            ULONG kind = ZOBJ_QUEST_ITEM;
            if (tile->flags & TILE_FLAG_WEAPON)
                kind = ZOBJ_QUEST_WEAPON;
            else if (tile->flags & TILE_FLAG_ITEM_LOCATOR)
                kind = ZOBJ_MAP_ITEM;
            else if (tile->flags & TILE_FLAG_ITEM)
                kind = ZOBJ_QUEST_ITEM;

            count = zone->objects.GetSize();
            index = 0;
            if (count > 0) {
                do {
                    if (((ZoneHotspot *)zone->objects.GetAt(index))->type == kind) {
                        candidates.Add((WORD)index);
                        result = 1;
                    }
                    ++index;
                } while (index < count);
            }
            if (result == 1) {
                count = candidates.GetSize();
                ZoneHotspot *chosen = (ZoneHotspot *)zone->objects.GetAt(
                    candidates.GetAt(rand() % count));
                chosen->param = (short)tileId;
                chosen->enabled = 1;
                DOC_THIS->addId((short)tileId, (short)auxiliary);
                DOC_THIS->awardTile = (short)tileId;
            }
        } else {
            count = zone->objects.GetSize();
            for (objectIndex = 0; objectIndex < count; ++objectIndex) {
                object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
                if (object->type == ZOBJ_DOOR_IN) {
                    int linkedZoneIndex = object->param;
                    if (linkedZoneIndex >= 0)
                        result = placeZoneChain(linkedZoneIndex, tileId, auxiliary);
                    if (result == 1)
                        break;
                }
            }
        }
        if (result == 1)
            DOC_THIS->collectLinkedObjects(zoneIndex);
        return result;
    }
    return 0;
}
// ---- 0x418560 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts placeZoneObject at cumulative phase +288 (recorded whole-TU path sweep;
// 20 -> 6 compensates placeZoneChain's two useIds locals and 12-local stand-in).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhasePlaceZoneObject000, symbolPhasePlaceZoneObject001, symbolPhasePlaceZoneObject002, symbolPhasePlaceZoneObject003,
    symbolPhasePlaceZoneObject004, symbolPhasePlaceZoneObject005;
#else
// English Ms1: 8 (recorded multi-target sweep; pzc-model-1 moved four before
// placeZoneChain; Spanish unchanged).
extern int symbolPhaseMs1placeZoneObject000, symbolPhaseMs1placeZoneObject001, symbolPhaseMs1placeZoneObject002, symbolPhaseMs1placeZoneObject003,
    symbolPhaseMs1placeZoneObject004, symbolPhaseMs1placeZoneObject005, symbolPhaseMs1placeZoneObject006, symbolPhaseMs1placeZoneObject007;
#endif

int CDeskcppDoc::placeZoneObject(short zoneIndex, short auxiliary, int useOutput)
{
#if !_SPANISH
    // English Ms1: 3 unused locals (recorded multi-target sweep).
    int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02;
#endif
    Zone *zone;
    int count;
    int idIndex;
    WORD id;
    int candidateCount;
    int chosenId;
    WORD idE2;
    int placedCount;
    int found;
    int placedIndex;
    CWordArray candidates;
    if (zoneIndex < 0)
        return 0;
    zone = (Zone *)DOC_THIS->zones.GetAt(zoneIndex);
    if (zone == NULL)
        return 0;

    if (useOutput)
        count = zone->outIds.GetSize();
    else
        count = zone->reqIds.GetSize();
    if (count == 0)
        return 0;
    if (!DOC_THIS->zoneAvailable(zoneIndex))
        return 0;

    if (useOutput) {
        for (idIndex = 0; idIndex < count; ++idIndex) {
            id = zone->outIds[idIndex];
            if (!DOC_THIS->containsObjectId((short)id))
                candidates.Add(id);
        }
    } else {
        for (idIndex = 0; idIndex < count; ++idIndex) {
            id = zone->reqIds[idIndex];
            if (!DOC_THIS->containsObjectId((short)id))
                candidates.Add(id);
        }
    }
    if (candidates.GetSize() == 0)
        return 0;
    candidateCount = candidates.GetSize();
    chosenId = candidates[rand() % candidateCount];

    if (zone->useIds.GetSize() == 1) {
        idE2 = zone->useIds[0];
#if _SPANISH
        found = 0;
#endif
        // Original award-list data is at Doc+0x238, named diffHist in this prefix.
        placedCount = DOC_THIS->diffHist.GetSize();
#if !_SPANISH
        found = 0; // English statement-order hypothesis (VC4.1 schedule).
#endif
        for (placedIndex = 0; placedIndex < placedCount; ++placedIndex) {
            if (DOC_THIS->diffHist[placedIndex] == idE2)
                found = 1;
        }
        if (found)
            return 0;
        DOC_THIS->diffHist.Add(idE2);
    }
    if (zone->type == ZONE_TYPE_GATEWAY_START)
        DOC_THIS->insertQueuedId((short)chosenId, 5);
    else
        DOC_THIS->insertQueuedId((short)chosenId, auxiliary);
    DOC_THIS->addId((short)chosenId, auxiliary);
    DOC_THIS->reqTileId = chosenId;
    DOC_THIS->collectLinkedObjects(zoneIndex);
    return 1;
}
// ---- 0x418750 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts containsObjectId at cumulative phase +310 (recorded whole-TU path sweep).
// English keeps one here plus21 before assignRequiredTile; Spanish keeps22.
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseContainsObjectId000, symbolPhaseContainsObjectId001, symbolPhaseContainsObjectId002, symbolPhaseContainsObjectId003,
    symbolPhaseContainsObjectId004, symbolPhaseContainsObjectId005, symbolPhaseContainsObjectId006, symbolPhaseContainsObjectId007,
    symbolPhaseContainsObjectId008, symbolPhaseContainsObjectId009, symbolPhaseContainsObjectId010, symbolPhaseContainsObjectId011,
    symbolPhaseContainsObjectId012, symbolPhaseContainsObjectId013, symbolPhaseContainsObjectId014, symbolPhaseContainsObjectId015,
    symbolPhaseContainsObjectId016, symbolPhaseContainsObjectId017, symbolPhaseContainsObjectId018, symbolPhaseContainsObjectId019,
    symbolPhaseContainsObjectId020, symbolPhaseContainsObjectId021;
#else
// English Ms1: 0 (recorded multi-target sweep; Spanish unchanged).

#endif

int CDeskcppDoc::containsObjectId(short id)
{
    int count = itemLedger.GetSize();
    if (count > 0) {
        for (int index = 0; index < count; ++index) {
            if (((ItemPlacement *)itemLedger[index])->tileId == id)
                return 1;
        }
    }
    return 0;
}
// ---- 0x418790 DESKDOC.CPP

void CDeskcppDoc::insertQueuedId(short id, short auxiliary)
{
    ItemPlacement *entry = new ItemPlacement(id, auxiliary);
    if (entry != NULL)
        objects.InsertAt(0, entry);
}
// ---- 0x418820 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts removeQueuedId at cumulative phase +2 relative to its predecessor
// (recorded E 0..31 sweep: exact at E=2..5); removeInventoryId's following
// block shrinks by the same count. Never referenced, emits no code or storage.
extern int symbolPhaseRemoveQueuedId000, symbolPhaseRemoveQueuedId001;

void CDeskcppDoc::removeQueuedId(short id)
{
    int count = objects.GetSize();
    for (int index = 0; index < count; ++index) {
        CObject *object = objects.GetAt(index);
        if (((ItemPlacement *)object)->tileId == id) {
            objects.RemoveAt(index, 1);
            delete object;
            return;
        }
    }
}
// ---- 0x418880 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts removeInventoryId at cumulative phase +320 (recorded whole-TU path sweep).
// Reduced 10 -> 8 to compensate the 2-extern removeQueuedId block above.
// English ledger context: two declarations move into addId, total unchanged;
// addid-orient-1 moves three more past addId (one in, two after it).
// Never referenced, emits no code or storage.
extern int symbolPhaseRemoveInventoryId000, symbolPhaseRemoveInventoryId001, symbolPhaseRemoveInventoryId002
#if _SPANISH
    , symbolPhaseRemoveInventoryId003,
    symbolPhaseRemoveInventoryId004, symbolPhaseRemoveInventoryId005
    , symbolPhaseRemoveInventoryId006, symbolPhaseRemoveInventoryId007
#endif
    ;

void CDeskcppDoc::removeInventoryId(short id)
{
    int count = itemLedger.GetSize();
    for (int index = 0; index < count; ++index) {
        CObject *object = itemLedger.GetAt(index);
        if (((ItemPlacement *)object)->tileId == id) {
            itemLedger.RemoveAt(index, 1);
            delete object;
            return;
        }
    }
}
// ---- 0x4188e0 DESKDOC.CPP

void CDeskcppDoc::addId(short id, short auxiliary)
{
#if !_SPANISH
    // Unknown original locals, zero credit; unused, emit no code/data/storage.
    // Two borrowed from removeInventoryId's before block and three from
    // placeCells' (addid-model-1); true TU total unchanged.
    int symbolPhaseLocalLedger0, symbolPhaseLocalLedger1, symbolPhaseLocalLedger2,
        symbolPhaseLocalLedger3, symbolPhaseLocalLedger4, symbolPhaseLocalLedger5;
    // English source-form hypothesis: existing locals use a C-style opening
    // block, ordered by the traced VC4.1 allocator model (addid-orient-1).
    int count;
    int found;
    CObject *object;
    ItemPlacement *entry;
    int index;
#endif
#if _SPANISH
    int count = itemLedger.GetSize();
    int found = 0;
    for (int index = 0; index < count; ++index) {
        CObject *object = itemLedger.GetAt(index);
#else
    count = itemLedger.GetSize();
    found = 0;
    for (index = 0; index < count; ++index) {
        object = itemLedger.GetAt(index);
#endif
        if (((ItemPlacement *)object)->tileId == id) {
            found = 1;
            break;
        }
    }
    if (!found) {
#if _SPANISH
        ItemPlacement *entry = new ItemPlacement(id, auxiliary);
#else
        entry = new ItemPlacement(id, auxiliary);
#endif
        if (entry != NULL)
            itemLedger.Add(entry);
    }
}
// ---- 0x4189b0 DESKDOC.CPP
#if !_SPANISH
// Zero-credit stand-ins (unused, no code/storage): two from removeInventoryId's.
extern int symbolPhaseZoneExcluded000, symbolPhaseZoneExcluded001;
#endif

int CDeskcppDoc::isZoneExcluded(short zoneIndex)
{
#if !_SPANISH
    // English source-form hypothesis: existing counters use a C-style opening
    // block; this order keeps the function exact after addid-model-1.
    int count;
    int index;
    int found;
#endif
    if (zones[zoneIndex] == NULL)
        return 1;

#if _SPANISH
    int count = awardIds.GetSize();
    int found = 0;
    for (int index = 0; index < count; ++index) {
#else
    count = awardIds.GetSize();
    found = 0;
    for (index = 0; index < count; ++index) {
#endif
        if (awardIds[index] == (WORD)zoneIndex) {
            found = 1;
            break;
        }
    }
    return found;
}
// ---- 0x418a00 DESKDOC.CPP

void CDeskcppDoc::excludeZone(short zoneIndex)
{
    awardIds.Add((WORD)zoneIndex);
}
// ---- 0x418a20 DESKDOC.CPP
// Included by DESKDOC.CPP.
// The never-read deadEnd flag set by one leftover case per neighbor switch
// (304/303/302/302) keeps those values in the original jump tables.

#if !_SPANISH
// Unknown original declarations, zero credit; unused, no code/storage.
// English finite before/local partitions select 1/19 before the edge block.
// English Ms1's three stand-ins here moved into addId's opening stand-ins
// (addid-model-1); the TU total is unchanged.
#endif

void CDeskcppDoc::placeCells(int ringDepth, int requestedCells,
    short *grid, int extraLimit, int *extraCount, int limitB,
    int *countB, int *countA)
{
#if !_SPANISH
    // Unknown original locals, zero credit; unused, emit no code.
    // English Ms1: 8 unused locals (recorded multi-target sweep).
int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04, symbolPhaseLocal05, symbolPhaseLocal06, symbolPhaseLocal07;
#endif
    int remainingCells;
    int totalA;
    int bLimit;
    int totalB;
    int deadEnd;
    int finished;
    int placementAttempts;
    int branchDenominator;
    int branchThreshold;
    int row;
    int extraCapacity;
    int extrasPlaced;
    int ringSpan;
    int extraChance;
    int minColumn;
    int minRow;
    int maxColumn;
    int maxRow;
    short neighbor;
    int column;

    extraCapacity = extraLimit;
    extrasPlaced = *extraCount;
    bLimit = limitB;
    totalB = *countB;
    totalA = *countA;

    switch (ringDepth) {
    case 2:
        minColumn = 3;
        maxColumn = 6;
        minRow = 3;
        maxRow = 6;
        ringSpan = 4;
        branchDenominator = 9;
        branchThreshold = 2;
        extraChance = 1;
        break;
    case 3:
        minColumn = 2;
        maxColumn = 7;
        minRow = 2;
        maxRow = 7;
        ringSpan = 6;
        branchDenominator = 4;
        branchThreshold = 2;
        extraChance = 3;
        break;
    case 4:
        minColumn = 1;
        maxColumn = 8;
        minRow = 1;
        maxRow = 8;
        ringSpan = 8;
        branchDenominator = 5;
        branchThreshold = 1;
        extraChance = 6;
        break;
    }

    remainingCells = requestedCells;
    placementAttempts = finished = 0;
    do {
        if (rand() % 2) {
            if (rand() % 2)
                column = minColumn;
            else
                column = maxColumn;
            row = rand() % ringSpan + minRow;
        } else {
            if (rand() % 2)
                row = minRow;
            else
                row = maxRow;
            column = rand() % ringSpan + minColumn;
        }
        ++placementAttempts;

        if (grid[row * WORLD_GRID_SIZE + column] == WORLD_GRID_EMPTY) {
            if (grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_EMPTY &&
                grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_RESERVED) {
                neighbor = grid[row * WORLD_GRID_SIZE + column - 1];
                switch (neighbor) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    if (totalB < bLimit &&
                        rand() % branchDenominator < branchThreshold) {
                        if (DOC_THIS->cell(column - 1, row)
                            >= ringDepth)
                            break;
                        if (!((grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_RESERVED) &&
                              (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED))) {
                            if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                                ++totalA;
                                --remainingCells;
                            }
                            break;
                        }
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_EAST;
                        ++totalA;
                        --remainingCells;
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_BLOCKADE_PATH;
                        ++totalA;
                        grid[row * WORLD_GRID_SIZE + column - (WORLD_GRID_SIZE - 1)] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + (WORLD_GRID_SIZE + 1)] = WORLD_GRID_RESERVED;
                        ++totalB;
                        break;
                    }
                    if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                case WORLD_GRID_BLOCKADE_EAST:
                    if ((grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_RESERVED) &&
                        (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED)) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_PATH;
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_SOUTH:
                    deadEnd = 1;
                    break;
                }
            } else if (grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_EMPTY &&
                       grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_RESERVED) {
                neighbor = grid[row * WORLD_GRID_SIZE + column + 1];
                switch (neighbor) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    if (totalB < bLimit &&
                        rand() % branchDenominator < branchThreshold) {
                        if (DOC_THIS->cell(column + 1, row)
                            >= ringDepth)
                            break;
                        if (!((grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_RESERVED) &&
                              (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED))) {
                            if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                                ++totalA;
                                --remainingCells;
                            }
                            break;
                        }
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_WEST;
                        ++totalA;
                        --remainingCells;
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_BLOCKADE_PATH;
                        ++totalA;
                        grid[row * WORLD_GRID_SIZE + column - (WORLD_GRID_SIZE + 1)] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + (WORLD_GRID_SIZE - 1)] = WORLD_GRID_RESERVED;
                        ++totalB;
                        break;
                    }
                    if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                case WORLD_GRID_BLOCKADE_WEST:
                    if ((grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_RESERVED) &&
                        (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED)) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_PATH;
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_NORTH:
                    deadEnd = 1;
                    break;
                }
            } else if (grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] != WORLD_GRID_EMPTY &&
                       grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] != WORLD_GRID_RESERVED) {
                neighbor = grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE];
                switch (neighbor) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    if (totalB < bLimit &&
                        rand() % branchDenominator < branchThreshold) {
                        if (DOC_THIS->cell(column, row - 1)
                            >= ringDepth)
                            break;
                        if (!((grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_RESERVED) &&
                              (grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_RESERVED))) {
                            if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                                ++totalA;
                                --remainingCells;
                            }
                            break;
                        }
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_SOUTH;
                        ++totalA;
                        --remainingCells;
                        grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_BLOCKADE_PATH;
                        ++totalA;
                        grid[row * WORLD_GRID_SIZE + column + (WORLD_GRID_SIZE - 1)] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + (WORLD_GRID_SIZE + 1)] = WORLD_GRID_RESERVED;
                        ++totalB;
                        break;
                    }
                    if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                case WORLD_GRID_BLOCKADE_SOUTH:
                    if ((grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_RESERVED) &&
                        (grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_RESERVED)) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_PATH;
                        grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_RESERVED;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_EAST:
                    deadEnd = 1;
                    break;
                }
            } else if (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] != WORLD_GRID_EMPTY &&
                       grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] != WORLD_GRID_RESERVED) {
                neighbor = grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE];
                switch (neighbor) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    if (totalB < bLimit &&
                        rand() % branchDenominator < branchThreshold) {
                        if (DOC_THIS->cell(column, row + 1)
                            >= ringDepth)
                            break;
                        if (!((grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_RESERVED) &&
                              (grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_RESERVED))) {
                            if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                                ++totalA;
                                --remainingCells;
                            }
                            break;
                        }
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_NORTH;
                        ++totalA;
                        --remainingCells;
                        grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_BLOCKADE_PATH;
                        ++totalA;
                        grid[row * WORLD_GRID_SIZE + column - (WORLD_GRID_SIZE + 1)] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column - (WORLD_GRID_SIZE - 1)] = WORLD_GRID_RESERVED;
                        ++totalB;
                        break;
                    }
                    if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                case WORLD_GRID_BLOCKADE_NORTH:
                    if ((grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_RESERVED) &&
                        (grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_RESERVED)) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_PATH;
                        grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_RESERVED;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_EAST:
                    deadEnd = 1;
                    break;
                }
            }

            if (grid[row * WORLD_GRID_SIZE + column] == WORLD_GRID_NORMAL && extrasPlaced < extraCapacity &&
                rand() % 8 < extraChance && neighbor != WORLD_GRID_GATEWAY_START && ringDepth > 2) {
                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_GATEWAY_START;
                ++extrasPlaced;
            }
        }

        if (remainingCells <= 0)
            ++finished;
        if (placementAttempts > 144)
            ++finished;
    } while (finished == 0);

    *extraCount = extrasPlaced;
    *countB = totalB;
    *countA = totalA;
}
// ---- 0x419430 GRIDALGO.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before placeEdgeRuns (the
// start of the original GRIDALGO.CPP unit). Round pe-2: 32. Recorded sweep
// 0..63 with the final case orders: only 32 is exact (0 gives 1348/1356):
// case 2's else fill guard needs (block + position of start) mod 17 in
// 13..16, which no in-case position reaches at 0. Never referenced, emits
// no code or storage.
// English keeps 12 here, compensating the 1/19 preceding cells context.
#if _SPANISH
extern int symbolPhasePlaceEdge00, symbolPhasePlaceEdge01, symbolPhasePlaceEdge02, symbolPhasePlaceEdge03,
    symbolPhasePlaceEdge04, symbolPhasePlaceEdge05, symbolPhasePlaceEdge06, symbolPhasePlaceEdge07,
    symbolPhasePlaceEdge08, symbolPhasePlaceEdge09, symbolPhasePlaceEdge10, symbolPhasePlaceEdge11,
    symbolPhasePlaceEdge12, symbolPhasePlaceEdge13, symbolPhasePlaceEdge14, symbolPhasePlaceEdge15,
    symbolPhasePlaceEdge16, symbolPhasePlaceEdge17, symbolPhasePlaceEdge18, symbolPhasePlaceEdge19,
    symbolPhasePlaceEdge20, symbolPhasePlaceEdge21, symbolPhasePlaceEdge22, symbolPhasePlaceEdge23,
    symbolPhasePlaceEdge24, symbolPhasePlaceEdge25, symbolPhasePlaceEdge26, symbolPhasePlaceEdge27,
    symbolPhasePlaceEdge28, symbolPhasePlaceEdge29, symbolPhasePlaceEdge30, symbolPhasePlaceEdge31;
#else
// English Ms1: 18 (round edge-model-1: traced-C2 model search, P=-3 from
// the recorded multi-target 21; Spanish unchanged).
extern int symbolPhaseMs1placeEdgeRuns000, symbolPhaseMs1placeEdgeRuns001, symbolPhaseMs1placeEdgeRuns002, symbolPhaseMs1placeEdgeRuns003,
    symbolPhaseMs1placeEdgeRuns004, symbolPhaseMs1placeEdgeRuns005, symbolPhaseMs1placeEdgeRuns006, symbolPhaseMs1placeEdgeRuns007,
    symbolPhaseMs1placeEdgeRuns008, symbolPhaseMs1placeEdgeRuns009, symbolPhaseMs1placeEdgeRuns010, symbolPhaseMs1placeEdgeRuns011,
    symbolPhaseMs1placeEdgeRuns012, symbolPhaseMs1placeEdgeRuns013, symbolPhaseMs1placeEdgeRuns014, symbolPhaseMs1placeEdgeRuns015,
    symbolPhaseMs1placeEdgeRuns016, symbolPhaseMs1placeEdgeRuns017;
#endif

// Layout debt: original primary 1356, complete 1372 bytes; keep whole native output.
// Source-form hypothesis (round dp-1): each scan walks an explicit cell
// pointer, as in Yodecomp's WorldgenPlaceBlockades, and the case counters are
// assigned after an uninitialized declaration block (the original's xor order
// is currentLength, bestLength, start, position, then the pointer). Each
// block's order is the recorded per-case declaration-order search result.
void CDeskcppDoc::placeEdgeRuns(int count, short *grid)
{
#if !_SPANISH
    // Unknown original locals, zero credit; unused, emit no code.
    // Round edge-model-1 selects 9 (K=-7); the new block before getReqId
    // restores the later functions' phase.
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2,
        symbolPhaseLocal3, symbolPhaseLocal4, symbolPhaseLocal5,
        symbolPhaseLocal6, symbolPhaseLocal7, symbolPhaseLocal8;
#endif
    int runIndex;
    int finished;
    int attempts;
    int success;

    if (count <= 0)
        return;

    for (runIndex = 0; runIndex < count; ++runIndex) {
        finished = 0;
        attempts = 0;
        while (!finished) {
            int edge = rand() % 4;
            success = 0;
            switch (edge) {
            case 0:
                {
#if _SPANISH
                    short *cell;
                    int currentLength;
                    int fillIndex;
                    int leftLength;
                    int bestLength;
                    int start;
                    int position;
                    int startAtLowEnd;
#else
                    // English source-order hypothesis (round edge-model-1);
                    // same uninitialized locals.
                    int leftLength;
                    int start;
                    int fillIndex;
                    int currentLength;
                    short *cell;
                    int bestLength;
                    int position;
                    int startAtLowEnd;
#endif

                    currentLength = 0;
                    bestLength = 0;
                    start = 0;
                    for (position = 0, cell = &grid[1]; position < WORLD_GRID_SIZE; ++position) {
                        if (cell[-1] == WORLD_GRID_EMPTY &&
                            (*cell == WORLD_GRID_EMPTY ||
                             *cell == WORLD_GRID_RESERVED)) {
                            ++currentLength;
                        } else {
                            if (bestLength < currentLength) {
                                bestLength = currentLength;
                                start = position - currentLength;
                            }
                            currentLength = 0;
                        }
                        cell += WORLD_GRID_SIZE;
                    }
                    if (bestLength < currentLength) {
                        bestLength = currentLength;
                        start = WORLD_GRID_SIZE - currentLength;
                    }

                    if (bestLength < 3)
                        break;
                    if (bestLength == 3 && (start == 0 || start == 7))
                        leftLength = 2;
                    if (bestLength == 3 && start > 0 && start < 7)
                        break;
                    if (bestLength >= 4)
                        leftLength = bestLength - 2;
                    if (leftLength > 4)
                        leftLength = 4;

                    startAtLowEnd = rand() % 2;
                    if (start > 0 && start + leftLength <= WORLD_GRID_LAST)
                        ++start;
                    if (startAtLowEnd) {
                        grid[start * WORLD_GRID_SIZE] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start + 1; fillIndex < start + leftLength; ++fillIndex)
                            grid[fillIndex * WORLD_GRID_SIZE] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                        break;
                    }
                    grid[(start + leftLength - 1) * WORLD_GRID_SIZE] = WORLD_GRID_GATEWAY_END;
                    for (fillIndex = start; fillIndex < start + leftLength - 1; ++fillIndex)
                        grid[fillIndex * WORLD_GRID_SIZE] = WORLD_GRID_GATEWAY_PATH;
                    success = 1;
                }
                break;

            case 1:
                {
#if _SPANISH
                    int startAtLowEnd;
                    int fillIndex;
                    int currentLength;
                    int topLength;
                    int bestLength;
                    int start;
                    int position;
                    short *cell;
#else
                    // English source-order hypothesis (round edge-model-1);
                    // same uninitialized locals.
                    short *cell;
                    int startAtLowEnd;
                    int fillIndex;
                    int topLength;
                    int position;
                    int start;
                    int currentLength;
                    int bestLength;
#endif

                    currentLength = 0;
                    bestLength = 0;
                    start = 0;
                    for (position = 0, cell = &grid[WORLD_GRID_SIZE]; position < WORLD_GRID_SIZE; ++position) {
                        if (cell[-WORLD_GRID_SIZE] == WORLD_GRID_EMPTY &&
                            (*cell == WORLD_GRID_EMPTY ||
                             *cell == WORLD_GRID_RESERVED)) {
                            ++currentLength;
                        } else {
                            if (bestLength < currentLength) {
                                bestLength = currentLength;
                                start = position - currentLength;
                            }
                            currentLength = 0;
                        }
                        cell += 1;
                    }
                    if (bestLength < currentLength) {
                        bestLength = currentLength;
                        start = WORLD_GRID_SIZE - currentLength;
                    }

                    if (bestLength < 3)
                        break;
                    if (bestLength == 3 && (start == 0 || start == 7))
                        topLength = 2;
                    if (bestLength == 3 && start > 0 && start < 7)
                        break;
                    if (bestLength >= 4)
                        topLength = bestLength - 2;
                    if (topLength > 4)
                        topLength = 4;

                    startAtLowEnd = rand() % 2;
                    if (start > 0 && start + topLength <= WORLD_GRID_LAST)
                        ++start;
                    if (startAtLowEnd) {
                        grid[start] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start + 1; fillIndex < start + topLength; ++fillIndex)
                            grid[fillIndex] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    } else {
                        grid[start + topLength - 1] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start; fillIndex < start + topLength - 1; ++fillIndex)
                            grid[fillIndex] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    }
                }
                break;

            case 2:
                {
#if _SPANISH
                    int start;
                    int bottomLength;
                    int currentLength;
                    int fillIndex;
                    int bestLength;
                    short *cell;
                    int position;
                    int startAtLowEnd;
#else
                    // English source-order hypothesis (round edge-model-1;
                    // replaces ct-edge-1): same uninitialized locals.
                    int bottomLength;
                    int startAtLowEnd;
                    short *cell;
                    int position;
                    int currentLength;
                    int start;
                    int fillIndex;
                    int bestLength;
#endif

                    currentLength = 0;
                    bestLength = 0;
                    start = 0;
                    for (position = 0, cell = &grid[80]; position < WORLD_GRID_SIZE; ++position) {
                        if (cell[WORLD_GRID_SIZE] == WORLD_GRID_EMPTY &&
                            (*cell == WORLD_GRID_EMPTY ||
                             *cell == WORLD_GRID_RESERVED)) {
                            ++currentLength;
                        } else {
                            if (bestLength < currentLength) {
                                bestLength = currentLength;
                                start = position - currentLength;
                            }
                            currentLength = 0;
                        }
                        cell += 1;
                    }
                    if (bestLength < currentLength) {
                        bestLength = currentLength;
                        start = WORLD_GRID_SIZE - currentLength;
                    }

                    // The original bottom/right guards precede the length-three leftovers.
                    if (bestLength < 4)
                        break;
                    if (bestLength == 3 && (start == 0 || start == 7))
                        bottomLength = 2;
                    if (bestLength == 3 && start > 0 && start < 7)
                        break;
                    if (bestLength >= 4)
                        bottomLength = bestLength - 2;
                    if (bottomLength > 4)
                        bottomLength = 4;

                    startAtLowEnd = rand() % 2;
                    if (start > 0 && start + bottomLength <= WORLD_GRID_LAST)
                        ++start;
                    if (startAtLowEnd) {
                        grid[start + 90] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start + 1; fillIndex < start + bottomLength; ++fillIndex)
                            grid[fillIndex + 90] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    } else {
                        grid[start + bottomLength - 1 + 90] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start; fillIndex < start + bottomLength - 1; ++fillIndex)
                            grid[fillIndex + 90] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    }
                }
                break;

            case 3:
                {
#if _SPANISH
                    int fillIndex;
                    int rightLength;
                    int startAtLowEnd;
                    int bestLength;
                    short *cell;
                    int position;
                    int start;
                    int currentLength;
#else
                    // English source-order hypothesis (round edge-model-1);
                    // same uninitialized locals.
                    int bestLength;
                    int startAtLowEnd;
                    int start;
                    int position;
                    short *cell;
                    int currentLength;
                    int fillIndex;
                    int rightLength;
#endif

                    currentLength = 0;
                    bestLength = 0;
                    start = 0;
                    for (position = 0, cell = &grid[8]; position < WORLD_GRID_SIZE; ++position) {
                        if (cell[1] == WORLD_GRID_EMPTY &&
                            (*cell == WORLD_GRID_EMPTY ||
                             *cell == WORLD_GRID_RESERVED)) {
                            ++currentLength;
                        } else {
                            if (bestLength < currentLength) {
                                bestLength = currentLength;
                                start = position - currentLength;
                            }
                            currentLength = 0;
                        }
                        cell += WORLD_GRID_SIZE;
                    }
                    if (bestLength < currentLength) {
                        bestLength = currentLength;
                        start = WORLD_GRID_SIZE - currentLength;
                    }

                    if (bestLength < 4)
                        break;
                    if (bestLength == 3 && (start == 0 || start == 7))
                        rightLength = 2;
                    if (bestLength == 3 && start > 0 && start < 7)
                        break;
                    if (bestLength >= 4)
                        rightLength = bestLength - 2;
                    if (rightLength > 4)
                        rightLength = 4;

                    startAtLowEnd = rand() % 2;
                    if (start > 0 && start + rightLength <= WORLD_GRID_LAST)
                        ++start;
                    if (startAtLowEnd) {
                        grid[start * WORLD_GRID_SIZE + WORLD_GRID_LAST] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start + 1; fillIndex < start + rightLength; ++fillIndex)
                            grid[fillIndex * WORLD_GRID_SIZE + WORLD_GRID_LAST] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    } else {
                        grid[(start + rightLength - 1) * WORLD_GRID_SIZE + WORLD_GRID_LAST] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start; fillIndex < start + rightLength - 1; ++fillIndex)
                            grid[fillIndex * WORLD_GRID_SIZE + WORLD_GRID_LAST] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    }
                }
                break;

            default:
                ++attempts;
                break;
            }

            if (success || ++attempts > 200)
                ++finished;
        }
    }
}
// ---- 0x419990 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English round edge-model-1: compensates placeEdgeRuns' before -3 and
// opening-local -7 changes so getReqId and later functions keep their phase.
// Never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseGetReqId000, symbolPhaseGetReqId001, symbolPhaseGetReqId002, symbolPhaseGetReqId003,
    symbolPhaseGetReqId004, symbolPhaseGetReqId005, symbolPhaseGetReqId006, symbolPhaseGetReqId007,
    symbolPhaseGetReqId008, symbolPhaseGetReqId009;
#endif

int CDeskcppDoc::getReqId(short zoneIndex, short mode, int useOutput)
{
    int result = -1;
    int filterSpecialIds = 0;
    if (mode == 0)
        filterSpecialIds = 1;

    Zone *zone = (Zone *)DOC_THIS->zones.GetAt(zoneIndex);
    CWordArray candidates;
    int idIndex;

    if (useOutput != 0) {
        short idCount = (short)zone->outIds.GetSize();
        for (idIndex = 0; idIndex < idCount; ++idIndex) {
            int id = (int)zone->outIds[idIndex];
            if (DOC_THIS->containsObjectId((short)id))
                continue;

            if (filterSpecialIds) {
                candidates.Add((WORD)id);
                continue;
            }
            candidates.Add((WORD)id);
        }
    } else {
        short idCount = (short)zone->reqIds.GetSize();
        for (idIndex = 0; idIndex < idCount; ++idIndex) {
            int id = (int)zone->reqIds[idIndex];
            if (DOC_THIS->containsObjectId((short)id))
                continue;

            if (filterSpecialIds) {
                candidates.Add((WORD)id);
                continue;
            }
            candidates.Add((WORD)id);
        }
    }

    int candidateCount = candidates.GetSize();
    if (candidateCount > 0)
        result = (int)candidates[rand() % candidateCount];

    if (result < 0) {
        int objectCount = zone->objects.GetSize();
        for (int objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            ZoneHotspot *object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
            if (object->type == ZOBJ_DOOR_IN) {
                result = getReqId(object->param, mode, useOutput);
                if (result >= 0)
                    break;
            }
        }
    }

    return result;
}
// ---- 0x419b20 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before selectRecord: its
// candidates[recordIndex] SIB base/index order is exact only at running
// offsets 94, 95, 128 and 129 (recorded whole-TU sweep 0..255; 94 is the
// minimum). Round dp-1: 94 -> 90 keeps that running offset after
// placeEdgeRuns' four walker pointers; round pe-2: 90 -> 58 compensates the
// PlaceEdge block (32). Never referenced, emits no code or storage.
// English ct-edge-1: 16 -> 18 preserves the exact SIB order after the
// corrected edge CSE; shuffleRecords gives the extra two back.
extern int symbolPhaseSelectRecord000, symbolPhaseSelectRecord001, symbolPhaseSelectRecord002, symbolPhaseSelectRecord003,
    symbolPhaseSelectRecord004, symbolPhaseSelectRecord005, symbolPhaseSelectRecord006, symbolPhaseSelectRecord007,
    symbolPhaseSelectRecord008, symbolPhaseSelectRecord009, symbolPhaseSelectRecord010, symbolPhaseSelectRecord011,
    symbolPhaseSelectRecord012, symbolPhaseSelectRecord013, symbolPhaseSelectRecord014, symbolPhaseSelectRecord015
#if _SPANISH
    , symbolPhaseSelectRecord016, symbolPhaseSelectRecord017, symbolPhaseSelectRecord018, symbolPhaseSelectRecord019,
    symbolPhaseSelectRecord020, symbolPhaseSelectRecord021, symbolPhaseSelectRecord022, symbolPhaseSelectRecord023,
    symbolPhaseSelectRecord024, symbolPhaseSelectRecord025, symbolPhaseSelectRecord026, symbolPhaseSelectRecord027,
    symbolPhaseSelectRecord028, symbolPhaseSelectRecord029, symbolPhaseSelectRecord030, symbolPhaseSelectRecord031,
    symbolPhaseSelectRecord032, symbolPhaseSelectRecord033, symbolPhaseSelectRecord034, symbolPhaseSelectRecord035,
    symbolPhaseSelectRecord036, symbolPhaseSelectRecord037, symbolPhaseSelectRecord038, symbolPhaseSelectRecord039,
    symbolPhaseSelectRecord040, symbolPhaseSelectRecord041, symbolPhaseSelectRecord042, symbolPhaseSelectRecord043,
    symbolPhaseSelectRecord044, symbolPhaseSelectRecord045, symbolPhaseSelectRecord046, symbolPhaseSelectRecord047,
    symbolPhaseSelectRecord048, symbolPhaseSelectRecord049, symbolPhaseSelectRecord050, symbolPhaseSelectRecord051,
    symbolPhaseSelectRecord052, symbolPhaseSelectRecord053, symbolPhaseSelectRecord054, symbolPhaseSelectRecord055,
    symbolPhaseSelectRecord056, symbolPhaseSelectRecord057
#else
    , symbolPhaseSelectRecord016, symbolPhaseSelectRecord017
#endif
    ;

int CDeskcppDoc::selectRecord(short requiredId, short unusedNextId,
    short zoneType, int unusedFirstSelection)
{
    // Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
    // Stands in for unknown original locals; recorded in-body sweep 1..31 (25 best).
    // Never referenced, emits no code.
    int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04, symbolPhaseLocal05,
        symbolPhaseLocal06, symbolPhaseLocal07, symbolPhaseLocal08, symbolPhaseLocal09, symbolPhaseLocal10, symbolPhaseLocal11,
        symbolPhaseLocal12, symbolPhaseLocal13, symbolPhaseLocal14, symbolPhaseLocal15, symbolPhaseLocal16, symbolPhaseLocal17,
        symbolPhaseLocal18, symbolPhaseLocal19, symbolPhaseLocal20, symbolPhaseLocal21, symbolPhaseLocal22, symbolPhaseLocal23,
        symbolPhaseLocal24;
    Puzzle *record;
    short exhausted = 0;
    short recordCount = (short)DOC_THIS->puzzles.GetSize();
    int alreadySelected;
    int historyCount;
    int historyIndex;
    short recordIndex;
    int candidateCount;
    int index;
    CWordArray candidates;
    candidates.SetSize(0);

    for (recordIndex = 0; recordIndex < recordCount; ++recordIndex) {
        record = (Puzzle *)DOC_THIS->puzzles[recordIndex];
        switch (zoneType) {
        case ZONE_TYPE_GOAL:
            if (record->type == PUZZLE_TYPE_GOAL && !containsId(recordIndex))
                candidates.Add((WORD)recordIndex);
            break;
        case ZONE_TYPE_TRADE:
            if (record->type == PUZZLE_TYPE_TRADE && !containsId(recordIndex))
                candidates.Add((WORD)recordIndex);
            break;
        case ZONE_TYPE_USE:
            if (record->type == PUZZLE_TYPE_USE && !containsId(recordIndex))
                candidates.Add((WORD)recordIndex);
            break;
        case SELECT_FINAL_RECORD:
            if (record->type == PUZZLE_TYPE_FINAL) {
                alreadySelected = 0;
                switch (DOC_THIS->worldType) {
                case WORLD_TYPE_DESERT:
                    historyCount = DOC_THIS->goalLog.GetSize();
                    for (historyIndex = 0; historyIndex < historyCount; ++historyIndex) {
                        if (DOC_THIS->goalLog.GetAt(historyIndex) == recordIndex)
                            alreadySelected = 1;
                    }
                    break;
                case WORLD_TYPE_SNOW:
                    historyCount = DOC_THIS->words298.GetSize();
                    for (historyIndex = 0; historyIndex < historyCount; ++historyIndex) {
                        if (DOC_THIS->words298.GetAt(historyIndex) == recordIndex)
                            alreadySelected = 1;
                    }
                    break;
                case WORLD_TYPE_FOREST:
                    historyCount = DOC_THIS->words2AC.GetSize();
                    for (historyIndex = 0; historyIndex < historyCount; ++historyIndex) {
                        if (DOC_THIS->words2AC.GetAt(historyIndex) == recordIndex)
                            alreadySelected = 1;
                    }
                    break;
                }
                if (!alreadySelected || DOC_THIS->questPick >= 0) {
                    switch (DOC_THIS->worldType) {
                    case WORLD_TYPE_DESERT:
                        switch (recordIndex) {
                        case PUZZLE_INDEX_FREE_FALCON:
                        case PUZZLE_INDEX_RESCUE_HAN:
                        case PUZZLE_INDEX_RECOVER_SITH_AMULET:
                        case PUZZLE_INDEX_FIND_ADEGAN_CRYSTAL:
                        case PUZZLE_INDEX_REBUILD_THREEPIO:
                            candidates.Add((WORD)recordIndex);
                            break;
                        }
                        break;
                    case WORLD_TYPE_SNOW:
                        switch (recordIndex) {
                        case PUZZLE_INDEX_RESCUE_GENERAL_MARUTZ:
                        case PUZZLE_INDEX_DESTROY_DROID_FACTORY:
                        case PUZZLE_INDEX_WARN_REBELS:
                        case PUZZLE_INDEX_RESCUE_YODA:
                        case PUZZLE_INDEX_CLONING_MACHINE:
                            candidates.Add((WORD)recordIndex);
                            break;
                        }
                        break;
                    case WORLD_TYPE_FOREST:
                        switch (recordIndex) {
                        case PUZZLE_INDEX_FIND_LEIA:
                        case PUZZLE_INDEX_RECOVER_BATTLE_CODE:
                        case PUZZLE_INDEX_DESTROY_RELAY_STATION:
                        case PUZZLE_INDEX_DESTROY_BATTLE_STATION:
                        case PUZZLE_INDEX_RECOVER_EWOK_LANTERN:
                            candidates.Add((WORD)recordIndex);
                            break;
                        }
                        break;
                    }
                }
            }
            break;
        }
    }

    if (candidates.GetSize() <= 0)
        return -1;

    shuffleRecords(&candidates);
    candidateCount = candidates.GetSize();
    recordIndex = 0;
    while (!exhausted) {
        index = candidates[recordIndex];
        record = (Puzzle *)DOC_THIS->puzzles[candidates[recordIndex]];
        if (!containsId(index)) {
            switch (zoneType) {
            case ZONE_TYPE_GOAL:
                if (record->type == PUZZLE_TYPE_GOAL && record->id == requiredId)
                    return candidates[recordIndex];
                break;
            case ZONE_TYPE_TRADE:
                if (record->type == PUZZLE_TYPE_TRADE && record->id == requiredId)
                    return candidates[recordIndex];
                break;
            case ZONE_TYPE_USE:
                if (record->type == PUZZLE_TYPE_USE && record->id == requiredId)
                    return candidates[recordIndex];
                break;
            case SELECT_FINAL_RECORD:
                if (record->type == PUZZLE_TYPE_FINAL)
                    return candidates[recordIndex];
                break;
            }
        }
        if (!exhausted) {
            ++recordIndex;
            if (recordIndex >= candidateCount)
                ++exhausted;
        }
    }
    return -1;
}
// ---- 0x41a000 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Unknown original declarations before shuffleRecords. English moves 26
// existing before-selectRecord stand-ins here: before/local/following
// 16/25/195, versus Spanish 58/25/169. Each edition's exact total is fixed;
// the recorded fresh-PCH whole-TU sweep keeps all other methods unchanged.
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseShuffleRecords000, symbolPhaseShuffleRecords001, symbolPhaseShuffleRecords002, symbolPhaseShuffleRecords003,
    symbolPhaseShuffleRecords004, symbolPhaseShuffleRecords005, symbolPhaseShuffleRecords006, symbolPhaseShuffleRecords007,
    symbolPhaseShuffleRecords008, symbolPhaseShuffleRecords009, symbolPhaseShuffleRecords010, symbolPhaseShuffleRecords011,
    symbolPhaseShuffleRecords012, symbolPhaseShuffleRecords013, symbolPhaseShuffleRecords014, symbolPhaseShuffleRecords015,
    symbolPhaseShuffleRecords016, symbolPhaseShuffleRecords017, symbolPhaseShuffleRecords018, symbolPhaseShuffleRecords019,
    symbolPhaseShuffleRecords020, symbolPhaseShuffleRecords021, symbolPhaseShuffleRecords022, symbolPhaseShuffleRecords023,
    symbolPhaseShuffleRecords024, symbolPhaseShuffleRecords025, symbolPhaseShuffleRecords026, symbolPhaseShuffleRecords027,
    symbolPhaseShuffleRecords028, symbolPhaseShuffleRecords029, symbolPhaseShuffleRecords030, symbolPhaseShuffleRecords031,
    symbolPhaseShuffleRecords032, symbolPhaseShuffleRecords033, symbolPhaseShuffleRecords034, symbolPhaseShuffleRecords035,
    symbolPhaseShuffleRecords036, symbolPhaseShuffleRecords037, symbolPhaseShuffleRecords038, symbolPhaseShuffleRecords039,
    symbolPhaseShuffleRecords040, symbolPhaseShuffleRecords041, symbolPhaseShuffleRecords042, symbolPhaseShuffleRecords043,
    symbolPhaseShuffleRecords044, symbolPhaseShuffleRecords045, symbolPhaseShuffleRecords046, symbolPhaseShuffleRecords047,
    symbolPhaseShuffleRecords048, symbolPhaseShuffleRecords049, symbolPhaseShuffleRecords050, symbolPhaseShuffleRecords051,
    symbolPhaseShuffleRecords052, symbolPhaseShuffleRecords053, symbolPhaseShuffleRecords054, symbolPhaseShuffleRecords055,
    symbolPhaseShuffleRecords056, symbolPhaseShuffleRecords057, symbolPhaseShuffleRecords058, symbolPhaseShuffleRecords059,
    symbolPhaseShuffleRecords060, symbolPhaseShuffleRecords061, symbolPhaseShuffleRecords062, symbolPhaseShuffleRecords063,
    symbolPhaseShuffleRecords064, symbolPhaseShuffleRecords065, symbolPhaseShuffleRecords066, symbolPhaseShuffleRecords067,
    symbolPhaseShuffleRecords068, symbolPhaseShuffleRecords069, symbolPhaseShuffleRecords070, symbolPhaseShuffleRecords071,
    symbolPhaseShuffleRecords072, symbolPhaseShuffleRecords073, symbolPhaseShuffleRecords074, symbolPhaseShuffleRecords075,
    symbolPhaseShuffleRecords076, symbolPhaseShuffleRecords077, symbolPhaseShuffleRecords078, symbolPhaseShuffleRecords079,
    symbolPhaseShuffleRecords080, symbolPhaseShuffleRecords081, symbolPhaseShuffleRecords082, symbolPhaseShuffleRecords083,
    symbolPhaseShuffleRecords084, symbolPhaseShuffleRecords085, symbolPhaseShuffleRecords086, symbolPhaseShuffleRecords087,
    symbolPhaseShuffleRecords088, symbolPhaseShuffleRecords089, symbolPhaseShuffleRecords090, symbolPhaseShuffleRecords091,
    symbolPhaseShuffleRecords092, symbolPhaseShuffleRecords093, symbolPhaseShuffleRecords094, symbolPhaseShuffleRecords095,
    symbolPhaseShuffleRecords096, symbolPhaseShuffleRecords097, symbolPhaseShuffleRecords098, symbolPhaseShuffleRecords099,
    symbolPhaseShuffleRecords100, symbolPhaseShuffleRecords101, symbolPhaseShuffleRecords102, symbolPhaseShuffleRecords103,
    symbolPhaseShuffleRecords104, symbolPhaseShuffleRecords105, symbolPhaseShuffleRecords106, symbolPhaseShuffleRecords107,
    symbolPhaseShuffleRecords108, symbolPhaseShuffleRecords109, symbolPhaseShuffleRecords110, symbolPhaseShuffleRecords111,
    symbolPhaseShuffleRecords112, symbolPhaseShuffleRecords113, symbolPhaseShuffleRecords114, symbolPhaseShuffleRecords115,
    symbolPhaseShuffleRecords116, symbolPhaseShuffleRecords117, symbolPhaseShuffleRecords118, symbolPhaseShuffleRecords119,
    symbolPhaseShuffleRecords120, symbolPhaseShuffleRecords121, symbolPhaseShuffleRecords122, symbolPhaseShuffleRecords123,
    symbolPhaseShuffleRecords124, symbolPhaseShuffleRecords125, symbolPhaseShuffleRecords126, symbolPhaseShuffleRecords127,
    symbolPhaseShuffleRecords128, symbolPhaseShuffleRecords129, symbolPhaseShuffleRecords130, symbolPhaseShuffleRecords131,
    symbolPhaseShuffleRecords132, symbolPhaseShuffleRecords133, symbolPhaseShuffleRecords134, symbolPhaseShuffleRecords135,
    symbolPhaseShuffleRecords136, symbolPhaseShuffleRecords137, symbolPhaseShuffleRecords138, symbolPhaseShuffleRecords139,
    symbolPhaseShuffleRecords140, symbolPhaseShuffleRecords141, symbolPhaseShuffleRecords142, symbolPhaseShuffleRecords143,
    symbolPhaseShuffleRecords144, symbolPhaseShuffleRecords145, symbolPhaseShuffleRecords146, symbolPhaseShuffleRecords147,
    symbolPhaseShuffleRecords148, symbolPhaseShuffleRecords149, symbolPhaseShuffleRecords150, symbolPhaseShuffleRecords151,
    symbolPhaseShuffleRecords152, symbolPhaseShuffleRecords153, symbolPhaseShuffleRecords154, symbolPhaseShuffleRecords155,
    symbolPhaseShuffleRecords156, symbolPhaseShuffleRecords157, symbolPhaseShuffleRecords158, symbolPhaseShuffleRecords159,
    symbolPhaseShuffleRecords160, symbolPhaseShuffleRecords161, symbolPhaseShuffleRecords162, symbolPhaseShuffleRecords163,
    symbolPhaseShuffleRecords164, symbolPhaseShuffleRecords165, symbolPhaseShuffleRecords166, symbolPhaseShuffleRecords167,
    symbolPhaseShuffleRecords168;
#else
// English ct-edge-1: 150 (Ms1 184, less the family's 32 and selectRecord's 2).
// The TU total and every following function retain their cumulative count.
extern int symbolPhaseMs1shuffleRecords000, symbolPhaseMs1shuffleRecords001, symbolPhaseMs1shuffleRecords002, symbolPhaseMs1shuffleRecords003,
    symbolPhaseMs1shuffleRecords004, symbolPhaseMs1shuffleRecords005, symbolPhaseMs1shuffleRecords006, symbolPhaseMs1shuffleRecords007,
    symbolPhaseMs1shuffleRecords008, symbolPhaseMs1shuffleRecords009, symbolPhaseMs1shuffleRecords010, symbolPhaseMs1shuffleRecords011,
    symbolPhaseMs1shuffleRecords012, symbolPhaseMs1shuffleRecords013, symbolPhaseMs1shuffleRecords014, symbolPhaseMs1shuffleRecords015,
    symbolPhaseMs1shuffleRecords016, symbolPhaseMs1shuffleRecords017, symbolPhaseMs1shuffleRecords018, symbolPhaseMs1shuffleRecords019,
    symbolPhaseMs1shuffleRecords020, symbolPhaseMs1shuffleRecords021, symbolPhaseMs1shuffleRecords022, symbolPhaseMs1shuffleRecords023,
    symbolPhaseMs1shuffleRecords024, symbolPhaseMs1shuffleRecords025, symbolPhaseMs1shuffleRecords026, symbolPhaseMs1shuffleRecords027,
    symbolPhaseMs1shuffleRecords028, symbolPhaseMs1shuffleRecords029, symbolPhaseMs1shuffleRecords030, symbolPhaseMs1shuffleRecords031,
    symbolPhaseMs1shuffleRecords032, symbolPhaseMs1shuffleRecords033, symbolPhaseMs1shuffleRecords034, symbolPhaseMs1shuffleRecords035,
    symbolPhaseMs1shuffleRecords036, symbolPhaseMs1shuffleRecords037, symbolPhaseMs1shuffleRecords038, symbolPhaseMs1shuffleRecords039,
    symbolPhaseMs1shuffleRecords040, symbolPhaseMs1shuffleRecords041, symbolPhaseMs1shuffleRecords042, symbolPhaseMs1shuffleRecords043,
    symbolPhaseMs1shuffleRecords044, symbolPhaseMs1shuffleRecords045, symbolPhaseMs1shuffleRecords046, symbolPhaseMs1shuffleRecords047,
    symbolPhaseMs1shuffleRecords048, symbolPhaseMs1shuffleRecords049, symbolPhaseMs1shuffleRecords050, symbolPhaseMs1shuffleRecords051,
    symbolPhaseMs1shuffleRecords052, symbolPhaseMs1shuffleRecords053, symbolPhaseMs1shuffleRecords054, symbolPhaseMs1shuffleRecords055,
    symbolPhaseMs1shuffleRecords056, symbolPhaseMs1shuffleRecords057, symbolPhaseMs1shuffleRecords058, symbolPhaseMs1shuffleRecords059,
    symbolPhaseMs1shuffleRecords060, symbolPhaseMs1shuffleRecords061, symbolPhaseMs1shuffleRecords062, symbolPhaseMs1shuffleRecords063,
    symbolPhaseMs1shuffleRecords064, symbolPhaseMs1shuffleRecords065, symbolPhaseMs1shuffleRecords066, symbolPhaseMs1shuffleRecords067,
    symbolPhaseMs1shuffleRecords068, symbolPhaseMs1shuffleRecords069, symbolPhaseMs1shuffleRecords070, symbolPhaseMs1shuffleRecords071,
    symbolPhaseMs1shuffleRecords072, symbolPhaseMs1shuffleRecords073, symbolPhaseMs1shuffleRecords074, symbolPhaseMs1shuffleRecords075,
    symbolPhaseMs1shuffleRecords076, symbolPhaseMs1shuffleRecords077, symbolPhaseMs1shuffleRecords078, symbolPhaseMs1shuffleRecords079,
    symbolPhaseMs1shuffleRecords080, symbolPhaseMs1shuffleRecords081, symbolPhaseMs1shuffleRecords082, symbolPhaseMs1shuffleRecords083,
    symbolPhaseMs1shuffleRecords084, symbolPhaseMs1shuffleRecords085, symbolPhaseMs1shuffleRecords086, symbolPhaseMs1shuffleRecords087,
    symbolPhaseMs1shuffleRecords088, symbolPhaseMs1shuffleRecords089, symbolPhaseMs1shuffleRecords090, symbolPhaseMs1shuffleRecords091,
    symbolPhaseMs1shuffleRecords092, symbolPhaseMs1shuffleRecords093, symbolPhaseMs1shuffleRecords094, symbolPhaseMs1shuffleRecords095,
    symbolPhaseMs1shuffleRecords096, symbolPhaseMs1shuffleRecords097, symbolPhaseMs1shuffleRecords098, symbolPhaseMs1shuffleRecords099,
    symbolPhaseMs1shuffleRecords100, symbolPhaseMs1shuffleRecords101, symbolPhaseMs1shuffleRecords102, symbolPhaseMs1shuffleRecords103,
    symbolPhaseMs1shuffleRecords104, symbolPhaseMs1shuffleRecords105, symbolPhaseMs1shuffleRecords106, symbolPhaseMs1shuffleRecords107,
    symbolPhaseMs1shuffleRecords108, symbolPhaseMs1shuffleRecords109, symbolPhaseMs1shuffleRecords110, symbolPhaseMs1shuffleRecords111,
    symbolPhaseMs1shuffleRecords112, symbolPhaseMs1shuffleRecords113, symbolPhaseMs1shuffleRecords114, symbolPhaseMs1shuffleRecords115,
    symbolPhaseMs1shuffleRecords116, symbolPhaseMs1shuffleRecords117, symbolPhaseMs1shuffleRecords118, symbolPhaseMs1shuffleRecords119,
    symbolPhaseMs1shuffleRecords120, symbolPhaseMs1shuffleRecords121, symbolPhaseMs1shuffleRecords122, symbolPhaseMs1shuffleRecords123,
    symbolPhaseMs1shuffleRecords124, symbolPhaseMs1shuffleRecords125, symbolPhaseMs1shuffleRecords126, symbolPhaseMs1shuffleRecords127,
    symbolPhaseMs1shuffleRecords128, symbolPhaseMs1shuffleRecords129, symbolPhaseMs1shuffleRecords130, symbolPhaseMs1shuffleRecords131,
    symbolPhaseMs1shuffleRecords132, symbolPhaseMs1shuffleRecords133, symbolPhaseMs1shuffleRecords134, symbolPhaseMs1shuffleRecords135,
    symbolPhaseMs1shuffleRecords136, symbolPhaseMs1shuffleRecords137, symbolPhaseMs1shuffleRecords138, symbolPhaseMs1shuffleRecords139,
    symbolPhaseMs1shuffleRecords140, symbolPhaseMs1shuffleRecords141, symbolPhaseMs1shuffleRecords142, symbolPhaseMs1shuffleRecords143,
    symbolPhaseMs1shuffleRecords144, symbolPhaseMs1shuffleRecords145, symbolPhaseMs1shuffleRecords146, symbolPhaseMs1shuffleRecords147,
    symbolPhaseMs1shuffleRecords148, symbolPhaseMs1shuffleRecords149;
#endif

void CDeskcppDoc::shuffleRecords(CWordArray *values)
{
    short i;
    short count = (short)values->GetSize();
    if (count <= 0)
        return;

    CWordArray shuffled;
    int size = count;
    shuffled.SetSize(size);
    short destination;

    for (i = 0; i < count; ++i)
        shuffled[i] = 0xFFFF;

    for (i = 0; i < count; ++i) {
        destination = (short)(rand() % size);
        if (shuffled[destination] == 0xFFFF) {
            shuffled[destination] = (*values)[i];
            (*values)[i] = 0xFFFF;
        }
    }

    short j;
    for (j = count - 1; j >= 0; --j) {
        // Preserve the original WORD promotion, including marked entries.
        if ((*values)[j] != -1) {
            int available = 0;
            short placed = 0;
            do {
                for (int k = 0; k < count; ++k) {
                    if (shuffled[k] == 0xFFFF)
                        available = 1;
                }
                if (!available)
                    break;
                destination = (short)(rand() % size);
                if (shuffled[destination] == 0xFFFF) {
                    ++placed;
                    shuffled[destination] = (*values)[j];
                    (*values)[j] = 0xFFFF;
                }
            } while (!placed);
        }
    }

    for (i = 0; i < count; ++i)
        (*values)[i] = shuffled[i];
}
// ---- 0x41a190 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Compensates the selectRecord block (see shuffleRecords' block above);
// never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseGenerateZone000, symbolPhaseGenerateZone001, symbolPhaseGenerateZone002, symbolPhaseGenerateZone003,
    symbolPhaseGenerateZone004, symbolPhaseGenerateZone005, symbolPhaseGenerateZone006, symbolPhaseGenerateZone007,
    symbolPhaseGenerateZone008, symbolPhaseGenerateZone009, symbolPhaseGenerateZone010, symbolPhaseGenerateZone011,
    symbolPhaseGenerateZone012, symbolPhaseGenerateZone013, symbolPhaseGenerateZone014, symbolPhaseGenerateZone015,
    symbolPhaseGenerateZone016, symbolPhaseGenerateZone017, symbolPhaseGenerateZone018, symbolPhaseGenerateZone019,
    symbolPhaseGenerateZone020, symbolPhaseGenerateZone021, symbolPhaseGenerateZone022, symbolPhaseGenerateZone023,
    symbolPhaseGenerateZone024, symbolPhaseGenerateZone025, symbolPhaseGenerateZone026, symbolPhaseGenerateZone027,
    symbolPhaseGenerateZone028, symbolPhaseGenerateZone029, symbolPhaseGenerateZone030, symbolPhaseGenerateZone031,
    symbolPhaseGenerateZone032, symbolPhaseGenerateZone033, symbolPhaseGenerateZone034, symbolPhaseGenerateZone035,
    symbolPhaseGenerateZone036, symbolPhaseGenerateZone037, symbolPhaseGenerateZone038, symbolPhaseGenerateZone039,
    symbolPhaseGenerateZone040, symbolPhaseGenerateZone041, symbolPhaseGenerateZone042, symbolPhaseGenerateZone043,
    symbolPhaseGenerateZone044, symbolPhaseGenerateZone045, symbolPhaseGenerateZone046, symbolPhaseGenerateZone047,
    symbolPhaseGenerateZone048, symbolPhaseGenerateZone049, symbolPhaseGenerateZone050, symbolPhaseGenerateZone051,
    symbolPhaseGenerateZone052, symbolPhaseGenerateZone053, symbolPhaseGenerateZone054, symbolPhaseGenerateZone055,
    symbolPhaseGenerateZone056, symbolPhaseGenerateZone057, symbolPhaseGenerateZone058, symbolPhaseGenerateZone059,
    symbolPhaseGenerateZone060, symbolPhaseGenerateZone061, symbolPhaseGenerateZone062, symbolPhaseGenerateZone063,
    symbolPhaseGenerateZone064, symbolPhaseGenerateZone065, symbolPhaseGenerateZone066, symbolPhaseGenerateZone067,
    symbolPhaseGenerateZone068, symbolPhaseGenerateZone069, symbolPhaseGenerateZone070, symbolPhaseGenerateZone071,
    symbolPhaseGenerateZone072, symbolPhaseGenerateZone073, symbolPhaseGenerateZone074, symbolPhaseGenerateZone075,
    symbolPhaseGenerateZone076, symbolPhaseGenerateZone077, symbolPhaseGenerateZone078, symbolPhaseGenerateZone079,
    symbolPhaseGenerateZone080, symbolPhaseGenerateZone081, symbolPhaseGenerateZone082, symbolPhaseGenerateZone083,
    symbolPhaseGenerateZone084, symbolPhaseGenerateZone085, symbolPhaseGenerateZone086, symbolPhaseGenerateZone087,
    symbolPhaseGenerateZone088, symbolPhaseGenerateZone089, symbolPhaseGenerateZone090, symbolPhaseGenerateZone091,
    symbolPhaseGenerateZone092, symbolPhaseGenerateZone093, symbolPhaseGenerateZone094, symbolPhaseGenerateZone095,
    symbolPhaseGenerateZone096, symbolPhaseGenerateZone097, symbolPhaseGenerateZone098, symbolPhaseGenerateZone099,
    symbolPhaseGenerateZone100, symbolPhaseGenerateZone101, symbolPhaseGenerateZone102, symbolPhaseGenerateZone103,
    symbolPhaseGenerateZone104, symbolPhaseGenerateZone105, symbolPhaseGenerateZone106, symbolPhaseGenerateZone107,
    symbolPhaseGenerateZone108, symbolPhaseGenerateZone109, symbolPhaseGenerateZone110, symbolPhaseGenerateZone111,
    symbolPhaseGenerateZone112, symbolPhaseGenerateZone113, symbolPhaseGenerateZone114, symbolPhaseGenerateZone115,
    symbolPhaseGenerateZone116, symbolPhaseGenerateZone117, symbolPhaseGenerateZone118, symbolPhaseGenerateZone119,
    symbolPhaseGenerateZone120, symbolPhaseGenerateZone121, symbolPhaseGenerateZone122, symbolPhaseGenerateZone123,
    symbolPhaseGenerateZone124, symbolPhaseGenerateZone125, symbolPhaseGenerateZone126, symbolPhaseGenerateZone127,
    symbolPhaseGenerateZone128, symbolPhaseGenerateZone129, symbolPhaseGenerateZone130, symbolPhaseGenerateZone131,
    symbolPhaseGenerateZone132, symbolPhaseGenerateZone133, symbolPhaseGenerateZone134, symbolPhaseGenerateZone135,
    symbolPhaseGenerateZone136, symbolPhaseGenerateZone137, symbolPhaseGenerateZone138, symbolPhaseGenerateZone139,
    symbolPhaseGenerateZone140, symbolPhaseGenerateZone141, symbolPhaseGenerateZone142, symbolPhaseGenerateZone143,
    symbolPhaseGenerateZone144, symbolPhaseGenerateZone145, symbolPhaseGenerateZone146, symbolPhaseGenerateZone147,
    symbolPhaseGenerateZone148, symbolPhaseGenerateZone149, symbolPhaseGenerateZone150, symbolPhaseGenerateZone151,
    symbolPhaseGenerateZone152, symbolPhaseGenerateZone153, symbolPhaseGenerateZone154, symbolPhaseGenerateZone155,
    symbolPhaseGenerateZone156, symbolPhaseGenerateZone157, symbolPhaseGenerateZone158, symbolPhaseGenerateZone159,
    symbolPhaseGenerateZone160, symbolPhaseGenerateZone161, symbolPhaseGenerateZone162, symbolPhaseGenerateZone163,
    symbolPhaseGenerateZone164, symbolPhaseGenerateZone165, symbolPhaseGenerateZone166, symbolPhaseGenerateZone167,
    symbolPhaseGenerateZone168, symbolPhaseGenerateZone169, symbolPhaseGenerateZone170;
#else
// English Ms1: 186 (recorded multi-target sweep; Spanish unchanged).
// English Ms3: 26 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs3generateZone000, symbolPhaseMs3generateZone001, symbolPhaseMs3generateZone002, symbolPhaseMs3generateZone003,
    symbolPhaseMs3generateZone004, symbolPhaseMs3generateZone005, symbolPhaseMs3generateZone006, symbolPhaseMs3generateZone007,
    symbolPhaseMs3generateZone008, symbolPhaseMs3generateZone009, symbolPhaseMs3generateZone010, symbolPhaseMs3generateZone011,
    symbolPhaseMs3generateZone012, symbolPhaseMs3generateZone013, symbolPhaseMs3generateZone014, symbolPhaseMs3generateZone015,
    symbolPhaseMs3generateZone016, symbolPhaseMs3generateZone017, symbolPhaseMs3generateZone018, symbolPhaseMs3generateZone019,
    symbolPhaseMs3generateZone020, symbolPhaseMs3generateZone021, symbolPhaseMs3generateZone022, symbolPhaseMs3generateZone023,
    symbolPhaseMs3generateZone024, symbolPhaseMs3generateZone025;
#endif

// Source-first: native code/placement still differ from fn_0041a190.
// The complete native contribution includes compiler-owned tables and cleanup.
short CDeskcppDoc::generateZone(short zoneType, short selectionIndex,
    short outputIndex, short requiredId, short outputId, short placementDepth,
    short useQuestList)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
#if _SPANISH
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2;
#else
    // English: 26 unused locals; the final former stand-in is now the real
    // promoted selection-slot cache. Authored symbol count stays unchanged.
int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04, symbolPhaseLocal05, symbolPhaseLocal06, symbolPhaseLocal07, symbolPhaseLocal08, symbolPhaseLocal09, symbolPhaseLocal10, symbolPhaseLocal11, symbolPhaseLocal12, symbolPhaseLocal13, symbolPhaseLocal14, symbolPhaseLocal15, symbolPhaseLocal16, symbolPhaseLocal17, symbolPhaseLocal18, symbolPhaseLocal19, symbolPhaseLocal20, symbolPhaseLocal21, symbolPhaseLocal22, symbolPhaseLocal23, symbolPhaseLocal24, symbolPhaseLocal25;
    int selectionSlot;
#endif
    int zoneCount;
    short zoneIndex;
    short candidateCount;
    Zone *zone;
    short candidateIndex;
    int exhausted;
    short i;
    int firstSelection;

    zoneCount = DOC_THIS->zones.GetSize();
    exhausted = 0;
    i = 0;
    firstSelection = 0;

    if (selectionIndex == 0)
        firstSelection = 1;

    CWordArray candidates;
    candidates.SetSize(i);

    for (i = 0; i < zoneCount; ++i) {
        zone = reinterpret_cast<Zone *>(DOC_THIS->zones[i]);
        if (zone != (Zone *)-1
            && zone->trailingStateB == DOC_THIS->worldType) {
            switch (zoneType) {
            case ZONE_TYPE_EMPTY: case ZONE_TYPE_BLOCKADE_NORTH: case ZONE_TYPE_BLOCKADE_SOUTH: case ZONE_TYPE_BLOCKADE_EAST: case ZONE_TYPE_BLOCKADE_WEST: case ZONE_TYPE_GATEWAY_START: case ZONE_TYPE_GATEWAY_END:
            case ZONE_TYPE_GOAL: case ZONE_TYPE_TOWN: case ZONE_TYPE_TRADE: case ZONE_TYPE_USE:
                if ((short)zone->type == zoneType)
                    candidates.Add((WORD)i);
                break;
            case ZONE_TYPE_FIND:
                if (zone->type == ZONE_TYPE_FIND || zone->type == ZONE_TYPE_FIND_UNIQUE_WEAPON)
                    candidates.Add((WORD)i);
                break;
            }
        }
    }

    if (candidates.GetSize() == 0)
        return -1;

    shuffleRecords(&candidates);
    candidateCount = (short)candidates.GetSize();
    candidateIndex = 0;
    while (!exhausted) {
        zoneIndex = (short)candidates[candidateIndex];
        zone = (Zone *)DOC_THIS->zones[zoneIndex];
        if (!DOC_THIS->isZoneExcluded(zoneIndex)
            || (zoneType == ZONE_TYPE_GOAL && DOC_THIS->questPick > 0)) {
            switch (zoneType) {
            case ZONE_TYPE_EMPTY:
                if (DOC_THIS->bareRoom == 0) {
                    if (zone->type == ZONE_TYPE_EMPTY)
                        return zoneIndex;
                } else {
                    int objectCount = zone->objects.GetSize();
                    if (objectCount <= 0)
                        return zoneIndex;
                    // The original nonempty bare-room scan never returns this zone.
                    int objectIndex;
                    for (objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
                        if (((ZoneHotspot *)zone->objects[objectIndex])->type == ZOBJ_MAP_TRAVEL)
                            break;
                    }
                    if (objectIndex < objectCount)
                        break;
                }
                break;
            case ZONE_TYPE_BLOCKADE_NORTH:
                if (zone->type == ZONE_TYPE_BLOCKADE_NORTH && placeZoneObject(zoneIndex, placementDepth, 0) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_BLOCKADE_SOUTH:
                if (zone->type == ZONE_TYPE_BLOCKADE_SOUTH && placeZoneObject(zoneIndex, placementDepth, 0) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_BLOCKADE_EAST:
                if (zone->type == ZONE_TYPE_BLOCKADE_EAST && placeZoneObject(zoneIndex, placementDepth, 0) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_BLOCKADE_WEST:
                if (zone->type == ZONE_TYPE_BLOCKADE_WEST && placeZoneObject(zoneIndex, placementDepth, 0) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_GATEWAY_START:
                if (zone->type == ZONE_TYPE_GATEWAY_START && placeZoneObject(zoneIndex, placementDepth, 0) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_GATEWAY_END:
                if (zone->type == ZONE_TYPE_GATEWAY_END && placeZoneObject(zoneIndex, placementDepth, 0) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_GOAL:
                if (zone->type == ZONE_TYPE_GOAL
                    && DOC_THIS->hasLinkedRewardTile(zoneIndex, requiredId) == 1
                    && DOC_THIS->hasLinkedRewardTile(zoneIndex, outputId) == 1) {
                    int itemId = getReqId(zoneIndex, selectionIndex, 0);
                    int outputItemId = getReqId(zoneIndex, outputIndex, 1);
                    if (itemId >= 0 && outputItemId >= 0) {
                        int recordIndex = selectRecord((short)itemId, requiredId, 10, firstSelection);
                        if (recordIndex >= 0)
                            DOC_THIS->excludedZones.Add((WORD)recordIndex);
                        int outputRecordIndex = selectRecord((short)outputItemId, outputId, 10, firstSelection);
                        if (outputRecordIndex >= 0)
                            DOC_THIS->excludedZones.Add((WORD)outputRecordIndex);
                        if (recordIndex >= 0 && outputRecordIndex >= 0) {
                            DOC_THIS->questIds[selectionIndex] = (WORD)recordIndex;
                            DOC_THIS->usedRecs[outputIndex] = (WORD)outputRecordIndex;
                            if (setupGoalZone(zoneIndex, selectionIndex, outputIndex,
                                placementDepth, useQuestList) == 1) {
                                DOC_THIS->addId((short)itemId, placementDepth);
                                DOC_THIS->addId((short)outputItemId, placementDepth);
                                return zoneIndex;
                            }
                            // Roll back the chains, not the appended record exclusions.
                            DOC_THIS->questIds[selectionIndex] = 0xFFFF;
                            DOC_THIS->usedRecs[outputIndex] = 0xFFFF;
                        }
                    }
                }
                break;
            case ZONE_TYPE_TOWN:
                if (zone->type == ZONE_TYPE_TOWN)
                    return zoneIndex;
                break;
            case ZONE_TYPE_TRADE:
                if (zone->type == ZONE_TYPE_TRADE
                    && DOC_THIS->hasLinkedRewardTile(zoneIndex, requiredId) == 1) {
                    int itemId = getReqId(zoneIndex, selectionIndex, 0);
                    if (itemId >= 0) {
                        int recordIndex = selectRecord((short)itemId, requiredId, 15, firstSelection);
                        if (recordIndex >= 0) {
                            // Source-form hypothesis (round gz-arm-1): the target list, its
                            // slot and the record value are chosen per list, then stored once.
#if _SPANISH
                            WORD *ids;
                            int slot;
#else
                            // English source-form hypothesis: index before base.
                            int slot;
                            WORD *ids;
#endif
                            WORD record;
                            if (!useQuestList) {
#if _SPANISH
                                ids = &DOC_THIS->usedRecs[0];
                                slot = selectionIndex;
#else
                                slot = selectionIndex;
                                ids = &DOC_THIS->usedRecs[0];
#endif
                                record = (WORD)recordIndex;
                            } else {
#if _SPANISH
                                ids = &DOC_THIS->questIds[0];
                                slot = selectionIndex;
#else
                                slot = selectionIndex;
                                ids = &DOC_THIS->questIds[0];
#endif
                                record = (WORD)recordIndex;
                            }
                            ids[slot] = record;
                            if (setupTradeZone(zoneIndex, selectionIndex, placementDepth,
                                useQuestList) == 1) {
                                DOC_THIS->excludedZones.Add(record);
                                DOC_THIS->addId((short)itemId, placementDepth);
                                return zoneIndex;
                            }
                        }
                    }
                }
                break;
            case ZONE_TYPE_USE:
                if (zone->type == ZONE_TYPE_USE
                    && DOC_THIS->hasLinkedRewardTile(zoneIndex, requiredId) == 1) {
                    int itemId = getReqId(zoneIndex, selectionIndex, 0);
                    if (itemId >= 0) {
                        int recordIndex = selectRecord((short)itemId, requiredId, 16, firstSelection);
                        if (recordIndex >= 0) {
                            // Source-form hypothesis (round gz-ptr-1): the selected list's
                            // data pointer is advanced to the slot in its own statement.
#if !_SPANISH
                            // English promotes the immutable index before choosing the list.
                            selectionSlot = selectionIndex;
#endif
                            WORD *ids = useQuestList ? &DOC_THIS->questIds[0]
                               : &DOC_THIS->usedRecs[0];
#if _SPANISH
                            ids += selectionIndex;
#else
                            ids += selectionSlot;
#endif
                            *ids = (WORD)recordIndex;
                            if (configureUseZone(zoneIndex, selectionIndex, placementDepth,
                                useQuestList) == 1) {
                                DOC_THIS->excludedZones.Add((WORD)recordIndex);
                                DOC_THIS->addId((short)itemId, placementDepth);
                                return zoneIndex;
                            }
                        }
                    }
                }
                break;
            case ZONE_TYPE_FIND:
                if ((zone->type == ZONE_TYPE_FIND || zone->type == ZONE_TYPE_FIND_UNIQUE_WEAPON)
                    && placeZoneChain(zoneIndex, requiredId, placementDepth) == 1)
                    return zoneIndex;
                break;
            }
        }
        ++candidateIndex;
        if (candidateIndex >= candidateCount)
            ++exhausted;
    }
    return -1;
}
// ---- 0x41a8a0 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseAvail00, symbolPhaseAvail01, symbolPhaseAvail02, symbolPhaseAvail03,
    symbolPhaseAvail04, symbolPhaseAvail05, symbolPhaseAvail06, symbolPhaseAvail07,
    symbolPhaseAvail08, symbolPhaseAvail09, symbolPhaseAvail10, symbolPhaseAvail11,
    symbolPhaseAvail12, symbolPhaseAvail13, symbolPhaseAvail14, symbolPhaseAvail15,
    symbolPhaseAvail16, symbolPhaseAvail17, symbolPhaseAvail18, symbolPhaseAvail19,
    symbolPhaseAvail20, symbolPhaseAvail21, symbolPhaseAvail22, symbolPhaseAvail23,
    symbolPhaseAvail24;
#else
// English Ms1: 17 (recorded multi-target sweep; Spanish unchanged).
// English Ms3: 153 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs3zoneAvailable000, symbolPhaseMs3zoneAvailable001, symbolPhaseMs3zoneAvailable002, symbolPhaseMs3zoneAvailable003,
    symbolPhaseMs3zoneAvailable004, symbolPhaseMs3zoneAvailable005, symbolPhaseMs3zoneAvailable006, symbolPhaseMs3zoneAvailable007,
    symbolPhaseMs3zoneAvailable008, symbolPhaseMs3zoneAvailable009, symbolPhaseMs3zoneAvailable010, symbolPhaseMs3zoneAvailable011,
    symbolPhaseMs3zoneAvailable012, symbolPhaseMs3zoneAvailable013, symbolPhaseMs3zoneAvailable014, symbolPhaseMs3zoneAvailable015,
    symbolPhaseMs3zoneAvailable016, symbolPhaseMs3zoneAvailable017, symbolPhaseMs3zoneAvailable018, symbolPhaseMs3zoneAvailable019,
    symbolPhaseMs3zoneAvailable020, symbolPhaseMs3zoneAvailable021, symbolPhaseMs3zoneAvailable022, symbolPhaseMs3zoneAvailable023,
    symbolPhaseMs3zoneAvailable024, symbolPhaseMs3zoneAvailable025, symbolPhaseMs3zoneAvailable026, symbolPhaseMs3zoneAvailable027,
    symbolPhaseMs3zoneAvailable028, symbolPhaseMs3zoneAvailable029, symbolPhaseMs3zoneAvailable030, symbolPhaseMs3zoneAvailable031,
    symbolPhaseMs3zoneAvailable032, symbolPhaseMs3zoneAvailable033, symbolPhaseMs3zoneAvailable034, symbolPhaseMs3zoneAvailable035,
    symbolPhaseMs3zoneAvailable036, symbolPhaseMs3zoneAvailable037, symbolPhaseMs3zoneAvailable038, symbolPhaseMs3zoneAvailable039,
    symbolPhaseMs3zoneAvailable040, symbolPhaseMs3zoneAvailable041, symbolPhaseMs3zoneAvailable042, symbolPhaseMs3zoneAvailable043,
    symbolPhaseMs3zoneAvailable044, symbolPhaseMs3zoneAvailable045, symbolPhaseMs3zoneAvailable046, symbolPhaseMs3zoneAvailable047,
    symbolPhaseMs3zoneAvailable048, symbolPhaseMs3zoneAvailable049, symbolPhaseMs3zoneAvailable050, symbolPhaseMs3zoneAvailable051,
    symbolPhaseMs3zoneAvailable052, symbolPhaseMs3zoneAvailable053, symbolPhaseMs3zoneAvailable054, symbolPhaseMs3zoneAvailable055,
    symbolPhaseMs3zoneAvailable056, symbolPhaseMs3zoneAvailable057, symbolPhaseMs3zoneAvailable058, symbolPhaseMs3zoneAvailable059,
    symbolPhaseMs3zoneAvailable060, symbolPhaseMs3zoneAvailable061, symbolPhaseMs3zoneAvailable062, symbolPhaseMs3zoneAvailable063,
    symbolPhaseMs3zoneAvailable064, symbolPhaseMs3zoneAvailable065, symbolPhaseMs3zoneAvailable066, symbolPhaseMs3zoneAvailable067,
    symbolPhaseMs3zoneAvailable068, symbolPhaseMs3zoneAvailable069, symbolPhaseMs3zoneAvailable070, symbolPhaseMs3zoneAvailable071,
    symbolPhaseMs3zoneAvailable072, symbolPhaseMs3zoneAvailable073, symbolPhaseMs3zoneAvailable074, symbolPhaseMs3zoneAvailable075,
    symbolPhaseMs3zoneAvailable076, symbolPhaseMs3zoneAvailable077, symbolPhaseMs3zoneAvailable078, symbolPhaseMs3zoneAvailable079,
    symbolPhaseMs3zoneAvailable080, symbolPhaseMs3zoneAvailable081, symbolPhaseMs3zoneAvailable082, symbolPhaseMs3zoneAvailable083,
    symbolPhaseMs3zoneAvailable084, symbolPhaseMs3zoneAvailable085, symbolPhaseMs3zoneAvailable086, symbolPhaseMs3zoneAvailable087,
    symbolPhaseMs3zoneAvailable088, symbolPhaseMs3zoneAvailable089, symbolPhaseMs3zoneAvailable090, symbolPhaseMs3zoneAvailable091,
    symbolPhaseMs3zoneAvailable092, symbolPhaseMs3zoneAvailable093, symbolPhaseMs3zoneAvailable094, symbolPhaseMs3zoneAvailable095,
    symbolPhaseMs3zoneAvailable096, symbolPhaseMs3zoneAvailable097, symbolPhaseMs3zoneAvailable098, symbolPhaseMs3zoneAvailable099,
    symbolPhaseMs3zoneAvailable100, symbolPhaseMs3zoneAvailable101, symbolPhaseMs3zoneAvailable102, symbolPhaseMs3zoneAvailable103,
    symbolPhaseMs3zoneAvailable104, symbolPhaseMs3zoneAvailable105, symbolPhaseMs3zoneAvailable106, symbolPhaseMs3zoneAvailable107,
    symbolPhaseMs3zoneAvailable108, symbolPhaseMs3zoneAvailable109, symbolPhaseMs3zoneAvailable110, symbolPhaseMs3zoneAvailable111,
    symbolPhaseMs3zoneAvailable112, symbolPhaseMs3zoneAvailable113, symbolPhaseMs3zoneAvailable114, symbolPhaseMs3zoneAvailable115,
    symbolPhaseMs3zoneAvailable116, symbolPhaseMs3zoneAvailable117, symbolPhaseMs3zoneAvailable118, symbolPhaseMs3zoneAvailable119,
    symbolPhaseMs3zoneAvailable120, symbolPhaseMs3zoneAvailable121, symbolPhaseMs3zoneAvailable122, symbolPhaseMs3zoneAvailable123,
    symbolPhaseMs3zoneAvailable124, symbolPhaseMs3zoneAvailable125, symbolPhaseMs3zoneAvailable126, symbolPhaseMs3zoneAvailable127,
    symbolPhaseMs3zoneAvailable128, symbolPhaseMs3zoneAvailable129, symbolPhaseMs3zoneAvailable130, symbolPhaseMs3zoneAvailable131,
    symbolPhaseMs3zoneAvailable132, symbolPhaseMs3zoneAvailable133, symbolPhaseMs3zoneAvailable134, symbolPhaseMs3zoneAvailable135,
    symbolPhaseMs3zoneAvailable136, symbolPhaseMs3zoneAvailable137, symbolPhaseMs3zoneAvailable138, symbolPhaseMs3zoneAvailable139,
    symbolPhaseMs3zoneAvailable140, symbolPhaseMs3zoneAvailable141, symbolPhaseMs3zoneAvailable142, symbolPhaseMs3zoneAvailable143,
    symbolPhaseMs3zoneAvailable144, symbolPhaseMs3zoneAvailable145, symbolPhaseMs3zoneAvailable146, symbolPhaseMs3zoneAvailable147,
    symbolPhaseMs3zoneAvailable148, symbolPhaseMs3zoneAvailable149, symbolPhaseMs3zoneAvailable150, symbolPhaseMs3zoneAvailable151,
    symbolPhaseMs3zoneAvailable152;
#endif

int CDeskcppDoc::zoneAvailable(short zoneIndex)
{
#if !_SPANISH
    // English Ms1: 2 unused locals (recorded multi-target sweep).
    int symbolPhaseLocal00, symbolPhaseLocal01;
#endif
    int available;
    Zone *zone;
    int index, count;
    available = 1;
    zone = reinterpret_cast<Zone *>(zones[zoneIndex]);
    if (zone == NULL)
        return 0;

    count = zone->objects.GetSize();
    for (index = 0; index < count; ++index) {
        ZoneHotspot *object = (ZoneHotspot *)zone->objects[index];
        switch (object->type) {
        case ZOBJ_ITEM:
        case ZOBJ_NPC:
        case ZOBJ_WEAPON:
            if (object->param >= 0) {
                short linkedId = object->param;
                if (containsObjectId(linkedId))
                    available = 0;
            }
            break;
        case ZOBJ_DOOR_IN:
            if (object->param >= 0) {
                short linkedId = object->param;
                available = zoneAvailable(linkedId);
            }
            break;
        }
        if (!available)
            break;
    }
    return available;
}
// ---- 0x41a950 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English Ms1: 2 (recorded multi-target sweep). Never referenced,
// emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs1collectLinkedObjects000, symbolPhaseMs1collectLinkedObjects001;
#endif

void CDeskcppDoc::collectLinkedObjects(short zoneIndex)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emits no code.
    // Spanish: 10 (recorded 1..29 sweep: 10, 11, 18, 19, 26, 27).
    // English: 11; transfer one from the following World block (total 27).
    int symbolPhaseLocalLinked00, symbolPhaseLocalLinked01, symbolPhaseLocalLinked02,
        symbolPhaseLocalLinked03, symbolPhaseLocalLinked04, symbolPhaseLocalLinked05,
        symbolPhaseLocalLinked06, symbolPhaseLocalLinked07, symbolPhaseLocalLinked08,
        symbolPhaseLocalLinked09
#if !_SPANISH
        , symbolPhaseLocalLinked10
#endif
        ;
    // Source-form hypothesis (round gz-arm-1): operator[] rather than GetAt
    // (identical code; the recorded TU-label sweep keeps later functions).
    Zone *    zone = reinterpret_cast<Zone *>(zones[zoneIndex]);

    if (zone == NULL)
        return;

    int count = zone->objects.GetSize();
    for (int index = 0; index < count; ++index) {
        ZoneHotspot *object = (ZoneHotspot *)zone->objects.GetAt(index);

        switch (object->type) {
        case ZOBJ_ITEM:
        case ZOBJ_NPC:
        case ZOBJ_WEAPON:
            if (object->param >= 0)
                addId(object->param, -1);
            break;
        case ZOBJ_DOOR_IN:
            if (object->param >= 0)
                collectLinkedObjects(object->param);
            break;
        }
    }
}
// ---- 0x41a9d0 WORLDGEN.CPP


#define CLEAR_WORLD() \
    DOC_THIS->questIds.RemoveAll(); \
    DOC_THIS->usedRecs.RemoveAll(); \
    DOC_THIS->diffHist.RemoveAll(); \
    switch (DOC_THIS->worldType) { \
    case WORLD_TYPE_DESERT: DOC_THIS->goalLog.RemoveAll(); break; \
    case WORLD_TYPE_SNOW: DOC_THIS->words298.RemoveAll(); break; \
    case WORLD_TYPE_FOREST: DOC_THIS->words2AC.RemoveAll(); break; \
    } \
    j = DOC_THIS->objects.GetSize(); \
    for (i = 0; i < j; i++) \
        delete DOC_THIS->objects[i]; \
    DOC_THIS->objects.RemoveAll(); \
    j = DOC_THIS->itemLedger.GetSize(); \
    for (i = 0; i < j; i++) \
        delete DOC_THIS->itemLedger[i]; \
    DOC_THIS->itemLedger.RemoveAll(); \
    DOC_THIS->excludedZones.RemoveAll(); \
    DOC_THIS->awardIds.RemoveAll()

// Original primary6669; complete native/table extent differences remain visible debt.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// Spanish: 17 after collectLinkedObjects' 10 local stand-ins; English: 16
// after its 11. Both keep the total 27 (recorded English local-phase sweep).
// (was 28 with the countdown do-while; recorded 1..29 sweep; 19 -> 17 in
// round gz-arm-1 for generateZone's case-15 locals);
// never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseWorld00, symbolPhaseWorld01, symbolPhaseWorld02, symbolPhaseWorld03,
    symbolPhaseWorld04, symbolPhaseWorld05, symbolPhaseWorld06, symbolPhaseWorld07,
    symbolPhaseWorld08, symbolPhaseWorld09, symbolPhaseWorld10, symbolPhaseWorld11,
    symbolPhaseWorld12, symbolPhaseWorld13, symbolPhaseWorld14, symbolPhaseWorld15,
    symbolPhaseWorld16;
#else
// English Ms1: 5 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1generateWorld000, symbolPhaseMs1generateWorld001, symbolPhaseMs1generateWorld002, symbolPhaseMs1generateWorld003,
    symbolPhaseMs1generateWorld004;
#endif

int CDeskcppDoc::generateWorld(LONG seed)
{
#if !_SPANISH
    // English: 8 unused locals (Ms1 sweep 9; gw-anneal-1 moves one after it).
    int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04, symbolPhaseLocal05, symbolPhaseLocal06, symbolPhaseLocal07;
#endif
    // Declaration order (rounds gw-id-1, gw-step-1, gw-order-3): recorded
    // searches over this C-style block's uninitialized declarations
    // (AGENTS.md); the two arrays keep their positions. VC4.2 numbers
    // register candidates by symbol index, so the order sets register,
    // frame and commutative-operand tie-breaks. Round gw-order-3 took this
    // order from a recorded real-compile search (whole-TU accounting).
    // Round gw-exact-1: with the fallback branch's zoneId copy, three more
    // recorded real-compile moves (row/extraLimit, x/minRing5, selectionCount
    // beside remainingCells) give the original numbering.
    // English source-order hypothesis: bounded move-one search inside this
    // uninitialized block. Fixed phase locals and address-passed buffers stay
    // in their original slots; all initializations and operations stay put.
#if _SPANISH
    int dy;
    int extraLimit;
    int objectIndex;
    int zoneCount;
    short zoneId;
    int minRing3;
    int maxRing4;
    int row;
    int countA;
    int dx;
    int minRing5;
    int column;
    int j;
    int maxRing3;
    CDeskcppView *view;
    int pairedZoneIndex;
    int selectionCount;
    // Source form (round gw-id-1): the ring walk's remaining-cell count is
    // reused as the quest loops' selection ordinal; the original frame
    // packing treats them as one variable.
    int remainingCells;
    int x;
    int borderCellFound;
    int requestedCells;
    int verticalEdge;
    int startY;
    int selectionPlaced;
    int outputCount;
    int finalRecordIndex;
    int i;
    int y;
    int selectionIndex;
    // Source-form hypothesis (round gw-order-3): unused leftover local,
    // never referenced; stands in for an unknown original declaration.
    int symbolPhaseLocalW0;
    int questCount;
    // Source-form hypothesis (round gw-order-3): unused leftover local,
    // never referenced; stands in for an unknown original declaration.
    int symbolPhaseLocalW1;
    int n;
    int extraCount;
    int limitB;
    short useQuestList;
    int minRing4;
    int oldExcludedCount;
    int k;
    int placementAttempts;
    ZoneHotspot *object;
    POSITION pos;
    int startX;
    int maxRing5;
    int maxRing2;
    int zoneIndex;
    int px;
    int linkedZoneIndex;
    // Source form (round gw-id-1): the ring placement's finished flag,
    // reused as quest loop A's output counter (one variable in the
    // original frame).
    int remainingOutput;
    int selectionCellFound;
    int py;
    int value;
    Zone *zone;
    int outputId;
    // Source-form hypothesis (round gw-order-3): unused leftover local,
    // never referenced; stands in for an unknown original declaration.
    int symbolPhaseLocalW2;
    int countB;
    int minRing2;
    // The quest loops' puzzle index (its own frame slot in the original).
    int puzzleIndex;
    short mapCodes[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    short selectionOrder[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    int handled;
    int horizontalEdge;
    Puzzle *puzzle;

#else
    // English source-form hypothesis (gw-anneal-1): one C-style block in the
    // order selected by a traced VC4.1 allocator model (198 web targets from
    // forced-colour runs and two operand-order rules); arrays keep their
    // positions and the three unused stand-ins remain zero-credit.
    int i;
    int value;
    int selectionIndex;
    int selectionCount;
    int minRing2;
    POSITION pos;
    int zoneCount;
    int limitB;
    int outputCount;
    int maxRing3;
    int borderCellFound;
    int column;
    int selectionCellFound;
    int dx;
    Puzzle *puzzle;
    short useQuestList;
    int countB;
    int minRing3;
    int j;
    int startX;
    int countA;
    int symbolPhaseLocalW2;
    int placementAttempts;
    int objectIndex;
    Zone *zone;
    int symbolPhaseLocalW1;
    int row;
    int questCount;
    int k;
    int y;
    int extraLimit;
    int handled;
    int minRing4;
    int minRing5;
    int selectionPlaced;
    int outputId;
    int x;
    int py;
    int symbolPhaseLocalW0;
    int maxRing5;
    ZoneHotspot *object;
    int dy;
    short zoneId;
    int px;
    int maxRing2;
    int requestedCells;
    int n;
    int verticalEdge;
    int puzzleIndex;
    int finalRecordIndex;
    int oldExcludedCount;
    int linkedZoneIndex;
    int startY;
    int remainingCells;
    int maxRing4;
    int horizontalEdge;
    CDeskcppView *view;
    int zoneIndex;
    short mapCodes[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    short selectionOrder[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    int extraCount;
    int pairedZoneIndex;
    int remainingOutput;
#endif
    pos = DOC_THIS->GetFirstViewPosition();
    view = NULL;
    if (pos != NULL)
        view = (CDeskcppView *)DOC_THIS->GetNextView(pos);
    view->m_bBusy = 1;

    DOC_THIS->seed = seed;
    DOC_THIS->result = 0;
    DOC_THIS->words248.RemoveAll();
    useQuestList = 1;
    DOC_THIS->scale = 0;
    DOC_THIS->seed = seed;
    srand((unsigned)abs(seed));

    extraLimit = rand() % 3;
    limitB = rand() % 4;
    rand();
    extraCount = 0;
    countB = 0;
    countA = 0;
    startX = rand() % 2 + 4;
    startY = rand() % 2 + 4;

    for (i = 0; i < WORLD_GRID_SIZE; i++) {
        for (j = 0; j < WORLD_GRID_SIZE; j++) {
            mapCodes[i][j] = WORLD_GRID_EMPTY;
            selectionOrder[i][j] = -1;
            DOC_THIS->worldCells[i][j].zoneId = -1;
            DOC_THIS->worldCells[i][j].questStep = -1;
            DOC_THIS->worldCells[i][j].rewardTileId = -1;
            DOC_THIS->worldCells[i][j].requiredTileId = -1;
            DOC_THIS->worldCells[i][j].alternateQuestStep = -1;
            DOC_THIS->worldCells[i][j].alternateRewardTileId = -1;
            DOC_THIS->worldCells[i][j].alternateRequiredTileId = -1;
            DOC_THIS->worldCells[i][j].interactionTileId = -1;
            DOC_THIS->worldCells[i][j].visited = 0;
            DOC_THIS->worldCells[i][j].objectiveComplete = 0;
            DOC_THIS->worldCells[i][j].rewardComplete = 0;
            DOC_THIS->worldCells[i][j].field20 = 0;
            DOC_THIS->worldCells[i][j].field2C = 0;
            DOC_THIS->worldCells[i][j].questSource = -1;
        }
    }

    CLEAR_WORLD();

    if (DOC_THIS->questPick < 0) {
        prepareWorldRecords();
        switch (DOC_THIS->worldType) {
        case WORLD_TYPE_DESERT: DOC_THIS->readGoalHistory(); break;
        case WORLD_TYPE_SNOW: DOC_THIS->readAlaskaGoalHistory(); break;
        case WORLD_TYPE_FOREST: DOC_THIS->prepareWorldOregon(); break;
        }
    }
    oldExcludedCount = DOC_THIS->awardIds.GetSize();
    switch (DOC_THIS->worldType) {
    case WORLD_TYPE_DESERT:
        if (DOC_THIS->goalLog.GetSize() > 3)
            DOC_THIS->goalLog.RemoveAt(0, 1);
        break;
    case WORLD_TYPE_SNOW:
        if (DOC_THIS->words298.GetSize() > 3)
            DOC_THIS->words298.RemoveAt(0, 1);
        break;
    case WORLD_TYPE_FOREST:
        if (DOC_THIS->words2AC.GetSize() > 3)
            DOC_THIS->words2AC.RemoveAt(0, 1);
        break;
    }

    // Begin with the central square, then grow successive rings.
    mapCodes[4][4] = WORLD_GRID_NORMAL;
    mapCodes[4][5] = WORLD_GRID_NORMAL;
    mapCodes[5][4] = WORLD_GRID_NORMAL;
    mapCodes[5][5] = WORLD_GRID_NORMAL;

    switch (DOC_THIS->worldSize) {
    case 1:
        maxRing2 = 8;
        minRing2 = 5;
        maxRing3 = 6;
        minRing3 = 4;
        minRing5 = maxRing5 = minRing4 = maxRing4 = 1;
        break;
    case 3:
        maxRing3 = maxRing2 = 12;
        minRing4 = minRing3 = minRing2 = 6;
        maxRing5 = maxRing4 = 11;
        minRing5 = 4;
        break;
    default:
        maxRing3 = maxRing2 = 9;
        minRing3 = minRing2 = 5;
        maxRing5 = maxRing4 = 8;
        minRing4 = 4;
        minRing5 = 3;
        break;
    }
    countA = 4;

    mapCodes[startY][startX] = WORLD_GRID_START;
    requestedCells = rand() % (maxRing2 - minRing2 + 1) + minRing2;
    requestedCells += limitB + extraLimit;
    if (requestedCells > 12)
        requestedCells = 12;
    DOC_THIS->placeCells(2, requestedCells, &mapCodes[0][0],
        extraLimit, &extraCount, limitB, &countB, &countA);
    requestedCells = rand() % (maxRing3 - minRing3 + 1) + minRing3;
    DOC_THIS->placeCells(3, requestedCells, &mapCodes[0][0],
        extraLimit, &extraCount, limitB, &countB, &countA);
    requestedCells = rand() % (maxRing4 - minRing4 + 1) + minRing4;
    DOC_THIS->placeCells(4, requestedCells, &mapCodes[0][0],
        extraLimit, &extraCount, limitB, &countB, &countA);
    remainingCells = rand() % (maxRing5 - minRing5 + 1) + minRing5;

    // Extend the generated rings to randomly chosen perimeter cells.
    remainingOutput = 0;
    placementAttempts = 0;
    do {
        horizontalEdge = 0;
        verticalEdge = 0;
        dy = 0;
        dx = 0;
        if (rand() % 2) {
            x = (rand() % 2) ? 0 : WORLD_GRID_LAST;
            horizontalEdge = 1;
            y = rand() % WORLD_GRID_SIZE;
        } else {
            y = (rand() % 2) ? 0 : WORLD_GRID_LAST;
            verticalEdge = 1;
            x = rand() % WORLD_GRID_SIZE;
        }
        placementAttempts++;
        if (mapCodes[y][x] == WORLD_GRID_EMPTY) {
            if (horizontalEdge) {
                if (x == 0) {
                    if (mapCodes[y][x + 1] != WORLD_GRID_EMPTY && mapCodes[y][x + 1] != WORLD_GRID_RESERVED) {
                        dx = -1;
                        dy = 0;
                    }
                } else if (x == WORLD_GRID_LAST) {
                    if (mapCodes[y][x - 1] != WORLD_GRID_EMPTY && mapCodes[y][x - 1] != WORLD_GRID_RESERVED) {
                        dx = 1;
                        dy = 0;
                    }
                }
            } else if (verticalEdge) {
                if (y == 0) {
                    if (mapCodes[y + 1][x] != WORLD_GRID_EMPTY && mapCodes[y + 1][x] != WORLD_GRID_RESERVED) {
                        dx = 0;
                        dy = -1;
                    }
                } else if (y == WORLD_GRID_LAST) {
                    if (mapCodes[y - 1][x] != WORLD_GRID_EMPTY && mapCodes[y - 1][x] != WORLD_GRID_RESERVED) {
                        dx = 0;
                        dy = 1;
                    }
                }
            }
            if (dx != 0 || dy != 0) {
                switch (mapCodes[y - dy][x - dx]) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    mapCodes[y][x] = WORLD_GRID_NORMAL;
                    countA++;
                    remainingCells--;
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (dx == 0) {
                        if (x > 0)
                            mapCodes[y][x - 1] = WORLD_GRID_RESERVED;
                        if (x < WORLD_GRID_LAST)
                            mapCodes[y][x + 1] = WORLD_GRID_RESERVED;
                    } else if (dy == 0) {
                        if (y > 0)
                            mapCodes[y - 1][x] = WORLD_GRID_RESERVED;
                        if (y < WORLD_GRID_LAST)
                            mapCodes[y + 1][x] = WORLD_GRID_RESERVED;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_WEST:
                    if (dx != -1)
                        break;
                    if (y != 0 && mapCodes[y - 1][x] != WORLD_GRID_EMPTY &&
                        mapCodes[y - 1][x] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    if (y != WORLD_GRID_LAST && mapCodes[y + 1][x] != WORLD_GRID_EMPTY &&
                        mapCodes[y + 1][x] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (y > 0)
                        mapCodes[y - 1][x] = WORLD_GRID_RESERVED;
                    if (y < WORLD_GRID_LAST)
                        mapCodes[y + 1][x] = WORLD_GRID_RESERVED;
                    countA++;
                    remainingCells--;
                    break;
                case WORLD_GRID_BLOCKADE_EAST:
                    if (dx != 1)
                        break;
                    if (y != 0 && mapCodes[y - 1][x] != WORLD_GRID_EMPTY &&
                        mapCodes[y - 1][x] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    if (y != WORLD_GRID_LAST && mapCodes[y + 1][x] != WORLD_GRID_EMPTY &&
                        mapCodes[y + 1][x] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (y > 0)
                        mapCodes[y - 1][x] = WORLD_GRID_RESERVED;
                    if (y < WORLD_GRID_LAST)
                        mapCodes[y + 1][x] = WORLD_GRID_RESERVED;
                    countA++;
                    remainingCells--;
                    break;
                case WORLD_GRID_BLOCKADE_NORTH:
                    if (dy != -1)
                        break;
                    if (x != 0 && mapCodes[y][x - 1] != WORLD_GRID_EMPTY &&
                        mapCodes[y][x - 1] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    if (x != WORLD_GRID_LAST && mapCodes[y][x + 1] != WORLD_GRID_EMPTY &&
                        mapCodes[y][x + 1] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (x > 0)
                        mapCodes[y][x - 1] = WORLD_GRID_RESERVED;
                    if (x < WORLD_GRID_LAST)
                        mapCodes[y][x + 1] = WORLD_GRID_RESERVED;
                    countA++;
                    remainingCells--;
                    break;
                case WORLD_GRID_BLOCKADE_SOUTH:
                    if (dy != 1)
                        break;
                    // Original horizontal accesses use y bounds here, not x bounds.
                    if (y != 0 && mapCodes[y][x - 1] != WORLD_GRID_EMPTY &&
                        mapCodes[y][x - 1] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    if (y != WORLD_GRID_LAST && mapCodes[y][x + 1] != WORLD_GRID_EMPTY &&
                        mapCodes[y][x + 1] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (x > 0)
                        mapCodes[y][x - 1] = WORLD_GRID_RESERVED;
                    if (x < WORLD_GRID_LAST)
                        mapCodes[y][x + 1] = WORLD_GRID_RESERVED;
                    countA++;
                    remainingCells--;
                    break;
                }
            }
        }
        if (remainingCells <= 0)
            ++remainingOutput;
        if (placementAttempts > 400)
            ++remainingOutput;
    } while (!remainingOutput);

    DOC_THIS->placeEdgeRuns(extraCount, &mapCodes[0][0]);
    zoneCount = DOC_THIS->zones.GetSize();
    for (n = 0; n < zoneCount; n++) {
        zone = reinterpret_cast<Zone *>(DOC_THIS->zones[n]);
        if (zone != (Zone *)-1)
            zone->entered = 0;
    }
    selectionCount = DOC_THIS->adjustGrid(&mapCodes[0][0], &selectionOrder[0][0]);

    if (DOC_THIS->questIds.GetSize() > 0)
        DOC_THIS->questIds.RemoveAll();
    if (DOC_THIS->usedRecs.GetSize() > 0)
        DOC_THIS->usedRecs.RemoveAll();
    if (selectionCount % 2 == 0) {
        questCount = selectionCount / 2 + 1;
        outputCount = selectionCount / 2;
    } else {
        questCount = outputCount = (selectionCount + 1) / 2;
    }
    DOC_THIS->questIds.SetSize(questCount + 1);
    DOC_THIS->usedRecs.SetSize(outputCount + 1);
    if (DOC_THIS->winCount < 1)
        DOC_THIS->words298.Add(0xBD);
    if (DOC_THIS->winCount < 10)
        DOC_THIS->words298.Add(0xC5);

    if (DOC_THIS->questPick >= 0)
        finalRecordIndex = DOC_THIS->questPick;
    else
        finalRecordIndex = selectRecord(-1, -1, SELECT_FINAL_RECORD, 0);
    if (finalRecordIndex >= 0) {
        DOC_THIS->questIds[questCount] = (WORD)finalRecordIndex;
        DOC_THIS->usedRecs[outputCount] = (WORD)finalRecordIndex;
        DOC_THIS->finalPuzzleIndex = finalRecordIndex;
        puzzle = (Puzzle *)DOC_THIS->puzzles.GetAt(finalRecordIndex);
        DOC_THIS->goalTile = puzzle->id;
        DOC_THIS->alternateGoalTile = puzzle->secondId;
        DOC_THIS->excludedZones.Add((WORD)finalRecordIndex);
        DOC_THIS->recordIndex = finalRecordIndex;
        switch (DOC_THIS->worldType) {
        case WORLD_TYPE_DESERT: DOC_THIS->goalLog.Add((WORD)finalRecordIndex); break;
        case WORLD_TYPE_SNOW: DOC_THIS->words298.Add((WORD)finalRecordIndex); break;
        case WORLD_TYPE_FOREST: DOC_THIS->words2AC.Add((WORD)finalRecordIndex); break;
        }
        for (i = 0; i < WORLD_GRID_SIZE; i++)
            for (j = 0; j < WORLD_GRID_SIZE; j++)
                DOC_THIS->worldZones[i][j] = NULL;

        // Pair type-6 zones with their linked type-7 zone at an edge endpoint.
        for (i = 0; i < WORLD_GRID_SIZE; i++) {
            for (j = 0; j < WORLD_GRID_SIZE; j++) {
                DOC_THIS->useTileId = -1;
                DOC_THIS->reqTileId = -1;
                DOC_THIS->awardTile = -1;
                if (mapCodes[i][j] == WORLD_GRID_GATEWAY_START && DOC_THIS->worldZones[i][j] == NULL) {
                    pairedZoneIndex = generateZone(ZONE_TYPE_GATEWAY_START, -1, -1, -1, -1, DOC_THIS->cell(j, i), 1);
                    linkedZoneIndex = -1;
                    if (pairedZoneIndex >= 0) {
                        DOC_THIS->worldCells[i][j].zoneId = pairedZoneIndex;
                        DOC_THIS->worldCells[i][j].type = ZONE_TYPE_GATEWAY_START;
                        DOC_THIS->worldCells[i][j].requiredTileId = DOC_THIS->reqTileId;
                        // Source form (round gw-order-3): the zone lookup precedes the
                        // just-reset linkedZoneIndex test (always true here), as the
                        // original numbering requires; behavior is unchanged.
                        zone = (Zone *)DOC_THIS->zones[pairedZoneIndex];
                        if (linkedZoneIndex < 0) {
                            // Source form (round gw-reuse-2): the ring-walk dy
                            // (dead after placement) holds this scan's bound and
                            // the edge scans' k is its index, as the original
                            // allocation requires; objectIndex is a leftover.
                            dy = zone->objects.GetSize();
                            for (k = 0; k < dy; k++) {
                                object = (ZoneHotspot *)zone->objects[k];
                                if (object->type == ZOBJ_VEHICLE_TO) {
                                    linkedZoneIndex = object->param;
                                    break;
                                }
                            }
                        }
                        if (linkedZoneIndex >= 0) {
                            borderCellFound = 0;
                            column = 0;
                            row = 0;
                            for (k = 0; k < WORLD_GRID_SIZE; k++) {
                                if (mapCodes[k][0] == WORLD_GRID_GATEWAY_END && DOC_THIS->worldZones[k][0] == NULL) {
                                    row = k;
                                    borderCellFound = 1;
                                    break;
                                }
                            }
                            if (!borderCellFound) {
                                for (k = 0; k < WORLD_GRID_SIZE; k++) {
                                    if (mapCodes[row][k] == WORLD_GRID_GATEWAY_END && DOC_THIS->worldZones[row][k] == NULL) {
                                        column = k;
                                        borderCellFound++;
                                        break;
                                    }
                                }
                            }
                            if (!borderCellFound) {
                                column = WORLD_GRID_LAST;
                                for (k = 0; k < WORLD_GRID_SIZE; k++) {
                                    if (mapCodes[k][WORLD_GRID_LAST] == WORLD_GRID_GATEWAY_END && DOC_THIS->worldZones[k][WORLD_GRID_LAST] == NULL) {
                                        row = k;
                                        borderCellFound++;
                                        break;
                                    }
                                }
                            }
                            if (!borderCellFound) {
                                row = WORLD_GRID_LAST;
                                column = 0;
                                for (k = 0; k < WORLD_GRID_SIZE; k++) {
                                    if (mapCodes[row][k] == WORLD_GRID_GATEWAY_END && DOC_THIS->worldZones[row][k] == NULL) {
                                        column = k;
                                        borderCellFound++;
                                        break;
                                    }
                                }
                            }
                            if (borderCellFound) {
                                if (!DOC_THIS->isZoneExcluded(linkedZoneIndex)) {
                                    DOC_THIS->worldZones[row][column] = (Zone *)DOC_THIS->zones[linkedZoneIndex];
                                    DOC_THIS->worldCells[row][column].zoneId = linkedZoneIndex;
                                    DOC_THIS->worldCells[row][column].type = ZONE_TYPE_GATEWAY_END;
                                    DOC_THIS->worldCells[row][column].requiredTileId = DOC_THIS->reqTileId;
                                    DOC_THIS->worldZones[i][j] = zone;
                                    DOC_THIS->excludeZone(pairedZoneIndex);
                                    DOC_THIS->excludeZone(linkedZoneIndex);
                                }
                            } else {
                                DOC_THIS->removeQueuedId(DOC_THIS->reqTileId);
                                DOC_THIS->worldZones[i][j] = NULL;
                                mapCodes[i][j] = WORLD_GRID_NORMAL;
                                DOC_THIS->worldCells[i][j].zoneId = -1;
                                DOC_THIS->worldCells[i][j].type = -1;
                                DOC_THIS->worldCells[i][j].requiredTileId = -1;
                            }
                        }
                    }
                }
            }
        }

        // Source form (round gw-init-1): the original stores y before the
        // other two counters and steps all three together at the bottom.
        y = questCount;
        remainingOutput = outputCount;
        remainingCells = selectionCount;
        while (y > 0) {
            DOC_THIS->zoneType = -1;
            DOC_THIS->awardTile = -1;
            DOC_THIS->alternateAwardTile = -1;
            DOC_THIS->reqTileId = -1;
            DOC_THIS->alternateReqTileId = -1;
            DOC_THIS->useTileId = -1;
            DOC_THIS->selectionIndex = -1;
            DOC_THIS->outputIndex = -1;
            puzzleIndex = DOC_THIS->questIds[y];
            selectionPlaced = 0;
            selectionCellFound = 0;
            for (py = 0; py < WORLD_GRID_SIZE; py++) {
                for (px = 0; px < WORLD_GRID_SIZE; px++) {
                    if (selectionOrder[py][px] == remainingCells - 1) {
                        selectionCellFound++;
                        break;
                    }
                }
                if (selectionCellFound)
                    break;
            }
            if (selectionCellFound) {
                zoneIndex = -1;
                short firstId = ((Puzzle *)DOC_THIS->puzzles[puzzleIndex])->id;
                short secondId = ((Puzzle *)DOC_THIS->puzzles[puzzleIndex])->secondId;
                for (k = 0; k <= 200; k++) {
                    if (zoneIndex >= 0)
                        break;
                    if (remainingCells == selectionCount) {
                        short step = y - 1;
                        zoneIndex = generateZone(ZONE_TYPE_GOAL, step, remainingOutput - 1,
                            firstId, secondId, DOC_THIS->cell(px, py), 1);
                        // Source-form hypothesis (round gw-step-1): a dead step-down left
                        // after the call (step is re-declared on the next attempt).
                        // VC4.2 deletes it, but its read keeps step a register web, so
                        // y reloads into its web and the original argument registers follow.
                        step = (step > 0) ? step - 1 : 0;
                        if (zoneIndex < 0)
                            goto placementFailedA;
                        DOC_THIS->zoneType = ZONE_TYPE_GOAL;
                        DOC_THIS->selectionIndex = y - 1;
                        DOC_THIS->outputIndex = remainingOutput - 1;
                    } else {
                        // Block-scoped per loop, as the original frame packing requires.
                        int zoneType = (rand() % 2) ? ZONE_TYPE_TRADE : ZONE_TYPE_USE;
                        short step = y - 1;
                        zoneIndex = generateZone(zoneType, step, -1,
                            firstId, -1, DOC_THIS->cell(px, py), 1);
                        if (zoneIndex >= 0) {
                            DOC_THIS->selectionIndex = y - 1;
                            DOC_THIS->zoneType = zoneType;
                        } else if (zoneType == ZONE_TYPE_USE) {
                            zoneIndex = generateZone(ZONE_TYPE_TRADE, step, -1,
                                firstId, -1, DOC_THIS->cell(px, py), 1);
                            if (zoneIndex < 0)
                                goto placementFailedA;
                            DOC_THIS->zoneType = ZONE_TYPE_TRADE;
                            DOC_THIS->selectionIndex = y - 1;
                        } else {
                            zoneIndex = generateZone(ZONE_TYPE_USE, step, -1,
                                firstId, -1, DOC_THIS->cell(px, py), 1);
                            if (zoneIndex < 0)
                                goto placementFailedA;
                            DOC_THIS->zoneType = ZONE_TYPE_USE;
                            DOC_THIS->selectionIndex = y - 1;
                        }
                    }
                    DOC_THIS->excludeZone((short)zoneIndex);
                    if (zoneIndex < 0) {
placementFailedA:
                        CLEAR_WORLD();
                        return 0;
                    }
                    DOC_THIS->worldCells[py][px].type = DOC_THIS->zoneType;
                    DOC_THIS->worldCells[py][px].rewardTileId = (short)DOC_THIS->awardTile;
                    DOC_THIS->worldCells[py][px].alternateRewardTileId = (short)DOC_THIS->alternateAwardTile;
                    DOC_THIS->worldCells[py][px].requiredTileId = (short)DOC_THIS->reqTileId;
                    DOC_THIS->worldCells[py][px].alternateRequiredTileId = (short)DOC_THIS->alternateReqTileId;
                    DOC_THIS->worldCells[py][px].interactionTileId = (short)DOC_THIS->useTileId;
                    DOC_THIS->worldCells[py][px].questStep = (short)DOC_THIS->selectionIndex;
                    DOC_THIS->worldCells[py][px].alternateQuestStep = (short)DOC_THIS->outputIndex;
                    DOC_THIS->worldCells[py][px].questSource = 1;
                    selectionPlaced = 1;
                    DOC_THIS->worldZones[py][px] = (Zone *)DOC_THIS->zones[zoneIndex];
                    DOC_THIS->worldCells[py][px].zoneId = (short)zoneIndex;
                    if (y == 1)
                        DOC_THIS->insertQueuedId((short)DOC_THIS->reqTileId, DOC_THIS->cell(px, py));
                }
            }
            if (!selectionPlaced) {
                // Preserve stale perimeter x/current ordinal for depth and scan px/py for placement.
                zoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1,
                    DOC_THIS->cell(x, remainingCells), 1);
                if (zoneIndex >= 0) {
                    DOC_THIS->worldCells[py][px].type = DOC_THIS->zoneType;
                    DOC_THIS->worldZones[py][px] = (Zone *)DOC_THIS->zones[zoneIndex];
                    DOC_THIS->worldCells[py][px].zoneId = (short)zoneIndex;
                    DOC_THIS->excludeZone((short)zoneIndex);
                }
            }
            --remainingCells;
            --remainingOutput;
            --y;
        }

        for (y = outputCount - 1; y > 0; y--) {
            useQuestList = 0;
            DOC_THIS->zoneType = -1;
            DOC_THIS->awardTile = -1;
            DOC_THIS->alternateAwardTile = -1;
            DOC_THIS->reqTileId = -1;
            DOC_THIS->alternateReqTileId = -1;
            DOC_THIS->useTileId = -1;
            DOC_THIS->selectionIndex = -1;
            DOC_THIS->outputIndex = -1;
            puzzleIndex = DOC_THIS->usedRecs[y];
            selectionPlaced = 0;
            selectionCellFound = 0;
            for (py = 0; py < WORLD_GRID_SIZE; py++) {
                for (px = 0; px < WORLD_GRID_SIZE; px++) {
                    if (selectionOrder[py][px] == remainingCells - 1) {
                        selectionCellFound++;
                        break;
                    }
                }
                if (selectionCellFound)
                    break;
            }
            if (selectionCellFound) {
                zoneIndex = -1;
                short firstId = ((Puzzle *)DOC_THIS->puzzles[puzzleIndex])->id;
                for (k = 0; k <= 200; k++) {
                    if (zoneIndex >= 0)
                        break;
                    // The original retains this comparison despite starting at outputCount - 1.
                    if (y == outputCount) {
                        zoneIndex = generateZone(ZONE_TYPE_GOAL, remainingCells - 1, -1,
                            firstId, -1, DOC_THIS->cell(px, py), 0);
                        if (zoneIndex < 0)
                            goto placementFailedB;
                        DOC_THIS->zoneType = ZONE_TYPE_GOAL;
                        DOC_THIS->selectionIndex = remainingCells - 1;
                    } else {
                        // Block-scoped per loop, as the original frame packing requires.
                        int zoneType = (rand() % 2) ? ZONE_TYPE_USE : ZONE_TYPE_TRADE;
                        short step = y - 1;
                        zoneIndex = generateZone(zoneType, step, -1,
                            firstId, -1, DOC_THIS->cell(px, py), 0);
                        if (zoneIndex >= 0) {
                            DOC_THIS->selectionIndex = y - 1;
                            DOC_THIS->zoneType = zoneType;
                        } else if (zoneType == ZONE_TYPE_USE) {
                            zoneIndex = generateZone(ZONE_TYPE_TRADE, step, -1,
                                firstId, -1, DOC_THIS->cell(px, py), 0);
                            if (zoneIndex < 0)
                                goto placementFailedB;
                            DOC_THIS->zoneType = ZONE_TYPE_TRADE;
                            DOC_THIS->selectionIndex = y - 1;
                        } else {
                            zoneIndex = generateZone(ZONE_TYPE_USE, step, -1,
                                firstId, -1, DOC_THIS->cell(px, py), 0);
                            if (zoneIndex < 0)
                                goto placementFailedB;
                            DOC_THIS->zoneType = ZONE_TYPE_USE;
                            DOC_THIS->selectionIndex = y - 1;
                        }
                    }
                    DOC_THIS->excludeZone((short)zoneIndex);
                    if (zoneIndex < 0) {
placementFailedB:
                        CLEAR_WORLD();
                        return 0;
                    }
                    DOC_THIS->worldCells[py][px].type = DOC_THIS->zoneType;
                    DOC_THIS->worldCells[py][px].rewardTileId = (short)DOC_THIS->awardTile;
                    DOC_THIS->worldCells[py][px].requiredTileId = (short)DOC_THIS->reqTileId;
                    DOC_THIS->worldCells[py][px].interactionTileId = (short)DOC_THIS->useTileId;
                    DOC_THIS->worldCells[py][px].questStep = (short)DOC_THIS->selectionIndex;
                    DOC_THIS->worldCells[py][px].questSource = 0;
                    selectionPlaced = 1;
                    DOC_THIS->worldZones[py][px] = (Zone *)DOC_THIS->zones[zoneIndex];
                    DOC_THIS->worldCells[py][px].zoneId = (short)zoneIndex;
                }
            }
            if (!selectionPlaced) {
                zoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1,
                    DOC_THIS->cell(x, remainingCells), 0);
                if (zoneIndex >= 0) {
                    DOC_THIS->worldCells[py][px].type = DOC_THIS->zoneType;
                    DOC_THIS->worldZones[py][px] = (Zone *)DOC_THIS->zones[zoneIndex];
                    DOC_THIS->worldCells[py][px].zoneId = (short)zoneIndex;
                    DOC_THIS->excludeZone((short)zoneIndex);
                }
            }
            --remainingCells;
        }
        // Convert special map codes into directional, linked and starting zones.
        for (y = 0; y < WORLD_GRID_SIZE; y++) {
            for (x = 0; x < WORLD_GRID_SIZE; x++) {
                DOC_THIS->selectionIndex = -1;
                DOC_THIS->useTileId = -1;
                DOC_THIS->reqTileId = -1;
                DOC_THIS->awardTile = -1;
                handled = 0;
                if (mapCodes[y][x] != WORLD_GRID_EMPTY && mapCodes[y][x] != WORLD_GRID_RESERVED
                    && DOC_THIS->worldZones[y][x] == NULL) {
                    value = mapCodes[y][x];
                    zoneIndex = -1;
                    switch (value) {
                    case WORLD_GRID_START:
                        zoneIndex = generateZone(ZONE_TYPE_TOWN, -1, -1, -1, -1, DOC_THIS->cell(x, y), useQuestList);
                        if (zoneIndex >= 0)
                            DOC_THIS->worldCells[y][x].type = ZONE_TYPE_TOWN;
                        ++handled;
                        break;
                    case WORLD_GRID_BLOCKADE_WEST:
                        zoneIndex = generateZone(ZONE_TYPE_BLOCKADE_WEST, -1, -1, -1, -1, DOC_THIS->cell(x, y), useQuestList);
                        if (zoneIndex >= 0) {
                            DOC_THIS->worldCells[y][x].type = ZONE_TYPE_BLOCKADE_WEST;
                            DOC_THIS->worldCells[y][x].requiredTileId = DOC_THIS->reqTileId;
                        }
                        ++handled;
                        break;
                    case WORLD_GRID_BLOCKADE_EAST:
                        zoneIndex = generateZone(ZONE_TYPE_BLOCKADE_EAST, -1, -1, -1, -1, DOC_THIS->cell(x, y), useQuestList);
                        if (zoneIndex >= 0) {
                            DOC_THIS->worldCells[y][x].type = ZONE_TYPE_BLOCKADE_EAST;
                            DOC_THIS->worldCells[y][x].requiredTileId = DOC_THIS->reqTileId;
                        }
                        ++handled;
                        break;
                    case WORLD_GRID_BLOCKADE_NORTH:
                        zoneIndex = generateZone(ZONE_TYPE_BLOCKADE_NORTH, -1, -1, -1, -1, DOC_THIS->cell(x, y), useQuestList);
                        if (zoneIndex >= 0) {
                            DOC_THIS->worldCells[y][x].type = ZONE_TYPE_BLOCKADE_NORTH;
                            DOC_THIS->worldCells[y][x].requiredTileId = DOC_THIS->reqTileId;
                        }
                        ++handled;
                        break;
                    case WORLD_GRID_BLOCKADE_SOUTH:
                        zoneIndex = generateZone(ZONE_TYPE_BLOCKADE_SOUTH, -1, -1, -1, -1, DOC_THIS->cell(x, y), useQuestList);
                        if (zoneIndex >= 0) {
                            DOC_THIS->worldCells[y][x].type = ZONE_TYPE_BLOCKADE_SOUTH;
                            DOC_THIS->worldCells[y][x].requiredTileId = DOC_THIS->reqTileId;
                        }
                        ++handled;
                        break;
                    }
                    if (zoneIndex >= 0) {
                        DOC_THIS->worldZones[y][x] = (Zone *)DOC_THIS->zones[zoneIndex];
                        DOC_THIS->worldCells[y][x].zoneId = zoneIndex;
                        DOC_THIS->worldCells[y][x].rewardTileId = -1;
                        if (DOC_THIS->worldCells[y][x].type != ZONE_TYPE_TOWN)
                            DOC_THIS->excludeZone(zoneIndex);
                    } else if (value != WORLD_GRID_NORMAL && value != WORLD_GRID_GATEWAY_PATH &&
                        value != WORLD_GRID_BLOCKADE_PATH && handled) {
                        zoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1, DOC_THIS->cell(x, y), useQuestList);
                        if (zoneIndex >= 0) {
                            // Source-form hypothesis (round gw-exact-1): the fallback zone's
                            // id goes through the short zoneId local for the cell field and
                            // the exclusion. VC4.2 then has no shared int-to-short copy
                            // temporary here, which gives the original register numbering.
                            zoneId = zoneIndex;
                            DOC_THIS->worldZones[y][x] = (Zone *)DOC_THIS->zones[zoneIndex];
                            DOC_THIS->worldCells[y][x].zoneId = zoneId;
                            DOC_THIS->worldCells[y][x].type = ZONE_TYPE_EMPTY;
                            DOC_THIS->worldCells[y][x].rewardTileId = -1;
                            DOC_THIS->worldCells[y][x].requiredTileId = -1;
                            DOC_THIS->worldCells[y][x].interactionTileId = -1;
                            DOC_THIS->excludeZone(zoneId);
                        }
                    }
                }
            }
        }

        if (!planGridZones(&mapCodes[0][0])) {
            CLEAR_WORLD();
            return 0;
        }

        for (y = 0; y < WORLD_GRID_SIZE; y++) {
            for (x = 0; x < WORLD_GRID_SIZE; x++) {
                zoneId = DOC_THIS->worldCells[y][x].zoneId;
                selectionIndex = DOC_THIS->worldCells[y][x].questStep;
                // Source-form hypothesis (round gw-order-3): a debug trace, empty in
                // release builds (MFC 4.2 AFX.H), where the earlier reconstruction
                // kept a dead value store; the condition read keeps its web.
                if (selectionIndex >= 0)
                    TRACE1("generateWorld: selection %d\n", selectionIndex);
                if (zoneId >= 0)
                    DOC_THIS->refreshObjectTiles(zoneId);
            }
        }

        DOC_THIS->awardIds.RemoveAt(0, oldExcludedCount);
        DOC_THIS->filterExcludedZones();
        finishWorldRecords();
        switch (DOC_THIS->worldType) {
        case WORLD_TYPE_DESERT: DOC_THIS->writeGoalHistory(); break;
        case WORLD_TYPE_SNOW: DOC_THIS->writeWorldAHistory(); break;
        case WORLD_TYPE_FOREST: writeWorldOregonHistory(); break;
        }
        DOC_THIS->questPick = -1;
        DOC_THIS->scale = DOC_THIS->usedRecs.GetSize() + DOC_THIS->questIds.GetSize()
            + (countB + extraCount) * 2;
        DOC_THIS->startSec = time(NULL);
        DOC_THIS->pausedSec = 0;
        return 1;
    }
    return 0;
}
// ---- 0x41c510 WORLDGEN.CPP

#undef CLEAR_WORLD

// Probe native extent 189 versus original primary189; complete code/data/placement debt remains visible, no padding.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English Ms1: 2 (recorded multi-target sweep), +1 from generateWorld's
// opening stand-ins (gw-anneal-1). Never referenced, emits no code or storage.
// Two typed history calls now replace two of these following reservations.
#if !_SPANISH
extern int symbolPhaseMs1snapshotWorld000;
#endif

void CDeskcppDoc::snapshotWorld()
{
    for (int row = 0; row < WORLD_GRID_SIZE; row++) {
        for (int column = 0; column < WORLD_GRID_SIZE; column++) {
            backupCells[row][column].zoneId = worldCells[row][column].zoneId;
            backupCells[row][column].questStep = worldCells[row][column].questStep;
            backupCells[row][column].alternateQuestStep = worldCells[row][column].alternateQuestStep;
            backupCells[row][column].type = worldCells[row][column].type;
            backupCells[row][column].requiredTileId = worldCells[row][column].requiredTileId;
            backupCells[row][column].alternateRequiredTileId = worldCells[row][column].alternateRequiredTileId;
            backupCells[row][column].rewardTileId = worldCells[row][column].rewardTileId;
            backupCells[row][column].alternateRewardTileId = worldCells[row][column].alternateRewardTileId;
            backupCells[row][column].interactionTileId = worldCells[row][column].interactionTileId;
            backupCells[row][column].visited = worldCells[row][column].visited;
            backupCells[row][column].objectiveComplete = worldCells[row][column].objectiveComplete;
            backupCells[row][column].rewardComplete = worldCells[row][column].rewardComplete;
            backupCells[row][column].field20 = worldCells[row][column].field20;
            backupCells[row][column].field2C = worldCells[row][column].field2C;
            backupCells[row][column].questSource = worldCells[row][column].questSource;
        }
    }
}
// ---- 0x41c5d0 WORLDGEN.CPP

void CDeskcppDoc::restoreWorld()
{
    for (int row = 0; row < WORLD_GRID_SIZE; row++) {
        for (int column = 0; column < WORLD_GRID_SIZE; column++) {
            worldCells[row][column].zoneId = backupCells[row][column].zoneId;
            worldCells[row][column].questStep = backupCells[row][column].questStep;
            worldCells[row][column].alternateQuestStep = backupCells[row][column].alternateQuestStep;
            worldCells[row][column].type = backupCells[row][column].type;
            worldCells[row][column].requiredTileId = backupCells[row][column].requiredTileId;
            worldCells[row][column].alternateRequiredTileId = backupCells[row][column].alternateRequiredTileId;
            worldCells[row][column].rewardTileId = backupCells[row][column].rewardTileId;
            worldCells[row][column].alternateRewardTileId = backupCells[row][column].alternateRewardTileId;
            worldCells[row][column].interactionTileId = backupCells[row][column].interactionTileId;
            worldCells[row][column].visited = backupCells[row][column].visited;
            worldCells[row][column].objectiveComplete = backupCells[row][column].objectiveComplete;
            worldCells[row][column].rewardComplete = backupCells[row][column].rewardComplete;
            worldCells[row][column].field20 = backupCells[row][column].field20;
            worldCells[row][column].field2C = backupCells[row][column].field2C;
            worldCells[row][column].questSource = backupCells[row][column].questSource;
        }
    }
}
// ---- 0x41c690 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
// Round gw-order-3: 19 -> 16, compensating generateWorld's 3 leftover
// locals so later functions keep their measured phase.
#if _SPANISH
extern int symbolPhaseGrid00, symbolPhaseGrid01, symbolPhaseGrid02, symbolPhaseGrid03,
    symbolPhaseGrid04, symbolPhaseGrid05, symbolPhaseGrid06, symbolPhaseGrid07,
    symbolPhaseGrid08, symbolPhaseGrid09, symbolPhaseGrid10, symbolPhaseGrid11,
    symbolPhaseGrid12, symbolPhaseGrid13;
#else
// English Ms1: 11 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1containsId000, symbolPhaseMs1containsId001, symbolPhaseMs1containsId002, symbolPhaseMs1containsId003,
    symbolPhaseMs1containsId004, symbolPhaseMs1containsId005, symbolPhaseMs1containsId006, symbolPhaseMs1containsId007,
    symbolPhaseMs1containsId008, symbolPhaseMs1containsId009, symbolPhaseMs1containsId010;
#endif

int CDeskcppDoc::containsId(int id)
{
#if !_SPANISH
    // English Ms1: 5 unused locals (recorded multi-target sweep).
    int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04;
#endif
#if !_SPANISH
    // English source-form hypothesis: existing lookup counters use a C-style block.
    int count;
    int i;
    int found;
#endif
#if _SPANISH
    int found = 0;
    int count = DOC_THIS->excludedZones.GetSize();
    for (int i = 0; i < count; ++i) {
#else
    found = 0;
    count = DOC_THIS->excludedZones.GetSize();
    for (i = 0; i < count; ++i) {
#endif
        if (DOC_THIS->excludedZones.GetAt(i) == id) {
            found = 1;
            break;
        }
    }
    return found;
}
// ---- 0x41c6d0 WORLDGEN.CPP
int CDeskcppDoc::findGridCell(short maxDepth, short *grid,
    int *outColumn, int *outRow)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused local for
    // an unknown original local declaration; never referenced, emits no code.
    int symbolPhaseLocal0;
    int column;
    CPoint *point;
    int found;
    int left;
    int right;
    int up;
    int down;
    int row;
    int i;
    short mapCode;
    CObArray isolated;
    CObArray adjacent;
    CObArray deeper;
    int count;

    found = FALSE;
    isolated.SetSize(0, -1);
    adjacent.SetSize(0, -1);
    deeper.SetSize(0, -1);

    for (row = 0; row < WORLD_GRID_SIZE; row++) {
        for (column = 0; column < WORLD_GRID_SIZE; column++) {
            up = down = left = right = 0;
            if (DOC_THIS->cell(column, row) <= maxDepth) {
                mapCode = grid[row * WORLD_GRID_SIZE + column];
                if (mapCode == WORLD_GRID_NORMAL || mapCode == WORLD_GRID_BLOCKADE_PATH) {
                    point = new CPoint(column, row);
                    if (column < 1 || grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_QUEST_SITE)
                        left = 1;
                    if (column > 8 || grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_QUEST_SITE)
                        right = 1;
                    if (row < 1 || grid[(row - 1) * WORLD_GRID_SIZE + column] != WORLD_GRID_QUEST_SITE)
                        up = 1;
                    if (row > 8 || grid[(row + 1) * WORLD_GRID_SIZE + column] != WORLD_GRID_QUEST_SITE)
                        down = 1;
                    if (left && right && up && down)
                        isolated.Add((CObject *)point);
                    else
                        adjacent.Add((CObject *)point);
                }
            } else if (grid[row * WORLD_GRID_SIZE + column] == WORLD_GRID_NORMAL) {
                point = new CPoint(column, row);
                deeper.Add((CObject *)point);
            }
        }
    }

    count = isolated.GetSize();
    if (count == 0 && adjacent.GetSize() == 0) {
        if (deeper.GetSize() != 0) {
            count = deeper.GetSize();
            point = (CPoint *)deeper[rand() % count];
            *outColumn = point->x;
            *outRow = point->y;
            found = 1;
            goto done;
        }
        CDeskcppApp *app = (CDeskcppApp *)AfxGetApp();
        app->WriteLog("!!!!No Place to put Find Puzzle!!!\n");
        found = 0;
    }

    if (count > 0) {
        point = (CPoint *)isolated[rand() % count];
        *outColumn = point->x;
        *outRow = point->y;
        found = 1;
    } else if ((count = adjacent.GetSize()) > 0) {
        point = (CPoint *)adjacent[rand() % count];
        *outColumn = point->x;
        *outRow = point->y;
        found = 1;
    }
done:

    count = isolated.GetSize();
    for (i = 0; i < count; i++)
        delete (CPoint *)isolated[i];
    isolated.RemoveAll();
    count = adjacent.GetSize();
    for (i = 0; i < count; i++)
        delete (CPoint *)adjacent[i];
    adjacent.RemoveAll();
    count = deeper.GetSize();
    for (i = 0; i < count; i++)
        delete (CPoint *)deeper[i];
    deeper.RemoveAll();

    return found;
}
// ---- 0x41c9e0 WORLDGEN.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseZones00, symbolPhaseZones01, symbolPhaseZones02, symbolPhaseZones03,
    symbolPhaseZones04, symbolPhaseZones05, symbolPhaseZones06, symbolPhaseZones07,
    symbolPhaseZones08, symbolPhaseZones09, symbolPhaseZones10, symbolPhaseZones11,
    symbolPhaseZones12, symbolPhaseZones13, symbolPhaseZones14, symbolPhaseZones15,
    symbolPhaseZones16, symbolPhaseZones17, symbolPhaseZones18, symbolPhaseZones19,
    symbolPhaseZones20, symbolPhaseZones21, symbolPhaseZones22, symbolPhaseZones23,
    symbolPhaseZones24;
#else
extern int symbolPhaseZones00, symbolPhaseZones01, symbolPhaseZones02, symbolPhaseZones03,
    symbolPhaseZones04, symbolPhaseZones05, symbolPhaseZones06, symbolPhaseZones07,
    symbolPhaseZones08, symbolPhaseZones09, symbolPhaseZones10, symbolPhaseZones11,
    symbolPhaseZones12, symbolPhaseZones13, symbolPhaseZones14, symbolPhaseZones15,
    symbolPhaseZones16, symbolPhaseZones17, symbolPhaseZones18, symbolPhaseZones19,
    symbolPhaseZones20, symbolPhaseZones21, symbolPhaseZones22, symbolPhaseZones23;
#endif

// Original primary is 1310 bytes; native size/placement debt remains visible, never padded.
int CDeskcppDoc::planGridZones(short *grid)
{
#if !_SPANISH
    // Symbol-phase transfer: existing unused declarations, zero credit.
    // Never referenced; before/local total stays25. See AGENTS.md.
    int symbolPhaseLocalZones00;
#endif
    CDeskcppDoc *state = (CDeskcppDoc *)this;
    int index;
    ItemPlacement *queued;
    Zone *zone;
    int itemId;
    int placementDepth;
    int depth;
    int found;
    int zoneIndex;
    int count;
    int i;
    int x;
    int y;
    int mapCode;
    // The original compares this unset cache even when cachedAvailable is zero.
    int cachedZoneIndex;
    int fillerZoneIndex;
    int objectCount;
    int j;
    int k;
    int hasType13;
    int type13Count;
    int candidateX;
    int candidateY;
    int cachedAvailable;

    state->insertQueuedId(TILE_ID_FORCE, 2);
    state->insertQueuedId(TILE_ID_LOCATOR, 1);
    count = state->objects.GetSize();
    for (i = 0; i < count; ++i)
    {
        queued = (ItemPlacement *)state->objects[i];
        placementDepth = queued->maxRingDepth;
        found = findGridCell(placementDepth, grid, &x, &y);
        itemId = queued->tileId;
        if (found == 1)
        {
            zoneIndex = generateZone(ZONE_TYPE_FIND, -1, -1, itemId, -1,
                placementDepth, 0);
            if (zoneIndex < 0)
                return 0;
            index = y * WORLD_GRID_SIZE + x;
            state->worldCells[y][x].type = ZONE_TYPE_FIND;
            state->worldCells[y][x].rewardTileId = state->awardTile;
            state->worldZones[y][x] = reinterpret_cast<Zone *>(state->zones[zoneIndex]);
            state->worldCells[y][x].zoneId = zoneIndex;
            grid[index] = WORLD_GRID_QUEST_SITE;
            state->excludeZone(zoneIndex);
        }
        else
            return 0;
    }
    for (k = 0; k < count; ++k)
        delete state->objects[k];
    state->objects.RemoveAll();
    state->diffHist.RemoveAll();

    type13Count = 0;
    cachedAvailable = 0;
    for (y = 0; y < WORLD_GRID_SIZE; ++y)
    {
        for (x = 0; x < WORLD_GRID_SIZE; ++x)
        {
            mapCode = grid[y * WORLD_GRID_SIZE + x];
            if (mapCode != WORLD_GRID_NORMAL && mapCode != WORLD_GRID_BLOCKADE_PATH &&
                mapCode != WORLD_GRID_GATEWAY_PATH)
                continue;
            depth = DOC_THIS->cell(x, y);
            if (mapCode != WORLD_GRID_GATEWAY_PATH && depth >= 2)
                state->bareRoom = 0;
            else
                state->bareRoom = 1;
            if (state->bareRoom)
                fillerZoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1,
                    depth, 0);
            else if (!cachedAvailable)
                fillerZoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1,
                    depth, 0);
            else
                fillerZoneIndex = cachedZoneIndex;
            while (fillerZoneIndex >= 0)
            {
                zone = (Zone *)state->zones[fillerZoneIndex];
                if (state->bareRoom)
                    goto placed;
                hasType13 = 0;
                objectCount = zone->objects.GetSize();
                for (j = 0; j < objectCount; ++j)
                {
                    if (((ZoneHotspot *)zone->objects[j])->type == ZOBJ_MAP_TRAVEL)
                        hasType13 = 1;
                }
                if (!hasType13)
                    goto placed;
                if (type13Count == 0)
                {
                    ++type13Count;
                    candidateX = x;
                    candidateY = y;
                    if (cachedAvailable)
                    {
                        cachedAvailable = 0;
                        cachedZoneIndex = -1;
                    }
                    goto placed;
                }
                switch (state->worldSize)
                {
                case 1:
                    if (abs(candidateX - x) > 1 || abs(candidateY - y) > 1)
                    {
                        ++type13Count;
                        candidateX = x;
                        candidateY = y;
                        if (cachedAvailable)
                        {
                            cachedAvailable = 0;
                            cachedZoneIndex = -1;
                        }
                        goto placed;
                    }
                    cachedZoneIndex = fillerZoneIndex;
                    cachedAvailable = 1;
                    fillerZoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1,
                        depth, 0);
                    break;
                case 2:
                    if (abs(candidateX - x) > 1 || abs(candidateY - y) > 1)
                    {
                        ++type13Count;
                        candidateX = x;
                        candidateY = y;
                        if (cachedAvailable)
                        {
                            cachedAvailable = 0;
                            cachedZoneIndex = -1;
                        }
                        goto placed;
                    }
                    cachedZoneIndex = fillerZoneIndex;
                    cachedAvailable = 1;
                    fillerZoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1,
                        depth, 0);
                    break;
                case 3:
                    if (abs(candidateX - x) > 2 || abs(candidateY - y) > 2)
                    {
                        ++type13Count;
                        candidateX = x;
                        candidateY = y;
                        if (cachedAvailable)
                        {
                            cachedAvailable = 0;
                            cachedZoneIndex = -1;
                        }
                        goto placed;
                    }
                    cachedZoneIndex = fillerZoneIndex;
                    cachedAvailable = 1;
                    fillerZoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1,
                        depth, 0);
                    break;
                default:
                    goto placed;
                }
            }
            return 0;
placed:
            {
                index = y * WORLD_GRID_SIZE + x;
                state->worldCells[y][x].type = ZONE_TYPE_EMPTY;
                state->worldZones[y][x] = zone;
                state->worldCells[y][x].zoneId = fillerZoneIndex;
                state->worldCells[y][x].requiredTileId = -1;
                state->worldCells[y][x].questStep = -1;
                state->worldCells[y][x].rewardTileId = -1;
                state->worldCells[y][x].interactionTileId = -1;
            }
            state->excludeZone(fillerZoneIndex);
            if (fillerZoneIndex == cachedZoneIndex)
            {
                cachedZoneIndex = -1;
                cachedAvailable = 0;
            }
        }
    }
    if (type13Count == 1)
    {
        state->bareRoom = 1;
        zoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, -1, -1,
            DOC_THIS->cell(candidateX, candidateY), 0);
        if (zoneIndex >= 0)
        {
            x = candidateX;
            y = candidateY;
            zone = reinterpret_cast<Zone *>(DOC_THIS->zones[zoneIndex]);
            int index = y * WORLD_GRID_SIZE + x;
            state->worldCells[y][x].type = ZONE_TYPE_EMPTY;
            state->worldZones[y][x] = zone;
            state->worldCells[y][x].zoneId = zoneIndex;
            state->worldCells[y][x].requiredTileId = -1;
            state->worldCells[y][x].questStep = -1;
            state->worldCells[y][x].rewardTileId = -1;
            state->worldCells[y][x].interactionTileId = -1;
            state->excludeZone(zoneIndex);
        }
    }
    return 1;
}
// ---- 0x41cf00 GRIDALGO.CPP

// Square-ring depth: 1 in the central 2x2 square, through 5 at the outer edge.
int cells[WORLD_GRID_SIZE][WORLD_GRID_SIZE] = {
    { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 4, 4, 4, 4, 4, 4, 4, 4, 5 },
    { 5, 4, 3, 3, 3, 3, 3, 3, 4, 5 },
    { 5, 4, 3, 2, 2, 2, 2, 3, 4, 5 },
    { 5, 4, 3, 2, 1, 1, 2, 3, 4, 5 },
    { 5, 4, 3, 2, 1, 1, 2, 3, 4, 5 },
    { 5, 4, 3, 2, 2, 2, 2, 3, 4, 5 },
    { 5, 4, 3, 3, 3, 3, 3, 3, 4, 5 },
    { 5, 4, 4, 4, 4, 4, 4, 4, 4, 5 },
    { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 }
};

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts cell at cumulative phase +476 (recorded whole-TU path sweep); one
// fewer extern offsets the symbol planGridZones' this-cast adds (pgz-1).
// Never referenced, emits no code or storage.
extern int symbolPhaseCell000, symbolPhaseCell001, symbolPhaseCell002, symbolPhaseCell003,
    symbolPhaseCell004, symbolPhaseCell005, symbolPhaseCell006, symbolPhaseCell007,
    symbolPhaseCell008, symbolPhaseCell009, symbolPhaseCell010, symbolPhaseCell011,
    symbolPhaseCell012, symbolPhaseCell013, symbolPhaseCell014, symbolPhaseCell015,
    symbolPhaseCell016, symbolPhaseCell017, symbolPhaseCell018, symbolPhaseCell019,
    symbolPhaseCell020, symbolPhaseCell021, symbolPhaseCell022, symbolPhaseCell023,
    symbolPhaseCell024, symbolPhaseCell025, symbolPhaseCell026, symbolPhaseCell027,
    symbolPhaseCell028, symbolPhaseCell029, symbolPhaseCell030, symbolPhaseCell031,
    symbolPhaseCell032, symbolPhaseCell033, symbolPhaseCell034, symbolPhaseCell035,
    symbolPhaseCell036, symbolPhaseCell037, symbolPhaseCell038, symbolPhaseCell039,
    symbolPhaseCell040, symbolPhaseCell041, symbolPhaseCell042, symbolPhaseCell043,
    symbolPhaseCell044, symbolPhaseCell045, symbolPhaseCell046, symbolPhaseCell047,
    symbolPhaseCell048, symbolPhaseCell049, symbolPhaseCell050, symbolPhaseCell051,
    symbolPhaseCell052, symbolPhaseCell053, symbolPhaseCell054, symbolPhaseCell055,
    symbolPhaseCell056, symbolPhaseCell057, symbolPhaseCell058, symbolPhaseCell059,
    symbolPhaseCell060, symbolPhaseCell061, symbolPhaseCell062, symbolPhaseCell063,
    symbolPhaseCell064, symbolPhaseCell065, symbolPhaseCell066, symbolPhaseCell067,
    symbolPhaseCell068, symbolPhaseCell069, symbolPhaseCell070, symbolPhaseCell071,
    symbolPhaseCell072, symbolPhaseCell073, symbolPhaseCell074, symbolPhaseCell075,
    symbolPhaseCell076, symbolPhaseCell077, symbolPhaseCell078, symbolPhaseCell079,
    symbolPhaseCell080, symbolPhaseCell081, symbolPhaseCell082, symbolPhaseCell083,
    symbolPhaseCell084, symbolPhaseCell085, symbolPhaseCell086, symbolPhaseCell087,
    symbolPhaseCell088, symbolPhaseCell089, symbolPhaseCell090, symbolPhaseCell091,
    symbolPhaseCell092, symbolPhaseCell093, symbolPhaseCell094, symbolPhaseCell095,
    symbolPhaseCell096, symbolPhaseCell097, symbolPhaseCell098, symbolPhaseCell099,
    symbolPhaseCell100, symbolPhaseCell101, symbolPhaseCell102, symbolPhaseCell103,
    symbolPhaseCell104, symbolPhaseCell105, symbolPhaseCell106, symbolPhaseCell107,
    symbolPhaseCell108, symbolPhaseCell109, symbolPhaseCell110, symbolPhaseCell111,
    symbolPhaseCell112, symbolPhaseCell113, symbolPhaseCell114, symbolPhaseCell115,
    symbolPhaseCell116, symbolPhaseCell117, symbolPhaseCell118, symbolPhaseCell119,
    symbolPhaseCell120, symbolPhaseCell121, symbolPhaseCell122;

int CDeskcppDoc::cell(int column, int row)
{
    return ::cells[row][column];
}
// ---- 0x41cf20 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
extern int symbolPhasePlan00, symbolPhasePlan01, symbolPhasePlan02, symbolPhasePlan03,
    symbolPhasePlan04, symbolPhasePlan05;

int CDeskcppDoc::readAnimations(CFile *file)
{
    int done = 0;
    short animationId;
    ActorAnimation *loadedAnimation;

    do
    {
        file->Read(&animationId, sizeof(animationId));
        if (animationId < 0)
            done++;
        else
        {
            TRY
            {
                loadedAnimation = new ActorAnimation;
            }
            CATCH_ALL(e)
            {
                THROW_LAST();
                AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                AfxAbort();
            }
            END_CATCH_ALL
            if (loadedAnimation == NULL)
                return 0;
            animations.Add(loadedAnimation);
            loadedAnimation->read(file);
        }
    } while (!done);
    if (animations[0] != NULL)
        actorAnim = (ActorAnimation *)animations[0];
    return 1;
}
// ---- 0x41d080 DESKDOC.CPP

#pragma intrinsic(strcmp)

// Original primary1679; native extent/placement differences remain visible defects.
#if !_SPANISH
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// One before plus seven opening locals is a recorded exact loader witness.
// readZoneEntitiesAndItems' existing block gives the eight back. Never referenced.
extern int symbolPhaseLoadZoneContext00;
#endif

int CDeskcppDoc::loadZoneData()
{
#if !_SPANISH
    // Unknown original locals, zero credit; unused, emit no code or storage.
    int symbolPhaseLocalLoadZone0, symbolPhaseLocalLoadZone1,
        symbolPhaseLocalLoadZone2, symbolPhaseLocalLoadZone3,
        symbolPhaseLocalLoadZone4, symbolPhaseLocalLoadZone5,
        symbolPhaseLocalLoadZone6;
#endif
    CDeskcppApp *app = (CDeskcppApp *)AfxGetApp();
    if (!keepTerrain)
    {
        worldType = app->GetProfileInt("OPTIONS", "Terrain", WORLD_TYPE_DESERT);
        if (winCount == 5 || winCount == 10 || winCount == 15)
        {
            switch (worldType)
            {
            case WORLD_TYPE_DESERT:
                worldType = WORLD_TYPE_FOREST;
                break;
            case WORLD_TYPE_SNOW:
                if (rand() % 2)
                    worldType = WORLD_TYPE_DESERT;
                else
                    worldType = WORLD_TYPE_FOREST;
                break;
            case WORLD_TYPE_FOREST:
                worldType = WORLD_TYPE_DESERT;
                break;
            }
        }
        else
        {
            switch (worldType)
            {
            case WORLD_TYPE_DESERT:
                if (!(rand() % 2))
                    worldType = WORLD_TYPE_FOREST;
                else
                    worldType = WORLD_TYPE_SNOW;
                break;
            case WORLD_TYPE_SNOW:
                if (rand() % 2)
                    worldType = WORLD_TYPE_DESERT;
                else
                    worldType = WORLD_TYPE_FOREST;
                break;
            case WORLD_TYPE_FOREST:
                if (rand() % 2)
                    worldType = WORLD_TYPE_SNOW;
                else
                    worldType = WORLD_TYPE_DESERT;
                break;
            }
        }
    }
    if (app != NULL)
        app->WriteProfileInt("OPTIONS", "Terrain", worldType);
    int result = 1;
    int done;
    char chunkTag[6];
    LONG chunkSize;
    CProgressCtrl progress;
    int left, top, right, bottom;
    left = viewport.left;
    top = viewport.top;
    right = left + 286;
    bottom = top + 285;
    left += 17;
    top += 272;
    progress.Create(WS_CHILD | WS_VISIBLE, CRect(left, top, right, bottom),
        AfxGetMainWnd(), 1001);
    progress.SetRange(0, 4);
    progress.SetStep(1);
    int zoneCount = zones.GetSize();
    for (int zoneIndex = 0; zoneIndex < zoneCount; zoneIndex++)
    {
        CObject *zone = zones[zoneIndex];
        if (zone != (CObject *)-1)
            delete zone;
    }
    zones.RemoveAll();

    CString dataPath;
    dataPath = app->m_strDataPath;
    CFile *file = new CFile;
    BOOL opened = file->Open(dataPath, CFile::modeRead | CFile::typeBinary);
    if (!opened)
    {
        delete file;
        mode = GAME_MODE_FATAL_ERROR;
        return 0;
    }
    AfxGetApp()->DoWaitCursor(1);
    file->Seek(0L, CFile::begin);

    done = 0;
    while (!done)
    {
        progress.StepIt();
        TRY
        {
            file->Read(chunkTag, 4);
            chunkTag[4] = 0;
            if (strcmp(chunkTag, "ZONE") != 0)
                file->Read(&chunkSize, sizeof(chunkSize));
        }
        CATCH(CFileException, e)
        {
            result = 0;
            done++;
        }
        END_CATCH

        if (!done)
        {
            if (strcmp(chunkTag, "VERS") == 0)
            {
                if (chunkSize != 0x200L)
                {
                    AfxMessageBox(IDS_MSG_DATA_FILE_VERSION_ERROR);
                    done++;
                }
            }
            else if (strcmp(chunkTag, "ZONE") == 0)
            {
                result = readZones(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAUX") == 0)
            {
                result = readZoneEntitiesAndItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAX2") == 0)
            {
                result = readZoneRewardItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAX3") == 0)
            {
                result = readZoneTriggerItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "HTSP") == 0)
            {
                result = readHotspots(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ACTN") == 0)
            {
                result = readActions(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ENDF") == 0)
                done++;
            else
            {
                LONG offset = chunkSize;
                file->Seek(offset, CFile::current);
            }
        }
    }

    delete file;
    return result;
}
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseSlots080, symbolPhaseSlots081, symbolPhaseSlots082;
#else
extern int symbolPhaseMs1loadResourceSlots059, symbolPhaseMs1loadResourceSlots060, symbolPhaseMs1loadResourceSlots061;
#endif
// ---- 0x41d730 DESKDOC.CPP

// Probe native extent 2317 versus original primary2275; complete code/data/placement debt, no padding.
int CDeskcppDoc::loadGameData()
{
    int result = 1;
    int done;
    LONG chunkSize;
    CFile *file;
    CDeskcppApp *app;
    BOOL opened;
    int left, top, right, bottom;
    CWnd *mainWnd;
    LONG offset;
    LONG seed;
    int worldCreated;
    int worldResult;
    char chunkTag[6];

    file = new CFile;
    CString dataPath;
    app = (CDeskcppApp *)AfxGetApp();
    dataPath = app->m_strDataPath;
    CFileException fileError;
    // Source-form hypothesis (round lgd-1): the Open result is kept in the
    // declared `opened` local, as in loadZoneData (temp numbering).
    opened = file->Open(dataPath, CFile::modeRead | CFile::typeBinary | CFile::shareDenyNone, &fileError);
    if (!opened)
    {
        switch (fileError.m_cause)
        {
        case CFileException::fileNotFound:
        case CFileException::badPath:
        case CFileException::tooManyOpenFiles:
        case CFileException::invalidFile:
        case CFileException::badSeek:
        case CFileException::hardIO:
        case CFileException::endOfFile:
            AfxMessageBox(IDS_MSG_DATA_FILE_OPEN_ERROR);
            break;
        // Source-form hypothesis (round lgd-1): related causes share a body;
        // the switch keeps enough distinct bodies for a one-level table.
        case CFileException::accessDenied:
        case CFileException::directoryFull:
            AfxMessageBox(IDS_MSG_DATA_FILE_SHARING_VIOLATION);
            break;
        case CFileException::sharingViolation:
        case CFileException::lockViolation:
            AfxMessageBox(IDS_MSG_DATA_FILE_SHARING_VIOLATION);
            break;
        case CFileException::diskFull:
            AfxMessageBox(IDS_MSG_DATA_FILE_SHARING_VIOLATION);
            break;
        default:
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            break;
        }
        AfxAbort();
        mode = GAME_MODE_FATAL_ERROR;
        return 0;
    }

    if (!loadCount)
        ++loadCount;
    CProgressCtrl progress;
    left = viewport.left;
    top = viewport.top;
    right = left + 286;
    bottom = top + 285;
    left += 17;
    top += 272;
    mainWnd = AfxGetMainWnd();
    progress.Create(WS_CHILD | WS_VISIBLE, CRect(left, top, right, bottom), mainWnd, 1001);
    progress.SetRange(0, 11);
    progress.SetStep(1);
    AfxGetApp()->DoWaitCursor(1);
    file->Seek(0L, CFile::begin);

    done = 0;
    while (!done)
    {
        progress.StepIt();
        TRY
        {
            file->Read(chunkTag, 4);
            chunkTag[4] = 0;
            if (strcmp(chunkTag, "ZONE") != 0)
                file->Read(&chunkSize, sizeof(chunkSize));
        }
        CATCH(CFileException, e)
        {
            // Original header-read failure stops the loop without clearing result.
            done++;
        }
        END_CATCH

        if (!done)
        {
            if (strcmp(chunkTag, "VERS") == 0)
            {
                if (chunkSize != 0x200L)
                    done++;
            }
            else if (strcmp(chunkTag, "TILE") == 0)
            {
                result = readTiles(file, chunkSize);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "TNAM") == 0)
            {
                result = readTileNames(file);
                if (!result)
                    break;
            }
#if _SPANISH
            else if (isTileGenTag(chunkTag))
            {
                result = readTileRecordWords(file);
                if (!result)
                    break;
            }
#endif
            else if (strcmp(chunkTag, "ZONE") == 0)
            {
                result = readZones(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAUX") == 0)
            {
                result = readZoneEntitiesAndItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAX2") == 0)
            {
                result = readZoneRewardItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ZAX3") == 0)
            {
                result = readZoneTriggerItems(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "CHAR") == 0)
            {
                result = readAnimations(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "CHWP") == 0)
            {
                result = readAnimationState(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "CAUX") == 0)
            {
                result = readAnimationFlags(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "HTSP") == 0)
            {
                result = readHotspots(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "SNDS") == 0)
            {
                result = readSounds(file);
                if (!result)
                    break;
                UpdateAllViews(NULL, 0x18F);
            }
            else if (strcmp(chunkTag, "PUZ2") == 0)
            {
                result = readPuzzles(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ACTN") == 0)
            {
                result = readActions(file);
                if (!result)
                    break;
            }
            else if (strcmp(chunkTag, "ENDF") == 0)
                done++;
            else
            {
                offset = chunkSize;
                file->Seek(offset, CFile::current);
            }
        }
    }

    delete file;
    if (!result)
    {
        AfxGetApp()->DoWaitCursor(-1);
        mode = GAME_MODE_FATAL_ERROR;
        return result;
    }

    zoneNum = zones.GetSize();
    loadResourceSlots();
    seed = (LONG)randomPackedValue();
    worldCreated = 0;
    while (!worldCreated)
    {
        worldResult = DOC_THIS->generateWorld(seed);
        if (worldResult)
            worldCreated++;
        else
            seed = (LONG)randomPackedValue();
    }
    AfxGetApp()->DoWaitCursor(-1);
    initializeWorld();
    return 1;
}
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseSlots083, symbolPhaseSlots084, symbolPhaseSlots085, symbolPhaseSlots086,
    symbolPhaseSlots087, symbolPhaseSlots088, symbolPhaseSlots089, symbolPhaseSlots090,
    symbolPhaseSlots091, symbolPhaseSlots092, symbolPhaseSlots093, symbolPhaseSlots094,
    symbolPhaseSlots095, symbolPhaseSlots096, symbolPhaseSlots097, symbolPhaseSlots098,
    symbolPhaseSlots099, symbolPhaseSlots100, symbolPhaseSlots101, symbolPhaseSlots102,
    symbolPhaseSlots103;
#else
extern int symbolPhaseMs1loadResourceSlots062, symbolPhaseMs1loadResourceSlots063, symbolPhaseMs1loadResourceSlots064, symbolPhaseMs1loadResourceSlots065,
    symbolPhaseMs1loadResourceSlots066, symbolPhaseMs1loadResourceSlots067, symbolPhaseMs1loadResourceSlots068, symbolPhaseMs1loadResourceSlots069,
    symbolPhaseMs1loadResourceSlots070, symbolPhaseMs1loadResourceSlots071, symbolPhaseMs1loadResourceSlots072, symbolPhaseMs1loadResourceSlots073,
    symbolPhaseMs1loadResourceSlots074, symbolPhaseMs1loadResourceSlots075, symbolPhaseMs1loadResourceSlots076, symbolPhaseMs1loadResourceSlots077,
    symbolPhaseMs1loadResourceSlots078, symbolPhaseMs1loadResourceSlots079, symbolPhaseMs1loadResourceSlots080, symbolPhaseMs1loadResourceSlots081,
    symbolPhaseMs1loadResourceSlots082;
#endif
// ---- 0x41e050 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function:
// loadGameData's grouped case bodies own two labels fewer, and 2 restores
// every later symbol/label index (recorded 1..8 sweep: only 2 keeps every
// other DOCSER function unchanged). Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseReadZones00, symbolPhaseReadZones01;
#else
// Front-end volume stand-in (user-approved 2026-11-03, zero-credit; see
// AGENTS.md). Stands in for unknown unreferenced original code: its
// front-end volume flushes CDocument::IsModified/SetModifiedFlag before
// readZones and the CProgressCtrl deleting destructor before
// initializeWorld, as in the original. Its two declared symbols replace the
// two phase externs above. Recorded sweep at ten statements per line:
// 700..1000 keep both flushes (660 and 1060 do not); 850 selected. Never
// referenced; emits no code, data or symbols.
static void symbolVolumeLoadGame()
{
    1; 2; 3; 4; 5; 6; 7; 8; 9; 10;
    11; 12; 13; 14; 15; 16; 17; 18; 19; 20;
    21; 22; 23; 24; 25; 26; 27; 28; 29; 30;
    31; 32; 33; 34; 35; 36; 37; 38; 39; 40;
    41; 42; 43; 44; 45; 46; 47; 48; 49; 50;
    51; 52; 53; 54; 55; 56; 57; 58; 59; 60;
    61; 62; 63; 64; 65; 66; 67; 68; 69; 70;
    71; 72; 73; 74; 75; 76; 77; 78; 79; 80;
    81; 82; 83; 84; 85; 86; 87; 88; 89; 90;
    91; 92; 93; 94; 95; 96; 97; 98; 99; 100;
    101; 102; 103; 104; 105; 106; 107; 108; 109; 110;
    111; 112; 113; 114; 115; 116; 117; 118; 119; 120;
    121; 122; 123; 124; 125; 126; 127; 128; 129; 130;
    131; 132; 133; 134; 135; 136; 137; 138; 139; 140;
    141; 142; 143; 144; 145; 146; 147; 148; 149; 150;
    151; 152; 153; 154; 155; 156; 157; 158; 159; 160;
    161; 162; 163; 164; 165; 166; 167; 168; 169; 170;
    171; 172; 173; 174; 175; 176; 177; 178; 179; 180;
    181; 182; 183; 184; 185; 186; 187; 188; 189; 190;
    191; 192; 193; 194; 195; 196; 197; 198; 199; 200;
    201; 202; 203; 204; 205; 206; 207; 208; 209; 210;
    211; 212; 213; 214; 215; 216; 217; 218; 219; 220;
    221; 222; 223; 224; 225; 226; 227; 228; 229; 230;
    231; 232; 233; 234; 235; 236; 237; 238; 239; 240;
    241; 242; 243; 244; 245; 246; 247; 248; 249; 250;
    251; 252; 253; 254; 255; 256; 257; 258; 259; 260;
    261; 262; 263; 264; 265; 266; 267; 268; 269; 270;
    271; 272; 273; 274; 275; 276; 277; 278; 279; 280;
    281; 282; 283; 284; 285; 286; 287; 288; 289; 290;
    291; 292; 293; 294; 295; 296; 297; 298; 299; 300;
    301; 302; 303; 304; 305; 306; 307; 308; 309; 310;
    311; 312; 313; 314; 315; 316; 317; 318; 319; 320;
    321; 322; 323; 324; 325; 326; 327; 328; 329; 330;
    331; 332; 333; 334; 335; 336; 337; 338; 339; 340;
    341; 342; 343; 344; 345; 346; 347; 348; 349; 350;
    351; 352; 353; 354; 355; 356; 357; 358; 359; 360;
    361; 362; 363; 364; 365; 366; 367; 368; 369; 370;
    371; 372; 373; 374; 375; 376; 377; 378; 379; 380;
    381; 382; 383; 384; 385; 386; 387; 388; 389; 390;
    391; 392; 393; 394; 395; 396; 397; 398; 399; 400;
    401; 402; 403; 404; 405; 406; 407; 408; 409; 410;
    411; 412; 413; 414; 415; 416; 417; 418; 419; 420;
    421; 422; 423; 424; 425; 426; 427; 428; 429; 430;
    431; 432; 433; 434; 435; 436; 437; 438; 439; 440;
    441; 442; 443; 444; 445; 446; 447; 448; 449; 450;
    451; 452; 453; 454; 455; 456; 457; 458; 459; 460;
    461; 462; 463; 464; 465; 466; 467; 468; 469; 470;
    471; 472; 473; 474; 475; 476; 477; 478; 479; 480;
    481; 482; 483; 484; 485; 486; 487; 488; 489; 490;
    491; 492; 493; 494; 495; 496; 497; 498; 499; 500;
    501; 502; 503; 504; 505; 506; 507; 508; 509; 510;
    511; 512; 513; 514; 515; 516; 517; 518; 519; 520;
    521; 522; 523; 524; 525; 526; 527; 528; 529; 530;
    531; 532; 533; 534; 535; 536; 537; 538; 539; 540;
    541; 542; 543; 544; 545; 546; 547; 548; 549; 550;
    551; 552; 553; 554; 555; 556; 557; 558; 559; 560;
    561; 562; 563; 564; 565; 566; 567; 568; 569; 570;
    571; 572; 573; 574; 575; 576; 577; 578; 579; 580;
    581; 582; 583; 584; 585; 586; 587; 588; 589; 590;
    591; 592; 593; 594; 595; 596; 597; 598; 599; 600;
    601; 602; 603; 604; 605; 606; 607; 608; 609; 610;
    611; 612; 613; 614; 615; 616; 617; 618; 619; 620;
    621; 622; 623; 624; 625; 626; 627; 628; 629; 630;
    631; 632; 633; 634; 635; 636; 637; 638; 639; 640;
    641; 642; 643; 644; 645; 646; 647; 648; 649; 650;
    651; 652; 653; 654; 655; 656; 657; 658; 659; 660;
    661; 662; 663; 664; 665; 666; 667; 668; 669; 670;
    671; 672; 673; 674; 675; 676; 677; 678; 679; 680;
    681; 682; 683; 684; 685; 686; 687; 688; 689; 690;
    691; 692; 693; 694; 695; 696; 697; 698; 699; 700;
    701; 702; 703; 704; 705; 706; 707; 708; 709; 710;
    711; 712; 713; 714; 715; 716; 717; 718; 719; 720;
    721; 722; 723; 724; 725; 726; 727; 728; 729; 730;
    731; 732; 733; 734; 735; 736; 737; 738; 739; 740;
    741; 742; 743; 744; 745; 746; 747; 748; 749; 750;
    751; 752; 753; 754; 755; 756; 757; 758; 759; 760;
    761; 762; 763; 764; 765; 766; 767; 768; 769; 770;
    771; 772; 773; 774; 775; 776; 777; 778; 779; 780;
    781; 782; 783; 784; 785; 786; 787; 788; 789; 790;
    791; 792; 793; 794; 795; 796; 797; 798; 799; 800;
    801; 802; 803; 804; 805; 806; 807; 808; 809; 810;
    811; 812; 813; 814; 815; 816; 817; 818; 819; 820;
    821; 822; 823; 824; 825; 826; 827; 828; 829; 830;
    831; 832; 833; 834; 835; 836; 837; 838; 839; 840;
    841; 842; 843; 844; 845; 846; 847; 848; 849; 850;
}
#endif

int CDeskcppDoc::readZones(CFile *file)
{
    short zoneCount;
    file->Read(&zoneCount, sizeof(zoneCount));
    zones.SetSize(zoneCount);
    for (int zoneIndex = 0; zoneIndex < zoneCount; ++zoneIndex)
    {
        Zone *zone = readZone(file, zoneIndex);
        if (zone == NULL)
            return 0;
        zones[zoneIndex] = reinterpret_cast<CObject *>(zone);
    }
    return 1;
}
// ---- 0x41e0c0 DESKDOC.CPP

int CDeskcppDoc::readPuzzles(CFile *file)
{
    Puzzle *puzzle;
    short puzzleId;
    int done;

    done = 0;
    while (!done)
    {
        file->Read(&puzzleId, sizeof(puzzleId));
        if (puzzleId >= 0)
        {
            TRY
            {
                puzzle = new Puzzle;
            }
            CATCH_ALL(e)
            {
                THROW_LAST();
                AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                AfxAbort();
            }
            END_CATCH_ALL
            if (puzzle == NULL)
                return 0;
            puzzles.Add(puzzle);
            puzzle->read(file);
        }
        else
            done++;
    }
    return 1;
}
// ---- 0x41e200 DESKDOC.CPP

#if !_SPANISH
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English round cf-1: 26 unused externs stand in for unknown original
// declarations before readZoneEntitiesAndItems. VC4.1 C2 traces show its file,
// counter and strength-reduced offset colours follow class-1 vreg order;
// the recorded sweep 1..31 (compensated after it) is exact at 26..31 only.
// Never referenced, emits no code or storage.
// The closed loader witness borrows eight: 18 remain here, retaining this
// method's measured cumulative phase and complete exact native body.
extern int symbolPhaseEntityGroups00, symbolPhaseEntityGroups01, symbolPhaseEntityGroups02, symbolPhaseEntityGroups03,
    symbolPhaseEntityGroups04, symbolPhaseEntityGroups05, symbolPhaseEntityGroups06, symbolPhaseEntityGroups07,
    symbolPhaseEntityGroups08, symbolPhaseEntityGroups09, symbolPhaseEntityGroups10, symbolPhaseEntityGroups11,
    symbolPhaseEntityGroups12, symbolPhaseEntityGroups13, symbolPhaseEntityGroups14, symbolPhaseEntityGroups15,
    symbolPhaseEntityGroups16, symbolPhaseEntityGroups17;
#endif

int CDeskcppDoc::readZoneEntitiesAndItems(CFile *file)
{
    Zone *zone;
    short zoneCount = zones.GetSize();
    unsigned char groupHeader[8];

    for (int zoneIndex = 0; zoneIndex < zoneCount; ++zoneIndex)
    {
        file->Read(groupHeader, sizeof groupHeader);
        zone = reinterpret_cast<Zone *>(zones.GetAt(zoneIndex));
        if (zone == 0)
            return 0;
        zone->readEntitiesAndItems(file);
    }
    return 1;
}
// ---- 0x41e280 DESKDOC.CPP

#if !_SPANISH
// English round cf-1: 6 more unused externs complete a +32 shift after
// readZoneEntitiesAndItems's 26, a period-32 neutral step for the following
// functions (recorded compensation sweep +32m, m = 1..8). Never referenced.
extern int symbolPhaseEntityGroupsAfter00, symbolPhaseEntityGroupsAfter01, symbolPhaseEntityGroupsAfter02, symbolPhaseEntityGroupsAfter03,
    symbolPhaseEntityGroupsAfter04, symbolPhaseEntityGroupsAfter05;
#endif

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Puts readZoneTriggerItems at cumulative phase +480 (recorded whole-TU path sweep);
// 5 since loadGameData's TGEN literal moved into isTileGenTag (-1).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseReadF0Groups000, symbolPhaseReadF0Groups001, symbolPhaseReadF0Groups002, symbolPhaseReadF0Groups003,
    symbolPhaseReadF0Groups004;
#endif

#define IMPLEMENT_ZONE_GROUP_READER(method, reader) \
int CDeskcppDoc::method(CFile *file) \
{ \
    int zoneIndex; \
    Zone *zone; \
    short zoneCount = zones.GetSize(); \
    char groupHeader[8]; \
    for (zoneIndex = 0; zoneIndex < zoneCount; ++zoneIndex) { \
        file->Read(groupHeader, sizeof(groupHeader)); \
        zone = reinterpret_cast<Zone *>(zones.GetAt(zoneIndex)); \
        if (!zone) \
            return 0; \
        zone->reader(file); \
    } \
    return 1; \
}

// Identical readers share source. Both originals define interaction-tile before reward-tile: the
// English reader call targets confirm it despite near-identical bodies.
IMPLEMENT_ZONE_GROUP_READER(readZoneTriggerItems, readTriggerItems)
IMPLEMENT_ZONE_GROUP_READER(readZoneRewardItems, readRewardItems)
#undef IMPLEMENT_ZONE_GROUP_READER
#if !_SPANISH
// English: the same five unused externs follow both readers, giving each the
// original register assignment (recorded sweep 0..39 before them, remainder
// after; 0 is the first and only match). Zero-credit, never referenced.
extern int symbolPhaseReadF0Groups000, symbolPhaseReadF0Groups001, symbolPhaseReadF0Groups002, symbolPhaseReadF0Groups003,
    symbolPhaseReadF0Groups004;
#endif

int CDeskcppDoc::readAnimationFlags(CFile *file)
{
    ActorAnimation *loadedAnimation;
    short animationIndex;
    int done = 0;

    do {
        file->Read(&animationIndex, sizeof(animationIndex));
        if (animationIndex >= 0) {
            loadedAnimation = (ActorAnimation *)animations[animationIndex];
            if (loadedAnimation == 0)
                return 0;
            file->Read(&loadedAnimation->damage, sizeof(loadedAnimation->damage));
        } else {
            ++done;
        }
    } while (!done);
    return 1;
}
// ---- 0x41e3f0 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
extern int symbolPhaseAnim00, symbolPhaseAnim01;

int CDeskcppDoc::readAnimationState(CFile *file)
{
    ActorAnimation *loadedAnimation;
    short animationIndex;
    int done = 0;

    do {
        file->Read(&animationIndex, sizeof(animationIndex));
        if (animationIndex >= 0) {
            loadedAnimation = (ActorAnimation *)animations[animationIndex];
            if (loadedAnimation == 0)
                return 0;
            file->Read(&loadedAnimation->nEffect, sizeof(loadedAnimation->nEffect));
            file->Read(&loadedAnimation->nHealth, sizeof(loadedAnimation->nHealth));
        } else {
            ++done;
        }
    } while (!done);
    return 1;
}
// ---- 0x41e470 DESKDOC.CPP

int CDeskcppDoc::readTileNames(CFile *file)
{
    Tile *tile;
    short tileId;
    char tileName[TILE_NAME_SIZE];
    int done = 0;

    do {
        file->Read(&tileId, sizeof(tileId));
        if (tileId < 0) {
            ++done;
        } else {
            tile = (Tile *)resources[tileId];
            file->Read(tileName, sizeof(tileName));
            tile->name = tileName;
        }
    } while (!done);
    return 1;
}
// ---- 0x41e4e0 DESKDOC.CPP

#if _SPANISH
int CDeskcppDoc::readTileRecordWords(CFile *file)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2,
        symbolPhaseLocal3;
    Tile *tile;
    int tileCount = resources.GetSize();
    short recordWord;

    for (int tileIndex = 0; tileIndex < tileCount; tileIndex++) {
        tile = (Tile *)resources[tileIndex];
        file->Read(&recordWord, sizeof(recordWord));
        tile->recordWord = recordWord;
    }
    return 1;
}
#endif
// ---- 0x41e540 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
extern int symbolPhaseSounds00, symbolPhaseSounds01, symbolPhaseSounds02, symbolPhaseSounds03,
    symbolPhaseSounds04, symbolPhaseSounds05, symbolPhaseSounds06, symbolPhaseSounds07,
    symbolPhaseSounds08, symbolPhaseSounds09, symbolPhaseSounds10, symbolPhaseSounds11,
    symbolPhaseSounds12, symbolPhaseSounds13, symbolPhaseSounds14, symbolPhaseSounds15,
    symbolPhaseSounds16, symbolPhaseSounds17, symbolPhaseSounds18, symbolPhaseSounds19,
    symbolPhaseSounds20, symbolPhaseSounds21, symbolPhaseSounds22, symbolPhaseSounds23,
    symbolPhaseSounds24, symbolPhaseSounds25, symbolPhaseSounds26, symbolPhaseSounds27;

int CDeskcppDoc::readSounds(CFile *file)
{
    short soundCount;
    int soundIndex;
    short pathLength;
    char storedPath[SOUND_PATH_BUFFER_SIZE];
    char soundName[SOUND_NAME_BUFFER_SIZE];
    char baseName[SOUND_BASENAME_BUFFER_SIZE];
    char extension[SOUND_EXTENSION_BUFFER_SIZE];

    file->Read(&soundCount, sizeof(soundCount));
    soundCount = -soundCount;
    for (soundIndex = 0; soundIndex < soundCount; soundIndex++) {
        file->Read(&pathLength, sizeof(pathLength));
        if (pathLength > 0) {
            file->Read(storedPath, pathLength);
            _splitpath(storedPath, NULL, NULL, baseName, extension);
            strcpy(soundName, baseName);
            strcat(soundName, extension);
            audio[soundIndex] = soundName;
        }
    }
    return 1;
}
// ---- 0x41e660 DESKDOC.CPP

int CDeskcppDoc::readActions(CFile *file)
{
    int done = 0;
    short zoneId;
    Zone *zone;
    short actionCount;
    int actionIndex;
    ZoneAction *action;

    do
    {
        file->Read(&zoneId, sizeof(zoneId));
        if (zoneId == -1)
            done++;
        else
        {
            zone = reinterpret_cast<Zone *>(zones[zoneId]);
            file->Read(&actionCount, sizeof(actionCount));
            zone->actions.SetSize(actionCount);
            for (actionIndex = 0; actionIndex < actionCount; actionIndex++)
            {
                TRY
                {
                    action = new ZoneAction;
                }
                CATCH_ALL(e)
                {
                    THROW_LAST();
                    AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                    AfxAbort();
                }
                END_CATCH_ALL
                if (action == NULL)
                    return 0;
                zone->actions[actionIndex] = action;
                action->read(file);
            }
        }
    } while (!done);
    return 1;
}
// ---- 0x41e800 DESKDOC.CPP

int CDeskcppDoc::readHotspots(CFile *file)
{
    int done = 0;
    short zoneId;
    Zone *zone;
    short objectCount;
    int objectIndex;
    ZoneHotspot *object;

    do
    {
        file->Read(&zoneId, sizeof(zoneId));
        if (zoneId < 0)
            done++;
        else
        {
            file->Read(&objectCount, sizeof(objectCount));
            zone = reinterpret_cast<Zone *>(zones[zoneId]);
            zone->objects.SetSize(objectCount);
            for (objectIndex = 0; objectIndex < objectCount; objectIndex++)
            {
                TRY
                {
                    object = new ZoneHotspot;
                }
                CATCH_ALL(e)
                {
                    THROW_LAST();
                    AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                    AfxAbort();
                }
                END_CATCH_ALL
                if (object == NULL)
                    return 0;
                object->readTypedRecord(file);
                zone->objects[objectIndex] = object;
            }
            zone->enableLoadedHotspots();
        }
    } while (!done);
    return 1;
}
// ---- 0x41e9a0 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseSlots104, symbolPhaseSlots105, symbolPhaseSlots106, symbolPhaseSlots107,
    symbolPhaseSlots108, symbolPhaseSlots109, symbolPhaseSlots110, symbolPhaseSlots111,
    symbolPhaseSlots112, symbolPhaseSlots113, symbolPhaseSlots114, symbolPhaseSlots115,
    symbolPhaseSlots116, symbolPhaseSlots117, symbolPhaseSlots118, symbolPhaseSlots119,
    symbolPhaseSlots120, symbolPhaseSlots121, symbolPhaseSlots122, symbolPhaseSlots123,
    symbolPhaseSlots124, symbolPhaseSlots125, symbolPhaseSlots126, symbolPhaseSlots127;
#else
extern int symbolPhaseMs1loadResourceSlots083, symbolPhaseMs1loadResourceSlots084, symbolPhaseMs1loadResourceSlots085, symbolPhaseMs1loadResourceSlots086,
    symbolPhaseMs1loadResourceSlots087, symbolPhaseMs1loadResourceSlots088, symbolPhaseMs1loadResourceSlots089, symbolPhaseMs1loadResourceSlots090,
    symbolPhaseMs1loadResourceSlots091, symbolPhaseMs1loadResourceSlots092, symbolPhaseMs1loadResourceSlots093, symbolPhaseMs1loadResourceSlots094,
    symbolPhaseMs1loadResourceSlots095, symbolPhaseMs1loadResourceSlots096, symbolPhaseMs1loadResourceSlots097, symbolPhaseMs1loadResourceSlots098,
    symbolPhaseMs1loadResourceSlots099, symbolPhaseMs1loadResourceSlots100, symbolPhaseMs1loadResourceSlots101, symbolPhaseMs1loadResourceSlots102,
    symbolPhaseMs1loadResourceSlots103, symbolPhaseMs1loadResourceSlots104, symbolPhaseMs1loadResourceSlots105, symbolPhaseMs1loadResourceSlots106;
#endif

// This sequel opens the data file itself; shared Indy loads STUP in Serialize.
// Original primary729 includes compiler support; native extent/placement debt
// remains explicit and cannot be filled with padding or credited SDK bodies.
void CDeskcppDoc::loadStartupBitmap()
{
    CFile *file = new CFile;
    CString dataPath;
    CDeskcppApp *app = (CDeskcppApp *)AfxGetApp();
    dataPath = app->m_strDataPath;
    CFileException fileError;
    file->Open(dataPath,
        CFile::modeRead | CFile::typeBinary | CFile::shareDenyNone, &fileError);

    int done = 0;
    char chunkTag[6];
    LONG chunkSize;
    while (!done)
    {
        TRY
        {
            file->Read(chunkTag, 4);
            chunkTag[4] = 0;
            file->Read(&chunkSize, sizeof(chunkSize));
        }
        CATCH(CFileException, e)
        {
            mode = GAME_MODE_FATAL_ERROR;
            done++;
        }
        END_CATCH

        if (!done)
        {
            if (strcmp(chunkTag, "VERS") == 0)
            {
                if (chunkSize != 0x200L)
                {
                    AfxMessageBox(IDS_MSG_DATA_FILE_OPEN_ERROR);
                    done++;
                }
            }
            else if (strcmp(chunkTag, "STUP") == 0)
            {
                if (!loadCount)
                {
                    readBitmapRows(file);
                    zoneIdx = 0;
                    hideHero = 1;
                    actorGuard = 1;
                    ignoreCollisions = 0;
                    transition = 1;
                    mode = GAME_MODE_SCREEN;
                    done++;
                }
                else
                    done++;
            }
            else if (strcmp(chunkTag, "ENDF") == 0)
                done++;
            else
            {
                LONG offset = chunkSize;
                file->Seek(offset, CFile::current);
            }
        }
    }
    UpdateAllViews(NULL);
    file->Close();
    delete file;
}
// ---- 0x41ec80 DESKDOC.CPP

void CDeskcppDoc::Serialize(CArchive& ar)
{
    if (ar.IsLoading()) {
        int done = 0;
        CFile *file = ar.GetFile();
        char tag[5];
        DWORD chunkSize;
        while (done == 0) {
            TRY
            {
                file->Read(tag, 4);
                tag[4] = '\0';
                file->Read(&chunkSize, sizeof(chunkSize));
            }
            CATCH(CFileException, e)
            {
                mode = GAME_MODE_FATAL_ERROR;
                done++;
            }
            END_CATCH
            if (done == 0) {
                if (strcmp(tag, "VERS") == 0) {
                    if (chunkSize != 0x200) {
                        AfxMessageBox(IDS_MSG_DATA_FILE_OPEN_ERROR);
                        done++;
                    }
                } else if (strcmp(tag, "STUP") == 0) {
                    if (loadCount == 0) {
                        readBitmapRows(file);
                        zoneIdx = 0;
                        hideHero = 1;
                        actorGuard = 1;
                        ignoreCollisions = 0;
                        transition = 1;
                        mode = GAME_MODE_SCREEN;
                        done++;
                    } else
                        done++;
                } else if (strcmp(tag, "ENDF") == 0)
                    done++;
                else
                    file->Seek((LONG)chunkSize, CFile::current);
            }
        }
        UpdateAllViews(NULL);
    }
}
// ---- 0x41ee70 DESKDOC.CPP

void CDeskcppDoc::selectInitialZone()
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused local for
    // an unknown original local declaration; never referenced, emits no code.
    int symbolPhaseLocal0;
    int count = zones.GetSize();
    for (int index = 0; index < count; ++index) {
        Zone *zone = reinterpret_cast<Zone *>(zones[index]);
        if (zone->type == ZONE_TYPE_LOADING) {
            activeZone = zone;
            redrawZone();
            return;
        }
    }
}
// ---- 0x41eeb0 DESKDOC.CPP

void CDeskcppDoc::readBitmapRows(CFile *file)
{
    if (!bitmap)
    {
        file->Seek(VIEWPORT_SIZE_LONG * VIEWPORT_SIZE, CFile::current);
        return;
    }
    int remaining = VIEWPORT_SIZE;
    unsigned char *destination = bitmap->dibPixels();
    do
    {
        file->Read(destination, VIEWPORT_SIZE);
        destination += ZONE_BITMAP_SIZE;
    } while (--remaining);
}
// ---- 0x41ef10 ITEMS.CPP

int CDeskcppDoc::findZone(Zone *zone)
{
    int count = zones.GetSize();
    for (int i = 0; i < count; ++i) {
        if (reinterpret_cast<Zone *>(zones[i]) == zone)
            return i;
    }
    return -1;
}
// ---- 0x41ef40 DOCRENDER.CPP

// Probe native extent 336 versus original 342; visible compiler/layout debt, no padding.
void CDeskcppDoc::drawOverview(CDC *dc, int highlight, int mapMode)
{
    bitmap->clear(0);
    for (short i = 1; i < MAP_ICON_BASE_COUNT; ++i)
    {
        if (overviewSprites[i] == NULL)
            overviewSprites[i] = overviewSprites[MAP_ICON_PLAIN];
    }

    short row = 0;
    do
    {
        short column = 0;
        do
        {
            short pixelX = column * MAP_CELL_SIZE + MAP_MARGIN;
            short pixelY = row * MAP_CELL_SIZE + MAP_MARGIN;
            Tile *background = (Tile *)resourceAt(TILE_ID_MAP_BACKGROUND);
            bitmap->copyPixels(background->pixels, MAP_CELL_SIZE, MAP_CELL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
            short index = mapDisplay(column, row, mapMode);
            if (index >= 0)
            {
                bitmap->copyPixels(((Tile *)overviewSprites[index])->pixels,
                    MAP_CELL_SIZE, MAP_CELL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
                if (mapColumn == column && mapRow == row && highlight != 0)
                    bitmap->copyTransparent(((Tile *)overviewSprites[MAP_ICON_PLAYER])->pixels,
                        TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
            }
            ++column;
        } while (column < WORLD_GRID_SIZE);
        ++row;
    } while (row < WORLD_GRID_SIZE);
    bitmap->blitTo(dc, playRect.left, playRect.top, VIEWPORT_SIZE, VIEWPORT_SIZE, 0, 0);
}
// ---- 0x41f0a0 DOCRENDER.CPP

void CDeskcppDoc::updateViewport()
{
    if (activeZone->width == SCREEN_GRID_SIZE)
    {
        viewport.left = 0;
        viewport.top = 0;
        viewport.right = VIEWPORT_SIZE;
        viewport.bottom = VIEWPORT_SIZE;
    }
    else
    {
        if (actorX <= 128)
            viewport.left = 0;
        else if (actorX > 416)
            viewport.left = VIEWPORT_SIZE;
        else
            viewport.left = actorX - 128;

        if (actorY <= 128)
            viewport.top = 0;
        else if (actorY > 416)
            viewport.top = VIEWPORT_SIZE;
        else
            viewport.top = actorY - 128;

        viewport.right = viewport.left + VIEWPORT_SIZE;
        viewport.bottom = viewport.top + VIEWPORT_SIZE;
    }
}
// ---- 0x41f160 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseBevel00, symbolPhaseBevel01, symbolPhaseBevel02, symbolPhaseBevel03,
    symbolPhaseBevel04, symbolPhaseBevel05, symbolPhaseBevel06, symbolPhaseBevel07,
    symbolPhaseBevel08, symbolPhaseBevel09, symbolPhaseBevel10, symbolPhaseBevel11,
    symbolPhaseBevel12, symbolPhaseBevel13, symbolPhaseBevel14, symbolPhaseBevel15,
    symbolPhaseBevel16, symbolPhaseBevel17, symbolPhaseBevel18, symbolPhaseBevel19,
    symbolPhaseBevel20, symbolPhaseBevel21, symbolPhaseBevel22, symbolPhaseBevel23;
#else
// English Ms1: 12 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs1drawBevel000, symbolPhaseMs1drawBevel001, symbolPhaseMs1drawBevel002, symbolPhaseMs1drawBevel003,
    symbolPhaseMs1drawBevel004, symbolPhaseMs1drawBevel005, symbolPhaseMs1drawBevel006, symbolPhaseMs1drawBevel007,
    symbolPhaseMs1drawBevel008, symbolPhaseMs1drawBevel009, symbolPhaseMs1drawBevel010, symbolPhaseMs1drawBevel011;
#endif

void CDeskcppDoc::drawBevel(CDC *dc, const RECT *bounds, int style, int thickness)
{
    COLORREF shadow;
    CPen *bottomRight;
    CPen *topLeft;
#if _SPANISH
    int x1;
    int y1;
    int x2;
    int y2;
#else
    int x1;
    int y1;
    int y2;
    int x2;
#endif
    int i;
    CPen *previous;
    COLORREF highlight;
    shadow = ::GetSysColor(COLOR_BTNSHADOW);
    highlight = ::GetSysColor(COLOR_BTNHIGHLIGHT);

    if (style == 1)
    {
        bottomRight = new CPen(PS_SOLID, 1, shadow);
        topLeft = new CPen(PS_SOLID, 1, highlight);
    }
    else
    {
        bottomRight = new CPen(PS_SOLID, 1, highlight);
        topLeft = new CPen(PS_SOLID, 1, shadow);
    }

    x1 = bounds->left;
    y1 = bounds->top;
    x2 = bounds->right;
    y2 = bounds->top;
    previous = dc->SelectObject(topLeft);

    for (i = 0; i < thickness; ++i)
    {
        dc->MoveTo(x1, y1);
        dc->LineTo(x2, y2);
        ++y1;
        ++y2;
        --x2;
    }

    x1 = bounds->left;
    y1 = bounds->top;
    x2 = bounds->left;
    y2 = bounds->bottom - 1;
    for (i = 0; i < thickness; ++i)
    {
        dc->MoveTo(x1, y1);
        dc->LineTo(x2, y2);
        ++x1;
        ++x2;
        --y2;
    }

    dc->SelectObject(bottomRight);
    x1 = bounds->left;
    y1 = bounds->bottom - 1;
    x2 = bounds->right;
    y2 = bounds->bottom - 1;
    for (i = 0; i < thickness; ++i)
    {
        dc->MoveTo(x1, y1);
        dc->LineTo(x2, y2);
        ++x1;
        --y1;
        --y2;
    }

    x1 = bounds->right - 1;
    y1 = bounds->bottom - 1;
    x2 = bounds->right - 1;
    y2 = bounds->top;
    for (i = 0; i < thickness; ++i)
    {
        dc->MoveTo(x1, y1);
        dc->LineTo(x2, y2);
        --x1;
        --x2;
        ++y2;
    }

    dc->SelectObject(previous);
    delete bottomRight;
    delete topLeft;
}
// ---- 0x41f3f0 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English Ms1: 12 (recorded multi-target sweep). Never referenced,
// emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs1OnOptionsSound000, symbolPhaseMs1OnOptionsSound001, symbolPhaseMs1OnOptionsSound002, symbolPhaseMs1OnOptionsSound003,
    symbolPhaseMs1OnOptionsSound004, symbolPhaseMs1OnOptionsSound005, symbolPhaseMs1OnOptionsSound006, symbolPhaseMs1OnOptionsSound007,
    symbolPhaseMs1OnOptionsSound008, symbolPhaseMs1OnOptionsSound009, symbolPhaseMs1OnOptionsSound010, symbolPhaseMs1OnOptionsSound011;
#endif

void CDeskcppDoc::OnOptionsSound()
{
    soundEnabled = !soundEnabled;
    POSITION position = GetFirstViewPosition();
    CDeskcppView *view = (CDeskcppView *)GetNextView(position);
    if (view != NULL && soundEnabled && view->m_hWaveMix == NULL)
        view->initializeAudio();
}
// ---- 0x41f440 DESKDOC.CPP

void CDeskcppDoc::OnUpdateOptionsSound(CCmdUI *ui)
{
    ui->SetCheck(soundEnabled);
}
// ---- 0x41f460 DESKDOC.CPP

void CDeskcppDoc::OnOptionsMusic()
{
    musicEnabled = !musicEnabled;
    POSITION position = GetFirstViewPosition();
    CDeskcppView *view = (CDeskcppView *)GetNextView(position);
    if (view != NULL && musicEnabled && view->m_hWaveMix == NULL)
        view->initializeAudio();
}
// ---- 0x41f4b0 DESKDOC.CPP

void CDeskcppDoc::OnUpdateOptionsMusic(CCmdUI *ui)
{
    ui->SetCheck(musicEnabled);
}
// ---- 0x41f4d0 DESKDOC.CPP

#if !_SPANISH
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English round cf-1: 192 unused externs stand in for unknown original
// declarations before randomPackedValue (cumulative +224 from here on).
// Recorded whole-TU sweep 0..63 and 184..200 after readZoneEntitiesAndItems's 26+6:
// only 192 makes randomPackedValue exact without any other loss (best in
// 0..63 is 0, which leaves it 2 short and configureStartingZone 8 short).
// Never referenced, emits no code or storage.
extern int symbolPhaseRandomPacked000, symbolPhaseRandomPacked001, symbolPhaseRandomPacked002, symbolPhaseRandomPacked003,
    symbolPhaseRandomPacked004, symbolPhaseRandomPacked005, symbolPhaseRandomPacked006, symbolPhaseRandomPacked007,
    symbolPhaseRandomPacked008, symbolPhaseRandomPacked009, symbolPhaseRandomPacked010, symbolPhaseRandomPacked011,
    symbolPhaseRandomPacked012, symbolPhaseRandomPacked013, symbolPhaseRandomPacked014, symbolPhaseRandomPacked015,
    symbolPhaseRandomPacked016, symbolPhaseRandomPacked017, symbolPhaseRandomPacked018, symbolPhaseRandomPacked019,
    symbolPhaseRandomPacked020, symbolPhaseRandomPacked021, symbolPhaseRandomPacked022, symbolPhaseRandomPacked023,
    symbolPhaseRandomPacked024, symbolPhaseRandomPacked025, symbolPhaseRandomPacked026, symbolPhaseRandomPacked027,
    symbolPhaseRandomPacked028, symbolPhaseRandomPacked029, symbolPhaseRandomPacked030, symbolPhaseRandomPacked031,
    symbolPhaseRandomPacked032, symbolPhaseRandomPacked033, symbolPhaseRandomPacked034, symbolPhaseRandomPacked035,
    symbolPhaseRandomPacked036, symbolPhaseRandomPacked037, symbolPhaseRandomPacked038, symbolPhaseRandomPacked039,
    symbolPhaseRandomPacked040, symbolPhaseRandomPacked041, symbolPhaseRandomPacked042, symbolPhaseRandomPacked043,
    symbolPhaseRandomPacked044, symbolPhaseRandomPacked045, symbolPhaseRandomPacked046, symbolPhaseRandomPacked047,
    symbolPhaseRandomPacked048, symbolPhaseRandomPacked049, symbolPhaseRandomPacked050, symbolPhaseRandomPacked051,
    symbolPhaseRandomPacked052, symbolPhaseRandomPacked053, symbolPhaseRandomPacked054, symbolPhaseRandomPacked055,
    symbolPhaseRandomPacked056, symbolPhaseRandomPacked057, symbolPhaseRandomPacked058, symbolPhaseRandomPacked059,
    symbolPhaseRandomPacked060, symbolPhaseRandomPacked061, symbolPhaseRandomPacked062, symbolPhaseRandomPacked063,
    symbolPhaseRandomPacked064, symbolPhaseRandomPacked065, symbolPhaseRandomPacked066, symbolPhaseRandomPacked067,
    symbolPhaseRandomPacked068, symbolPhaseRandomPacked069, symbolPhaseRandomPacked070, symbolPhaseRandomPacked071,
    symbolPhaseRandomPacked072, symbolPhaseRandomPacked073, symbolPhaseRandomPacked074, symbolPhaseRandomPacked075,
    symbolPhaseRandomPacked076, symbolPhaseRandomPacked077, symbolPhaseRandomPacked078, symbolPhaseRandomPacked079,
    symbolPhaseRandomPacked080, symbolPhaseRandomPacked081, symbolPhaseRandomPacked082, symbolPhaseRandomPacked083,
    symbolPhaseRandomPacked084, symbolPhaseRandomPacked085, symbolPhaseRandomPacked086, symbolPhaseRandomPacked087,
    symbolPhaseRandomPacked088, symbolPhaseRandomPacked089, symbolPhaseRandomPacked090, symbolPhaseRandomPacked091,
    symbolPhaseRandomPacked092, symbolPhaseRandomPacked093, symbolPhaseRandomPacked094, symbolPhaseRandomPacked095,
    symbolPhaseRandomPacked096, symbolPhaseRandomPacked097, symbolPhaseRandomPacked098, symbolPhaseRandomPacked099,
    symbolPhaseRandomPacked100, symbolPhaseRandomPacked101, symbolPhaseRandomPacked102, symbolPhaseRandomPacked103,
    symbolPhaseRandomPacked104, symbolPhaseRandomPacked105, symbolPhaseRandomPacked106, symbolPhaseRandomPacked107,
    symbolPhaseRandomPacked108, symbolPhaseRandomPacked109, symbolPhaseRandomPacked110, symbolPhaseRandomPacked111,
    symbolPhaseRandomPacked112, symbolPhaseRandomPacked113, symbolPhaseRandomPacked114, symbolPhaseRandomPacked115,
    symbolPhaseRandomPacked116, symbolPhaseRandomPacked117, symbolPhaseRandomPacked118, symbolPhaseRandomPacked119,
    symbolPhaseRandomPacked120, symbolPhaseRandomPacked121, symbolPhaseRandomPacked122, symbolPhaseRandomPacked123,
    symbolPhaseRandomPacked124, symbolPhaseRandomPacked125, symbolPhaseRandomPacked126, symbolPhaseRandomPacked127,
    symbolPhaseRandomPacked128, symbolPhaseRandomPacked129, symbolPhaseRandomPacked130, symbolPhaseRandomPacked131,
    symbolPhaseRandomPacked132, symbolPhaseRandomPacked133, symbolPhaseRandomPacked134, symbolPhaseRandomPacked135,
    symbolPhaseRandomPacked136, symbolPhaseRandomPacked137, symbolPhaseRandomPacked138, symbolPhaseRandomPacked139,
    symbolPhaseRandomPacked140, symbolPhaseRandomPacked141, symbolPhaseRandomPacked142, symbolPhaseRandomPacked143,
    symbolPhaseRandomPacked144, symbolPhaseRandomPacked145, symbolPhaseRandomPacked146, symbolPhaseRandomPacked147,
    symbolPhaseRandomPacked148, symbolPhaseRandomPacked149, symbolPhaseRandomPacked150, symbolPhaseRandomPacked151,
    symbolPhaseRandomPacked152, symbolPhaseRandomPacked153, symbolPhaseRandomPacked154, symbolPhaseRandomPacked155,
    symbolPhaseRandomPacked156, symbolPhaseRandomPacked157, symbolPhaseRandomPacked158, symbolPhaseRandomPacked159,
    symbolPhaseRandomPacked160, symbolPhaseRandomPacked161, symbolPhaseRandomPacked162, symbolPhaseRandomPacked163,
    symbolPhaseRandomPacked164, symbolPhaseRandomPacked165, symbolPhaseRandomPacked166, symbolPhaseRandomPacked167,
    symbolPhaseRandomPacked168, symbolPhaseRandomPacked169, symbolPhaseRandomPacked170, symbolPhaseRandomPacked171,
    symbolPhaseRandomPacked172, symbolPhaseRandomPacked173, symbolPhaseRandomPacked174, symbolPhaseRandomPacked175,
    symbolPhaseRandomPacked176, symbolPhaseRandomPacked177, symbolPhaseRandomPacked178, symbolPhaseRandomPacked179,
    symbolPhaseRandomPacked180, symbolPhaseRandomPacked181, symbolPhaseRandomPacked182, symbolPhaseRandomPacked183,
    symbolPhaseRandomPacked184, symbolPhaseRandomPacked185, symbolPhaseRandomPacked186, symbolPhaseRandomPacked187,
    symbolPhaseRandomPacked188, symbolPhaseRandomPacked189, symbolPhaseRandomPacked190, symbolPhaseRandomPacked191;
#endif

ULONG CDeskcppDoc::randomPackedValue()
{
    union {
        ULONG value;
        unsigned char bytes[4];
    } result;
    POINT cursorPosition;

    result.value = 0;
    GetCursorPos(&cursorPosition);
    time_t currentTime = time(NULL);
    clock_t currentClock = clock();
    srand((unsigned int)(currentClock + currentTime));

    ULONG firstDraw = rand();
    ULONG secondDraw = rand();
    ULONG thirdDraw = rand();
    ULONG fourthDraw = rand();

    switch (rand() % 3) {
    case 0:
        secondDraw <<= 8;
        secondDraw &= 0x0000FF00UL;
        thirdDraw <<= 16;
        thirdDraw &= 0x00FF0000UL;
        fourthDraw <<= 24;
        fourthDraw &= 0xFF000000UL;
        break;
    case 1:
        thirdDraw <<= 8;
        thirdDraw &= 0x0000FF00UL;
        fourthDraw <<= 16;
        fourthDraw &= 0x00FF0000UL;
        secondDraw <<= 24;
        secondDraw &= 0xFF000000UL;
        break;
    case 2:
        fourthDraw <<= 8;
        fourthDraw &= 0x0000FF00UL;
        secondDraw <<= 16;
        secondDraw &= 0x00FF0000UL;
        thirdDraw <<= 24;
        thirdDraw &= 0xFF000000UL;
        break;
    }

    // Original first draw is unmasked and can overlap the following byte.
    return fourthDraw | thirdDraw | secondDraw | firstDraw;
}
// ---- 0x41f5a0 DESKDOC.CPP

void CDeskcppDoc::OnNewWorld()
{
    int answer;
    if (noPrompt == 0 && result == 0)
        answer = AfxMessageBox(IDS_MSG_CONFIRM_NEW_WORLD, MB_YESNO, 0);
    else
        answer = IDYES;

    if (answer == IDYES) {
        ULONG newSeed = randomPackedValue();
        AfxGetApp()->DoWaitCursor(1);
        int worldCreated = resetWorld(newSeed, 0);
        AfxGetApp()->DoWaitCursor(-1);
        if (!worldCreated) {
            CString message;
            message.LoadString(IDS_MSG_UNRECOVERABLE_ERROR);
            mode = GAME_MODE_FATAL_ERROR;
            OnCloseDocument();
            ::FatalAppExit(0, message);
        }
    }
}
// ---- 0x41f690 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseSlots128, symbolPhaseSlots129, symbolPhaseSlots130, symbolPhaseSlots131,
    symbolPhaseSlots132, symbolPhaseSlots133, symbolPhaseSlots134, symbolPhaseSlots135,
    symbolPhaseSlots136, symbolPhaseSlots137, symbolPhaseSlots138, symbolPhaseSlots139,
    symbolPhaseSlots140, symbolPhaseSlots141, symbolPhaseSlots142, symbolPhaseSlots143,
    symbolPhaseSlots144, symbolPhaseSlots145, symbolPhaseSlots146, symbolPhaseSlots147,
    symbolPhaseSlots148, symbolPhaseSlots149, symbolPhaseSlots150, symbolPhaseSlots151,
    symbolPhaseSlots152, symbolPhaseLoadResourceSlots000, symbolPhaseLoadResourceSlots001, symbolPhaseLoadResourceSlots002,
    symbolPhaseLoadResourceSlots003, symbolPhaseLoadResourceSlots004, symbolPhaseLoadResourceSlots005, symbolPhaseLoadResourceSlots006,
    symbolPhaseLoadResourceSlots007, symbolPhaseLoadResourceSlots008, symbolPhaseLoadResourceSlots009, symbolPhaseLoadResourceSlots010,
    symbolPhaseOnOpenDocument000, symbolPhaseOnOpenDocument001, symbolPhaseOnOpenDocument002, symbolPhaseOnOpenDocument003,
    symbolPhaseOnOpenDocument004, symbolPhaseOnOpenDocument005, symbolPhaseOnOpenDocument006, symbolPhaseOnOpenDocument007,
    symbolPhaseOnOpenDocument008, symbolPhaseOnNewDocument000, symbolPhaseOnNewDocument001;
#else
extern int symbolPhaseMs1loadResourceSlots107, symbolPhaseMs1loadResourceSlots108, symbolPhaseMs1loadResourceSlots109, symbolPhaseMs1loadResourceSlots110,
    symbolPhaseMs1loadResourceSlots111, symbolPhaseMs1loadResourceSlots112, symbolPhaseMs1loadResourceSlots113, symbolPhaseMs1loadResourceSlots114,
    symbolPhaseMs1loadResourceSlots115, symbolPhaseMs1loadResourceSlots116, symbolPhaseMs1loadResourceSlots117, symbolPhaseMs1loadResourceSlots118,
    symbolPhaseMs1loadResourceSlots119, symbolPhaseMs1loadResourceSlots120, symbolPhaseMs1loadResourceSlots121, symbolPhaseMs1loadResourceSlots122,
    symbolPhaseMs1loadResourceSlots123, symbolPhaseMs1loadResourceSlots124, symbolPhaseMs1loadResourceSlots125, symbolPhaseMs1loadResourceSlots126,
    symbolPhaseMs1loadResourceSlots127, symbolPhaseMs1loadResourceSlots128, symbolPhaseMs1loadResourceSlots129, symbolPhaseMs1loadResourceSlots130,
    symbolPhaseMs1loadResourceSlots131, symbolPhaseMs1loadResourceSlots132, symbolPhaseMs1loadResourceSlots133, symbolPhaseMs1loadResourceSlots134,
    symbolPhaseMs1loadResourceSlots135, symbolPhaseMs1loadResourceSlots136, symbolPhaseMs1loadResourceSlots137, symbolPhaseMs1loadResourceSlots138,
    symbolPhaseMs1OnOpenDocument000, symbolPhaseMs1OnOpenDocument001, symbolPhaseMs1OnOpenDocument002, symbolPhaseMs1OnOpenDocument003,
    symbolPhaseMs1OnOpenDocument004, symbolPhaseMs1OnOpenDocument005, symbolPhaseMs1OnOpenDocument006, symbolPhaseMs1OnOpenDocument007,
    symbolPhaseMs1OnOpenDocument008, symbolPhaseMs1OnOpenDocument009, symbolPhaseMs1OnNewDocument000, symbolPhaseMs1OnNewDocument001,
    symbolPhaseMs1OnNewDocument002, symbolPhaseMs1OnNewDocument003, symbolPhaseMs1OnNewDocument004;
#endif

// Original primary excludes separately measured compiler switch/support bytes.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage.
extern int symbolPhaseSave00, symbolPhaseSave01, symbolPhaseSave02, symbolPhaseSave03,
    symbolPhaseSave04, symbolPhaseSave05, symbolPhaseSave06, symbolPhaseSave07,
    symbolPhaseSave08, symbolPhaseSave09, symbolPhaseSave10;

void CDeskcppDoc::OnFileSave()
{
    // Symbol-phase locals (zero-credit; see AGENTS.md): 7 unused locals
    // standing in for unknown original locals, from a recorded 0..30 sweep
    // (exact at 7, 15, 23 with the Indy checksum loop).
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2, symbolPhaseLocal3,
        symbolPhaseLocal4, symbolPhaseLocal5, symbolPhaseLocal6;
    CString fileName;
    CString filter;
    int inventoryCount, index, mapColumn, endMarker;
    short count, zoneIndex, sampleCount, sampleTotal;
    LONG savedElapsed;
    filter.LoadString(IDS_SAVE_WORLD_FILTER);

    if (mode == GAME_MODE_SCRIPT || mode == GAME_MODE_SCREEN ||
        mode == GAME_MODE_ZONE_TRANSITION || mode == GAME_MODE_WORLD_START ||
        result != 0)
        return;
    if (status > 99 && band >= 3)
        return;

    POSITION pos = GetFirstViewPosition();
    CView *view = NULL;
    if (pos != NULL)
        view = GetNextView(pos);
    int savedMode = mode;
    mode = GAME_MODE_SUSPENDED;
    CFileDialog *fileDlg = new CFileDialog(FALSE, "wld", "savegame",
        OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_EXPLORER, filter, view);
    CString title;
    title.LoadString(IDS_SAVE_DIRECTORY);
    // Original assigns the directory before checking allocation failure.
    fileDlg->m_ofn.lpstrInitialDir = dataDirectory;
    if (fileDlg == NULL) {
        AfxMessageBox(IDS_MSG_FILE_CREATE_ERROR);
        return;
    }
    if (fileDlg->DoModal() == IDOK) {
        {
            CString path = fileDlg->GetPathName();
            fileName = path.GetBuffer(200);
        }
        CFile *file = new CFile;
        CFileException fileError;
        if (!file->Open(fileName, CFile::modeCreate | CFile::modeReadWrite, &fileError)) {
            switch (fileError.m_cause) {
            case CFileException::generic:
            case CFileException::fileNotFound:
            case CFileException::badPath:
            case CFileException::tooManyOpenFiles:
            case CFileException::invalidFile:
            case CFileException::removeCurrentDir:
            case CFileException::badSeek:
            case CFileException::hardIO:
            case CFileException::sharingViolation:
            case CFileException::lockViolation:
            case CFileException::endOfFile:
                AfxMessageBox(IDS_MSG_FILE_CREATE_ERROR);
                delete fileDlg;
                mode = savedMode;
                ((CDeskcppView *)view)->m_bBusy = 0;
                break;
            case CFileException::accessDenied:
            case CFileException::directoryFull:
            case CFileException::diskFull:
                AfxMessageBox(IDS_MSG_DISK_FULL_OR_WRITE_PROTECTED);
                delete fileDlg;
                mode = savedMode;
                ((CDeskcppView *)view)->m_bBusy = 0;
                break;
            default:
                AfxMessageBox(IDS_MSG_FILE_CREATE_ERROR);
                delete fileDlg;
                mode = savedMode;
                ((CDeskcppView *)view)->m_bBusy = 0;
                break;
            }
            // Failed Open retains the original heap-file leak.
            return;
        }

        file->Write("YODASAV44", sizeof("YODASAV44") - 1);
        file->Write(&seed, sizeof(seed));
        file->Write(&worldType, sizeof(worldType));
        file->Write(&state13240, sizeof(state13240));
        count = (short)questIds.GetSize();
        file->Write(&count, sizeof(count));
        for (index = 0; index < count; index++) {
            short value = questIds[index];
            file->Write(&value, sizeof(value));
        }
        count = (short)usedRecs.GetSize();
        file->Write(&count, sizeof(count));
        for (index = 0; index < count; index++) {
            short value = (short)usedRecs[index];
            file->Write(&value, sizeof(value));
        }
        for (index = 0; index < 2; index++) {
            for (mapColumn = 0; mapColumn < 2; mapColumn++) {
                MapCell *cell;
                if (state13240 != 0)
                    cell = &worldCells[index + 4][mapColumn + 4];
                else
                    cell = &cityCells[index * 2 + mapColumn];
                file->Write(&cell->visited, sizeof(cell->visited));
                file->Write(&cell->objectiveComplete, sizeof(cell->objectiveComplete));
                file->Write(&cell->field20, sizeof(cell->field20));
                file->Write(&cell->rewardComplete, sizeof(cell->rewardComplete));
                file->Write(&cell->field2C, sizeof(cell->field2C));
                file->Write(&cell->zoneId, sizeof(cell->zoneId));
                file->Write(&cell->questStep, sizeof(cell->questStep));
                file->Write(&cell->requiredTileId, sizeof(cell->requiredTileId));
                file->Write(&cell->rewardTileId, sizeof(cell->rewardTileId));
                file->Write(&cell->alternateQuestStep, sizeof(cell->alternateQuestStep));
                file->Write(&cell->alternateRequiredTileId, sizeof(cell->alternateRequiredTileId));
                file->Write(&cell->alternateRewardTileId, sizeof(cell->alternateRewardTileId));
                file->Write(&cell->interactionTileId, sizeof(cell->interactionTileId));
                file->Write(&cell->type, sizeof(cell->type));
                file->Write(&cell->questSource, sizeof(cell->questSource));
            }
        }
        if (state13240 != 0) {
            for (index = 4; index < 6; index++) {
                for (mapColumn = 4; mapColumn < 6; mapColumn++) {
                    MapCell *cell = &worldCells[index][mapColumn];
                    if (cell->zoneId >= 0) {
                        file->Write(&index, sizeof(index));
                        file->Write(&mapColumn, sizeof(mapColumn));
                        writeLinkedZones(file, cell->zoneId, cell->visited);
                    }
                }
            }
        } else {
            for (index = 0; index < 2; index++) {
                for (mapColumn = 0; mapColumn < 2; mapColumn++) {
                    MapCell *cell = &cityCells[index * 2 + mapColumn];
                    if (cell->zoneId >= 0) {
                        file->Write(&index, sizeof(index));
                        file->Write(&mapColumn, sizeof(mapColumn));
                        writeLinkedZones(file, cell->zoneId, cell->visited);
                    }
                }
            }
        }
        endMarker = -1;
        file->Write(&endMarker, sizeof(endMarker));
        file->Write(&endMarker, sizeof(endMarker));

        for (index = 0; index < WORLD_GRID_SIZE; index++) {
            for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; mapColumn++) {
                MapCell *cell;
                if (state13240 != 0)
                    cell = &backupCells[index][mapColumn];
                else
                    cell = &worldCells[index][mapColumn];
                file->Write(&cell->visited, sizeof(cell->visited));
                file->Write(&cell->objectiveComplete, sizeof(cell->objectiveComplete));
                file->Write(&cell->field20, sizeof(cell->field20));
                file->Write(&cell->rewardComplete, sizeof(cell->rewardComplete));
                file->Write(&cell->field2C, sizeof(cell->field2C));
                file->Write(&cell->zoneId, sizeof(cell->zoneId));
                file->Write(&cell->questStep, sizeof(cell->questStep));
                file->Write(&cell->requiredTileId, sizeof(cell->requiredTileId));
                file->Write(&cell->rewardTileId, sizeof(cell->rewardTileId));
                file->Write(&cell->alternateQuestStep, sizeof(cell->alternateQuestStep));
                file->Write(&cell->alternateRequiredTileId, sizeof(cell->alternateRequiredTileId));
                file->Write(&cell->alternateRewardTileId, sizeof(cell->alternateRewardTileId));
                file->Write(&cell->interactionTileId, sizeof(cell->interactionTileId));
                file->Write(&cell->type, sizeof(cell->type));
                file->Write(&cell->questSource, sizeof(cell->questSource));
            }
        }
        for (index = 0; index < WORLD_GRID_SIZE; index++) {
            for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; mapColumn++) {
                MapCell *cell;
                if (state13240 != 0)
                    cell = &backupCells[index][mapColumn];
                else
                    cell = &worldCells[index][mapColumn];
                if (cell->zoneId >= 0) {
                    file->Write(&index, sizeof(index));
                    file->Write(&mapColumn, sizeof(mapColumn));
                    writeLinkedZones(file, cell->zoneId, cell->visited);
                }
            }
        }
        endMarker = -1;
        file->Write(&endMarker, sizeof(endMarker));
        file->Write(&endMarker, sizeof(endMarker));
        inventoryCount = inventory.GetSize();
        file->Write(&inventoryCount, sizeof(inventoryCount));
        for (index = 0; index < inventoryCount; index++) {
            InventoryEntry *item;
            short id;
            item = (InventoryEntry *)inventory[index];
            id = (short)findTile(item->tile);
            file->Write(&id, sizeof(id));
        }
        zoneIndex = (short)findZone(activeZone);
        file->Write(&zoneIndex, sizeof(zoneIndex));
        file->Write(&this->mapColumn, sizeof(this->mapColumn));
        file->Write(&mapRow, sizeof(mapRow));
        if (weapon == NULL) {
            short none = -1;
            file->Write(&none, sizeof(none));
        } else {
            count = (short)animations.GetSize();
            for (index = 0; index < count; index++) {
                if (animations[index] == weapon) {
                    short runtimeWord;
                    short animationIndex = (short)index;
                    file->Write(&animationIndex, sizeof(animationIndex));
                    runtimeWord = weapon->runtimeWord;
                    file->Write(&runtimeWord, sizeof(runtimeWord));
                    break;
                }
            }
        }
        file->Write(&forceCharge, sizeof(forceCharge));
        file->Write(&blasterCharge, sizeof(blasterCharge));
        file->Write(&blasterRifleCharge, sizeof(blasterRifleCharge));
        file->Write(&actorX, sizeof(actorX));
        file->Write(&actorY, sizeof(actorY));
        file->Write(&status, sizeof(status));
        file->Write(&band, sizeof(band));
        file->Write(&difficulty, sizeof(difficulty));
        savedElapsed = (LONG)difftime(startSec, time(NULL));
        file->Write(&savedElapsed, sizeof(savedElapsed));
        file->Write(&scale, sizeof(scale));
        sampleCount = (short)words248.GetSize();
        file->Write(&sampleCount, sizeof(sampleCount));
        sampleTotal = 0;
        for (int k = 0; k < sampleCount; k++)
            sampleTotal += words248[k];
        file->Write(&sampleTotal, sizeof(sampleTotal));
        file->Write(&recordIndex, sizeof(recordIndex));
        file->Write(&finalPuzzleIndex, sizeof(finalPuzzleIndex));
        file->Close();
        delete file;
        delete fileDlg;
        mode = savedMode;
        return;
    }
    delete fileDlg;
    mode = savedMode;
    ((CDeskcppView *)view)->m_bBusy = 0;
}
// ---- 0x420100 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Existing cross-release names preserve the native compiler's serial phase;
// never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseOnNewDocument002, symbolPhaseOnNewDocument003, symbolPhaseOnNewDocument004, symbolPhaseOnNewDocument005,
    symbolPhaseOnNewDocument006, symbolPhaseOnNewDocument007, symbolPhaseOnNewDocument008, symbolPhaseOnNewDocument009,
    symbolPhaseOnNewDocument010, symbolPhaseOnNewDocument011, symbolPhaseOnNewDocument012, symbolPhaseOnNewDocument013,
    symbolPhaseOnNewDocument014, symbolPhaseHasRequiredTile000, symbolPhaseHasRequiredTile001, symbolPhaseHasRequiredTile002,
    symbolPhaseHasRequiredTile003, symbolPhaseHasRequiredTile004, symbolPhaseHasRequiredTile005, symbolPhaseHasRequiredTile006,
    symbolPhaseHasRequiredTile007, symbolPhaseHasRequiredTile008, symbolPhaseHasRequiredTile009, symbolPhaseHasRequiredTile010,
    symbolPhaseHasRequiredTile011, symbolPhaseHasRequiredTile012, symbolPhaseHasRequiredTile013, symbolPhaseHasRequiredTile014,
    symbolPhaseHasRequiredTile015, symbolPhaseHasRequiredTile016, symbolPhaseHasRequiredTile017, symbolPhaseHasRequiredTile018,
    symbolPhaseHasRequiredTile019, symbolPhaseHasRequiredTile020, symbolPhaseHasRequiredTile021, symbolPhaseHasRequiredTile022,
    symbolPhaseHasRequiredTile023, symbolPhaseHasRequiredTile024, symbolPhaseHasRequiredTile025, symbolPhaseHasRequiredTile026,
    symbolPhaseHasRequiredTile027, symbolPhaseHasRequiredTile028, symbolPhaseHasRequiredTile029, symbolPhaseHasRequiredTile030,
    symbolPhaseHasRequiredTile031, symbolPhaseHasLinkedRewardTile000, symbolPhaseHasLinkedRewardTile001, symbolPhaseHasLinkedRewardTile002,
    symbolPhaseHasLinkedRewardTile003, symbolPhaseHasLinkedRewardTile004, symbolPhaseHasLinkedRewardTile005, symbolPhaseHasLinkedRewardTile006,
    symbolPhaseGetUseId000, symbolPhaseGetUseId001, symbolPhaseGetUseId002, symbolPhaseGetUseId003,
    symbolPhaseGetUseId004, symbolPhaseGetUseId005, symbolPhaseGetUseId006, symbolPhaseGetUseId007,
    symbolPhaseGetUseId008, symbolPhaseFindReqId000, symbolPhaseFindReqId001, symbolPhaseFindReqId002,
    symbolPhaseFindReqId003, symbolPhaseFindReqId004, symbolPhaseFindReqId005, symbolPhaseFindReqId006,
    symbolPhaseFindReqId007, symbolPhaseFindReqId008, symbolPhaseFindReqId009, symbolPhaseFindReqId010,
    symbolPhaseFindReqId011, symbolPhaseFindReqId012, symbolPhaseFindReqId013, symbolPhaseFindReqId014,
    symbolPhaseFindReqId015, symbolPhaseFindReqId016, symbolPhaseFindReqId017, symbolPhaseFindReqId018,
    symbolPhaseFindReqId019, symbolPhaseFindReqId020, symbolPhaseFindReqId021, symbolPhaseFindReqId022,
    symbolPhaseFindReqId023, symbolPhaseFindReqId024, symbolPhaseSetAward008, symbolPhaseSetAward009,
    symbolPhaseSetAward010, symbolPhaseSetAward011, symbolPhaseSetAward012, symbolPhaseSetupTradeZone002,
    symbolPhaseSetupTradeZone003, symbolPhaseSetupTradeZone004, symbolPhaseSetupTradeZone005, symbolPhaseSetupTradeZone006,
    symbolPhaseSetupTradeZone007, symbolPhasePlaceZoneObject000, symbolPhasePlaceZoneObject001, symbolPhasePlaceZoneObject002,
    symbolPhasePlaceZoneObject003, symbolPhasePlaceZoneObject004, symbolPhasePlaceZoneObject005, symbolPhaseContainsObjectId000,
    symbolPhaseContainsObjectId001, symbolPhaseContainsObjectId002, symbolPhaseContainsObjectId003, symbolPhaseContainsObjectId004,
    symbolPhaseContainsObjectId005, symbolPhaseContainsObjectId006, symbolPhaseContainsObjectId007, symbolPhaseContainsObjectId008,
    symbolPhaseContainsObjectId009, symbolPhaseContainsObjectId010, symbolPhaseContainsObjectId011, symbolPhaseContainsObjectId012,
    symbolPhaseContainsObjectId013, symbolPhaseContainsObjectId014, symbolPhaseContainsObjectId015, symbolPhaseContainsObjectId016,
    symbolPhaseContainsObjectId017, symbolPhaseContainsObjectId018, symbolPhaseContainsObjectId019, symbolPhaseContainsObjectId020,
    symbolPhaseContainsObjectId021, symbolPhaseRemoveInventoryId003, symbolPhaseRemoveInventoryId004, symbolPhaseRemoveInventoryId005,
    symbolPhaseRemoveInventoryId006, symbolPhaseRemoveInventoryId007, symbolPhasePlaceEdge00, symbolPhasePlaceEdge01,
    symbolPhasePlaceEdge02, symbolPhasePlaceEdge03, symbolPhasePlaceEdge04, symbolPhasePlaceEdge05,
    symbolPhasePlaceEdge06, symbolPhasePlaceEdge07, symbolPhasePlaceEdge08, symbolPhasePlaceEdge09,
    symbolPhasePlaceEdge10, symbolPhasePlaceEdge11, symbolPhasePlaceEdge12, symbolPhasePlaceEdge13,
    symbolPhasePlaceEdge14, symbolPhasePlaceEdge15, symbolPhasePlaceEdge16, symbolPhasePlaceEdge17,
    symbolPhasePlaceEdge18, symbolPhasePlaceEdge19, symbolPhasePlaceEdge20, symbolPhasePlaceEdge21,
    symbolPhasePlaceEdge22, symbolPhasePlaceEdge23, symbolPhasePlaceEdge24, symbolPhasePlaceEdge25,
    symbolPhasePlaceEdge26, symbolPhasePlaceEdge27, symbolPhasePlaceEdge28, symbolPhasePlaceEdge29,
    symbolPhasePlaceEdge30, symbolPhasePlaceEdge31, symbolPhaseSelectRecord018, symbolPhaseSelectRecord019,
    symbolPhaseSelectRecord020, symbolPhaseSelectRecord021, symbolPhaseSelectRecord022, symbolPhaseSelectRecord023,
    symbolPhaseSelectRecord024, symbolPhaseSelectRecord025, symbolPhaseSelectRecord026, symbolPhaseSelectRecord027,
    symbolPhaseSelectRecord028, symbolPhaseSelectRecord029, symbolPhaseSelectRecord030, symbolPhaseSelectRecord031,
    symbolPhaseSelectRecord032, symbolPhaseSelectRecord033, symbolPhaseSelectRecord034, symbolPhaseSelectRecord035,
    symbolPhaseSelectRecord036, symbolPhaseSelectRecord037, symbolPhaseSelectRecord038, symbolPhaseSelectRecord039,
    symbolPhaseSelectRecord040, symbolPhaseSelectRecord041, symbolPhaseSelectRecord042, symbolPhaseSelectRecord043,
    symbolPhaseSelectRecord044, symbolPhaseSelectRecord045, symbolPhaseSelectRecord046, symbolPhaseSelectRecord047,
    symbolPhaseSelectRecord048, symbolPhaseSelectRecord049, symbolPhaseSelectRecord050, symbolPhaseSelectRecord051,
    symbolPhaseSelectRecord052, symbolPhaseSelectRecord053, symbolPhaseSelectRecord054, symbolPhaseSelectRecord055,
    symbolPhaseSelectRecord056, symbolPhaseSelectRecord057, symbolPhaseShuffleRecords000, symbolPhaseShuffleRecords001,
    symbolPhaseShuffleRecords002, symbolPhaseShuffleRecords003, symbolPhaseShuffleRecords004, symbolPhaseShuffleRecords005,
    symbolPhaseShuffleRecords006, symbolPhaseShuffleRecords007, symbolPhaseShuffleRecords008, symbolPhaseShuffleRecords009,
    symbolPhaseShuffleRecords010, symbolPhaseShuffleRecords011, symbolPhaseShuffleRecords012, symbolPhaseShuffleRecords013;
#else
extern int symbolPhaseMs1OnNewDocument005, symbolPhaseMs1OnNewDocument006, symbolPhaseMs1OnNewDocument007, symbolPhaseMs1OnNewDocument008,
    symbolPhaseMs1OnNewDocument009, symbolPhaseMs1OnNewDocument010, symbolPhaseMs1OnNewDocument011, symbolPhaseMs1OnNewDocument012,
    symbolPhaseMs1hasRequiredTile000, symbolPhaseMs1hasRequiredTile001, symbolPhaseMs1hasRequiredTile002, symbolPhaseMs1hasRequiredTile003,
    symbolPhaseMs1hasRequiredTile004, symbolPhaseMs1hasRequiredTile005, symbolPhaseMs1hasRequiredTile006, symbolPhaseMs1hasRequiredTile007,
    symbolPhaseMs1hasRequiredTile008, symbolPhaseMs1hasRequiredTile009, symbolPhaseMs1hasRequiredTile010, symbolPhaseMs1hasRequiredTile011,
    symbolPhaseMs1hasRequiredTile012, symbolPhaseMs1hasRequiredTile013, symbolPhaseMs1hasRequiredTile014, symbolPhaseMs1hasRequiredTile015,
    symbolPhaseMs1hasRequiredTile016, symbolPhaseMs1hasRequiredTile017, symbolPhaseMs1hasRequiredTile018, symbolPhaseMs1hasRequiredTile019,
    symbolPhaseMs1hasRequiredTile020, symbolPhaseMs1hasRequiredTile021, symbolPhaseMs1hasRequiredTile022, symbolPhaseMs1hasRequiredTile023,
    symbolPhaseMs1hasRequiredTile024, symbolPhaseMs1hasLinkedRewardTile000, symbolPhaseMs1hasLinkedRewardTile001, symbolPhaseMs1hasLinkedRewardTile002,
    symbolPhaseMs1hasLinkedRewardTile003, symbolPhaseMs1hasLinkedRewardTile004, symbolPhaseMs1hasLinkedRewardTile005, symbolPhaseMs1hasLinkedRewardTile006,
    symbolPhaseMs1hasLinkedRewardTile007, symbolPhaseMs1hasLinkedRewardTile008, symbolPhaseMs1hasLinkedRewardTile009, symbolPhaseMs1hasLinkedRewardTile010,
    symbolPhaseMs1hasLinkedRewardTile011, symbolPhaseMs1hasLinkedRewardTile012, symbolPhaseMs1hasLinkedRewardTile013, symbolPhaseMs1hasLinkedRewardTile014,
    symbolPhaseMs1hasLinkedRewardTile015, symbolPhaseMs1hasLinkedRewardTile016, symbolPhaseMs1hasLinkedRewardTile017, symbolPhaseMs1hasLinkedRewardTile018,
    symbolPhaseMs1hasLinkedRewardTile019, symbolPhaseMs1getUseId000, symbolPhaseMs1getUseId001, symbolPhaseMs1getUseId002,
    symbolPhaseMs1getUseId003, symbolPhaseMs1containsTargetTile000, symbolPhaseMs1containsTargetTile001, symbolPhaseMs1findReqId000,
    symbolPhaseMs1findReqId001, symbolPhaseMs1findReqId002, symbolPhaseMs1findReqId003, symbolPhaseMs1findReqId004,
    symbolPhaseMs1findReqId005, symbolPhaseMs1findReqId006, symbolPhaseMs1findReqId007, symbolPhaseMs1findReqId008,
    symbolPhaseMs1findReqId009, symbolPhaseMs1findReqId010, symbolPhaseMs1findReqId011, symbolPhaseMs1findReqId012,
    symbolPhaseMs1findReqId013, symbolPhaseSetAward013, symbolPhaseGoalZoneContext00, symbolPhaseGoalZoneContext01,
    symbolPhaseGoalZoneContext02, symbolPhaseGoalZoneContext03, symbolPhaseGoalZoneContext04, symbolPhaseGoalZoneContext05,
    symbolPhaseGoalZoneContext06, symbolPhaseGoalZoneContext07, symbolPhaseGoalZoneContext08, symbolPhaseGoalZoneContext09,
    symbolPhaseGoalZoneContext10, symbolPhaseGoalZoneContext11, symbolPhaseGoalZoneContext12, symbolPhaseGoalZoneContext13,
    symbolPhaseGoalZoneContext14, symbolPhaseGoalZoneContext15, symbolPhaseGoalZoneContext16, symbolPhaseGoalZoneContext17,
    symbolPhaseGoalZoneContext18, symbolPhaseGoalZoneContext19, symbolPhaseGoalZoneContext20, symbolPhaseGoalZoneContext21,
    symbolPhaseGoalZoneContext22, symbolPhaseGoalZoneContext23, symbolPhaseGoalZoneContext24, symbolPhaseMs1configureUseZone000,
    symbolPhaseMs1configureUseZone001, symbolPhaseMs1configureUseZone002, symbolPhaseMs1configureUseZone003, symbolPhaseMs1configureUseZone004,
    symbolPhaseMs1configureUseZone005, symbolPhaseMs1configureUseZone006, symbolPhaseMs1configureUseZone007, symbolPhaseMs1configureUseZone008,
    symbolPhaseMs1configureUseZone009, symbolPhaseMs1configureUseZone010, symbolPhaseMs1assignRequiredTile000, symbolPhaseMs1assignRequiredTile001,
    symbolPhaseMs1assignRequiredTile002, symbolPhaseMs1assignRequiredTile003, symbolPhaseMs1assignRequiredTile004, symbolPhaseMs1assignRequiredTile005,
    symbolPhaseMs1assignRequiredTile006, symbolPhaseMs1assignRequiredTile007, symbolPhaseMs1assignRequiredTile008, symbolPhaseMs1assignRequiredTile009,
    symbolPhaseMs1assignRequiredTile010, symbolPhaseMs1assignRequiredTile011, symbolPhaseMs1assignRequiredTile012, symbolPhaseMs1assignRequiredTile013,
    symbolPhaseMs1assignRequiredTile014, symbolPhaseMs1assignRequiredTile015, symbolPhaseMs1assignRequiredTile016, symbolPhaseMs1assignRequiredTile017,
    symbolPhaseMs1placeZoneChain000, symbolPhaseMs1placeZoneChain001, symbolPhaseMs1placeZoneChain002, symbolPhaseMs1placeZoneChain003,
    symbolPhaseMs1placeZoneChain004, symbolPhaseMs1placeZoneChain005, symbolPhaseMs1placeZoneChain006, symbolPhaseMs1placeZoneChain007,
    symbolPhaseMs1placeZoneObject000, symbolPhaseMs1placeZoneObject001, symbolPhaseMs1placeZoneObject002, symbolPhaseMs1placeZoneObject003,
    symbolPhaseMs1placeZoneObject004, symbolPhaseMs1placeZoneObject005, symbolPhaseMs1placeZoneObject006, symbolPhaseMs1placeZoneObject007,
    symbolPhaseZoneExcluded000, symbolPhaseZoneExcluded001, symbolPhaseMs1placeEdgeRuns000, symbolPhaseMs1placeEdgeRuns001,
    symbolPhaseMs1placeEdgeRuns002, symbolPhaseMs1placeEdgeRuns003, symbolPhaseMs1placeEdgeRuns004, symbolPhaseMs1placeEdgeRuns005,
    symbolPhaseMs1placeEdgeRuns006, symbolPhaseMs1placeEdgeRuns007, symbolPhaseMs1placeEdgeRuns008, symbolPhaseMs1placeEdgeRuns009,
    symbolPhaseMs1placeEdgeRuns010, symbolPhaseMs1placeEdgeRuns011, symbolPhaseMs1placeEdgeRuns012, symbolPhaseMs1placeEdgeRuns013,
    symbolPhaseMs1placeEdgeRuns014, symbolPhaseMs1placeEdgeRuns015, symbolPhaseMs1placeEdgeRuns016, symbolPhaseMs1placeEdgeRuns017,
    symbolPhaseGetReqId000, symbolPhaseGetReqId001, symbolPhaseGetReqId002, symbolPhaseGetReqId003,
    symbolPhaseGetReqId004, symbolPhaseGetReqId005, symbolPhaseGetReqId006, symbolPhaseGetReqId007,
    symbolPhaseGetReqId008, symbolPhaseGetReqId009, symbolPhaseMs1shuffleRecords000, symbolPhaseMs1shuffleRecords001,
    symbolPhaseMs1shuffleRecords002, symbolPhaseMs1shuffleRecords003, symbolPhaseMs1shuffleRecords004, symbolPhaseMs1shuffleRecords005,
    symbolPhaseMs1shuffleRecords006, symbolPhaseMs1shuffleRecords007, symbolPhaseMs1shuffleRecords008, symbolPhaseMs1shuffleRecords009,
    symbolPhaseMs1shuffleRecords010, symbolPhaseMs1shuffleRecords011, symbolPhaseMs1shuffleRecords012, symbolPhaseMs1shuffleRecords013,
    symbolPhaseMs1shuffleRecords014, symbolPhaseMs1shuffleRecords015, symbolPhaseMs1shuffleRecords016, symbolPhaseMs1shuffleRecords017,
    symbolPhaseMs1shuffleRecords018, symbolPhaseMs1shuffleRecords019, symbolPhaseMs1shuffleRecords020, symbolPhaseMs1shuffleRecords021,
    symbolPhaseMs1shuffleRecords022, symbolPhaseMs1shuffleRecords023, symbolPhaseMs1shuffleRecords024, symbolPhaseMs1shuffleRecords025,
    symbolPhaseMs1shuffleRecords026, symbolPhaseMs1shuffleRecords027, symbolPhaseMs1shuffleRecords028, symbolPhaseMs1shuffleRecords029,
    symbolPhaseMs1shuffleRecords030, symbolPhaseMs1shuffleRecords031, symbolPhaseMs1shuffleRecords032, symbolPhaseMs1shuffleRecords033,
    symbolPhaseMs1shuffleRecords034, symbolPhaseMs1shuffleRecords035, symbolPhaseMs1shuffleRecords036, symbolPhaseMs1shuffleRecords037,
    symbolPhaseMs1shuffleRecords038, symbolPhaseMs1shuffleRecords039, symbolPhaseMs1shuffleRecords040, symbolPhaseMs1shuffleRecords041;
#endif

void CDeskcppDoc::loadSavedWorld()
{
    OnLoadGame();
}
// ---- 0x420110 DESKDOC.CPP

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// 31 from a recorded 0..63 before-function sweep (period 32); 24 after
// OnFileSave's 7 symbol-phase locals and Indy checksum for loop (recorded
// sweep: keeps the TU total and every other function unchanged).
// Never referenced, emits no code or storage.
#if _SPANISH
extern int symbolPhaseLoadGame00, symbolPhaseLoadGame01, symbolPhaseLoadGame02, symbolPhaseLoadGame03,
    symbolPhaseLoadGame04, symbolPhaseLoadGame05, symbolPhaseLoadGame06, symbolPhaseLoadGame07,
    symbolPhaseLoadGame08, symbolPhaseLoadGame09, symbolPhaseLoadGame10, symbolPhaseLoadGame11,
    symbolPhaseLoadGame12, symbolPhaseLoadGame13, symbolPhaseLoadGame14, symbolPhaseLoadGame15,
    symbolPhaseLoadGame16, symbolPhaseLoadGame17, symbolPhaseLoadGame18, symbolPhaseLoadGame19,
    symbolPhaseLoadGame20, symbolPhaseLoadGame21, symbolPhaseLoadGame22, symbolPhaseLoadGame23;
#else
// English Ms1: 14 (recorded multi-target sweep; olg-model-1 moved two into
// OnLoadGame's opening stand-ins; Spanish unchanged).
extern int symbolPhaseMs1OnLoadGame000, symbolPhaseMs1OnLoadGame001, symbolPhaseMs1OnLoadGame002, symbolPhaseMs1OnLoadGame003,
    symbolPhaseMs1OnLoadGame004, symbolPhaseMs1OnLoadGame005, symbolPhaseMs1OnLoadGame006, symbolPhaseMs1OnLoadGame007,
    symbolPhaseMs1OnLoadGame008, symbolPhaseMs1OnLoadGame009, symbolPhaseMs1OnLoadGame010, symbolPhaseMs1OnLoadGame011,
    symbolPhaseMs1OnLoadGame012, symbolPhaseMs1OnLoadGame013;
#endif

// Original primary excludes separately inventoried SDK/compiler support.
void CDeskcppDoc::OnLoadGame()
{
#if !_SPANISH
    // Existing unused declarations transferred here; zero credit.
    // Before/local total stays24; all later phases unchanged.
    // English Ms1: 6 unused locals (recorded multi-target sweep; olg-model-1
    // takes two from the before block and three from initializeWorld's).
int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04, symbolPhaseLocal05;
#endif
#if _SPANISH
    Tile *tile;
    CFileDialog *fileDlg;
    int savedMode;
    int done;
    UINT answer;
    CDeskcppView *view;
    CFile *file;
    short count;
    int mapColumn;
    short tileId;
    InventoryEntry *item;
    short zoneTarget;
    short animationIndex;
    // Declaration-order hypothesis (round olg-5): index after the shorts
    // (class-1 numbering of the worldType case-2 loop; same code).
    int index;
    short runtimeWord;
    LONG savedElapsed;
    int sampleShare;
    int sample;
    POSITION pos;
    CString fileName;
    int inventoryCount;
#else
    // English source-form hypothesis: opening declaration order selected by the
    // traced VC4.1 allocator model (olg-model-1); same declarators, the
    // CString object keeps its place among the block's class objects.
    LONG savedElapsed;
    short count;
    CFile *file;
    int inventoryCount;
    int done;
    UINT answer;
    int mapColumn;
    CDeskcppView *view;
    short runtimeWord;
    int index;
    short zoneTarget;
    short animationIndex;
    short tileId;
    CFileDialog *fileDlg;
    InventoryEntry *item;
    int sample;
    Tile *tile;
    int sampleShare;
    CString fileName;
    POSITION pos;
    int savedMode;
#endif
    fileDlg = NULL;

    if (result != 0 || g_bOpenWld)
        answer = IDYES;
    else
        answer = AfxMessageBox(IDS_MSG_CONFIRM_LOAD_WORLD, MB_YESNO, 0);
    if (answer != IDYES)
        return;
    CString filter;
    filter.LoadString(IDS_LOAD_WORLD_FILTER);
    if (!g_bOpenWld) {
        fileDlg = new CFileDialog(TRUE, "wld", "*.wld",
            OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_FILEMUSTEXIST,
            filter, NULL);
        // The original assigns the directory before testing allocation.
        fileDlg->m_ofn.lpstrInitialDir = dataDirectory;
        if (fileDlg == NULL)
            return;
        fileDlg->m_ofn.Flags &= ~OFN_SHOWHELP;
        // Source-form hypothesis (round olg-3): the dialog result reuses the
        // dead `answer` local before the IDOK test (temp numbering, see
        // docs/c2-allocator.md).
        answer = fileDlg->DoModal();
        if (answer == IDOK) {
            CString path = fileDlg->GetPathName();
            fileName = path.GetBuffer(200);
        } else {
            delete fileDlg;
            return;
        }
    } else {
        fileName = g_strOpenWld;
    }

    pos = GetFirstViewPosition();
    view = NULL;
    if (pos != NULL)
        view = (CDeskcppView *)GetNextView(pos);
    savedMode = mode;
    if (savedMode == GAME_MODE_SCRIPT) {
        delete fileDlg;
        return;
    }
    mode = GAME_MODE_SUSPENDED;
    view->m_bBusy = 1;
    file = new CFile;
    CFileException fileError;
    // Source-form hypothesis (round olg-4): the Open result also reuses the
    // dead `answer` local before its test (temp numbering).
    answer = file->Open(fileName, CFile::modeRead, &fileError);
    if (!answer) {
        switch (fileError.m_cause) {
        case CFileException::generic:
        case CFileException::fileNotFound:
        case CFileException::badPath:
        case CFileException::tooManyOpenFiles:
        case CFileException::removeCurrentDir:
        case CFileException::badSeek:
        case CFileException::hardIO:
        case CFileException::sharingViolation:
        case CFileException::lockViolation:
        case CFileException::endOfFile:
            AfxMessageBox(IDS_MSG_FILE_OPEN_ERROR);
            if (fileDlg != NULL)
                delete fileDlg;
            mode = savedMode;
            view->m_bBusy = 0;
            g_bOpenWld = FALSE;
            break;
        case CFileException::accessDenied:
        case CFileException::invalidFile:
        case CFileException::directoryFull:
        case CFileException::diskFull:
            AfxMessageBox(IDS_MSG_FILE_OPEN_ERROR);
            if (fileDlg != NULL)
                delete fileDlg;
            mode = savedMode;
            view->m_bBusy = 0;
            g_bOpenWld = FALSE;
            break;
        default:
            AfxMessageBox(IDS_MSG_FILE_OPEN_ERROR);
            if (fileDlg != NULL)
                delete fileDlg;
            mode = savedMode;
            view->m_bBusy = 0;
            g_bOpenWld = FALSE;
            break;
        }
        // Source-form hypothesis (round olg-4): the error paths test
        // fileDlg before deleting it (temp numbering; same code).
        // Failed Open retains the original heap-file leak.
        return;
    }
    char header[SAVE_HEADER_BUFFER_SIZE];
    file->Read(header, sizeof(header) - 1);
    header[sizeof(header) - 1] = 0;
    if (strcmp(header, "YODASAV44") != 0) {
        if (fileDlg != NULL)
            delete fileDlg;
        AfxMessageBox(IDS_MSG_INVALID_SAVED_WORLD);
        mode = savedMode;
        view->m_bBusy = 0;
        g_bOpenWld = FALSE;
        // This original error path also leaks the open file and handle.
        return;
    }
    file->Read(&seed, sizeof(seed));
    file->Read(&worldType, sizeof(worldType));
    file->Read(&state13240, sizeof(state13240));
    keepTerrain = 1;
    resetWorld(0L, 1);
    result = 0;
    endState = 0;

    file->Read(&count, sizeof(count));
    questIds.RemoveAll();
    questIds.SetSize(count);
    for (index = 0; index < count; ++index) {
        short value;
        file->Read(&value, sizeof(value));
        questIds[index] = value;
        if (count - index - 1 == 0) {
            recordIndex = value;
            goalTile = ((Puzzle *)puzzles[value])->id;
        }
    }
    file->Read(&count, sizeof(count));
    usedRecs.RemoveAll();
    usedRecs.SetSize(count);
    for (index = 0; index < count; ++index) {
        short value;
        file->Read(&value, sizeof(value));
        usedRecs[index] = value;
        if (count - index - 1 == 0) {
            recordIndex = value;
            alternateGoalTile = ((Puzzle *)puzzles[value])->secondId;
        }
    }
    for (index = 0; index < 2; ++index) {
        for (mapColumn = 0; mapColumn < 2; ++mapColumn) {
            MapCell *cell;
            if (state13240 != 0)
                cell = &worldCells[index + 4][mapColumn + 4];
            else
                cell = &cityCells[index * 2 + mapColumn];
            file->Read(&cell->visited, sizeof(cell->visited));
            file->Read(&cell->objectiveComplete, sizeof(cell->objectiveComplete));
            file->Read(&cell->field20, sizeof(cell->field20));
            file->Read(&cell->rewardComplete, sizeof(cell->rewardComplete));
            file->Read(&cell->field2C, sizeof(cell->field2C));
            file->Read(&cell->zoneId, sizeof(cell->zoneId));
            file->Read(&cell->questStep, sizeof(cell->questStep));
            file->Read(&cell->requiredTileId, sizeof(cell->requiredTileId));
            file->Read(&cell->rewardTileId, sizeof(cell->rewardTileId));
            file->Read(&cell->alternateQuestStep, sizeof(cell->alternateQuestStep));
            file->Read(&cell->alternateRequiredTileId, sizeof(cell->alternateRequiredTileId));
            file->Read(&cell->alternateRewardTileId, sizeof(cell->alternateRewardTileId));
            file->Read(&cell->interactionTileId, sizeof(cell->interactionTileId));
            file->Read(&cell->type, sizeof(cell->type));
            file->Read(&cell->questSource, sizeof(cell->questSource));
        }
    }
    done = 0;
    do {
        int savedRow;
        int savedColumn;
        file->Read(&savedRow, sizeof(savedRow));
        file->Read(&savedColumn, sizeof(savedColumn));
        if (savedColumn == -1 && savedRow == -1)
            ++done;
        else {
            short zoneIndex;
            int includeTiles;
            file->Read(&zoneIndex, sizeof(zoneIndex));
            file->Read(&includeTiles, sizeof(includeTiles));
            readLinkedZones(file, zoneIndex, includeTiles);
        }
    } while (!done);
    for (index = 0; index < WORLD_GRID_SIZE; ++index) {
        for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; ++mapColumn) {
            MapCell *cell;
            if (state13240 != 0)
                cell = &backupCells[index][mapColumn];
            else
                cell = &worldCells[index][mapColumn];
            file->Read(&cell->visited, sizeof(cell->visited));
            file->Read(&cell->objectiveComplete, sizeof(cell->objectiveComplete));
            file->Read(&cell->field20, sizeof(cell->field20));
            file->Read(&cell->rewardComplete, sizeof(cell->rewardComplete));
            file->Read(&cell->field2C, sizeof(cell->field2C));
            file->Read(&cell->zoneId, sizeof(cell->zoneId));
            file->Read(&cell->questStep, sizeof(cell->questStep));
            file->Read(&cell->requiredTileId, sizeof(cell->requiredTileId));
            file->Read(&cell->rewardTileId, sizeof(cell->rewardTileId));
            file->Read(&cell->alternateQuestStep, sizeof(cell->alternateQuestStep));
            file->Read(&cell->alternateRequiredTileId, sizeof(cell->alternateRequiredTileId));
            file->Read(&cell->alternateRewardTileId, sizeof(cell->alternateRewardTileId));
            file->Read(&cell->interactionTileId, sizeof(cell->interactionTileId));
            file->Read(&cell->type, sizeof(cell->type));
            file->Read(&cell->questSource, sizeof(cell->questSource));
            if (cell->zoneId >= 0)
                worldZones[index][mapColumn] = reinterpret_cast<Zone *>(zones[cell->zoneId]);
        }
    }
    done = 0;
    do {
        int savedRow;
        int savedColumn;
        file->Read(&savedRow, sizeof(savedRow));
        file->Read(&savedColumn, sizeof(savedColumn));
        if (savedColumn == -1 && savedRow == -1)
            ++done;
        else {
            short zoneIndex;
            int includeTiles;
            file->Read(&zoneIndex, sizeof(zoneIndex));
            file->Read(&includeTiles, sizeof(includeTiles));
            readLinkedZones(file, zoneIndex, includeTiles);
        }
    } while (!done);

    inventoryCount = inventory.GetSize();
    for (index = 0; index < inventoryCount; ++index)
        delete inventory[index];
    inventory.RemoveAll();
    file->Read(&inventoryCount, sizeof(inventoryCount));
    for (index = 0; index < inventoryCount; ++index) {
        file->Read(&tileId, sizeof(tileId));
        tile = (Tile *)resources[tileId];
        TRY
        {
            item = new InventoryEntry;
        }
        CATCH_ALL(ex)
        {
            THROW_LAST();
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
        item->tile = tile;
        item->name = tile->name;
        inventory.Add((CObject *)item);
    }
    file->Read(&zoneTarget, sizeof(zoneTarget));
    view->nZone = zoneTarget;
    view->nStep = 0;
    file->Read(&this->mapColumn, sizeof(this->mapColumn));
    file->Read(&mapRow, sizeof(mapRow));
    file->Read(&animationIndex, sizeof(animationIndex));
    if (animationIndex < 0)
        weapon = NULL;
    else {
        weapon = (ActorAnimation *)animations[animationIndex];
        file->Read(&runtimeWord, sizeof(runtimeWord));
        weapon->runtimeWord = runtimeWord;
    }
    file->Read(&forceCharge, sizeof(forceCharge));
    file->Read(&blasterCharge, sizeof(blasterCharge));
    file->Read(&blasterRifleCharge, sizeof(blasterRifleCharge));
    file->Read(&actorX, sizeof(actorX));
    file->Read(&actorY, sizeof(actorY));
    file->Read(&status, sizeof(status));
    file->Read(&band, sizeof(band));
    file->Read(&difficulty, sizeof(difficulty));
    file->Read(&savedElapsed, sizeof(savedElapsed));
    startSec = time(NULL) - savedElapsed;
    file->Read(&scale, sizeof(scale));
    words248.RemoveAll();
    short sampleCount;
    short sampleTotal;
    file->Read(&sampleCount, sizeof(sampleCount));
    file->Read(&sampleTotal, sizeof(sampleTotal));
    if (sampleCount > 0 && sampleTotal > 0) {
        sampleShare = sampleTotal / sampleCount;
        words248.SetSize(sampleCount);
        for (sample = 0; sample < sampleCount; ++sample)
            words248[sample] = sampleShare;
    }
    file->Read(&recordIndex, sizeof(recordIndex));
    file->Read(&finalPuzzleIndex, sizeof(finalPuzzleIndex));
    file->Close();
    delete file;
    delete fileDlg;

    for (index = 0; index < WORLD_GRID_SIZE; ++index) {
        for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; ++mapColumn) {
            if (worldCells[index][mapColumn].zoneId >= 0 &&
                worldCells[index][mapColumn].visited == 0)
                refreshObjectTiles(worldCells[index][mapColumn].zoneId);
        }
    }
    switch (worldType) {
    case WORLD_TYPE_DESERT: {
        int found;
        int historyCount;
        historyCount = goalLog.GetSize();
        count = (short)historyCount;
        found = 0;
        for (index = 0; index < count; ++index) {
            if (goalLog[index] == recordIndex) {
                found = 1;
                break;
            }
        }
        if (!found) {
            WORD goal = recordIndex;
            goalLog.SetAtGrow(historyCount, goal);
        }
        break;
    }
    case WORLD_TYPE_SNOW: {
        int found;
        int historyCount;
        historyCount = words298.GetSize();
        count = (short)historyCount;
        found = 0;
        for (index = 0; index < count; ++index) {
            if (words298[index] == recordIndex) {
                found = 1;
                break;
            }
        }
        if (!found) {
            WORD goal = recordIndex;
            words298.SetAtGrow(historyCount, goal);
        }
        break;
    }
    case WORLD_TYPE_FOREST: {
        int found;
        int historyCount;
        historyCount = words2AC.GetSize();
        count = (short)historyCount;
        found = 0;
        for (index = 0; index < count; ++index) {
            if (words2AC[index] == recordIndex) {
                found = 1;
                break;
            }
        }
        if (!found) {
            WORD goal = recordIndex;
            words2AC.SetAtGrow(historyCount, goal);
        }
        break;
    }
    }
    view->m_bBusy = 0;
    endState = 0;
    transition = 0;
    busy = 1;
    actorGuard = 1;
    mode = GAME_MODE_WORLD_START;
    keepTerrain = 0;
    g_bOpenWld = FALSE;
}
// ---- 0x420f60 WORLDGEN.CPP

// Probe native extent 692 versus original primary670; complete code/data/placement debt remains visible, no padding.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English Ms1: 4 (recorded multi-target sweep; olg-model-1 moved three into
// OnLoadGame's opening stand-ins). Never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs1initializeWorld000, symbolPhaseMs1initializeWorld001, symbolPhaseMs1initializeWorld002, symbolPhaseMs1initializeWorld003;
#endif

int CDeskcppDoc::initializeWorld()
{
    POSITION pos = GetFirstViewPosition();
    CDeskcppView *view = NULL;
    if (pos != NULL)
        view = (CDeskcppView *)GetNextView(pos);
    view->m_bBusy = 1;
    snapshotWorld();
    resetWorldCells();

    short startingChoice = (short)(rand() % 4);
    if (finalPuzzleIndex == PUZZLE_INDEX_RECOVER_BATTLE_CODE)
        startingChoice = 3;
    if (finalPuzzleIndex == PUZZLE_INDEX_RESCUE_YODA)
        startingChoice = 4;
    switch (startingChoice) {
    case 0:
        configureStartingZone(ZONE_ID_CITY_NORTHWEST, TILE_ID_YODA);
        worldCells[4][4].type = ZONE_TYPE_USE;
        worldCells[4][4].interactionTileId = (short)useTileId;
        worldCells[4][4].zoneId = ZONE_ID_CITY_NORTHWEST;
        worldCells[4][4].objectiveComplete = 0;
        worldCells[4][4].visited = 0;
        worldCells[4][4].rewardTileId = ((Puzzle *)puzzles[usedRecs[0]])->id;
        refreshObjectTiles(ZONE_ID_CITY_NORTHWEST);
        break;
    case 1:
        configureStartingZone(ZONE_ID_YODA_HUT, TILE_ID_YODA);
        goto configureCentralCell;
    case 2:
        configureStartingZone(ZONE_ID_CITY_SOUTHEAST, TILE_ID_YODA);
        worldCells[5][5].type = ZONE_TYPE_USE;
        worldCells[5][5].interactionTileId = (short)useTileId;
        worldCells[5][5].zoneId = ZONE_ID_CITY_SOUTHEAST;
        worldCells[5][5].objectiveComplete = 0;
        worldCells[5][5].visited = 0;
        worldCells[5][5].rewardTileId = ((Puzzle *)puzzles[usedRecs[0]])->id;
        refreshObjectTiles(ZONE_ID_CITY_SOUTHEAST);
        break;
    case 3:
        configureStartingZone(ZONE_ID_CITY_SOUTHWEST, TILE_ID_YODA);
        worldCells[5][4].type = ZONE_TYPE_USE;
        worldCells[5][4].interactionTileId = (short)useTileId;
        worldCells[5][4].zoneId = ZONE_ID_CITY_SOUTHWEST;
        worldCells[5][4].objectiveComplete = 0;
        worldCells[5][4].visited = 0;
        worldCells[5][4].rewardTileId = ((Puzzle *)puzzles[usedRecs[0]])->id;
        refreshObjectTiles(ZONE_ID_CITY_SOUTHWEST);
        break;
    case 4:
        configureStartingZone(ZONE_ID_YODA_HUT, TILE_ID_YODA_MESSAGE);
configureCentralCell:
        worldCells[4][5].type = ZONE_TYPE_USE;
        worldCells[4][5].interactionTileId = (short)useTileId;
        worldCells[4][5].zoneId = ZONE_ID_YODA_HUT;
        worldCells[4][5].objectiveComplete = 0;
        worldCells[4][5].visited = 0;
        worldCells[4][5].rewardTileId = ((Puzzle *)puzzles[usedRecs[0]])->id;
        refreshObjectTiles(ZONE_ID_YODA_HUT);
        break;
    }
    worldCells[4][4].zoneId = ZONE_ID_CITY_NORTHWEST;
    worldCells[4][5].zoneId = ZONE_ID_CITY_NORTHEAST;
    worldCells[5][4].zoneId = ZONE_ID_CITY_SOUTHWEST;
    worldCells[5][5].zoneId = ZONE_ID_CITY_SOUTHEAST;
    worldCells[5][4].visited = 0;
    activeZone = NULL;
    view->nZone = 0;
    resetTmp = 0;
    zoneIdx = 0;
    mapColumn = 4;
    mapRow = 5;
    actorX = 320;
    actorY = 320;
    mode = GAME_MODE_WORLD_START;
    state13240 = 1;
    snapshotCityCells();
    view->m_bBusy = 0;
    return 1;
}
// ---- 0x421220 WORLDGEN.CPP

// Probe native extent 670 versus original primary670; complete code/data/placement debt remains visible, no padding.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// never referenced, emits no code or storage. Round csz-1: 133 from a
// compensated whole-TU sweep 0..255 (exact only at 100, 132..134, 166);
// 130 after OnLoadGame's four guarded deletes (round olg-4: with the
// WorldInit block removed, recorded 0..6 sweep keeps every other function).
#if _SPANISH
extern int symbolPhaseStart000, symbolPhaseStart001, symbolPhaseStart002, symbolPhaseStart003,
    symbolPhaseStart004, symbolPhaseStart005, symbolPhaseStart006, symbolPhaseStart007,
    symbolPhaseStart008, symbolPhaseStart009, symbolPhaseStart010, symbolPhaseStart011,
    symbolPhaseStart012, symbolPhaseStart013, symbolPhaseStart014, symbolPhaseStart015,
    symbolPhaseStart016, symbolPhaseStart017, symbolPhaseStart018, symbolPhaseStart019,
    symbolPhaseStart020, symbolPhaseStart021, symbolPhaseStart022, symbolPhaseStart023,
    symbolPhaseStart024, symbolPhaseStart025, symbolPhaseStart026, symbolPhaseStart027,
    symbolPhaseStart028, symbolPhaseStart029, symbolPhaseStart030, symbolPhaseStart031,
    symbolPhaseStart032, symbolPhaseStart033, symbolPhaseStart034, symbolPhaseStart035,
    symbolPhaseStart036, symbolPhaseStart037, symbolPhaseStart038, symbolPhaseStart039,
    symbolPhaseStart040, symbolPhaseStart041, symbolPhaseStart042, symbolPhaseStart043,
    symbolPhaseStart044, symbolPhaseStart045, symbolPhaseStart046, symbolPhaseStart047,
    symbolPhaseStart048, symbolPhaseStart049, symbolPhaseStart050, symbolPhaseStart051,
    symbolPhaseStart052, symbolPhaseStart053, symbolPhaseStart054, symbolPhaseStart055,
    symbolPhaseStart056, symbolPhaseStart057, symbolPhaseStart058, symbolPhaseStart059,
    symbolPhaseStart060, symbolPhaseStart061, symbolPhaseStart062, symbolPhaseStart063,
    symbolPhaseStart064, symbolPhaseStart065, symbolPhaseStart066, symbolPhaseStart067,
    symbolPhaseStart068, symbolPhaseStart069, symbolPhaseStart070, symbolPhaseStart071,
    symbolPhaseStart072, symbolPhaseStart073, symbolPhaseStart074, symbolPhaseStart075,
    symbolPhaseStart076, symbolPhaseStart077, symbolPhaseStart078, symbolPhaseStart079,
    symbolPhaseStart080, symbolPhaseStart081, symbolPhaseStart082, symbolPhaseStart083,
    symbolPhaseStart084, symbolPhaseStart085, symbolPhaseStart086, symbolPhaseStart087,
    symbolPhaseStart088, symbolPhaseStart089, symbolPhaseStart090, symbolPhaseStart091,
    symbolPhaseStart092, symbolPhaseStart093, symbolPhaseStart094, symbolPhaseStart095,
    symbolPhaseStart096, symbolPhaseStart097, symbolPhaseStart098, symbolPhaseStart099,
    symbolPhaseStart100, symbolPhaseStart101, symbolPhaseStart102, symbolPhaseStart103,
    symbolPhaseStart104, symbolPhaseStart105, symbolPhaseStart106, symbolPhaseStart107,
    symbolPhaseStart108, symbolPhaseStart109, symbolPhaseStart110, symbolPhaseStart111,
    symbolPhaseStart112, symbolPhaseStart113, symbolPhaseStart114, symbolPhaseStart115,
    symbolPhaseStart116, symbolPhaseStart117, symbolPhaseStart118, symbolPhaseStart119,
    symbolPhaseStart120, symbolPhaseStart121, symbolPhaseStart122, symbolPhaseStart123,
    symbolPhaseStart124, symbolPhaseStart125, symbolPhaseStart126, symbolPhaseStart127,
    symbolPhaseStart128, symbolPhaseStart129;
#else
// English Ms1: 142 (recorded multi-target sweep; Spanish unchanged).
// English Ms3: 13 (recorded multi-target sweep; Spanish unchanged).
extern int symbolPhaseMs3configureStartingZone000, symbolPhaseMs3configureStartingZone001, symbolPhaseMs3configureStartingZone002, symbolPhaseMs3configureStartingZone003,
    symbolPhaseMs3configureStartingZone004, symbolPhaseMs3configureStartingZone005, symbolPhaseMs3configureStartingZone006, symbolPhaseMs3configureStartingZone007,
    symbolPhaseMs3configureStartingZone008, symbolPhaseMs3configureStartingZone009, symbolPhaseMs3configureStartingZone010, symbolPhaseMs3configureStartingZone011,
    symbolPhaseMs3configureStartingZone012;
#endif

int CDeskcppDoc::configureStartingZone(short zoneIndex, short itemId)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
#if _SPANISH
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2, symbolPhaseLocal3,
        symbolPhaseLocal4, symbolPhaseLocal5, symbolPhaseLocal6, symbolPhaseLocal7,
        symbolPhaseLocal8, symbolPhaseLocal9, symbolPhaseLocal10, symbolPhaseLocal11,
        symbolPhaseLocal12, symbolPhaseLocal13, symbolPhaseLocal14, symbolPhaseLocal15,
        symbolPhaseLocal16, symbolPhaseLocal17, symbolPhaseLocal18, symbolPhaseLocal19,
        symbolPhaseLocal20, symbolPhaseLocal21, symbolPhaseLocal22, symbolPhaseLocal23,
        symbolPhaseLocal24;
#else
    // English Ms1: 5 unused locals (recorded multi-target sweep; csz-model-1
    // moved four to restoreCityCells' before block, TU total unchanged).
int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04;
#endif
#if _SPANISH
    int j;
    int found = -1;
    Zone *zone;
    int itemCount;
    int objectIndex;
    short selectedId;
    ZoneHotspot *object;
    int objectCount;
    int i;
#else
    // English source-form hypothesis: opening declaration order selected by the
    // traced VC4.1 allocator model (csz-model-1); same declarators/initializer.
    Zone *zone;
    ZoneHotspot *object;
    int found = -1;
    short selectedId;
    int j;
    int objectIndex;
    int itemCount;
    int objectCount;
    int i;
#endif
    CWordArray candidates;
    zone = zoneAtIndex(zoneIndex);
    if (zone == NULL)
        return -1;

    itemCount = zone->auxiliaryIds.GetSize();

    if (zoneIndex == ZONE_ID_YODA_HUT) {
        if (itemId == TILE_ID_YODA) {
            // The original retains the last ID, or an unset local for an empty list.
            for (j = 0; j < itemCount; j++) {
                selectedId = (short)zone->auxiliaryIds[j];
                if (selectedId == itemId)
                    break;
            }
            objectCount = zone->objects.GetSize();
            for (i = 0; i < objectCount; i++) {
                object = (ZoneHotspot *)zone->objects[i];
                if (object->x == 3 && object->y == 3) {
                    object->param = selectedId;
                    object->enabled = 1;
                    useTileId = selectedId;
                    return 1;
                }
            }
        } else if (itemId == TILE_ID_YODA_MESSAGE) {
            for (i = 0; i < itemCount; i++) {
                selectedId = (short)zone->auxiliaryIds[i];
                if (selectedId == itemId)
                    break;
            }
            objectCount = zone->objects.GetSize();
            for (i = 0; i < objectCount; i++) {
                object = (ZoneHotspot *)zone->objects[i];
                if (object->x == 3 && object->y == 2) {
                    object->param = selectedId;
                    object->enabled = 1;
                    useTileId = selectedId;
                    return 1;
                }
            }
        }
    } else {
        for (i = 0; i < itemCount; i++) {
            selectedId = (short)zone->auxiliaryIds[i];
            if (selectedId == itemId) {
                objectCount = zone->objects.GetSize();
                candidates.RemoveAll();
                for (objectIndex = 0; objectIndex < objectCount; objectIndex++) {
                    object = (ZoneHotspot *)zone->objects[objectIndex];
                    if (object->type == ZOBJ_QUEST_NPC)
                        candidates.Add((WORD)objectIndex);
                }
                if (candidates.GetSize() > 0) {
                    object = (ZoneHotspot *)zone->objects[
                        candidates[rand() % candidates.GetSize()]];
                    if (object != NULL && object->type == ZOBJ_QUEST_NPC) {
                        found = selectedId;
                        object->param = selectedId;
                        object->enabled = 1;
                        useTileId = selectedId;
                    }
                }
                if (found >= 0)
                    break;
            }
        }
    }
    // This is the original explicit return, even when no object was activated.
    return 1;
}
// ---- 0x4214c0 WORLDGEN.CPP

// Symbol-phase stand-in (user-approved, zero-credit; see AGENTS.md).
// 21 unused extern declarations stand in for unknown original declarations.
// Never referenced; emit no code or storage. Count minimized in cleanup-minimum.
#if _SPANISH
extern int symbolPhaseCity000, symbolPhaseCity001, symbolPhaseCity002, symbolPhaseCity003,
    symbolPhaseCity004, symbolPhaseCity005, symbolPhaseCity006, symbolPhaseCity007,
    symbolPhaseCity008, symbolPhaseCity009, symbolPhaseCity010, symbolPhaseCity011,
    symbolPhaseCity012, symbolPhaseCity013, symbolPhaseCity014, symbolPhaseCity015,
    symbolPhaseCity016, symbolPhaseCity017, symbolPhaseCity018, symbolPhaseCity019,
    symbolPhaseCity020;
#else
// English Ms1: 25 (recorded multi-target sweep; Spanish unchanged).
// English Ms3: 158 (recorded multi-target sweep plus four csz-model-1 moved
// from configureStartingZone's unused locals; Spanish unchanged).
extern int symbolPhaseMs3restoreCityCells000, symbolPhaseMs3restoreCityCells001, symbolPhaseMs3restoreCityCells002, symbolPhaseMs3restoreCityCells003,
    symbolPhaseMs3restoreCityCells004, symbolPhaseMs3restoreCityCells005, symbolPhaseMs3restoreCityCells006, symbolPhaseMs3restoreCityCells007,
    symbolPhaseMs3restoreCityCells008, symbolPhaseMs3restoreCityCells009, symbolPhaseMs3restoreCityCells010, symbolPhaseMs3restoreCityCells011,
    symbolPhaseMs3restoreCityCells012, symbolPhaseMs3restoreCityCells013, symbolPhaseMs3restoreCityCells014, symbolPhaseMs3restoreCityCells015,
    symbolPhaseMs3restoreCityCells016, symbolPhaseMs3restoreCityCells017, symbolPhaseMs3restoreCityCells018, symbolPhaseMs3restoreCityCells019,
    symbolPhaseMs3restoreCityCells020, symbolPhaseMs3restoreCityCells021, symbolPhaseMs3restoreCityCells022, symbolPhaseMs3restoreCityCells023,
    symbolPhaseMs3restoreCityCells024, symbolPhaseMs3restoreCityCells025, symbolPhaseMs3restoreCityCells026, symbolPhaseMs3restoreCityCells027,
    symbolPhaseMs3restoreCityCells028, symbolPhaseMs3restoreCityCells029, symbolPhaseMs3restoreCityCells030, symbolPhaseMs3restoreCityCells031,
    symbolPhaseMs3restoreCityCells032, symbolPhaseMs3restoreCityCells033, symbolPhaseMs3restoreCityCells034, symbolPhaseMs3restoreCityCells035,
    symbolPhaseMs3restoreCityCells036, symbolPhaseMs3restoreCityCells037, symbolPhaseMs3restoreCityCells038, symbolPhaseMs3restoreCityCells039,
    symbolPhaseMs3restoreCityCells040, symbolPhaseMs3restoreCityCells041, symbolPhaseMs3restoreCityCells042, symbolPhaseMs3restoreCityCells043,
    symbolPhaseMs3restoreCityCells044, symbolPhaseMs3restoreCityCells045, symbolPhaseMs3restoreCityCells046, symbolPhaseMs3restoreCityCells047,
    symbolPhaseMs3restoreCityCells048, symbolPhaseMs3restoreCityCells049, symbolPhaseMs3restoreCityCells050, symbolPhaseMs3restoreCityCells051,
    symbolPhaseMs3restoreCityCells052, symbolPhaseMs3restoreCityCells053, symbolPhaseMs3restoreCityCells054, symbolPhaseMs3restoreCityCells055,
    symbolPhaseMs3restoreCityCells056, symbolPhaseMs3restoreCityCells057, symbolPhaseMs3restoreCityCells058, symbolPhaseMs3restoreCityCells059,
    symbolPhaseMs3restoreCityCells060, symbolPhaseMs3restoreCityCells061, symbolPhaseMs3restoreCityCells062, symbolPhaseMs3restoreCityCells063,
    symbolPhaseMs3restoreCityCells064, symbolPhaseMs3restoreCityCells065, symbolPhaseMs3restoreCityCells066, symbolPhaseMs3restoreCityCells067,
    symbolPhaseMs3restoreCityCells068, symbolPhaseMs3restoreCityCells069, symbolPhaseMs3restoreCityCells070, symbolPhaseMs3restoreCityCells071,
    symbolPhaseMs3restoreCityCells072, symbolPhaseMs3restoreCityCells073, symbolPhaseMs3restoreCityCells074, symbolPhaseMs3restoreCityCells075,
    symbolPhaseMs3restoreCityCells076, symbolPhaseMs3restoreCityCells077, symbolPhaseMs3restoreCityCells078, symbolPhaseMs3restoreCityCells079,
    symbolPhaseMs3restoreCityCells080, symbolPhaseMs3restoreCityCells081, symbolPhaseMs3restoreCityCells082, symbolPhaseMs3restoreCityCells083,
    symbolPhaseMs3restoreCityCells084, symbolPhaseMs3restoreCityCells085, symbolPhaseMs3restoreCityCells086, symbolPhaseMs3restoreCityCells087,
    symbolPhaseMs3restoreCityCells088, symbolPhaseMs3restoreCityCells089, symbolPhaseMs3restoreCityCells090, symbolPhaseMs3restoreCityCells091,
    symbolPhaseMs3restoreCityCells092, symbolPhaseMs3restoreCityCells093, symbolPhaseMs3restoreCityCells094, symbolPhaseMs3restoreCityCells095,
    symbolPhaseMs3restoreCityCells096, symbolPhaseMs3restoreCityCells097, symbolPhaseMs3restoreCityCells098, symbolPhaseMs3restoreCityCells099,
    symbolPhaseMs3restoreCityCells100, symbolPhaseMs3restoreCityCells101, symbolPhaseMs3restoreCityCells102, symbolPhaseMs3restoreCityCells103,
    symbolPhaseMs3restoreCityCells104, symbolPhaseMs3restoreCityCells105, symbolPhaseMs3restoreCityCells106, symbolPhaseMs3restoreCityCells107,
    symbolPhaseMs3restoreCityCells108, symbolPhaseMs3restoreCityCells109, symbolPhaseMs3restoreCityCells110, symbolPhaseMs3restoreCityCells111,
    symbolPhaseMs3restoreCityCells112, symbolPhaseMs3restoreCityCells113, symbolPhaseMs3restoreCityCells114, symbolPhaseMs3restoreCityCells115,
    symbolPhaseMs3restoreCityCells116, symbolPhaseMs3restoreCityCells117, symbolPhaseMs3restoreCityCells118, symbolPhaseMs3restoreCityCells119,
    symbolPhaseMs3restoreCityCells120, symbolPhaseMs3restoreCityCells121, symbolPhaseMs3restoreCityCells122, symbolPhaseMs3restoreCityCells123,
    symbolPhaseMs3restoreCityCells124, symbolPhaseMs3restoreCityCells125, symbolPhaseMs3restoreCityCells126, symbolPhaseMs3restoreCityCells127,
    symbolPhaseMs3restoreCityCells128, symbolPhaseMs3restoreCityCells129, symbolPhaseMs3restoreCityCells130, symbolPhaseMs3restoreCityCells131,
    symbolPhaseMs3restoreCityCells132, symbolPhaseMs3restoreCityCells133, symbolPhaseMs3restoreCityCells134, symbolPhaseMs3restoreCityCells135,
    symbolPhaseMs3restoreCityCells136, symbolPhaseMs3restoreCityCells137, symbolPhaseMs3restoreCityCells138, symbolPhaseMs3restoreCityCells139,
    symbolPhaseMs3restoreCityCells140, symbolPhaseMs3restoreCityCells141, symbolPhaseMs3restoreCityCells142, symbolPhaseMs3restoreCityCells143,
    symbolPhaseMs3restoreCityCells144, symbolPhaseMs3restoreCityCells145, symbolPhaseMs3restoreCityCells146, symbolPhaseMs3restoreCityCells147,
    symbolPhaseMs3restoreCityCells148, symbolPhaseMs3restoreCityCells149, symbolPhaseMs3restoreCityCells150, symbolPhaseMs3restoreCityCells151,
    symbolPhaseMs3restoreCityCells152, symbolPhaseMs3restoreCityCells153, symbolPhaseMs3restoreCityCells154, symbolPhaseMs3restoreCityCells155,
    symbolPhaseMs3restoreCityCells156, symbolPhaseMs3restoreCityCells157;
#endif

void CDeskcppDoc::restoreCityCells()
{
    worldCells[4][4].zoneId = ZONE_ID_CITY_NORTHWEST;
    worldCells[4][4].questStep = cityCells[0].questStep;
    worldCells[4][4].alternateQuestStep = cityCells[0].alternateQuestStep;
    worldCells[4][4].type = cityCells[0].type;
    worldCells[4][4].requiredTileId = cityCells[0].requiredTileId;
    worldCells[4][4].alternateRequiredTileId = cityCells[0].alternateRequiredTileId;
    worldCells[4][4].rewardTileId = cityCells[0].rewardTileId;
    worldCells[4][4].alternateRewardTileId = cityCells[0].alternateRewardTileId;
    worldCells[4][4].interactionTileId = cityCells[0].interactionTileId;
    worldCells[4][4].visited = cityCells[0].visited;
    worldCells[4][4].objectiveComplete = cityCells[0].objectiveComplete;
    worldCells[4][4].rewardComplete = cityCells[0].rewardComplete;
    worldCells[4][4].field20 = cityCells[0].field20;
    worldCells[4][4].field2C = cityCells[0].field2C;
    worldCells[4][4].questSource = cityCells[0].questSource;
    worldCells[4][5].zoneId = ZONE_ID_CITY_NORTHEAST;
    worldCells[4][5].questStep = cityCells[1].questStep;
    worldCells[4][5].alternateQuestStep = cityCells[1].alternateQuestStep;
    worldCells[4][5].type = cityCells[1].type;
    worldCells[4][5].requiredTileId = cityCells[1].requiredTileId;
    worldCells[4][5].alternateRequiredTileId = cityCells[1].alternateRequiredTileId;
    worldCells[4][5].rewardTileId = cityCells[1].rewardTileId;
    worldCells[4][5].alternateRewardTileId = cityCells[1].alternateRewardTileId;
    worldCells[4][5].interactionTileId = cityCells[1].interactionTileId;
    worldCells[4][5].visited = cityCells[1].visited;
    worldCells[4][5].objectiveComplete = cityCells[1].objectiveComplete;
    worldCells[4][5].rewardComplete = cityCells[1].rewardComplete;
    worldCells[4][5].field20 = cityCells[1].field20;
    worldCells[4][5].field2C = cityCells[1].field2C;
    worldCells[4][5].questSource = cityCells[1].questSource;
    worldCells[5][4].zoneId = ZONE_ID_CITY_SOUTHWEST;
    worldCells[5][4].questStep = cityCells[2].questStep;
    worldCells[5][4].alternateQuestStep = cityCells[2].alternateQuestStep;
    worldCells[5][4].type = cityCells[2].type;
    worldCells[5][4].requiredTileId = cityCells[2].requiredTileId;
    worldCells[5][4].alternateRequiredTileId = cityCells[2].alternateRequiredTileId;
    worldCells[5][4].rewardTileId = cityCells[2].rewardTileId;
    worldCells[5][4].alternateRewardTileId = cityCells[2].alternateRewardTileId;
    worldCells[5][4].interactionTileId = cityCells[2].interactionTileId;
    worldCells[5][4].visited = cityCells[2].visited;
    worldCells[5][4].objectiveComplete = cityCells[2].objectiveComplete;
    worldCells[5][4].rewardComplete = cityCells[2].rewardComplete;
    worldCells[5][4].field20 = cityCells[2].field20;
    worldCells[5][4].field2C = cityCells[2].field2C;
    worldCells[5][4].questSource = cityCells[2].questSource;
    worldCells[5][5].zoneId = ZONE_ID_CITY_SOUTHEAST;
    worldCells[5][5].questStep = cityCells[3].questStep;
    worldCells[5][5].alternateQuestStep = cityCells[3].alternateQuestStep;
    worldCells[5][5].type = cityCells[3].type;
    worldCells[5][5].requiredTileId = cityCells[3].requiredTileId;
    worldCells[5][5].alternateRequiredTileId = cityCells[3].alternateRequiredTileId;
    worldCells[5][5].rewardTileId = cityCells[3].rewardTileId;
    worldCells[5][5].alternateRewardTileId = cityCells[3].alternateRewardTileId;
    worldCells[5][5].interactionTileId = cityCells[3].interactionTileId;
    worldCells[5][5].visited = cityCells[3].visited;
    worldCells[5][5].objectiveComplete = cityCells[3].objectiveComplete;
    worldCells[5][5].rewardComplete = cityCells[3].rewardComplete;
    worldCells[5][5].field20 = cityCells[3].field20;
    worldCells[5][5].field2C = cityCells[3].field2C;
    worldCells[5][5].questSource = cityCells[3].questSource;
}
// ---- 0x4217d0 WORLDGEN.CPP

// Probe native extent 773 versus original primary773; complete code/data/placement debt remains visible, no padding.
void CDeskcppDoc::snapshotCityCells()
{
    cityCells[0].zoneId = ZONE_ID_CITY_NORTHWEST;
    cityCells[0].questStep = worldCells[4][4].questStep;
    cityCells[0].alternateQuestStep = worldCells[4][4].alternateQuestStep;
    cityCells[0].type = worldCells[4][4].type;
    cityCells[0].requiredTileId = worldCells[4][4].requiredTileId;
    cityCells[0].alternateRequiredTileId = worldCells[4][4].alternateRequiredTileId;
    cityCells[0].rewardTileId = worldCells[4][4].rewardTileId;
    cityCells[0].alternateRewardTileId = worldCells[4][4].alternateRewardTileId;
    cityCells[0].interactionTileId = worldCells[4][4].interactionTileId;
    cityCells[0].visited = worldCells[4][4].visited;
    cityCells[0].objectiveComplete = worldCells[4][4].objectiveComplete;
    cityCells[0].rewardComplete = worldCells[4][4].rewardComplete;
    cityCells[0].field20 = worldCells[4][4].field20;
    cityCells[0].field2C = worldCells[4][4].field2C;
    cityCells[0].questSource = worldCells[4][4].questSource;
    cityCells[1].zoneId = ZONE_ID_CITY_NORTHEAST;
    cityCells[1].questStep = worldCells[4][5].questStep;
    cityCells[1].alternateQuestStep = worldCells[4][5].alternateQuestStep;
    cityCells[1].type = worldCells[4][5].type;
    cityCells[1].requiredTileId = worldCells[4][5].requiredTileId;
    cityCells[1].alternateRequiredTileId = worldCells[4][5].alternateRequiredTileId;
    cityCells[1].rewardTileId = worldCells[4][5].rewardTileId;
    cityCells[1].alternateRewardTileId = worldCells[4][5].alternateRewardTileId;
    cityCells[1].interactionTileId = worldCells[4][5].interactionTileId;
    cityCells[1].visited = worldCells[4][5].visited;
    cityCells[1].objectiveComplete = worldCells[4][5].objectiveComplete;
    cityCells[1].rewardComplete = worldCells[4][5].rewardComplete;
    cityCells[1].field20 = worldCells[4][5].field20;
    cityCells[1].field2C = worldCells[4][5].field2C;
    cityCells[1].questSource = worldCells[4][5].questSource;
    cityCells[2].zoneId = ZONE_ID_CITY_SOUTHWEST;
    cityCells[2].questStep = worldCells[5][4].questStep;
    cityCells[2].alternateQuestStep = worldCells[5][4].alternateQuestStep;
    cityCells[2].type = worldCells[5][4].type;
    cityCells[2].requiredTileId = worldCells[5][4].requiredTileId;
    cityCells[2].alternateRequiredTileId = worldCells[5][4].alternateRequiredTileId;
    cityCells[2].rewardTileId = worldCells[5][4].rewardTileId;
    cityCells[2].alternateRewardTileId = worldCells[5][4].alternateRewardTileId;
    cityCells[2].interactionTileId = worldCells[5][4].interactionTileId;
    cityCells[2].visited = worldCells[5][4].visited;
    cityCells[2].objectiveComplete = worldCells[5][4].objectiveComplete;
    cityCells[2].rewardComplete = worldCells[5][4].rewardComplete;
    cityCells[2].field20 = worldCells[5][4].field20;
    cityCells[2].field2C = worldCells[5][4].field2C;
    cityCells[2].questSource = worldCells[5][4].questSource;
    cityCells[3].zoneId = ZONE_ID_CITY_SOUTHEAST;
    cityCells[3].questStep = worldCells[5][5].questStep;
    cityCells[3].alternateQuestStep = worldCells[5][5].alternateQuestStep;
    cityCells[3].type = worldCells[5][5].type;
    cityCells[3].requiredTileId = worldCells[5][5].requiredTileId;
    cityCells[3].alternateRequiredTileId = worldCells[5][5].alternateRequiredTileId;
    cityCells[3].rewardTileId = worldCells[5][5].rewardTileId;
    cityCells[3].alternateRewardTileId = worldCells[5][5].alternateRewardTileId;
    cityCells[3].interactionTileId = worldCells[5][5].interactionTileId;
    cityCells[3].visited = worldCells[5][5].visited;
    cityCells[3].objectiveComplete = worldCells[5][5].objectiveComplete;
    cityCells[3].rewardComplete = worldCells[5][5].rewardComplete;
    cityCells[3].field20 = worldCells[5][5].field20;
    cityCells[3].field2C = worldCells[5][5].field2C;
    cityCells[3].questSource = worldCells[5][5].questSource;
}
// ---- 0x421ae0 WORLDGEN.CPP

// Probe native extent 87 versus original primary87; complete code/data/placement debt remains visible, no padding.
void CDeskcppDoc::resetWorldCells()
{
    for (int row = 0; row < WORLD_GRID_SIZE; row++) {
        for (int column = 0; column < WORLD_GRID_SIZE; column++) {

            worldCells[row][column].zoneId = -1;
            worldCells[row][column].questStep = -1;
            worldCells[row][column].rewardTileId = -1;
            worldCells[row][column].requiredTileId = -1;
            worldCells[row][column].alternateQuestStep = -1;
            worldCells[row][column].alternateRewardTileId = -1;
            worldCells[row][column].alternateRequiredTileId = -1;
            worldCells[row][column].interactionTileId = -1;
            worldCells[row][column].visited = 0;
            worldCells[row][column].objectiveComplete = 0;
            worldCells[row][column].rewardComplete = 0;
            worldCells[row][column].field20 = 0;
            worldCells[row][column].field2C = 0;
            worldCells[row][column].questSource = -1;
        }
    }
}
// ---- 0x421b40 DESKDOC.CPP

Zone *CDeskcppDoc::readZone(CFile *file, int zoneIndex)
{
    int alwaysLoad = 0;
    switch (zoneIndex)
    {
    case ZONE_ID_LOADING:
    case ZONE_ID_VICTORY:
    case ZONE_ID_DEFEAT:
    case ZONE_ID_CITY_SOUTHWEST:
    case ZONE_ID_CITY_NORTHWEST:
    case ZONE_ID_CITY_NORTHEAST:
    case ZONE_ID_CITY_SOUTHEAST:
    case ZONE_ID_DAGOBAH_LIGHTSABER_TRIAL:
    case ZONE_ID_DAGOBAH_FORCE_CAVE:
    case ZONE_ID_DAGOBAH_DIANOGA_SWAMP:
    case ZONE_ID_SPACE_FLIGHT:
    case ZONE_ID_YODA_HUT:
    case ZONE_ID_MEDICAL_RECOVERY:
        alwaysLoad = 1;
        break;
    }
    short terrain;
    LONG blockLength;
    file->Read(&terrain, sizeof(terrain));
    file->Read(&blockLength, sizeof(blockLength));
    if (worldType != terrain && !alwaysLoad)
    {
        file->Seek(blockLength, CFile::current);
        return (Zone *)-1;
    }
    Zone *zone = new Zone(18, 18);
    short unusedWord;
    file->Read(&unusedWord, sizeof(unusedWord));
    zone->read(file);
    short objectCount;
    file->Read(&objectCount, sizeof(objectCount));
    for (int i = 0; i < objectCount; ++i)
    {
        ZoneHotspot *object = new ZoneHotspot;
        object->readTypedRecord(file);
        zone->objects.Add(object);
    }
    zone->readEntitiesAndItems(file);
    zone->readRewardItems(file);
    zone->readTriggerItems(file);
    zone->readIgnoredGroup(file);
    short actionCount;
    file->Read(&actionCount, sizeof(actionCount));
    for (int actionIndex = 0; actionIndex < actionCount; ++actionIndex)
    {
        ZoneAction *action = new ZoneAction;
        zone->actions.Add(action);
        action->read(file);
    }
    return zone;
}

// Defined after loadGameData: its "TGEN" literal is emitted first in that
// function's literal group, matching the original .data order.
#if _SPANISH
inline BOOL isTileGenTag(const char *tag)
{
    return strcmp(tag, "TGEN") == 0;
}
#endif

// Symbol-phase stand-in (user-approved, zero-credit; see AGENTS.md).
// 21 unused extern declarations stand in for unknown original declarations.
// Never referenced; emit no code or storage. Count minimized in cleanup-minimum.
#if _SPANISH
extern int symbolPhase00, symbolPhase01, symbolPhase02, symbolPhase03,
    symbolPhase04, symbolPhase05, symbolPhase06, symbolPhase07,
    symbolPhase08, symbolPhase09, symbolPhase10, symbolPhase11,
    symbolPhase12, symbolPhase13, symbolPhase14, symbolPhase15,
    symbolPhase16, symbolPhase17, symbolPhase18, symbolPhase19,
    symbolPhase20;
#else
// English TU-total count selected by the bounded 0..31 whole-TU sweep.
// Same unused, zero-credit reservation; no code or storage. Round ms-3:
// 5 -> 4 after the Ms1 contexts (recorded 0..300 tail sweep; period 32,
// OnLoadGame +22 and generateWorld +2, no other function changes).
extern int symbolPhaseEnglishTotal00, symbolPhaseEnglishTotal01, symbolPhaseEnglishTotal02, symbolPhaseEnglishTotal03;
#endif
