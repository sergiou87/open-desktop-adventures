// Origin: none (shared declarations)
#ifndef WORLD_H
#define WORLD_H

#include <afx.h>

namespace oda::yoda
{
class Tile;

class InventoryEntry : public CObject
{
  public:
    Tile *tile;
    CString name;

    InventoryEntry();
    InventoryEntry(Tile *pTile, const char *pszName);
    ~InventoryEntry();
};

} // namespace oda::yoda
#endif
