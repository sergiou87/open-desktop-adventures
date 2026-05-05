// Origin: none (shared declarations)
#ifndef ZACTION_H
#define ZACTION_H

#include <afxwin.h>
#include <afxcoll.h>
#include "GAMESIZE.H"

// Disk opcodes and operands are signed words; runtime values are Win32 ints.
class ActionCommand : public CObject {
public:
    int opcode;             // ZCMD_*; separate from the ZCOND_* table.
    int operands[ACTION_OPERAND_COUNT];
    CString text;

    ActionCommand();
    ~ActionCommand();
    void read(CFile* file);
};

class ZoneAction : public CObject {
public:
    CObArray conditions;
    CObArray commands;
    int state;

    ZoneAction();
    ~ZoneAction();
    // Primary379 excludes both compiler resumes/EH; whole native572 is measured.
    void read(CFile* file);
};

class ActionCondition : public CObject {
public:
    int opcode;             // ZCOND_*; command opcodes use a separate table.
    int operands[ACTION_OPERAND_COUNT];

    ActionCondition();
    ~ActionCondition();
    void read(CFile* file);
};

#define ZCOND_FIRST_ENTER           0
#define ZCOND_ENTER                 1
#define ZCOND_BUMP_TILE             2
#define ZCOND_USE_ITEM              3
#define ZCOND_STAND_ON_TILE         4
#define ZCOND_COUNTER_IS            5
#define ZCOND_RANDOM_IS             6
#define ZCOND_RANDOM_GREATER        7
#define ZCOND_RANDOM_LESS           8
#define ZCOND_ZONE_READY            9
#define ZCOND_TILE_IS               10
#define ZCOND_ENTITY_DEAD           11
#define ZCOND_ALL_ENTITIES_DEAD     12
#define ZCOND_HAS_ITEM              13
#define ZCOND_REQUIRED_ITEM_IS      14
#define ZCOND_GOAL_ITEM_IS          15
#define ZCOND_REWARD_COMPLETE       16
#define ZCOND_GAME_LOST             17
#define ZCOND_GAME_WON              18
#define ZCOND_HEALTH_LESS           19
#define ZCOND_HEALTH_GREATER        20
#define ZCOND_REWARD_ITEM_IS        22
#define ZCOND_WRONG_ITEM            23
#define ZCOND_ACTOR_AT              24
#define ZCOND_COUNTER2_IS           25
#define ZCOND_COUNTER2_LESS         26
#define ZCOND_COUNTER2_GREATER      27
#define ZCOND_WINS_IS               28
#define ZCOND_QUEST_ITEM_AT         29
#define ZCOND_HAS_REQUIRED_ITEM     30
#define ZCOND_COUNTER_IS_NOT        31
#define ZCOND_RANDOM_IS_NOT         32
#define ZCOND_COUNTER2_IS_NOT       33
// Separate serialized opcode, identical tile-test handler.
#define ZCOND_TILE_IS_ALT           34
#define ZCOND_WINS_GREATER          35

#define ZCMD_SET_TILE                0
#define ZCMD_REMOVE_TILE             1
#define ZCMD_MOVE_TILE               2
#define ZCMD_DRAW_TILE               3
#define ZCMD_SPEAK_ACTOR             4
#define ZCMD_SPEAK_AT                5
#define ZCMD_REDRAW_CELL             6
#define ZCMD_REDRAW_RECT             7
#define ZCMD_PRESENT                 8
#define ZCMD_WAIT                    9
#define ZCMD_PLAY_SOUND             10
// Sets the sound-result bit; does not stop or start playback.
#define ZCMD_SUPPRESS_DEFAULT_SOUND 11
#define ZCMD_RANDOMIZE              12
#define ZCMD_SET_COUNTER            13
#define ZCMD_ADD_COUNTER            14
// Separate serialized opcode, identical tile-setting handler.
#define ZCMD_SET_TILE_ALT           15
#define ZCMD_HIDE_ACTOR             16
#define ZCMD_SHOW_ACTOR             17
#define ZCMD_SET_ACTOR_POSITION     18
#define ZCMD_WALK_ACTOR             19
#define ZCMD_DISABLE_ACTION         20
#define ZCMD_ENABLE_HOTSPOT         21
#define ZCMD_DISABLE_HOTSPOT        22
#define ZCMD_ENABLE_ENTITY          23
#define ZCMD_DISABLE_ENTITY         24
#define ZCMD_ENABLE_ALL_ENTITIES    25
#define ZCMD_DISABLE_ALL_ENTITIES   26
#define ZCMD_PICKUP_ITEM            27
#define ZCMD_ADD_ITEM               28
#define ZCMD_REMOVE_ITEM            29
#define ZCMD_COMPLETE_OBJECTIVE     30
#define ZCMD_WIN_GAME               31
#define ZCMD_LOSE_GAME              32
#define ZCMD_CHANGE_ZONE            33
#define ZCMD_SET_COUNTER2           34
#define ZCMD_ADD_COUNTER2           35
#define ZCMD_SET_RANDOM             36
#define ZCMD_ADJUST_HEALTH          37

#endif
