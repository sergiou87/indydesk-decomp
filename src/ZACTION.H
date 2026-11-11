#ifndef ZACTION_H
#define ZACTION_H

#include <afxwin.h>
#include <afxcoll.h>
class ActionCommand;
class ZoneAction;
class ActionCondition;
#include "GAMESIZE.H"

// Script records carry a 16-bit opcode and five 16-bit operands. Commands
// may also contain text; conditions do not.
//
// One instruction of a zone action script.
class ActionCommand : public CObject {
public:
    int opcode;             // ZCMD_*; separate from the ZCOND_* table.
    int operands[ACTION_OPERAND_COUNT];
    CString text;

    ActionCommand();
    ~ActionCommand();
    void read(CFile* file);
};

// Zone action script: owned conditions followed by owned commands.
// state is saved separately from the script's immutable instruction data.
class ZoneAction : public CObject {
public:
    CObArray conditions;
    CObArray commands;
    int state;

    ZoneAction();
    ~ZoneAction();
    void read(CFile* file);
};

// One test of a zone action script.
class ActionCondition : public CObject {
public:
    int opcode;             // ZCOND_*; command opcodes use a separate table.
    int operands[ACTION_OPERAND_COUNT];

    ActionCondition();
    ~ActionCondition();
    void read(CFile* file);
};

#define ZCOND_CLICK_TILE            0
#define ZCOND_STAND_ON_TILE         1
#define ZCOND_BUMP_TILE             2
#define ZCOND_USE_ITEM              3
#define ZCOND_FIRST_ENTER           4
#define ZCOND_ENTER                 5
#define ZCOND_COUNTER_IS            6
// Diagnostic only: a negative operand traces but does not fail the condition.
#define ZCOND_DEBUG_NONNEGATIVE     7
#define ZCOND_GAME_LOST             8
#define ZCOND_GAME_WON              9
#define ZCOND_HAS_ITEM              10
#define ZCOND_RANDOM_READY          11
#define ZCOND_RANDOM_GREATER        12
#define ZCOND_RANDOM_IS             13
#define ZCOND_RANDOM_LESS           14
#define ZCOND_REWARD_COMPLETE       15
#define ZCOND_ZONE_READY            16
#define ZCOND_ENTITY_DEAD           17
#define ZCOND_ALL_ENTITIES_DEAD     18
#define ZCOND_TILE_IS               19
#define ZCOND_REQUIRED_ITEM_IS      20
#define ZCOND_GOAL_ITEM_IS          21
#define ZCOND_HEALTH_LESS           22

#define ZCMD_SET_TILE                0
#define ZCMD_MOVE_TILE               1
#define ZCMD_REMOVE_TILE             2
#define ZCMD_ENABLE_HOTSPOT          3
#define ZCMD_DISABLE_HOTSPOT         4
#define ZCMD_SPEAK_ACTOR             5
#define ZCMD_WAIT                    6
// Distinct serialized commands with empty handlers; original roles unknown.
#define ZCMD_NO_OP                   7
#define ZCMD_NO_OP_ALT               8
#define ZCMD_SET_COUNTER             9
#define ZCMD_ADD_COUNTER            10
#define ZCMD_PLAY_SOUND             11
#define ZCMD_PRESENT                12
#define ZCMD_RANDOMIZE              13
#define ZCMD_HIDE_ACTOR             14
#define ZCMD_SHOW_ACTOR             15
#define ZCMD_DRAW_TILE              16
#define ZCMD_REDRAW_CELL            17
#define ZCMD_SET_ACTOR_POSITION     18
#define ZCMD_REDRAW_RECT            19
#define ZCMD_REDRAW_VIEW            20
#define ZCMD_DISABLE_ACTION         21
#define ZCMD_ENABLE_ENTITY          22
#define ZCMD_DISABLE_ENTITY         23
#define ZCMD_ENABLE_ALL_ENTITIES    24
#define ZCMD_DISABLE_ALL_ENTITIES   25
#define ZCMD_WALK_ACTOR             26
#define ZCMD_WIN_GAME               27
#define ZCMD_SPEAK_AT               28
#define ZCMD_ADD_ITEM               29
#define ZCMD_PICKUP_ITEM            30
#define ZCMD_LOSE_GAME              31
#define ZCMD_REMOVE_ITEM            32
#define ZCMD_COMPLETE_OBJECTIVE     33
#define ZCMD_CHANGE_ZONE            34
// Sets the sound-result bit; does not stop or start playback.
#define ZCMD_SUPPRESS_DEFAULT_SOUND 35

#endif
