#ifndef QUEUEDID_H
#define QUEUEDID_H

#include <afx.h>

// Generation placement record: tile ID and maximum ring depth.
// Shared by pending requests and the assigned-item ledger.
class ItemPlacement : public CObject {
public:
    int tileId;
    int maxRingDepth;

    ItemPlacement(int itemId, int ringDepthLimit);
    ~ItemPlacement();
};

#endif
