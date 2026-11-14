// Origin: none (shared declarations)
#ifndef ANIM_H
#define ANIM_H

#include <afxwin.h>
#include <afxcoll.h>
#include <stddef.h>
#include "GAMESIZE.H"

// Weapon records store their inventory tile in this frame-table slot.
#define ANIMATION_SLOT_WEAPON_TILE 7

namespace oda::yoda
{
enum {
    AnimationTileCount = ANIMATION_TILE_COUNT,
    AnimationDirectionCount = ANIMATION_DIRECTION_COUNT
};

class Tile;

class ActorAnimation : public CObject
{
  public:
    short slots[AnimationTileCount];
    short rawWord;
    short aiStyle;
    short nEffect;
    short nHealth;
    short currentTileId;
    short damage;
    // Yoda record extensions; their full meanings are not yet established.
    short recordWord;
    DWORD recordData;
    short runtimeWord;

    ActorAnimation();
    ~ActorAnimation();
    void initialize(short dataVal, short behavior, short extraWord, DWORD extraData);
    void read(CFile *file);
    Tile *selectBaseFrame(int dy, int dx, CObArray *resources);
    Tile *selectDirectionFrame(int dy, int dx, CObArray *resources, int mode);
    Tile *selectFrame(int mode, int dy, int dx, int frame, CObArray *resources);
};

} // namespace oda::yoda
#endif
