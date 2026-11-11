// Origin: none (shared declarations)
#ifndef MAPCELL_H
#define MAPCELL_H

#include <afxwin.h>

namespace oda::yoda
{
class MapCell : public CObject
{
  public:
    MapCell();
    ~MapCell();

    short zoneId;
    int type;
    short questStep;
    short alternateQuestStep;
    short requiredTileId;
    short alternateRequiredTileId;
    short rewardTileId;
    short alternateRewardTileId;
    short interactionTileId;
    int visited;
    int field20;
    int objectiveComplete;
    int rewardComplete; // May precede inventory pickup.
    int field2C;
    short questSource;
};

} // namespace oda::yoda
#endif
