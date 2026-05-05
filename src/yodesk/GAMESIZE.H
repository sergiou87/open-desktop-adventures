#ifndef GAMESIZE_H
#define GAMESIZE_H

// Fixed engine and file-format sizes, not runtime tuning options.
#define WORLD_GRID_SIZE              10
#define WORLD_GRID_LAST              9
#define WORLD_GRID_INNER_LAST        8
#define TILE_PIXEL_SIZE                    32
#define SCREEN_GRID_SIZE             9
#define VIEWPORT_SIZE                288
#define VIEWPORT_SIZE_LONG           288L
#define ZONE_BITMAP_SIZE             576
#define MAP_CELL_SIZE                28
#define MAP_MARGIN                   4
#define MAP_DRAW_LIMIT               284
#define TILE_PIXEL_COUNT             1024
// Preserve the original typed arithmetic shared with the Win16 engine.
#define TILE_PIXEL_COUNT_LONG        1024L
#define BITS_PER_BYTE                8
#define ZONE_MAX_SIZE                18
#define ZONE_LAYER_COUNT             3
#define ZONE_STATE_COUNT             4
#define DIB_COLOR_COUNT              256
#define DIB_BIT_COUNT                8
#define ANIMATION_TILE_COUNT         24
#define ANIMATION_DIRECTION_COUNT    8
#define CITY_ZONE_COUNT              4
#define ENTITY_PAIR_COUNT            4

#define ACTION_OPERAND_COUNT         5
#define ACTION_CONDITION_WORDS       7
#define ACTION_COMMAND_WORDS         6
#if _SPANISH
#define ACTION_TEXT_BUFFER_SIZE      2049
#else
#define ACTION_TEXT_BUFFER_SIZE      2048
#endif
#define PUZZLE_TEXT_BUFFER_SIZE      2048
#define SAVE_HEADER_BUFFER_SIZE      10
#define TILE_NAME_SIZE               24

// These ranges coincide in Yoda but have separate meanings in Indy.
#define SOUND_SLOT_COUNT             64
#define WAVE_SLOT_COUNT              64
#define WAVE_PRELOAD_COUNT           64
#define SOUND_PATH_BUFFER_SIZE       128
#define SOUND_NAME_BUFFER_SIZE       16
#define SOUND_BASENAME_BUFFER_SIZE   10
#define SOUND_EXTENSION_BUFFER_SIZE  6

#endif
