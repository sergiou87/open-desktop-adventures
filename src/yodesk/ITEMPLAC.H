// Origin: none (shared declarations)
#ifndef QUEUEDID_H
#define QUEUEDID_H

#include <afx.h>

// Shared by pending placement requests and the assigned-item ledger.
class ItemPlacement : public CObject
{
  public:
    short tileId;
    short maxRingDepth;

    ItemPlacement();
    ItemPlacement(short itemId, short ringDepthLimit);
    ~ItemPlacement();
};

#endif
