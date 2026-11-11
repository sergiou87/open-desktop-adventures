#ifndef MAPCELL_H
#define MAPCELL_H

#include <afxwin.h>

class MapCell : public CObject
{
  public:
    MapCell();
    ~MapCell();

    SHORT zoneId;
    SHORT type;
    SHORT questStep;
    SHORT requiredTileId;
    SHORT rewardTileId;
    SHORT interactionTileId;
    SHORT visited;
    SHORT objectiveComplete;
    SHORT rewardComplete; // May precede inventory pickup.
};

#endif
