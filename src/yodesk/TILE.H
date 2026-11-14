// Origin: none (shared declarations)
#ifndef TILE_H
#define TILE_H

#include <afxwin.h>
#include "GAMESIZE.H"

// Named entries in the YODESK.DTA tile table, not Windows resource IDs.
#define TILE_ID_LOCATOR 421
#define TILE_ID_ADEGAN_CRYSTAL 459
#define TILE_ID_FORCE 511
#define TILE_ID_STARTER_LIGHTSABER 18
#define TILE_ID_BACTA_FLUID 480
#define TILE_ID_CHAKROOT 482
#define TILE_ID_REBEL_FIRST_AID_KIT 505
#define TILE_ID_IMPERIAL_FIRST_AID_KIT 506
#define TILE_ID_Q_RATIONS 507
#define TILE_ID_LIGHTSABER 510
#define TILE_ID_BLASTER 512
#define TILE_ID_BLASTER_RIFLE 513
#define TILE_ID_THERMAL_DETONATOR 514
#define TILE_ID_ORANGE_KEY_CARD 516
// Retained weapon selector; the shipped record is an unnamed floor tile.
#define TILE_ID_LEGACY_WEAPON_CASE 517
#define TILE_ID_YODA 780
#define TILE_ID_R2D2 794
#define TILE_ID_ICE_MUSHROOM 1196
#define TILE_ID_MUSHROOM 1197
#define TILE_ID_SCRUBROOT 1198
#define TILE_ID_SPIRIT_HEART 1432
// Unnamed NPC tile that presents the Yoda-rescue briefing.
#define TILE_ID_YODA_MESSAGE 2034

#define TILE_ID_EXPLOSION_FRAME_1 1073
#define TILE_ID_EXPLOSION_FRAME_2 1074
#define TILE_ID_EXPLOSION_FRAME_3 1075

// Overview graphics indexed by the document's MAP_ICON_* cache.
#define TILE_ID_MAP_PLAIN 832
#define TILE_ID_MAP_TOWN 829
#define TILE_ID_MAP_QUEST 817
#define TILE_ID_MAP_QUEST_DONE 818
#define TILE_ID_MAP_GATEWAY 819
#define TILE_ID_MAP_GATEWAY_DONE 820
#define TILE_ID_MAP_BLOCKADE_NORTH 821
#define TILE_ID_MAP_BLOCKADE_SOUTH 825
#define TILE_ID_MAP_BLOCKADE_WEST 827
#define TILE_ID_MAP_BLOCKADE_EAST 823
#define TILE_ID_MAP_BLOCKADE_NORTH_DONE 822
#define TILE_ID_MAP_BLOCKADE_SOUTH_DONE 826
#define TILE_ID_MAP_BLOCKADE_WEST_DONE 828
#define TILE_ID_MAP_BLOCKADE_EAST_DONE 824
#define TILE_ID_MAP_GOAL_DONE 830
#define TILE_ID_MAP_PLAYER 837
#define TILE_ID_MAP_GOAL 831
#define TILE_ID_MAP_HIDDEN 835
#define TILE_ID_MAP_TRAVEL_TARGET 834
#define TILE_ID_MAP_TRAVEL_POINT 833
// Drawn beneath every cell; not an overview cache slot.
#define TILE_ID_MAP_BACKGROUND 836

// Inherited Indy hint exceptions, not identities of the shipped Yoda tiles.
#define TILE_ID_LEGACY_HINT_BAMBOO_POLE 531
#define TILE_ID_LEGACY_HINT_PLANK 645
#define TILE_ID_LEGACY_HINT_TREE_BRANCH 1087
#define TILE_ID_LEGACY_HINT_PADDLE 1075

