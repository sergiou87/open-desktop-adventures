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

// Return a cached overview-icon slot, or -1 for a cell without a usable zone.
// The original 957-byte primary excludes its separate compiler switch table.
int CDeskcppDoc::mapDisplay(int column, int row, int mapMode)
{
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

// Native probe: 2631 bytes as original, but VA0x4155e0 versus0x4158e0;
// source-first only: placement, instruction scheduling and relocations differ.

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

CDeskcppDoc::~CDeskcppDoc()
{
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

// Primary932 omits original unreachable catch code and compiler continuations.
// Actual whole native extent/placement remains measured, not extra source credit.
BOOL CDeskcppDoc::OnNewDocument()
{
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

int CDeskcppDoc::hasRequiredTile(short zoneIndex, short id, int useOutput)
{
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

int CDeskcppDoc::hasLinkedRewardTile(short zoneIndex, short id)
{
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

int CDeskcppDoc::getUseId(short zoneIndex)
{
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

int CDeskcppDoc::containsTargetTile(short zoneIndex, short id)
{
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

int CDeskcppDoc::findReqId(short zoneIndex, short id, int useOutput)
{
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

int CDeskcppDoc::setAward(short zoneIndex, short id)
{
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

int CDeskcppDoc::assignRequiredTile(short zoneIndex, int recordIndex,
    short auxiliary, short id, int useOutput)
{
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

int CDeskcppDoc::placeZoneChain(short zoneIndex, short tileId, short auxiliary)
{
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

int CDeskcppDoc::placeZoneObject(short zoneIndex, short auxiliary, int useOutput)
{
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

void CDeskcppDoc::placeCells(int ringDepth, int requestedCells,
    short *grid, int extraLimit, int *extraCount, int limitB,
    int *countB, int *countA)
{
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

// Layout debt: original primary 1356, complete 1372 bytes; keep whole native output.
// Source-form hypothesis (round dp-1): each scan walks an explicit cell
// pointer, as in Yodecomp's WorldgenPlaceBlockades, and the case counters are
// assigned after an uninitialized declaration block (the original's xor order
// is currentLength, bestLength, start, position, then the pointer). Each
// block's order is the recorded per-case declaration-order search result.
void CDeskcppDoc::placeEdgeRuns(int count, short *grid)
{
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

int CDeskcppDoc::selectRecord(short requiredId, short unusedNextId,
    short zoneType, int unusedFirstSelection)
{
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

// Source-first: native code/placement still differ from fn_0041a190.
// The complete native contribution includes compiler-owned tables and cleanup.
short CDeskcppDoc::generateZone(short zoneType, short selectionIndex,
    short outputIndex, short requiredId, short outputId, short placementDepth,
    short useQuestList)
{
#if !_SPANISH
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

int CDeskcppDoc::zoneAvailable(short zoneIndex)
{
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

void CDeskcppDoc::collectLinkedObjects(short zoneIndex)
{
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

int CDeskcppDoc::generateWorld(LONG seed)
{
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
    int questCount;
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
    int placementAttempts;
    int objectIndex;
    Zone *zone;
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

int CDeskcppDoc::containsId(int id)
{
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

// Original primary is 1310 bytes; native size/placement debt remains visible, never padded.
int CDeskcppDoc::planGridZones(short *grid)
{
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

int CDeskcppDoc::cell(int column, int row)
{
    return ::cells[row][column];
}
// ---- 0x41cf20 DESKDOC.CPP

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

int CDeskcppDoc::loadZoneData()
{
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
// ---- 0x41e050 DESKDOC.CPP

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

// Original primary excludes separately measured compiler switch/support bytes.

void CDeskcppDoc::OnFileSave()
{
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

void CDeskcppDoc::loadSavedWorld()
{
    OnLoadGame();
}
// ---- 0x420110 DESKDOC.CPP

// Original primary excludes separately inventoried SDK/compiler support.
void CDeskcppDoc::OnLoadGame()
{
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

int CDeskcppDoc::configureStartingZone(short zoneIndex, short itemId)
{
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
