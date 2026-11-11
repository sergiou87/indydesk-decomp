#ifndef IMPORT_PROBE_H
#define IMPORT_PROBE_H

#include "RENDER.H"
#include "BMPLIFE.H"

#pragma pack(1)

// Partial application views only; never instantiate these as runtime objects.
class RoomTileReader {
public:
    void read(CFile *file);
};

// Historical split flag view: flagsHighWord is the high word of the tile's
// DWORD flags. This is not a second independently owned resource object.

#pragma pack()

#endif