// Ranged-action pass-through exceptions, not a movement collision mask.
#define TILE_ID_SKELETON_TAIL            103
#define TILE_ID_SKELETON_SPINE_WEST      104
#define TILE_ID_SKELETON_SPINE_EAST      105
#define TILE_ID_SKELETON_SKULL           107
#define TILE_ID_INVISIBLE_BLOCKER        355
#define TILE_ID_WATER_SHORE_NORTHWEST    374
#define TILE_ID_WATER_SHORE_NORTH        375
#define TILE_ID_WATER_SHORE_NORTHEAST    376
#define TILE_ID_WATER_SHORE_WEST         380
#define TILE_ID_WATER_SHORE_EAST         381
#define TILE_ID_WATER_INNER_NORTHWEST    382
#define TILE_ID_WATER_INNER_NORTHEAST    383
#define TILE_ID_WATER_INNER_SOUTHWEST    384
#define TILE_ID_WATER_INNER_SOUTHEAST    385
#define TILE_ID_WATER_1                 386
#define TILE_ID_WATER_2                 387
#define TILE_ID_WATER_POOL              388
#define TILE_ID_WATER_ISLAND            389
#define TILE_ID_WATER_POOL_SMALL        390
#define TILE_ID_METAL_STEPS             625
#define TILE_ID_METAL_STEPS_GRATE       626
#define TILE_ID_RIVER_CURVE_1           838
#define TILE_ID_RIVER_CURVE_2           839
#define TILE_ID_RIVER_CURVE_3           840
#define TILE_ID_RIVER_CURVE_4           841
#define TILE_ID_RIVER_CURVE_5           842
#define TILE_ID_RIVER_CURVE_6           843
#define TILE_ID_RIVER_BANK_NORTHWEST    844
#define TILE_ID_RIVER_BANK_NORTHEAST    845
#define TILE_ID_RIVER_BANK_WEST         846
#define TILE_ID_RIVER_BANK_EAST         847
#define TILE_ID_RIVER_BANK_NORTH        848
#define TILE_ID_RIVER_BANK_SOUTH        849
#define TILE_ID_RIVER_JUNCTION_1        850
#define TILE_ID_RIVER_JUNCTION_2        851
#define TILE_ID_RIVER_JUNCTION_3        852
#define TILE_ID_RIVER_JUNCTION_4        853
#define TILE_ID_RIVER_REEDS             854
#define TILE_ID_SWAMP_BANK_DIAGONAL     855
#define TILE_ID_SWAMP_WATER             918
#define TILE_ID_SWAMP_BANK_NORTHEAST    919
#define TILE_ID_SWAMP_BANK_NORTH        920
#define TILE_ID_SWAMP_BANK_WEST         923
#define TILE_ID_SWAMP_BANK_EAST         925
#define TILE_ID_SWAMP_BANK_SOUTHEAST    926
#define TILE_ID_SWAMP_BANK_SOUTH        927
#define TILE_ID_SWAMP_BANK_SOUTHWEST    928
#define TILE_ID_SWAMP_REEDS_EAST        929
#define TILE_ID_SWAMP_REEDS_WEST        930
#define TILE_ID_SWAMP_GRASS_ISLAND      931
#define TILE_ID_SWAMP_LOG               932
#define TILE_ID_ICE_CRACK_LARGE         1021
#define TILE_ID_ICE_SPECKLED            1147
#define TILE_ID_ICE_CRACKED             1148
#define TILE_ID_ICE_BROKEN              1149
#define TILE_ID_ICE_CRACK_FINE          1150
#define TILE_ID_ICE_SHARDS_1            1151
#define TILE_ID_ICE_SHARDS_2            1152
#define TILE_ID_ICE_SHARDS_3            1153
#define TILE_ID_ICE_SHARDS_4            1154
#define TILE_ID_ICE_SHARDS_5            1155
#define TILE_ID_ICE_SHARDS_6            1156
#define TILE_ID_ICE_SHARDS_7            1157
#define TILE_ID_ICE_SHARDS_8            1158
#define TILE_ID_METAL_STEPS_LIGHTS      1341
#define TILE_ID_MOON_CRATER             1856

