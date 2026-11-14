#ifndef BATCH_PROBE_H
#define BATCH_PROBE_H

// Keep the supplied release class/vtable declarations without application-global
// inline bodies. Collection definitions are supplied where their accessors run.
#include <afx.h>
#undef _AFX_ENABLE_INLINES
#include <afxwin.h>
#include <stddef.h>
#include "GAMESIZE.H"

// Weapon records store their inventory tile in this frame-table slot.
#define ANIMATION_SLOT_WEAPON_TILE 7

class CObArray;
class Tile;

// Directional frame table loaded from the animation chunks. Frame selectors
// return borrowed tile resources; the resource table owns those tiles.
class ActorAnimation : public CObject
{
  public:
    SHORT slots[ANIMATION_TILE_COUNT];
    SHORT rawWord;       // Unclassified first animation-file scalar.
    SHORT aiStyle;       // Entity movement behavior, 1..6.
    SHORT nEffect;       // Secondary animation ID, or sound ID on effect/weapon records.
    SHORT nHealth;       // Total damage that removes an entity, not remaining health.
    SHORT currentTileId; // Tile ID selected by selectDirectionFrame.
    SHORT damage;

    ActorAnimation();
    ~ActorAnimation();
    void initialize(int dataVal, int behavior);
    void read(CFile *file);
    Tile *selectBaseFrame(int dy, int dx, CObArray *resources);
    Tile *selectDirectionFrame(int dy, int dx, CObArray *resources, int mode);
    Tile *selectFrame(int mode, int dy, int dx, int frame, CObArray *resources);
};

#endif
