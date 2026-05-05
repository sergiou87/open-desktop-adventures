// Origin: none (shared declarations)
#ifndef TILE_H
#define TILE_H

#include <afxwin.h>
#include "GAMESIZE.H"

// Named entries in the YODESK.DTA tile table, not Windows resource IDs.
#define TILE_ID_LOCATOR  421
#define TILE_ID_ADEGAN_CRYSTAL  459
#define TILE_ID_FORCE    511
#define TILE_ID_STARTER_LIGHTSABER       18
#define TILE_ID_BACTA_FLUID              480
#define TILE_ID_CHAKROOT                 482
#define TILE_ID_REBEL_FIRST_AID_KIT      505
#define TILE_ID_IMPERIAL_FIRST_AID_KIT   506
#define TILE_ID_Q_RATIONS                507
#define TILE_ID_LIGHTSABER               510
#define TILE_ID_BLASTER                  512
#define TILE_ID_BLASTER_RIFLE            513
#define TILE_ID_THERMAL_DETONATOR        514
#define TILE_ID_ORANGE_KEY_CARD          516
// Retained weapon selector; the shipped record is an unnamed floor tile.
#define TILE_ID_LEGACY_WEAPON_CASE       517
#define TILE_ID_YODA                     780
#define TILE_ID_R2D2                     794
#define TILE_ID_ICE_MUSHROOM             1196
#define TILE_ID_MUSHROOM                 1197
#define TILE_ID_SCRUBROOT                 1198
// Unnamed NPC tile that presents the Yoda-rescue briefing.
#define TILE_ID_YODA_MESSAGE             2034

// Overview graphics indexed by the document's MAP_ICON_* cache.
#define TILE_ID_MAP_PLAIN                   832
#define TILE_ID_MAP_TOWN                    829
#define TILE_ID_MAP_QUEST                   817
#define TILE_ID_MAP_QUEST_DONE              818
#define TILE_ID_MAP_GATEWAY                 819
#define TILE_ID_MAP_GATEWAY_DONE            820
#define TILE_ID_MAP_BLOCKADE_NORTH          821
#define TILE_ID_MAP_BLOCKADE_SOUTH          825
#define TILE_ID_MAP_BLOCKADE_WEST           827
#define TILE_ID_MAP_BLOCKADE_EAST           823
#define TILE_ID_MAP_BLOCKADE_NORTH_DONE     822
#define TILE_ID_MAP_BLOCKADE_SOUTH_DONE     826
#define TILE_ID_MAP_BLOCKADE_WEST_DONE      828
#define TILE_ID_MAP_BLOCKADE_EAST_DONE      824
#define TILE_ID_MAP_GOAL_DONE               830
#define TILE_ID_MAP_PLAYER                  837
#define TILE_ID_MAP_GOAL                    831
#define TILE_ID_MAP_HIDDEN                  835
#define TILE_ID_MAP_TRAVEL_TARGET           834
#define TILE_ID_MAP_TRAVEL_POINT            833
// Drawn beneath every cell; not an overview cache slot.
#define TILE_ID_MAP_BACKGROUND              836

class Tile : public CObject {
public:
    Tile();
    ~Tile();

    unsigned char pixels[TILE_PIXEL_SIZE * TILE_PIXEL_SIZE];
    unsigned long flags;
    CString name;
#if _SPANISH
    short recordWord; // Spanish grammatical gender: 1 selects feminine forms.
#endif
};

// Low bits identify drawing/storage categories; draggable modifies objects.
#define TILE_FLAG_TRANSPARENT           0x0001
#define TILE_FLAG_FLOOR                 0x0002
#define TILE_FLAG_OBJECT                0x0004
#define TILE_FLAG_DRAGGABLE             0x0008
#define TILE_FLAG_ROOF                  0x0010
#define TILE_FLAG_MAP                   0x0020
#define TILE_FLAG_WEAPON                0x0040
#define TILE_FLAG_ITEM                  0x0080
#define TILE_FLAG_CHARACTER             0x0100

// High bits are category-dependent, not one shared set of properties.
// Ground cells with this bit are excluded by NPC movement.
#define TILE_FLAG_FLOOR_NO_NPC          0x00010000UL
#define TILE_FLAG_CHARACTER_PLAYER      0x00010000L
#define TILE_FLAG_CHARACTER_ENEMY       0x00020000L
#define TILE_FLAG_CHARACTER_NPC         0x00040000L

// Key-type items are retained after use, including the original tool exceptions.
#define TILE_FLAG_ITEM_KEY              0x00010000L
#define TILE_FLAG_ITEM_TOOL             0x00020000L
#define TILE_FLAG_ITEM_PART             0x00040000L
#define TILE_FLAG_ITEM_VALUABLE         0x00080000L
#define TILE_FLAG_ITEM_LOCATOR          0x00100000L
#define TILE_FLAG_ITEM_HARMFUL          0x00200000L
#define TILE_FLAG_ITEM_HEALING          0x00400000L

// Same families as Indy: Blaster, Rifle/Detonator, Lightsaber, and the Force.
#define TILE_FLAG_WEAPON_HANDGUN        0x00010000L
#define TILE_FLAG_WEAPON_PROJECTILE     0x00020000L
#define TILE_FLAG_WEAPON_BLADE          0x00040000L
#define TILE_FLAG_WEAPON_SPECIAL        0x00080000L

// Stored map attributes are independent of MAP_ICON_* cache-slot numbers.
#define TILE_FLAG_MAP_PLAIN             0x00010000UL
#define TILE_FLAG_MAP_TOWN              0x00020000UL
#define TILE_FLAG_MAP_QUEST             0x00040000UL
#define TILE_FLAG_MAP_QUEST_DONE        0x00080000UL
#define TILE_FLAG_MAP_GATEWAY           0x00100000UL
#define TILE_FLAG_MAP_GATEWAY_DONE      0x00200000UL
#define TILE_FLAG_MAP_BLOCKADE_NORTH    0x00400000UL
#define TILE_FLAG_MAP_BLOCKADE_SOUTH    0x00800000UL
#define TILE_FLAG_MAP_BLOCKADE_WEST     0x01000000UL
#define TILE_FLAG_MAP_BLOCKADE_EAST     0x02000000UL
#define TILE_FLAG_MAP_BLOCKADE_NORTH_DONE 0x04000000UL
#define TILE_FLAG_MAP_BLOCKADE_SOUTH_DONE 0x08000000UL
#define TILE_FLAG_MAP_BLOCKADE_WEST_DONE  0x10000000UL
#define TILE_FLAG_MAP_BLOCKADE_EAST_DONE  0x20000000UL
#define TILE_FLAG_MAP_GOAL              0x40000000UL
#define TILE_FLAG_MAP_PLAYER            0x80000000UL

// An any-bit pickup mask versus an exact full attribute word.
#define TILE_MASK_ITEM_OR_LOCATOR       0x00100080UL
#define TILE_FLAGS_LOCATOR_ITEM         0x00100081L

#endif