// Scenery and character frames recognized by the R2-D2 scanner.
#define TILE_ID_CRATE_TAN                  16
#define TILE_ID_DOOR_CAVE_METAL            70
#define TILE_ID_DOOR_CAVE_STONE            71
#define TILE_ID_DOOR_CAVE_RUBBLE           72
#define TILE_ID_DOOR_WOOD_PANEL            73
#define TILE_ID_DOOR_HAZARD_STRIPES        74
#define TILE_ID_DOOR_RED_PANELS            75
#define TILE_ID_DOOR_RED_BRACE             76
#define TILE_ID_DOOR_ARCHED_GRAY           145
#define TILE_ID_DOOR_RED_INSET             149
#define TILE_ID_DOOR_GRAY_BRACE            152
#define TILE_ID_DOOR_RED_SLATS             153
#define TILE_ID_DOOR_GRAY_RED_SWITCH       220
#define TILE_ID_DOOR_GRAY_PANELS           221
#define TILE_ID_DOOR_CAVE_BARS             223
#define TILE_ID_HUT_DOOR_PANEL             231
#define TILE_ID_HUT_DOOR                   232
#define TILE_ID_DOOR_ARCHED_METAL          233
#define TILE_ID_CRATE_GRATED               258
#define TILE_ID_ROUND_HATCH                350
#define TILE_ID_TELEPORT_INACTIVE          536
#define TILE_ID_TELEPORT_ACTIVE            537
#define TILE_ID_DOOR_RED_FRAME_CROSS       582
#define TILE_ID_DOOR_RED_FRAME_PANEL       584
#define TILE_ID_DOOR_RED_FRAME_BRACE       586
#define TILE_ID_DOOR_RED_FRAME_BARS        588
#define TILE_ID_CRATE_HAZARD               633
#define TILE_ID_CRATE_GRAY                 635
#define TILE_ID_CRATE_RED                  636
#define TILE_ID_DOOR_SNOW_WHITE            702
#define TILE_ID_ROUND_DOUBLE_DOOR          709
#define TILE_ID_DOOR_ICE_METAL             755
#define TILE_ID_DOOR_ICE_RED_SWITCH        756
#define TILE_ID_DOOR_ICE_HATCH             759
#define TILE_ID_DOOR_ICE_DOUBLE            760
#define TILE_ID_JAWA                       784
#define TILE_ID_DARTH_VADER                788
#define TILE_ID_MEDICAL_DROID              797
#define TILE_ID_DOOR_SNOW_ROUND_1          804
#define TILE_ID_DOOR_SNOW_ROUND_2          806
// Layer-1 footprint beneath the visible layer-2 X-wing tiles.
#define TILE_ID_X_WING_FOOTPRINT_NORTHWEST 952
#define TILE_ID_X_WING_FOOTPRINT_NORTHEAST 953
#define TILE_ID_X_WING_FOOTPRINT_SOUTHWEST 954
#define TILE_ID_X_WING_FOOTPRINT_SOUTHEAST 955
#define TILE_ID_DOOR_HAZARD_RED            983
#define TILE_ID_DOOR_HAZARD_ROUND          984
#define TILE_ID_DOOR_METAL_DIAGONAL        1047
#define TILE_ID_DOOR_HAZARD_DIAGONAL       1048
#define TILE_ID_DOOR_SNOW_ARCHED           1081
#define TILE_ID_DOOR_GREEN_TRIANGLE        1112
#define TILE_ID_DOOR_HAZARD_SPIRAL         1120
#define TILE_ID_ICE_CHEST                  1165
#define TILE_ID_DOOR_SNOW_ARCHED_SWITCH    1259
#define TILE_ID_JAWA_NORTH                 1418
#define TILE_ID_DOOR_WOOD_SLATS            1461
#define TILE_ID_DOOR_WOOD_SLATS_LATCH      1462
#define TILE_ID_DOOR_WOOD_PLANKS           1472
#define TILE_ID_DOOR_WOOD_PLANKS_LATCH     1473
#define TILE_ID_CAVE_DOOR_MOSS             1536
#define TILE_ID_CAVE_DOOR_STEPS            1539
#define TILE_ID_DOOR_METAL_RED_LIGHTS      1544
#define TILE_ID_EWOK                       1605
#define TILE_ID_EWOK_NORTH                 1606
#define TILE_ID_EWOK_WEST                  1615
#define TILE_ID_EWOK_EAST                  1616
#define TILE_ID_JAWA_EAST                  1763
#define TILE_ID_JAWA_WEST                  1764
#define TILE_ID_STORAGE_CABINET_YELLOW     1765
#define TILE_ID_TOOL_DROID                 1768
#define TILE_ID_R2_UNIT_EAST               1774
#define TILE_ID_R2_UNIT_WEST               1775
#define TILE_ID_R2_UNIT_SOUTH              1776
#define TILE_ID_R2_UNIT_NORTH              1777
#define TILE_ID_DARTH_VADER_WEST           1916
#define TILE_ID_DARTH_VADER_NORTH          1917
#define TILE_ID_DARTH_VADER_EAST           1918

