// Seeded world generation and ring-limited placement.
// Included by DESKDOC.CPP in translation-unit order.

#include "RUNTIME.H"
#include "DESKVIEW.H"
#include <stdlib.h>
#include <time.h>

// GAME.H disables MFC inlines before afxcoll.h is seen; the original inlines
// the CWordArray/CObArray accessors (GetSize, operator[], Add, RemoveAll).
#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif


#define CLEAR_WORLD() \
    this->questIds.RemoveAll(); \
    this->awardIds.RemoveAll(); \
    this->goalLog.RemoveAll(); \
    j = this->objects.GetSize(); \
    for (i = 0; i < j; i++) \
        delete this->objects[i]; \
    this->objects.RemoveAll(); \
    j = this->itemLedger.GetSize(); \
    for (i = 0; i < j; i++) \
        delete this->itemLedger[i]; \
    this->itemLedger.RemoveAll(); \
    this->usedRecs.RemoveAll(); \
    this->excludedZones.RemoveAll()

// Build map topology, link the puzzle chain, then place queued and filler zones.
// Return zero when the caller must retry with a new seed.
int CDeskcppDoc::generateWorld(long seed)
{
    POSITION pos;
    CDeskcppView *view;
    int mapCodes[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    int selectionOrder[WORLD_GRID_SIZE][WORLD_GRID_SIZE];
    int extraLimit, limitB;
    int extraCount, countB, countA;
    int startX, startY;
    int x, y;
    int i, j, k, zoneCount;
    int minRing2, maxRing2, minRing3, maxRing3, minRing4, maxRing4, minRing5, maxRing5;
    int requestedCells, remainingCells;
    int placementAttempts, placementFinished;
    int horizontalEdge, verticalEdge, dx, dy;
    int selectionCount, finalRecordIndex, oldExcludedCount;
    int zoneIndex, pairedZoneIndex, linkedZoneIndex, borderCellFound, column, row;
    Zone *zone;
    ZoneHotspot *object;
    int puzzleIndex, selectionPlaced, handled, zoneType;
    int px, py;
    int objectIndex;
    int selectionCellFound;
    int value, n, zoneId, selectionIndex;

    pos = this->GetFirstViewPosition();
    view = NULL;
    if (pos != NULL)
        view = (CDeskcppView *)this->GetNextView(pos);
    view->m_bBusy = 1;

    this->seed = seed;
    this->result = 0;
    this->diffHist.RemoveAll();
    this->scale = 0;
    this->seed = seed;
    srand((unsigned)(seed < 0 ? -seed : seed));

    extraLimit = rand() % 3;
    limitB = rand() % 4;
    rand();
    extraCount = 0;
    countB = 0;
    countA = 0;
    startX = rand() % 2 + 4;
    startY = rand() % 2 + 4;

    for (i = 0; i < WORLD_GRID_SIZE; i++) {
        for (j = 0; j < WORLD_GRID_SIZE; j++) {
            mapCodes[i][j] = WORLD_GRID_EMPTY;
            selectionOrder[i][j] = -1;
            this->worldCells[i][j].zoneId = -1;
            this->worldCells[i][j].questStep = -1;
            this->worldCells[i][j].rewardTileId = -1;
            this->worldCells[i][j].requiredTileId = -1;
            this->worldCells[i][j].interactionTileId = -1;
            this->worldCells[i][j].visited = 0;
            this->worldCells[i][j].objectiveComplete = 0;
            this->worldCells[i][j].rewardComplete = 0;
        }
    }

    CLEAR_WORLD();

    if (this->questPick < 0) {
        readExcludedZoneHistory();
        readGoalHistory();
    }
    oldExcludedCount = this->excludedZones.GetSize();
    if (this->goalLog.GetSize() == 0)
        this->goalLog.Add(0x86);
    if (this->goalLog.GetSize() > 10)
        this->goalLog.RemoveAt(0, 1);

    // Begin with the central square, then grow successive rings.
    mapCodes[4][4] = WORLD_GRID_NORMAL;
    mapCodes[4][5] = WORLD_GRID_NORMAL;
    mapCodes[5][4] = WORLD_GRID_NORMAL;
    mapCodes[5][5] = WORLD_GRID_NORMAL;

    switch (this->worldSize) {
    default:
        maxRing3 = maxRing2 = 12;
        minRing4 = minRing2 = minRing3 = 6;
        maxRing4 = 11;
        maxRing5 = 11;
        minRing5 = 4;
        break;
    case WORLD_SIZE_SMALL:
        maxRing2 = 8;
        minRing2 = 5;
        maxRing3 = 6;
        minRing3 = 4;
        minRing5 = maxRing5 = minRing4 = maxRing4 = 1;
        break;
    case WORLD_SIZE_LARGE:
        maxRing3 = 14;
        minRing2 = minRing3 = 7;
        maxRing4 = 17;
        minRing4 = 8;
        maxRing5 = maxRing2 = 12;
        minRing5 = 5;
        break;
    }
    countA = 4;

    mapCodes[startY][startX] = WORLD_GRID_START;
    requestedCells = rand() % (maxRing2 - minRing2 + 1) + minRing2;
    requestedCells += limitB + extraLimit;
    if (requestedCells > 12)
        requestedCells = 12;
    this->placeCells(2, requestedCells, &mapCodes[0][0],
        extraLimit, &extraCount, limitB, &countB, &countA);
    this->placeCells(3,
        rand() % (maxRing3 - minRing3 + 1) + minRing3, &mapCodes[0][0],
        extraLimit, &extraCount, limitB, &countB, &countA);
    this->placeCells(4,
        rand() % (maxRing4 - minRing4 + 1) + minRing4, &mapCodes[0][0],
        extraLimit, &extraCount, limitB, &countB, &countA);
    remainingCells = rand() % (maxRing5 - minRing5 + 1) + minRing5;

    // Extend the generated rings to randomly chosen perimeter cells.
    placementFinished = 0;
    placementAttempts = 0;
    do {
        horizontalEdge = 0;
        verticalEdge = 0;
        dy = 0;
        dx = 0;
        if (rand() % 2) {
            x = (rand() % 2) ? 0 : WORLD_GRID_LAST;
            horizontalEdge = 1;
            y = rand() % WORLD_GRID_SIZE;
        } else {
            y = (rand() % 2) ? 0 : WORLD_GRID_LAST;
            verticalEdge = 1;
            x = rand() % WORLD_GRID_SIZE;
        }
        placementAttempts++;
        if (mapCodes[y][x] == WORLD_GRID_EMPTY) {
            if (horizontalEdge) {
                if (x == 0) {
                    if (mapCodes[y][x + 1] != WORLD_GRID_EMPTY && mapCodes[y][x + 1] != WORLD_GRID_RESERVED) {
                        dx = -1;
                        dy = 0;
                    }
                } else if (x == WORLD_GRID_LAST) {
                    if (mapCodes[y][x - 1] != WORLD_GRID_EMPTY && mapCodes[y][x - 1] != WORLD_GRID_RESERVED) {
                        dx = 1;
                        dy = 0;
                    }
                }
            } else if (verticalEdge) {
                if (y == 0) {
                    if (mapCodes[y + 1][x] != WORLD_GRID_EMPTY && mapCodes[y + 1][x] != WORLD_GRID_RESERVED) {
                        dx = 0;
                        dy = -1;
                    }
                } else if (y == WORLD_GRID_LAST) {
                    if (mapCodes[y - 1][x] != WORLD_GRID_EMPTY && mapCodes[y - 1][x] != WORLD_GRID_RESERVED) {
                        dx = 0;
                        dy = 1;
                    }
                }
            }
            if (dx != 0 || dy != 0) {
                switch (mapCodes[y - dy][x - dx]) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    mapCodes[y][x] = WORLD_GRID_NORMAL;
                    countA++;
                    remainingCells--;
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (dx == 0) {
                        if (x > 0)
                            mapCodes[y][x - 1] = WORLD_GRID_RESERVED;
                        if (x < WORLD_GRID_LAST)
                            mapCodes[y][x + 1] = WORLD_GRID_RESERVED;
                    } else if (dy == 0) {
                        if (y > 0)
                            mapCodes[y - 1][x] = WORLD_GRID_RESERVED;
                        if (y < WORLD_GRID_LAST)
                            mapCodes[y + 1][x] = WORLD_GRID_RESERVED;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_WEST:
                    if (dx != -1)
                        break;
                    if (y != 0 && mapCodes[y - 1][x] != WORLD_GRID_EMPTY &&
                        mapCodes[y - 1][x] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    if (y != WORLD_GRID_LAST && mapCodes[y + 1][x] != WORLD_GRID_EMPTY &&
                        mapCodes[y + 1][x] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (y > 0)
                        mapCodes[y - 1][x] = WORLD_GRID_RESERVED;
                    if (y < WORLD_GRID_LAST)
                        mapCodes[y + 1][x] = WORLD_GRID_RESERVED;
                    countA++;
                    remainingCells--;
                    break;
                case WORLD_GRID_BLOCKADE_EAST:
                    if (dx != 1)
                        break;
                    if (y != 0 && mapCodes[y - 1][x] != WORLD_GRID_EMPTY &&
                        mapCodes[y - 1][x] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    if (y != WORLD_GRID_LAST && mapCodes[y + 1][x] != WORLD_GRID_EMPTY &&
                        mapCodes[y + 1][x] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (y > 0)
                        mapCodes[y - 1][x] = WORLD_GRID_RESERVED;
                    if (y < WORLD_GRID_LAST)
                        mapCodes[y + 1][x] = WORLD_GRID_RESERVED;
                    countA++;
                    remainingCells--;
                    break;
                case WORLD_GRID_BLOCKADE_NORTH:
                    if (dy != -1)
                        break;
                    if (x != 0 && mapCodes[y][x - 1] != WORLD_GRID_EMPTY &&
                        mapCodes[y][x - 1] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    if (x != WORLD_GRID_LAST && mapCodes[y][x + 1] != WORLD_GRID_EMPTY &&
                        mapCodes[y][x + 1] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (x > 0)
                        mapCodes[y][x - 1] = WORLD_GRID_RESERVED;
                    if (x < WORLD_GRID_LAST)
                        mapCodes[y][x + 1] = WORLD_GRID_RESERVED;
                    countA++;
                    remainingCells--;
                    break;
                case WORLD_GRID_BLOCKADE_SOUTH:
                    if (dy != 1)
                        break;
                    // Original horizontal accesses use y bounds here, not x bounds.
                    if (y != 0 && mapCodes[y][x - 1] != WORLD_GRID_EMPTY &&
                        mapCodes[y][x - 1] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    if (y != WORLD_GRID_LAST && mapCodes[y][x + 1] != WORLD_GRID_EMPTY &&
                        mapCodes[y][x + 1] <= WORLD_GRID_BLOCKADE_NORTH)
                        break;
                    mapCodes[y][x] = WORLD_GRID_BLOCKADE_PATH;
                    if (x > 0)
                        mapCodes[y][x - 1] = WORLD_GRID_RESERVED;
                    if (x < WORLD_GRID_LAST)
                        mapCodes[y][x + 1] = WORLD_GRID_RESERVED;
                    countA++;
                    remainingCells--;
                    break;
                }
            }
        }
        if (remainingCells <= 0)
            ++placementFinished;
        if (placementAttempts > 400)
            ++placementFinished;
    } while (!placementFinished);

    this->placeEdgeRuns(extraCount, &mapCodes[0][0]);
    zoneCount = this->zones.GetSize();
    for (n = 0; n < zoneCount; n++)
        ((Zone *)this->zones[n])->entered = 0;
    selectionCount = this->adjustGrid(&mapCodes[0][0], &selectionOrder[0][0]);
    if (this->questIds.GetSize() > 0)
        this->questIds.RemoveAll();
    this->questIds.SetSize(selectionCount + 1);

    if (this->questPick >= 0)
        finalRecordIndex = this->questPick;
    else
        finalRecordIndex = this->selectRecord(-1, -1, SELECT_FINAL_RECORD, 0);
    if (finalRecordIndex >= 0) {
        this->questIds[selectionCount] = finalRecordIndex;
        this->goalTile = ((Puzzle *)this->puzzles[finalRecordIndex])->id;
        this->usedRecs.Add(finalRecordIndex);
        this->recordIndex = finalRecordIndex;
        this->goalLog.Add(finalRecordIndex);
        for (i = 0; i < WORLD_GRID_SIZE; i++)
            for (j = 0; j < WORLD_GRID_SIZE; j++)
                this->worldZones[i][j] = NULL;

        // Pair type-6 zones with their linked type-7 zone at an edge endpoint.
        for (i = 0; i < WORLD_GRID_SIZE; i++) {
            for (j = 0; j < WORLD_GRID_SIZE; j++) {
                this->useTileId = -1;
                this->reqTileId = -1;
                this->awardTile = -1;
                if (mapCodes[i][j] == WORLD_GRID_GATEWAY_START && this->worldZones[i][j] == NULL) {
                    pairedZoneIndex = generateZone(ZONE_TYPE_GATEWAY_START, -1, -1, this->cell(j, i));
                    linkedZoneIndex = -1;
                    if (pairedZoneIndex >= 0) {
                        this->worldCells[i][j].zoneId = pairedZoneIndex;
                        this->worldCells[i][j].type = ZONE_TYPE_GATEWAY_START;
                        this->worldCells[i][j].requiredTileId = this->reqTileId;
                        if (linkedZoneIndex < 0) {
                            zone = (Zone *)this->zones[pairedZoneIndex];
                            // The row scratch also holds the bound of this object scan.
                            py = zone->objects.GetSize();
                            for (objectIndex = 0; objectIndex < py; objectIndex++) {
                                object = (ZoneHotspot *)zone->objects[objectIndex];
                                if (object->type == ZOBJ_VEHICLE_TO) {
                                    linkedZoneIndex = object->param;
                                    break;
                                }
                            }
                        }
                        if (linkedZoneIndex >= 0) {
                            borderCellFound = 0;
                            column = 0;
                            row = 0;
                            for (k = 0; k < WORLD_GRID_SIZE; k++) {
                                if (mapCodes[k][0] == WORLD_GRID_GATEWAY_END && this->worldZones[k][0] == NULL) {
                                    row = k;
                                    borderCellFound = 1;
                                    break;
                                }
                            }
                            if (!borderCellFound) {
                                for (k = 0; k < WORLD_GRID_SIZE; k++) {
                                    if (mapCodes[row][k] == WORLD_GRID_GATEWAY_END && this->worldZones[row][k] == NULL) {
                                        column = k;
                                        borderCellFound++;
                                        break;
                                    }
                                }
                            }
                            if (!borderCellFound) {
                                column = WORLD_GRID_LAST;
                                for (k = 0; k < WORLD_GRID_SIZE; k++) {
                                    if (mapCodes[k][WORLD_GRID_LAST] == WORLD_GRID_GATEWAY_END && this->worldZones[k][WORLD_GRID_LAST] == NULL) {
                                        row = k;
                                        borderCellFound++;
                                        break;
                                    }
                                }
                            }
                            if (!borderCellFound) {
                                row = WORLD_GRID_LAST;
                                column = 0;
                                for (k = 0; k < WORLD_GRID_SIZE; k++) {
                                    if (mapCodes[row][k] == WORLD_GRID_GATEWAY_END && this->worldZones[row][k] == NULL) {
                                        column = k;
                                        borderCellFound++;
                                        break;
                                    }
                                }
                            }
                            if (borderCellFound) {
                                if (!this->isZoneExcluded(linkedZoneIndex)) {
                                    this->worldZones[row][column] = (Zone *)this->zones[linkedZoneIndex];
                                    this->worldCells[row][column].zoneId = linkedZoneIndex;
                                    this->worldCells[row][column].type = ZONE_TYPE_GATEWAY_END;
                                    this->worldCells[row][column].requiredTileId = this->reqTileId;
                                    this->worldZones[i][j] = zone;
                                    excludeZone(pairedZoneIndex);
                                    excludeZone(linkedZoneIndex);
                                }
                            } else {
                                removeQueuedId(this->reqTileId);
                                this->worldZones[i][j] = NULL;
                                mapCodes[i][j] = WORLD_GRID_NORMAL;
                                this->worldCells[i][j].zoneId = -1;
                                this->worldCells[i][j].type = -1;
                                this->worldCells[i][j].requiredTileId = -1;
                            }
                        }
                    }
                }
            }
        }

        // Work backward from the final record to earlier puzzle selections.
        for (y = selectionCount; y > 0; y--) {
            this->questStep = -1;
            this->useTileId = -1;
            this->reqTileId = -1;
            this->awardTile = -1;
            puzzleIndex = this->questIds[y];
            selectionPlaced = 0;
            selectionCellFound = 0;
            for (py = 0; py < WORLD_GRID_SIZE; py++) {
                for (px = 0; px < WORLD_GRID_SIZE; px++) {
                    if (selectionOrder[py][px] == y - 1) {
                        selectionCellFound++;
                        break;
                    }
                }
                if (selectionCellFound)
                    break;
            }
            if (selectionCellFound) {
                zoneIndex = -1;
                k = 0;
                n = ((Puzzle *)this->puzzles[puzzleIndex])->id;
                for (; k <= 200; k++) {
                    if (zoneIndex >= 0)
                        break;
                    if (y == selectionCount) {
                        zoneIndex = generateZone(ZONE_TYPE_GOAL, y - 1, n, this->cell(px, py));
                        if (zoneIndex >= 0) {
                            this->nRoomType = ZONE_TYPE_GOAL;
                            this->questStep = y - 1;
                            excludeZone(zoneIndex);
                        }
                    } else {
                        zoneType = (rand() % 2) ? ZONE_TYPE_USE : ZONE_TYPE_TRADE;
                        zoneIndex = generateZone(zoneType, y - 1, n, this->cell(px, py));
                        if (zoneIndex >= 0) {
                            this->questStep = y - 1;
                            this->nRoomType = zoneType;
                            excludeZone(zoneIndex);
                        } else if (zoneIndex < 0) {
                            if (zoneType == ZONE_TYPE_USE) {
                                zoneIndex = generateZone(ZONE_TYPE_TRADE, y - 1, n, this->cell(px, py));
                                if (zoneIndex >= 0) {
                                    this->nRoomType = ZONE_TYPE_TRADE;
                                    this->questStep = y - 1;
                                    excludeZone(zoneIndex);
                                }
                            } else {
                                zoneIndex = generateZone(ZONE_TYPE_USE, y - 1, n, this->cell(px, py));
                                if (zoneIndex >= 0) {
                                    this->nRoomType = ZONE_TYPE_USE;
                                    this->questStep = y - 1;
                                    excludeZone(zoneIndex);
                                }
                            }
                        }
                    }
                    if (zoneIndex < 0) {
                        CLEAR_WORLD();
                        return 0;
                    }
                    this->worldCells[py][px].type = this->nRoomType;
                    this->worldCells[py][px].rewardTileId = this->awardTile;
                    this->worldCells[py][px].requiredTileId = this->reqTileId;
                    this->worldCells[py][px].interactionTileId = this->useTileId;
                    this->worldCells[py][px].questStep = this->questStep;
                    selectionPlaced = 1;
                    this->worldZones[py][px] = (Zone *)this->zones[zoneIndex];
                    this->worldCells[py][px].zoneId = zoneIndex;
                }
            }
            if (!selectionPlaced) {
                // Original fallback uses x/y for depth but px/py for placement.
                zoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, this->cell(x, y));
                if (zoneIndex >= 0) {
                    this->worldCells[py][px].type = this->nRoomType;
                    this->worldZones[py][px] = (Zone *)this->zones[zoneIndex];
                    this->worldCells[py][px].zoneId = zoneIndex;
                    excludeZone(zoneIndex);
                }
            }
        }

        // Convert special map codes into directional, linked and starting zones.
        for (y = 0; y < WORLD_GRID_SIZE; y++) {
            for (x = 0; x < WORLD_GRID_SIZE; x++) {
                this->questStep = -1;
                this->useTileId = -1;
                this->reqTileId = -1;
                this->awardTile = -1;
                handled = 0;
                if (mapCodes[y][x] != WORLD_GRID_EMPTY && mapCodes[y][x] != WORLD_GRID_RESERVED
                    && this->worldZones[y][x] == NULL) {
                    value = mapCodes[y][x];
                    zoneIndex = -1;
                    switch (value) {
                    case WORLD_GRID_START:
                        zoneIndex = generateZone(ZONE_TYPE_TOWN, -1, -1, this->cell(x, y));
                        if (zoneIndex >= 0)
                            this->worldCells[y][x].type = ZONE_TYPE_TOWN;
                        ++handled;
                        break;
                    case WORLD_GRID_BLOCKADE_WEST:
                        zoneIndex = generateZone(ZONE_TYPE_BLOCKADE_WEST, -1, -1, this->cell(x, y));
                        if (zoneIndex >= 0) {
                            this->worldCells[y][x].type = ZONE_TYPE_BLOCKADE_WEST;
                            this->worldCells[y][x].requiredTileId = this->reqTileId;
                        }
                        ++handled;
                        break;
                    case WORLD_GRID_BLOCKADE_EAST:
                        zoneIndex = generateZone(ZONE_TYPE_BLOCKADE_EAST, -1, -1, this->cell(x, y));
                        if (zoneIndex >= 0) {
                            this->worldCells[y][x].type = ZONE_TYPE_BLOCKADE_EAST;
                            this->worldCells[y][x].requiredTileId = this->reqTileId;
                        }
                        ++handled;
                        break;
                    case WORLD_GRID_BLOCKADE_NORTH:
                        zoneIndex = generateZone(ZONE_TYPE_BLOCKADE_NORTH, -1, -1, this->cell(x, y));
                        if (zoneIndex >= 0) {
                            this->worldCells[y][x].type = ZONE_TYPE_BLOCKADE_NORTH;
                            this->worldCells[y][x].requiredTileId = this->reqTileId;
                        }
                        ++handled;
                        break;
                    case WORLD_GRID_BLOCKADE_SOUTH:
                        zoneIndex = generateZone(ZONE_TYPE_BLOCKADE_SOUTH, -1, -1, this->cell(x, y));
                        if (zoneIndex >= 0) {
                            this->worldCells[y][x].type = ZONE_TYPE_BLOCKADE_SOUTH;
                            this->worldCells[y][x].requiredTileId = this->reqTileId;
                        }
                        ++handled;
                        break;
                    }
                    if (zoneIndex >= 0) {
                        this->worldZones[y][x] = (Zone *)this->zones[zoneIndex];
                        this->worldCells[y][x].zoneId = zoneIndex;
                        this->worldCells[y][x].rewardTileId = -1;
                        if (this->worldCells[y][x].type != ZONE_TYPE_TOWN)
                            excludeZone(zoneIndex);
                    } else if (value != WORLD_GRID_NORMAL && value != WORLD_GRID_GATEWAY_PATH &&
                        value != WORLD_GRID_BLOCKADE_PATH && handled) {
                        zoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, this->cell(x, y));
                        if (zoneIndex >= 0) {
                            this->worldZones[y][x] = (Zone *)this->zones[zoneIndex];
                            this->worldCells[y][x].zoneId = zoneIndex;
                            this->worldCells[y][x].type = ZONE_TYPE_EMPTY;
                            this->worldCells[y][x].rewardTileId = -1;
                            this->worldCells[y][x].requiredTileId = -1;
                            this->worldCells[y][x].interactionTileId = -1;
                            excludeZone(zoneIndex);
                        }
                    }
                }
            }
        }

        if (!planGridZones(&mapCodes[0][0])) {
            CLEAR_WORLD();
            return 0;
        }

        for (y = 0; y < WORLD_GRID_SIZE; y++) {
            for (x = 0; x < WORLD_GRID_SIZE; x++) {
                zoneId = this->worldCells[y][x].zoneId;
                selectionIndex = this->worldCells[y][x].questStep;
                if (selectionIndex >= 0)
                    value = selectionIndex;
                if (zoneId >= 0)
                    this->refreshObjectTiles(zoneId);
            }
        }
        if (oldExcludedCount > 0)
            this->excludedZones.RemoveAt(0, oldExcludedCount);
        filterExcludedZones();
        finishWorldA();
        writeGoalHistory();
        this->questPick = -1;
        this->scale = (countB + extraCount) * 2 + this->questIds.GetSize();
        this->startSec = time(NULL);
        view->nZone = ZONE_ID_START;
        this->resetTmp = 0;
        this->zoneIdx = ZONE_ID_START;
        this->column = startX;
        this->row = startY;
        this->actorX = 0x160;
        this->actorY = 0xA0;
        view->m_bBusy = 0;
        this->mode = GAME_MODE_WORLD_START;
        return 1;
    }
    return 0;
}

#include "GAME.H"

int CDeskcppDoc::containsId(int id)
{
    int found = 0;
    int count = this->usedRecs.GetSize();
    for (int i = 0; i < count; ++i) {
        if (this->usedRecs[i] == id) {
            found = 1;
            break;
        }
    }
    return found;
}

#include "RUNTIME.H"
#include "WORLD.H"
#include <stdlib.h>

// GAME.H disables MFC inlines before afxcoll.h is seen; the original inlines
// the CObArray/CWordArray accessors (GetSize, operator[], RemoveAll).
#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif
#ifndef _AFXWIN_INLINE
#define _AFXWIN_INLINE inline
#include <afxwin1.inl>
#endif

// Pick a normal/blockade-path cell, preferring no neighboring quest sites.
// Other adjacent cells rank next, followed by deeper normal cells.
int CDeskcppDoc::findGridCell(int maxDepth, int *grid,
    int *outColumn, int *outRow)
{
    CObArray isolated;
    CObArray adjacent;
    CObArray deeper;
    CPoint *point;
    int found;
    int left;
    int right;
    int up;
    int down;
    int column;
    int row;
    int count;
    int i;
    int mapCode;

    found = FALSE;
    isolated.SetSize(0, -1);
    adjacent.SetSize(0, -1);
    deeper.SetSize(0, -1);

    for (row = 0; row < WORLD_GRID_SIZE; row++) {
        for (column = 0; column < WORLD_GRID_SIZE; column++) {
            up = down = left = right = 0;
            if (this->cell(column, row) <= maxDepth) {
                mapCode = grid[row * WORLD_GRID_SIZE + column];
                if (mapCode == WORLD_GRID_NORMAL || mapCode == WORLD_GRID_BLOCKADE_PATH) {
                    point = new CPoint(column, row);
                    if (column < 1 || grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_QUEST_SITE)
                        left = 1;
                    if (column > 8 || grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_QUEST_SITE)
                        right = 1;
                    if (row < 1 || grid[(row - 1) * WORLD_GRID_SIZE + column] != WORLD_GRID_QUEST_SITE)
                        up = 1;
                    if (row > 8 || grid[(row + 1) * WORLD_GRID_SIZE + column] != WORLD_GRID_QUEST_SITE)
                        down = 1;
                    if (left && right && up && down)
                        isolated.Add((CObject *)point);
                    else
                        adjacent.Add((CObject *)point);
                }
            } else if (grid[row * WORLD_GRID_SIZE + column] == WORLD_GRID_NORMAL) {
                point = new CPoint(column, row);
                deeper.Add((CObject *)point);
            }
        }
    }

    count = isolated.GetSize();
    if (count == 0 && adjacent.GetSize() == 0) {
        if (deeper.GetSize() != 0) {
            count = deeper.GetSize();
            point = (CPoint *)deeper[rand() % count];
            *outColumn = point->x;
            *outRow = point->y;
            found = 1;
            goto done;
        }
        found = 0;
    }

    if (count > 0) {
        point = (CPoint *)isolated[rand() % count];
        *outColumn = point->x;
        *outRow = point->y;
        found = 1;
    } else if ((count = adjacent.GetSize()) > 0) {
        point = (CPoint *)adjacent[rand() % count];
        *outColumn = point->x;
        *outRow = point->y;
        found = 1;
    }
done:

    count = isolated.GetSize();
    for (i = 0; i < count; i++)
        delete (CPoint *)isolated[i];
    isolated.RemoveAll();
    count = adjacent.GetSize();
    for (i = 0; i < count; i++)
        delete (CPoint *)adjacent[i];
    adjacent.RemoveAll();
    count = deeper.GetSize();
    for (i = 0; i < count; i++)
        delete (CPoint *)deeper[i];
    deeper.RemoveAll();

    return found;
}

// Place the queued goal zones on free grid cells, then fill every remaining
// plain cell with a generated filler zone.
int CDeskcppDoc::planGridZones(int *grid)
{
    ItemPlacement *queued;
    Zone *zone;
    int weaponTileId;
    int itemId;
    int placementDepth;
    int found;
    int zoneIndex;
    int count;
    int i;
    int x;
    int y;
    int mapCode;
    int fillerZoneIndex;
    int objectCount;
    int j;
    int hasType13;
    int type13Count;
    int candidateX;
    int candidateY;
    int replacementZoneIndex;

    // Guarantee an early weapon: Luger twice as likely as each other choice.
    switch (rand() % 5) {
    case 0:
    case 1:
        weaponTileId = TILE_ID_LUGER;
        break;
    case 2:
        weaponTileId = TILE_ID_BOW;
        break;
    case 3:
        weaponTileId = TILE_ID_SPEAR;
        break;
    case 4:
        weaponTileId = TILE_ID_MACHETE;
        break;
    default:
        weaponTileId = TILE_ID_LUGER;
        break;
    }
    insertQueuedId(weaponTileId, 2);
    insertQueuedId(TILE_ID_MAP, 1);

    count = this->objects.GetSize();
    for (i = 0; i < count; i++) {
        queued = (ItemPlacement *)this->objects[i];
        placementDepth = queued->maxRingDepth;
        found = findGridCell(placementDepth, grid, &x, &y);
        itemId = queued->tileId;
        if (found != 1)
            return 0;
        zoneIndex = generateZone(ZONE_TYPE_FIND, -1, itemId, placementDepth);
        if (zoneIndex < 0)
            return 0;
        this->worldCells[y][x].type = ZONE_TYPE_FIND;
        this->worldCells[y][x].rewardTileId = this->awardTile;
        this->worldZones[y][x] = (Zone *)this->zones[zoneIndex];
        this->worldCells[y][x].zoneId = zoneIndex;
        grid[y * WORLD_GRID_SIZE + x] = WORLD_GRID_QUEST_SITE;
        excludeZone(zoneIndex);
    }
    for (i = 0; i < count; i++)
        delete this->objects[i];
    this->objects.RemoveAll();
    this->awardIds.RemoveAll();

    type13Count = 0;
    for (y = 0; y < WORLD_GRID_SIZE; y++) {
        for (x = 0; x < WORLD_GRID_SIZE; x++) {
            mapCode = grid[y * WORLD_GRID_SIZE + x];
            if (mapCode != WORLD_GRID_NORMAL && mapCode != WORLD_GRID_BLOCKADE_PATH &&
                mapCode != WORLD_GRID_GATEWAY_PATH)
                continue;
            placementDepth = this->cell(x, y);
            if (mapCode != WORLD_GRID_GATEWAY_PATH && placementDepth >= 2)
                this->bareRoom = 0;
            else
                this->bareRoom = 1;
            fillerZoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1, placementDepth);
            if (fillerZoneIndex < 0)
                continue;
            zone = (Zone *)this->zones[fillerZoneIndex];
            if (this->bareRoom == 0) {
                hasType13 = 0;
                objectCount = zone->objects.GetSize();
                for (j = 0; j < objectCount; j++) {
                    if (((ZoneHotspot *)zone->objects[j])->type == ZOBJ_MAP_TRAVEL)
                        hasType13 = 1;
                }
                if (hasType13) {
                    type13Count++;
                    candidateX = x;
                    candidateY = y;
                }
            }
            this->worldCells[y][x].type = ZONE_TYPE_EMPTY;
            this->worldZones[y][x] = zone;
            this->worldCells[y][x].zoneId = fillerZoneIndex;
            this->worldCells[y][x].requiredTileId = -1;
            this->worldCells[y][x].questStep = -1;
            this->worldCells[y][x].rewardTileId = -1;
            this->worldCells[y][x].interactionTileId = -1;
            excludeZone(fillerZoneIndex);
        }
    }

    if (type13Count == 1) {
        this->bareRoom = 1;
        replacementZoneIndex = generateZone(ZONE_TYPE_EMPTY, -1, -1,
            this->cell(candidateX, candidateY));
        if (replacementZoneIndex >= 0) {
            x = candidateX;
            y = candidateY;
            zone = (Zone *)this->zones[replacementZoneIndex];
            this->worldCells[y][x].type = ZONE_TYPE_EMPTY;
            this->worldZones[y][x] = zone;
            this->worldCells[y][x].zoneId = replacementZoneIndex;
            this->worldCells[y][x].requiredTileId = -1;
            this->worldCells[y][x].questStep = -1;
            this->worldCells[y][x].rewardTileId = -1;
            this->worldCells[y][x].interactionTileId = -1;
            excludeZone(replacementZoneIndex);
        }
    }
    return 1;
}

// Square-ring depth: 1 in the central 2x2 square, through 5 at the outer edge.
int __near cells[WORLD_GRID_SIZE][WORLD_GRID_SIZE] = {
    { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 },
    { 5, 4, 4, 4, 4, 4, 4, 4, 4, 5 },
    { 5, 4, 3, 3, 3, 3, 3, 3, 4, 5 },
    { 5, 4, 3, 2, 2, 2, 2, 3, 4, 5 },
    { 5, 4, 3, 2, 1, 1, 2, 3, 4, 5 },
    { 5, 4, 3, 2, 1, 1, 2, 3, 4, 5 },
    { 5, 4, 3, 2, 2, 2, 2, 3, 4, 5 },
    { 5, 4, 3, 3, 3, 3, 3, 3, 4, 5 },
    { 5, 4, 4, 4, 4, 4, 4, 4, 4, 5 },
    { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 }
};

class CDeskcppDoc;

// The current document, set by its constructor.
CDeskcppDoc* __near g_pDoc = 0;

#include "WORLD.H"

int CDeskcppDoc::cell(int column, int row)
{
    return ::cells[row][column];
}
