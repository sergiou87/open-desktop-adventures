// Origin: none (shared declarations)
#ifndef WORLD_H
#define WORLD_H

#include <afx.h>

// Retained compatibility declarations; grid methods belong to CDeskcppDoc.
class GameWorldState {};

// Six existing reservations plus the recovered size header retain the retired
// empty class's seven C1 serials in consumer units. No code or storage is emitted.
extern int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02,
    symbolPhaseLocal03, symbolPhaseLocal04, symbolPhaseLocal05;

class GameWorldLinks {};

class Tile;

class InventoryEntry : public CObject {
public:
    Tile *tile;
    CString name;

    InventoryEntry();
    InventoryEntry(Tile *pTile, const char *pszName);
    ~InventoryEntry();
};

#endif
