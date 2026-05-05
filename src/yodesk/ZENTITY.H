// Origin: none (shared declarations)
#ifndef ZENTITY_H
#define ZENTITY_H

#include "TILE.H"
#include <afxcoll.h>
#include "GAMESIZE.H"

// Runtime script results, not serialized opcodes or event selectors.
#define ACTION_RESULT_SOUND_HANDLED     0x0001
#define ACTION_RESULT_SPEECH            0x0002
#define ACTION_RESULT_ACTOR_MOVED       0x0004
#define ACTION_RESULT_PICKUP            0x0008
#define ACTION_RESULT_HOTSPOTS          0x0010
#define ACTION_RESULT_TILES             0x0020
#define ACTION_RESULT_ENTITIES          0x0040
#define ACTION_RESULT_PRESENTED         0x0080
#define ACTION_RESULT_ACTOR_VISIBILITY  0x0100
#define ACTION_RESULT_GAME_END          0x0200
#define ACTION_RESULT_INVENTORY         0x0400
#define ACTION_RESULT_ZONE_CHANGE       0x0800
// Speech, pickup, or tile work suppresses the normal blocked-cell fallback.
#define ACTION_RESULT_BUMP_HANDLED_MASK 0x002A
// Pickup or zone change keeps the mode selected by the command.
#define ACTION_RESULT_MODE_CHANGE_MASK  0x0808

class CDeskcppDoc;
class CDeskcppView;

struct ZoneEntityPair {
    long first;
    long second;
};

class ZoneEntity : public CObject {
public:
    short id;               // Animation-table index; -1 removes the entity.
    short x;
    short y;
    short damage;           // Accumulated damage, not remaining health.
    int active;             // Enables updates and combat interaction.
    short aiPhase;          // Chase/avoid phase for movement behavior 6.
    short secondaryX;       // Secondary projectile position, in tiles.
    short secondaryY;
    short behaviorCount;    // Pursuit/retreat counter for movement behavior 1.
    int falling;
    int retreat;
    int auxWord;            // Saved opaque state; no gameplay reader identified.
    short moveDelay;        // Movement/fire pause, in update ticks.
    short dropItemCode;     // 0 selects a reward hotspot; otherwise tile ID + 1.
    int dropsEnabled;
    int legacyFrame;        // Saved legacy animation state.
    short wanderDirection;  // -1 north, 0 south, 1 east, 2 west.
    int initialFramePending; // One-shot base-frame selection request.
    short shot_dx;          // Secondary projectile direction, in tiles.
    short shot_dy;
    short projectileStep;
    short sequenceIndex;    // Cursor for waypoint or tile-animation sequences.
    ZoneEntityPair pairs[ENTITY_PAIR_COUNT];
    short unusedSavedWord;  // Opaque saved word; no gameplay reader identified.

    ZoneEntity();
    virtual ~ZoneEntity();
};

class ZoneHotspot : public CObject {
public:
    unsigned long type;     // ZOBJ_* hotspot kind, separate from Zone::type.
    short enabled;
    short x;
    short y;
    short param;

    ZoneHotspot();
    ZoneHotspot(unsigned long objectType, short objectX, short objectY);
    void readTypedRecord(CFile* file);
    ~ZoneHotspot();
};

class Zone : public CObject {
public:
    unsigned long type;
    int entered;
    short width;
    short height;
    short tiles[ZONE_MAX_SIZE][ZONE_MAX_SIZE][ZONE_LAYER_COUNT];
    CObArray objects;
    CObArray actions;
    CObArray entities;
    CWordArray reqIds;
    CWordArray outIds;
    CWordArray useIds;
    CWordArray auxiliaryIds;
    int savedState[ZONE_STATE_COUNT];
    short trailingStateA; // Provisional names for the two IZON state words.
    short trailingStateB;

    Zone(short zoneWidth, short zoneHeight);
    ~Zone();
    ZoneHotspot* findEnabledHotspot(int x, int y);
    int classify(int x, int y);
    short cell(int x, int y, int layer);
    void setCell(int x, int y, int layer, short value);
    void enableLoadedHotspots();
    int damageEntity(int x, int y, CObArray *animations, int damage,
        CDeskcppDoc *state, CDeskcppView *view);
    int affectEntity(int x, int y, CObArray *animations, int value,
        CDeskcppDoc *state, CDeskcppView *view);
    // Both script entry points return combined ACTION_RESULT_* bits.
    int evaluateActions(int event, int x, int y, int dx, int dy,
        int unused, CDC *dc, CDeskcppDoc *state, CDeskcppView *view);
    int executeAction(int actionIndex, CDC *dc,
        CDeskcppDoc *state, CDeskcppView *view);
    void read(CFile* file);
    void readZone(CFile* file, int includeFullState);
    void writeZone(CFile* file, int includeFullState);
    void readEntitiesAndItems(CFile* file);
    void readRewardItems(CFile* file);
    void readTriggerItems(CFile* file);
    void readIgnoredGroup(CFile* file);
    int detour(int x, int y, int dx, int dy,
        CObArray* resources, int allowOccupiedDetour);
};

#define ZOBJ_QUEST_ITEM             0
#define ZOBJ_QUEST_NPC              1
#define ZOBJ_QUEST_WEAPON           2
#define ZOBJ_VEHICLE_TO             3
#define ZOBJ_VEHICLE_BACK           4
#define ZOBJ_MAP_ITEM               5
#define ZOBJ_ITEM                   6
#define ZOBJ_NPC                    7
#define ZOBJ_WEAPON                 8
#define ZOBJ_DOOR_IN                9
#define ZOBJ_DOOR_OUT               10
#define ZOBJ_BONUS_ITEM             11
#define ZOBJ_ITEM_LOCK              12
#define ZOBJ_MAP_TRAVEL             13
#define ZOBJ_XWING_FROM_DAGOBAH      14
#define ZOBJ_XWING_TO_DAGOBAH        15

#endif