namespace oda::yoda
{
class Tile : public CObject
{
  public:
    Tile();
    ~Tile();

    unsigned char pixels[TILE_PIXEL_SIZE * TILE_PIXEL_SIZE];
    ULONG flags;
    CString name;
    short recordWord; // Spanish grammatical gender: 1 selects feminine forms.
};

// Low bits identify drawing/storage categories; draggable modifies objects.
#define TILE_FLAG_TRANSPARENT 0x0001
#define TILE_FLAG_FLOOR 0x0002
#define TILE_FLAG_OBJECT 0x0004
#define TILE_FLAG_DRAGGABLE 0x0008
#define TILE_FLAG_ROOF 0x0010
#define TILE_FLAG_MAP 0x0020
#define TILE_FLAG_WEAPON 0x0040
#define TILE_FLAG_ITEM 0x0080
#define TILE_FLAG_CHARACTER 0x0100

// High bits are category-dependent, not one shared set of properties.
// Ground cells with this bit are excluded by NPC movement.
#define TILE_FLAG_FLOOR_NO_NPC 0x00010000UL
#define TILE_FLAG_CHARACTER_PLAYER 0x00010000L
#define TILE_FLAG_CHARACTER_ENEMY 0x00020000L
#define TILE_FLAG_CHARACTER_NPC 0x00040000L

// Key-type items are retained after use, including the original tool exceptions.
#define TILE_FLAG_ITEM_KEY 0x00010000L
#define TILE_FLAG_ITEM_TOOL 0x00020000L
#define TILE_FLAG_ITEM_PART 0x00040000L
#define TILE_FLAG_ITEM_VALUABLE 0x00080000L
#define TILE_FLAG_ITEM_LOCATOR 0x00100000L
#define TILE_FLAG_ITEM_HARMFUL 0x00200000L
#define TILE_FLAG_ITEM_HEALING 0x00400000L

// Same families as Indy: Blaster, Rifle/Detonator, Lightsaber, and the Force.
#define TILE_FLAG_WEAPON_HANDGUN 0x00010000L
#define TILE_FLAG_WEAPON_PROJECTILE 0x00020000L
#define TILE_FLAG_WEAPON_BLADE 0x00040000L
#define TILE_FLAG_WEAPON_SPECIAL 0x00080000L

// Stored map attributes are independent of MAP_ICON_* cache-slot numbers.
#define TILE_FLAG_MAP_PLAIN 0x00010000UL
#define TILE_FLAG_MAP_TOWN 0x00020000UL
#define TILE_FLAG_MAP_QUEST 0x00040000UL
#define TILE_FLAG_MAP_QUEST_DONE 0x00080000UL
#define TILE_FLAG_MAP_GATEWAY 0x00100000UL
#define TILE_FLAG_MAP_GATEWAY_DONE 0x00200000UL
#define TILE_FLAG_MAP_BLOCKADE_NORTH 0x00400000UL
#define TILE_FLAG_MAP_BLOCKADE_SOUTH 0x00800000UL
#define TILE_FLAG_MAP_BLOCKADE_WEST 0x01000000UL
#define TILE_FLAG_MAP_BLOCKADE_EAST 0x02000000UL
#define TILE_FLAG_MAP_BLOCKADE_NORTH_DONE 0x04000000UL
#define TILE_FLAG_MAP_BLOCKADE_SOUTH_DONE 0x08000000UL
#define TILE_FLAG_MAP_BLOCKADE_WEST_DONE 0x10000000UL
#define TILE_FLAG_MAP_BLOCKADE_EAST_DONE 0x20000000UL
#define TILE_FLAG_MAP_GOAL 0x40000000UL
#define TILE_FLAG_MAP_PLAYER 0x80000000UL

// An any-bit pickup mask versus an exact full attribute word.
#define TILE_MASK_ITEM_OR_LOCATOR 0x00100080UL
#define TILE_FLAGS_LOCATOR_ITEM 0x00100081L

} // namespace oda::yoda
#endif
