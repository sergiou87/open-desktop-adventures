// Origin: none (shared declarations)
#ifndef PUZZLE_H
#define PUZZLE_H

#include <afxwin.h>
#include "GAMESIZE.H"

class Puzzle : public CObject {
public:
    unsigned long type;
    unsigned long flags;
    unsigned long recordData; // Serialized Yoda field; meaning not yet recovered.
    short id;
    short secondId;          // Second serialized ID; role not yet recovered.
    short value;
    CString requestText;
    CString completionText;
    CString objectiveText;
    CString briefingText;
    CString extraText;

    Puzzle();
    ~Puzzle();
    void read(CFile* file);
};

// Serialized Puzzle::type values, distinct from zone kinds and selector modes.
#define PUZZLE_TYPE_USE      0UL
#define PUZZLE_TYPE_TRADE    1UL
#define PUZZLE_TYPE_GOAL     2UL
#define PUZZLE_TYPE_FINAL    3UL

// Final-mission indexes in CDeskcppDoc::puzzles, not Puzzle::id tile IDs.
#define PUZZLE_INDEX_FREE_FALCON             85
#define PUZZLE_INDEX_RESCUE_HAN              115
#define PUZZLE_INDEX_RECOVER_SITH_AMULET     185
#define PUZZLE_INDEX_FIND_ADEGAN_CRYSTAL     199
#define PUZZLE_INDEX_REBUILD_THREEPIO        201
#define PUZZLE_INDEX_RESCUE_GENERAL_MARUTZ   103
#define PUZZLE_INDEX_DESTROY_DROID_FACTORY   108
#define PUZZLE_INDEX_WARN_REBELS             135
#define PUZZLE_INDEX_RESCUE_YODA             189
#define PUZZLE_INDEX_CLONING_MACHINE         197
#define PUZZLE_INDEX_FIND_LEIA               131
#define PUZZLE_INDEX_RECOVER_BATTLE_CODE     132
#define PUZZLE_INDEX_DESTROY_RELAY_STATION   133
#define PUZZLE_INDEX_DESTROY_BATTLE_STATION  134
#define PUZZLE_INDEX_RECOVER_EWOK_LANTERN    198

#endif
