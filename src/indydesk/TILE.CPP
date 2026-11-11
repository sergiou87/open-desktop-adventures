#include "TILE.H"

Tile::Tile()
{
    flags = 0;
    name = "";
#if _SPANISH
    gender = 0;
#endif
}

Tile::~Tile() {}
