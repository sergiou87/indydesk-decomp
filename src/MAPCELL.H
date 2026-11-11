#ifndef MAPCELL_H
#define MAPCELL_H

#include <afxwin.h>

#pragma pack(1)

class MapCell : public CObject {
public:
    MapCell();
    ~MapCell();

    int zoneId;
    int type;
    int questStep;
    int requiredTileId;
    int rewardTileId;
    int interactionTileId;
    int visited;
    int objectiveComplete;
    int rewardComplete;      // May precede inventory pickup.
};

#pragma pack()

#endif
