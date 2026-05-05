// Origin: none (shared declarations)
#ifndef DESKDOC_H
#define DESKDOC_H
#define MAP_ICON_COUNT 20

#include <afxwin.h>
#include <afxcoll.h>
#include "MAPCELL.H"
#include "DESKCPP.H"
#include "GAMESIZE.H"

class Zone;
class GameBitmapSurface;
class Tile;
class ActorAnimation;

// Partial recovered members; marked field-layout reservations are uncredited.
// Original13248-byte extent; the authorized factory leaves reservations unresolved.
class CDeskcppDoc : public CDocument {
public:
    // mode uses GAME_MODE_*; transition selects SCREEN_KIND_* or zone-entry effects.
    int zoneIdx, zoneNum, scale, mode, transition, endState;
    int result, questPick, score, mciMode;
    long startSec, pausedSec;
    CObArray resources, zones, inventory, animations, puzzles;
    CString audio[SOUND_SLOT_COUNT];
    CWordArray questIds, usedRecs, excludedZones, awardIds, diffHist, words248;
    CObArray objects, itemLedger;
    CWordArray goalLog, words298, words2AC;
    Zone *activeZone;
    CPalette *palette;
    // Unrecovered field-layout scaffolding [712,716); zero source/data credit.
    unsigned char unrecovered_02C8[4];
    long seed;
    // Parallel world-coordinate grids, not the current Zone's tile layers.
    Zone *worldZones[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    CObject *overviewSprites[MAP_ICON_COUNT]; // Borrowed Tiles; native-sensitive base type.
    MapCell worldCells[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    // Field copies prove these arrays; complete Doc lifetimes remain unrecovered.
    MapCell backupCells[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    MapCell cityCells[CITY_ZONE_COUNT];
    int mapColumn, mapRow;
    // Unrecovered storage [11816,11820); zero lifetime/data credit.
    unsigned char unrecovered_2E28[4];
    ActorAnimation *weapon;
    int weaponFrame; // Original drop selects animation-bank index i+8.
    int resetTmp;
    short goalTile, alternateGoalTile;
    int worldType;           // WORLD_TYPE_* terrain category.
    int keepTerrain;
    int m_state11844; // Original attack clears this DWORD; no lifetime/data credit.
    int actionX, actionY;
    int finalPuzzleIndex;
    int hideHero;
    int noPrompt; // Original new-world confirmation guard; no lifetime credit.
    int cycleEnabled;
    int revealMap;
    int bareRoom;
    WORD logicalPaletteVersion, palNumEntries;
    PALETTEENTRY palEntries[DIB_COLOR_COUNT];
    RGBQUAD *colors;
    GameBitmapSurface *bitmap;
    RECT playRect;
    RECT itemsBox;
    RECT scrollRc;
    RECT weaponRect, chargeBounds;
    RECT statusRc;
    RECT viewport;
    CRect mapBoxRc;
    int actorGuard;
    int loadCount;
    int startupBitmapLoadStarted; // First-paint latch, set before startup bitmap I/O.
    // Original timer saves actor pixels and the active Zone pointer here.
    int savedX, savedY;
    Zone *savedZone;
    int soundEnabled, musicEnabled;
    int status, band;
    int difficulty;
    int scoreDifficulty; // Separate from the live difficulty slider.
    int gameSpeed, worldSize, winCount;
    int actorX, actorY;
    int unusedMoveStateA, unusedMoveStateB;
    int clickX, clickY;
    // Per-weapon charge words; active charge also lives in the animation.
    short lightsaberCharge, starterLightsaberCharge;
    short forceCharge, blasterCharge, blasterRifleCharge;
    // Compatibility counters for the obsolete weapon cases 516 and 517.
    short legacyWeaponCharge1, legacyWeaponCharge2;
    // Unrecovered storage [13142,13144); zero lifetime/data credit.
    unsigned char unrecovered_3356[2];
    Tile *heroFrame;
    ActorAnimation *actorAnim;
    // Observed transition directions and interaction DWORD; no Doc lifetime credit.
    int scrollX, scrollDY;
    int unusedStateA, unusedStateB;
    int activeUse;
    Tile *selectedResource;
    int ignoreCollisions;
    int busy; // Original transition/event-suppression DWORD.
    int awardTile, alternateAwardTile, reqTileId, alternateReqTileId, useTileId;
    int selectionIndex, outputIndex;
    int zoneType, recordIndex;
    int m_state13220; // Constructor stores -1; meaning remains provisional.
    int lossCount, highScore, lastScore;
    int m_state13236; // Constructor stores -1; meaning remains provisional.
    int state13240; // Nonzero selects saved backup/central-city storage.
    CString dataDirectory;

    void snapshotWorld();
    void restoreWorld();
    void selectInitialZone();
    int resetWorld(unsigned long seed, int loadingGame);
    void resetWorldCells();
    int configureStartingZone(short zoneIndex, short itemId);
    void snapshotCityCells();
    void restoreCityCells();
    int initializeWorld();
    int loadGameData();
    virtual BOOL OnOpenDocument(LPCTSTR pathName);
    virtual BOOL OnNewDocument();
    virtual void Serialize(CArchive& ar);
    void loadStartupBitmap();
    void readBitmapRows(CFile *file);
    int loadZoneData();
    int readTiles(CFile *file, long chunkSize);
    int readAnimations(CFile *file);
    int readZones(CFile *file);
    Zone *readZone(CFile *file, int zoneIndex);
    int readPuzzles(CFile *file);
    int readZoneEntitiesAndItems(CFile *file);
    int readZoneTriggerItems(CFile *file);
    int readZoneRewardItems(CFile *file);
    int readAnimationFlags(CFile *file);
    int readAnimationState(CFile *file);
    int readTileNames(CFile *file);
#if _SPANISH
    int readTileRecordWords(CFile *file);
#endif
    int readSounds(CFile *file);
    int readActions(CFile *file);
    int readHotspots(CFile *file);
    unsigned long randomPackedValue();
    void filterExcludedZones();
    void refreshObjectTiles(short zoneIndex);
    void calculateScore();
    int completedCellScore();
    int difficultyScore();
    int visitedCellScore();
    int elapsedTimeScore();
    int findVictoryZoneIndex();
    Zone *findDefeatZone();
    Tile *resourceAt(int index);
    Zone *zoneAtIndex(short index);
    int findZone(Zone *zone);
    int findTile(Tile *tile);
    int hasRequiredTile(short zoneIndex, short id, int useOutput);
    int hasLinkedRewardTile(short zoneIndex, short id);
    int getUseId(short zoneIndex);
    int containsTargetTile(short zoneIndex, short id);
    int findReqId(short zoneIndex, short id, int useOutput);
    int setAward(short zoneIndex, short id);
    int containsObjectId(short id);
    void insertQueuedId(short id, short auxiliary);
    void removeQueuedId(short id);
    void removeInventoryId(short id);
    void addId(short id, short auxiliary);
    int isZoneExcluded(short zoneIndex);
    void excludeZone(short zoneIndex);
    int zoneAvailable(short zoneIndex);
    void collectLinkedObjects(short zoneIndex);
    void readGoalHistory();
    void writeGoalHistory();
    void writeWorldAHistory();
    void readAlaskaGoalHistory();
    void prepareWorldOregon();
    void OnFileSave();
    void OnNewWorld();
    void loadSavedWorld();
    void OnLoadGame();
    void OnOptionsSound();
    void OnUpdateOptionsSound(CCmdUI *ui);
    void OnOptionsMusic();
    void OnUpdateOptionsMusic(CCmdUI *ui);
    void OnUpdateFileSave(CCmdUI *pCmdUI);
    void OnUpdateWindowHideme(CCmdUI *pCmdUI);
    void OnUpdateNewWorld(CCmdUI *pCmdUI);
    void OnUpdateAppExit(CCmdUI *pCmdUI);
    void OnUpdateLoadGame(CCmdUI *pCmdUI);
    void OnUpdateReplayWorld(CCmdUI *pCmdUI);
    void OnReplayWorld();
    int adjacentTile(int column, int row, const short *grid);

    int cell(int column, int row);

    void placeEdgeRuns(int count, short *grid);
    int adjustGrid(short *grid, short *placementIds);

    int setUseId(short zoneIndex, short id);
    int setupGoalZone(short zoneIndex, short selectionIndex, short outputIndex, short auxiliary, short unused);
    int configureUseZone(short zoneIndex, short selectionIndex, short auxiliary, short useQuestList);
    int assignRequiredTile(short zoneIndex, int recordIndex, short auxiliary, short id, int useOutput);
    int setAwardId(short zoneIndex, short recordIndex, short auxiliary, short id);
    int setupTradeZone(short zoneIndex, short selectionIndex, short auxiliary, short useQuestList);
    int placeZoneChain(short zoneIndex, short tileId, short auxiliary);
    int placeZoneObject(short zoneIndex, short auxiliary, int useOutput);
    void writeWorldOregonHistory();
    int selectRecord(short requiredId, short unusedNextId, short zoneType, int unusedFirstSelection);
    short generateZone(short zoneType, short selectionIndex, short outputIndex, short requiredId, short outputId, short placementDepth, short useQuestList);
    int generateWorld(long seed);
    int planGridZones(short *grid);
    void prepareWorldRecords();
    void finishWorldRecords();
    int getReqId(short zoneIndex, short mode, int useOutput);
    int containsId(int id);
    void shuffleRecords(CWordArray *values);
    int findGridCell(short maxDepth, short *grid, int *outColumn, int *outRow);

    void placeCells(int ringDepth, int requestedCells, short *grid,
        int extraLimit, int *extraCount, int limitB, int *countB, int *countA);

    int mapDisplay(int column, int row, int mapMode);
    void loadResourceSlots();
    void drawOverview(CDC *dc, int highlight, int mapMode);
    void drawBevel(CDC *dc, const RECT *bounds, int style, int thickness);
    short mapZoneAt(int column, int row);
    int findZoneCell(short zoneIndex, int *column, int *row);
    unsigned char neighborMask();
    void writeLinkedZones(CFile *file, short zoneIndex, int includeTiles);
    void readLinkedZones(CFile *file, short zoneIndex, int includeTiles);
    void redrawActor();
    void updateViewport();
    void redrawZone();

    virtual ~CDeskcppDoc();
    DECLARE_DYNCREATE(CDeskcppDoc)
    DECLARE_MESSAGE_MAP()
private:
    CDeskcppDoc();
};

extern CDeskcppDoc *g_pDoc;

// Preserve native-sensitive document receiver casts behind one readable name.
#define DOC_THIS ((CDeskcppDoc *)this)

// Persisted terrain categories, not planet IDs or zone kinds.
#define WORLD_TYPE_DESERT  1
#define WORLD_TYPE_SNOW    2
#define WORLD_TYPE_FOREST  3

#define GAME_MODE_SUSPENDED        0
#define GAME_MODE_SCRIPT           1
#define GAME_MODE_WALKING          2
#define GAME_MODE_IDLE             3
#define GAME_MODE_DRAGGING         4
#define GAME_MODE_DIALOG           5
#define GAME_MODE_ZONE_TRANSITION  6
#define GAME_MODE_SCREEN           7
#define GAME_MODE_ATTACKING        8
#define GAME_MODE_PICKUP           9
#define GAME_MODE_WORLD_START      11
#define GAME_MODE_FATAL_ERROR      12
// Same fatal dispatch; no writer of this alternate value is recovered.
#define GAME_MODE_FATAL_ERROR_ALT  13
#define GAME_MODE_PAUSED           14

// transition values only while mode == GAME_MODE_SCREEN.
#define SCREEN_KIND_VICTORY         2
#define SCREEN_KIND_OVERVIEW        4

// Fixed zone indices, not zone kinds or map-icon slots.
#define ZONE_ID_LOADING              0
#define ZONE_ID_VICTORY             76
#define ZONE_ID_DEFEAT              77
#define ZONE_ID_CITY_SOUTHWEST      93
#define ZONE_ID_CITY_NORTHWEST      94
#define ZONE_ID_CITY_NORTHEAST      95
#define ZONE_ID_CITY_SOUTHEAST      96
#define ZONE_ID_DAGOBAH_LIGHTSABER_TRIAL  266
#define ZONE_ID_DAGOBAH_FORCE_CAVE        267
#define ZONE_ID_DAGOBAH_DIANOGA_SWAMP     271
#define ZONE_ID_SPACE_FLIGHT              471
#define ZONE_ID_YODA_HUT                  535
#define ZONE_ID_MEDICAL_RECOVERY          642

// Temporary generation topology, not MapCell::type or Zone::type.
#define WORLD_GRID_EMPTY            0
#define WORLD_GRID_NORMAL           1
#define WORLD_GRID_GATEWAY_START    101
#define WORLD_GRID_GATEWAY_END      102
#define WORLD_GRID_GATEWAY_PATH     104
#define WORLD_GRID_START            201
#define WORLD_GRID_BLOCKADE_PATH    300
#define WORLD_GRID_BLOCKADE_WEST    301
#define WORLD_GRID_BLOCKADE_EAST    302
#define WORLD_GRID_BLOCKADE_NORTH   303
#define WORLD_GRID_BLOCKADE_SOUTH   304
#define WORLD_GRID_RESERVED         305
#define WORLD_GRID_QUEST_SITE       306

// adjacentTile's one-based direction result, not an actor-facing value.
#define WORLD_GRID_DIR_NONE         0
#define WORLD_GRID_DIR_WEST         1
#define WORLD_GRID_DIR_NORTH        2
#define WORLD_GRID_DIR_EAST         3
#define WORLD_GRID_DIR_SOUTH        4

// Overview cache slots, not tile IDs or Windows resources.
#define MAP_ICON_NONE                   -1
#define MAP_ICON_PLAIN                   0
#define MAP_ICON_TOWN                    1
#define MAP_ICON_QUEST                   2
#define MAP_ICON_QUEST_DONE              3
#define MAP_ICON_GATEWAY                 4
#define MAP_ICON_GATEWAY_DONE            5
#define MAP_ICON_BLOCKADE_NORTH          6
#define MAP_ICON_BLOCKADE_SOUTH          7
#define MAP_ICON_BLOCKADE_WEST           8
#define MAP_ICON_BLOCKADE_EAST           9
#define MAP_ICON_BLOCKADE_NORTH_DONE     10
#define MAP_ICON_BLOCKADE_SOUTH_DONE     11
#define MAP_ICON_BLOCKADE_WEST_DONE      12
#define MAP_ICON_BLOCKADE_EAST_DONE      13
#define MAP_ICON_GOAL_DONE               14
#define MAP_ICON_PLAYER                  15
#define MAP_ICON_GOAL                    16
#define MAP_ICON_HIDDEN                  17
#define MAP_ICON_TRAVEL_TARGET           18
#define MAP_ICON_TRAVEL_POINT            19
// Original initialization/fallback covers only slots 0 through 15.
#define MAP_ICON_BASE_COUNT              16

#endif
