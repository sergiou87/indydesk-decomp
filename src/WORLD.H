#ifndef CALLS_PROBE_H
#define CALLS_PROBE_H

#include "GAME.H"

class CDeskcppDoc;
class Zone;
class ZoneHotspot;
#include <stddef.h>
#include <stdlib.h>
#include <time.h>

#pragma pack(1)

// Inventory entry (0x10 bytes, CObject-derived in the original): +4 tile
// resource, +8 name copied from the tile.
class InventoryEntry : public CObject {
public:
    Tile *tile;
    CString name;

    InventoryEntry();
    InventoryEntry(Tile *pTile, const char *pszName);
    ~InventoryEntry();
};

#pragma pack()

#endif
