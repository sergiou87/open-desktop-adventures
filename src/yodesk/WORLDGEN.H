// Origin: none (shared declarations)
#ifndef WORLDGEN_H
#define WORLDGEN_H

#include <afxwin.h>

// Method-only receiver view; no storage or instance is supplied.
class CWordArray;
namespace oda::yoda
{
class Zone;

class WorldGenerator
{
  public:
    int setUseId(short zoneIndex, short id);
    int setupGoalZone(short zoneIndex, short selectionIndex, short outputIndex, short auxiliary,
                      short unused);
    int configureUseZone(short zoneIndex, short selectionIndex, short auxiliary,
                         short useQuestList);
    int assignRequiredTile(short zoneIndex, int recordIndex, short auxiliary, short id,
                           int useOutput);
    int setAwardId(short zoneIndex, short recordIndex, short auxiliary, short id);
    int setupTradeZone(short zoneIndex, short selectionIndex, short auxiliary, short useQuestList);
    int placeZoneChain(short zoneIndex, short tileId, short auxiliary);
    int placeZoneObject(short zoneIndex, short auxiliary, int useOutput);
    void writeWorldOregonHistory();
    int selectRecord(short requiredId, short unusedNextId, short zoneType,
                     int unusedFirstSelection);
    short generateZone(short zoneType, short selectionIndex, short outputIndex, short requiredId,
                       short outputId, short placementDepth, short useQuestList);
    int generateWorld(LONG seed);
    int planGridZones(short *grid);
    void prepareWorldRecords();
    void finishWorldRecords();
    int getReqId(short zoneIndex, short mode, int useOutput);
    int containsId(int id);
    void shuffleRecords(CWordArray *values);
    int findGridCell(short maxDepth, short *grid, int *outColumn, int *outRow);

  private:
    WorldGenerator();
};

} // namespace oda::yoda
#endif
