// Map topology, edge runs, puzzle selection, and zone candidates.
// Included by DESKDOC.CPP in translation-unit order.

/////////////////////////////////////////////////////////////////////////////
// World-map topology and puzzle selection
#include "DESKDOC.H"
#include "RUNTIME.H"
#include "WORLD.H"
#include "ENTITYVW.H"

// Grow one square ring. A/B/extra counters are shared across successive rings.
// Reserved flanking cells keep the directional connections clear.
void CDeskcppDoc::placeCells(int ringDepth, int requestedCells,
    int *grid, int extraLimit, int *extraCount, int limitB,
    int *countB, int *countA)
{
    int remainingCells;
    int totalA;
    int bLimit;
    int totalB;
    int finished;
    int placementAttempts;
    int branchDenominator;
    int branchThreshold;
    int ringSpan;
    int extraCapacity;
    int extrasPlaced;
    int extraChance;
    int minColumn;
    int minRow;
    int maxColumn;
    int maxRow;
    int neighbor;
    int column;
    int row;

    extraCapacity = extraLimit;
    extrasPlaced = *extraCount;
    bLimit = limitB;
    totalB = *countB;
    totalA = *countA;

    switch (ringDepth) {
    case 2:
        minRow = minColumn = 3;
        maxRow = maxColumn = 6;
        ringSpan = 4;
        branchDenominator = 9;
        branchThreshold = 2;
        extraChance = 1;
        break;
    case 3:
        maxRow = maxColumn = 7;
        ringSpan = 6;
        branchDenominator = 4;
        minRow = minColumn = 2;
        branchThreshold = 2;
        extraChance = 3;
        break;
    case 4:
        maxRow = maxColumn = 8;
        ringSpan = 8;
        branchDenominator = 5;
        minRow = minColumn = 1;
        branchThreshold = 1;
        extraChance = 6;
        break;
    }

    remainingCells = requestedCells;
    placementAttempts = finished = 0;
    do {
        if (rand() % 2) {
            if (rand() % 2)
                column = minColumn;
            else
                column = maxColumn;
            row = rand() % ringSpan + minRow;
        } else {
            if (rand() % 2)
                row = minRow;
            else
                row = maxRow;
            column = rand() % ringSpan + minColumn;
        }
        ++placementAttempts;

        if (grid[row * WORLD_GRID_SIZE + column] == WORLD_GRID_EMPTY) {
            if (grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_EMPTY &&
                grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_RESERVED) {
                neighbor = grid[row * WORLD_GRID_SIZE + column - 1];
                switch (neighbor) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    if (totalB < bLimit &&
                        rand() % branchDenominator < branchThreshold) {
                        if (this->cell(column - 1, row)
                            >= ringDepth)
                            break;
                        if (!((grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_RESERVED) &&
                              (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED))) {
                            if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                                ++totalA;
                                --remainingCells;
                            }
                        } else {
                            grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_EAST;
                            grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                            grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                            ++totalB;
                            --remainingCells;
                            grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_BLOCKADE_PATH;
                            grid[row * WORLD_GRID_SIZE + column - (WORLD_GRID_SIZE - 1)] = WORLD_GRID_RESERVED;
                            grid[row * WORLD_GRID_SIZE + column + (WORLD_GRID_SIZE + 1)] = WORLD_GRID_RESERVED;
                            totalA += 2;
                        }
                        break;
                    }
                    if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                case WORLD_GRID_BLOCKADE_EAST:
                    if ((grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_RESERVED) &&
                        (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED)) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_PATH;
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                }
            } else if (grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_EMPTY &&
                       grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_RESERVED) {
                neighbor = grid[row * WORLD_GRID_SIZE + column + 1];
                switch (neighbor) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    if (totalB < bLimit &&
                        rand() % branchDenominator < branchThreshold) {
                        if (this->cell(column + 1, row)
                            >= ringDepth)
                            break;
                        if ((grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                             grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_RESERVED) &&
                            (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                             grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED)) {
                            grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_WEST;
                            grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                            grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                            ++totalB;
                            --remainingCells;
                            grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_BLOCKADE_PATH;
                            grid[row * WORLD_GRID_SIZE + column - (WORLD_GRID_SIZE + 1)] = WORLD_GRID_RESERVED;
                            grid[row * WORLD_GRID_SIZE + column + (WORLD_GRID_SIZE - 1)] = WORLD_GRID_RESERVED;
                            totalA += 2;
                            break;
                        }
                    }
                    if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                case WORLD_GRID_BLOCKADE_WEST:
                    if ((grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] == WORLD_GRID_RESERVED) &&
                        (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED)) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_PATH;
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_RESERVED;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                }
            } else if (grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] != WORLD_GRID_EMPTY &&
                       grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] != WORLD_GRID_RESERVED) {
                neighbor = grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE];
                switch (neighbor) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    if (totalB < bLimit &&
                        rand() % branchDenominator < branchThreshold) {
                        if (this->cell(column, row - 1)
                            >= ringDepth)
                            break;
                        if (!((grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_RESERVED) &&
                              (grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_EMPTY ||
                               grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_RESERVED))) {
                            if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                                grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                                ++totalA;
                                --remainingCells;
                            }
                        } else {
                            grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_SOUTH;
                            grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_RESERVED;
                            grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_RESERVED;
                            ++totalB;
                            --remainingCells;
                            grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_BLOCKADE_PATH;
                            grid[row * WORLD_GRID_SIZE + column + (WORLD_GRID_SIZE - 1)] = WORLD_GRID_RESERVED;
                            grid[row * WORLD_GRID_SIZE + column + (WORLD_GRID_SIZE + 1)] = WORLD_GRID_RESERVED;
                            totalA += 2;
                        }
                        break;
                    }
                    if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                case WORLD_GRID_BLOCKADE_SOUTH:
                    if ((grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_RESERVED) &&
                        (grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_RESERVED)) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_PATH;
                        grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_RESERVED;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                }
            } else if (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] != WORLD_GRID_EMPTY &&
                       grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] != WORLD_GRID_RESERVED) {
                neighbor = grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE];
                switch (neighbor) {
                case WORLD_GRID_NORMAL:
                case WORLD_GRID_GATEWAY_START:
                case WORLD_GRID_START:
                case WORLD_GRID_QUEST_SITE:
                    if (totalB < bLimit &&
                        rand() % branchDenominator < branchThreshold) {
                        if (this->cell(column, row + 1)
                            >= ringDepth)
                            break;
                        if ((grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_EMPTY ||
                             grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_RESERVED) &&
                            (grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_EMPTY ||
                             grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_RESERVED)) {
                            grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_NORTH;
                            grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_RESERVED;
                            grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_RESERVED;
                            ++totalB;
                            --remainingCells;
                            grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_BLOCKADE_PATH;
                            grid[row * WORLD_GRID_SIZE + column - (WORLD_GRID_SIZE + 1)] = WORLD_GRID_RESERVED;
                            grid[row * WORLD_GRID_SIZE + column - (WORLD_GRID_SIZE - 1)] = WORLD_GRID_RESERVED;
                            totalA += 2;
                            break;
                        }
                    }
                    if (grid[row * WORLD_GRID_SIZE + column - 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + 1] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH &&
                        grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] < WORLD_GRID_BLOCKADE_PATH) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_NORMAL;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                case WORLD_GRID_BLOCKADE_PATH:
                case WORLD_GRID_BLOCKADE_NORTH:
                    if ((grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column - 1] == WORLD_GRID_RESERVED) &&
                        (grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_EMPTY ||
                         grid[row * WORLD_GRID_SIZE + column + 1] == WORLD_GRID_RESERVED)) {
                        grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_BLOCKADE_PATH;
                        grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_RESERVED;
                        grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_RESERVED;
                        ++totalA;
                        --remainingCells;
                    }
                    break;
                }
            }

            if (grid[row * WORLD_GRID_SIZE + column] == WORLD_GRID_NORMAL && extrasPlaced < extraCapacity &&
                rand() % 8 < extraChance && neighbor != WORLD_GRID_GATEWAY_START && ringDepth > 2) {
                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_GATEWAY_START;
                ++extrasPlaced;
            }
        }

        if (remainingCells <= 0)
            ++finished;
        if (placementAttempts > 144)
            ++finished;
    } while (finished == 0);

    *extraCount = extrasPlaced;
    *countB = totalB;
    *countA = totalA;
}

// Use the longest available edge run, with one endpoint and at most four cells.
void CDeskcppDoc::placeEdgeRuns(int count, int *grid)
{
    int runIndex;
    int finished;
    int attempts;
    int success;

    if (count <= 0)
        return;

    for (runIndex = 0; runIndex < count; ++runIndex) {
        finished = 0;
        attempts = 0;
        while (!finished) {
            success = 0;
            switch (rand() % 4) {
            case 0:
                {
                    int position;
                    int currentLength = 0;
                    int bestLength = 0;
                    int start = 0;
                    int leftLength;
                    int startAtLowEnd;
                    int fillIndex;

                    for (position = 0; position < WORLD_GRID_SIZE; ++position) {
                        if (grid[position * WORLD_GRID_SIZE] == WORLD_GRID_EMPTY &&
                            (grid[position * WORLD_GRID_SIZE + 1] == WORLD_GRID_EMPTY ||
                             grid[position * WORLD_GRID_SIZE + 1] == WORLD_GRID_RESERVED)) {
                            ++currentLength;
                        } else {
                            if (bestLength < currentLength) {
                                bestLength = currentLength;
                                start = position - currentLength;
                            }
                            currentLength = 0;
                        }
                    }
                    if (bestLength < currentLength) {
                        bestLength = currentLength;
                        start = WORLD_GRID_SIZE - currentLength;
                    }

                    if (bestLength < 3)
                        break;
                    if (bestLength == 3 && (start == 0 || start == 7))
                        leftLength = 2;
                    if (bestLength == 3 && start > 0 && start < 7)
                        break;
                    if (bestLength >= 4)
                        leftLength = bestLength - 2;
                    if (leftLength > 4)
                        leftLength = 4;

                    startAtLowEnd = rand() % 2;
                    if (start > 0 && start + leftLength <= WORLD_GRID_LAST)
                        ++start;
                    if (startAtLowEnd) {
                        grid[start * WORLD_GRID_SIZE] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start + 1; fillIndex < start + leftLength; ++fillIndex)
                            grid[fillIndex * WORLD_GRID_SIZE] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    } else {
                        grid[(start + leftLength - 1) * WORLD_GRID_SIZE] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start; fillIndex < start + leftLength - 1; ++fillIndex)
                            grid[fillIndex * WORLD_GRID_SIZE] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    }
                }
                break;

            case 1:
                {
                    int position;
                    int currentLength = 0;
                    int bestLength = 0;
                    int start = 0;
                    int topLength;
                    int startAtLowEnd;
                    int fillIndex;

                    for (position = 0; position < WORLD_GRID_SIZE; ++position) {
                        if (grid[position] == WORLD_GRID_EMPTY &&
                            (grid[position + WORLD_GRID_SIZE] == WORLD_GRID_EMPTY ||
                             grid[position + WORLD_GRID_SIZE] == WORLD_GRID_RESERVED)) {
                            ++currentLength;
                        } else {
                            if (bestLength < currentLength) {
                                bestLength = currentLength;
                                start = position - currentLength;
                            }
                            currentLength = 0;
                        }
                    }
                    if (bestLength < currentLength) {
                        bestLength = currentLength;
                        start = WORLD_GRID_SIZE - currentLength;
                    }

                    if (bestLength < 3)
                        break;
                    if (bestLength == 3 && (start == 0 || start == 7))
                        topLength = 2;
                    if (bestLength == 3 && start > 0 && start < 7)
                        break;
                    if (bestLength >= 4)
                        topLength = bestLength - 2;
                    if (topLength > 4)
                        topLength = 4;

                    startAtLowEnd = rand() % 2;
                    if (start > 0 && start + topLength <= WORLD_GRID_LAST)
                        ++start;
                    if (startAtLowEnd) {
                        grid[start] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start + 1; fillIndex < start + topLength; ++fillIndex)
                            grid[fillIndex] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    } else {
                        grid[start + topLength - 1] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start; fillIndex < start + topLength - 1; ++fillIndex)
                            grid[fillIndex] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    }
                }
                break;

            case 2:
                {
                    int position;
                    int currentLength = 0;
                    int bestLength = 0;
                    int start = 0;
                    int bottomLength;
                    int startAtLowEnd;
                    int fillIndex;

                    for (position = 0; position < WORLD_GRID_SIZE; ++position) {
                        if (grid[position + 90] == WORLD_GRID_EMPTY &&
                            (grid[position + 80] == WORLD_GRID_EMPTY ||
                             grid[position + 80] == WORLD_GRID_RESERVED)) {
                            ++currentLength;
                        } else {
                            if (bestLength < currentLength) {
                                bestLength = currentLength;
                                start = position - currentLength;
                            }
                            currentLength = 0;
                        }
                    }
                    if (bestLength < currentLength) {
                        bestLength = currentLength;
                        start = WORLD_GRID_SIZE - currentLength;
                    }

                    // Bottom/right reject length-three runs before the corner cases.
                    if (bestLength < 4)
                        break;
                    if (bestLength == 3 && (start == 0 || start == 7))
                        bottomLength = 2;
                    if (bestLength == 3 && start > 0 && start < 7)
                        break;
                    if (bestLength >= 4)
                        bottomLength = bestLength - 2;
                    if (bottomLength > 4)
                        bottomLength = 4;

                    startAtLowEnd = rand() % 2;
                    if (start > 0 && start + bottomLength <= WORLD_GRID_LAST)
                        ++start;
                    if (startAtLowEnd) {
                        grid[start + 90] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start + 1; fillIndex < start + bottomLength; ++fillIndex)
                            grid[fillIndex + 90] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    } else {
                        grid[start + bottomLength - 1 + 90] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start; fillIndex < start + bottomLength - 1; ++fillIndex)
                            grid[fillIndex + 90] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    }
                }
                break;

            case 3:
                {
                    int position;
                    int currentLength = 0;
                    int bestLength = 0;
                    int start = 0;
                    int rightLength;
                    int startAtLowEnd;
                    int fillIndex;

                    for (position = 0; position < WORLD_GRID_SIZE; ++position) {
                        if (grid[position * WORLD_GRID_SIZE + WORLD_GRID_LAST] == WORLD_GRID_EMPTY &&
                            (grid[position * WORLD_GRID_SIZE + WORLD_GRID_INNER_LAST] == WORLD_GRID_EMPTY ||
                             grid[position * WORLD_GRID_SIZE + WORLD_GRID_INNER_LAST] == WORLD_GRID_RESERVED)) {
                            ++currentLength;
                        } else {
                            if (bestLength < currentLength) {
                                bestLength = currentLength;
                                start = position - currentLength;
                            }
                            currentLength = 0;
                        }
                    }
                    if (bestLength < currentLength) {
                        bestLength = currentLength;
                        start = WORLD_GRID_SIZE - currentLength;
                    }

                    if (bestLength < 4)
                        break;
                    if (bestLength == 3 && (start == 0 || start == 7))
                        rightLength = 2;
                    if (bestLength == 3 && start > 0 && start < 7)
                        break;
                    if (bestLength >= 4)
                        rightLength = bestLength - 2;
                    if (rightLength > 4)
                        rightLength = 4;

                    startAtLowEnd = rand() % 2;
                    if (start > 0 && start + rightLength <= WORLD_GRID_LAST)
                        ++start;
                    if (startAtLowEnd) {
                        grid[start * WORLD_GRID_SIZE + WORLD_GRID_LAST] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start + 1; fillIndex < start + rightLength; ++fillIndex)
                            grid[fillIndex * WORLD_GRID_SIZE + WORLD_GRID_LAST] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    } else {
                        grid[(start + rightLength - 1) * WORLD_GRID_SIZE + WORLD_GRID_LAST] = WORLD_GRID_GATEWAY_END;
                        for (fillIndex = start; fillIndex < start + rightLength - 1; ++fillIndex)
                            grid[fillIndex * WORLD_GRID_SIZE + WORLD_GRID_LAST] = WORLD_GRID_GATEWAY_PATH;
                        success = 1;
                    }
                }
                break;

            default:
                ++attempts;
                break;
            }

            if (success || ++attempts > 200)
                ++finished;
        }
    }
}

// First selection (mode zero) excludes three fixed required-tile IDs.
int CDeskcppDoc::getReqId(int zoneIndex, int mode)
{
    int result = -1;
    int filterSpecialIds = 0;
    if (mode == 0)
        filterSpecialIds = 1;

    Zone *zone = (Zone *)
        this->zones.GetAt(zoneIndex);
    int idCount = zone->reqIds.GetSize();
    CWordArray candidates;
    int idIndex;

    for (idIndex = 0; idIndex < idCount; ++idIndex)
    {
        int id = (int)zone->reqIds[idIndex];
        if (this->containsObjectId(id))
            continue;

        if (filterSpecialIds)
        {
            switch (id)
            {
            case TILE_ID_CHICO:
            case TILE_ID_CONCHITA:
            case TILE_ID_LOLA:
                continue;
            }
        }
        candidates.Add((WORD)id);
    }

    int candidateCount = candidates.GetSize();
    if (candidateCount > 0)
        result = (int)candidates[rand() % candidateCount];

    if (result < 0)
    {
        int objectCount = zone->objects.GetSize();
        for (int objectIndex = 0; objectIndex < objectCount; ++objectIndex)
        {
            ZoneHotspot *object = (ZoneHotspot *)
                zone->objects.GetAt(objectIndex);
            if (object->type == ZOBJ_DOOR_IN)
            {
                result = getReqId(object->param, mode);
                if (result >= 0)
                    break;
            }
        }
    }

    return result;
}

#include "RENDER.H"

// Select an unused record matching the zone type; the final record has its own mode.
int CDeskcppDoc::selectRecord(int requiredId, int unusedNextId,
    int zoneType, int unusedFirstSelection)
{
    int recordCount = this->puzzles.GetSize();
    CWordArray candidates;
    int exhausted = 0;
    candidates.SetSize(0);

    int alreadySelected;
    int candidateIndex;
    int selectionIndex;
    int recordIndex;
    Puzzle *record;
    for (recordIndex = 0; recordIndex < recordCount; ++recordIndex) {
        record = (Puzzle *)puzzles[recordIndex];
        switch (zoneType) {
        case ZONE_TYPE_GOAL:
            if (record->type == PUZZLE_TYPE_GOAL && !this->containsId(recordIndex))
                candidates.Add((WORD)recordIndex);
            break;

        case ZONE_TYPE_TRADE:
            if (record->type == PUZZLE_TYPE_TRADE && !this->containsId(recordIndex))
                candidates.Add((WORD)recordIndex);
            break;

        case ZONE_TYPE_USE:
            if (record->type == PUZZLE_TYPE_USE && !this->containsId(recordIndex))
                candidates.Add((WORD)recordIndex);
            break;

        case SELECT_FINAL_RECORD:
            if (record->type == PUZZLE_TYPE_FINAL) {
                // Final goals use cross-world history, not this world's puzzle chain.
                int selectionCount = goalLog.GetSize();
                alreadySelected = 0;
                for (selectionIndex = 0; selectionIndex < selectionCount; ++selectionIndex) {
                    if (goalLog[selectionIndex] == recordIndex)
                        alreadySelected = 1;
                }
                if (!alreadySelected || this->questPick >= 0) {
                    if (recordIndex == 134) {
                        if (winCount >= 10)
                            candidates.Add((WORD)recordIndex);
                    } else
                        candidates.Add((WORD)recordIndex);
                }
            }
            break;
        }
    }

    if (candidates.GetSize() <= 0)
        return -1;
    {
        shuffleRecords(&candidates);
        int candidateCount = candidates.GetSize();
        candidateIndex = 0;
        while (!exhausted) {
            int index = candidates[candidateIndex];
            record = (Puzzle *)puzzles[candidates[candidateIndex]];
            if (!this->containsId(index)) {
                switch (zoneType) {
                case ZONE_TYPE_GOAL:
                    if (record->type == PUZZLE_TYPE_GOAL && record->id == requiredId)
                        return candidates[candidateIndex];
                    break;

                case ZONE_TYPE_TRADE:
                    if (record->type == PUZZLE_TYPE_TRADE && record->id == requiredId)
                        return candidates[candidateIndex];
                    break;

                case ZONE_TYPE_USE:
                    if (record->type == PUZZLE_TYPE_USE && record->id == requiredId)
                        return candidates[candidateIndex];
                    break;

                case SELECT_FINAL_RECORD:
                    if (record->type == PUZZLE_TYPE_FINAL)
                        return candidates[candidateIndex];
                    break;
                }
            }
            if (!exhausted) {
                ++candidateIndex;
                if (candidateIndex >= candidateCount)
                    ++exhausted;
            }
        }
    }
    return -1;
}

#include "RENDER.H"

// Scatter once, then retry collisions in reverse order. FFFF marks an empty slot.
void CDeskcppDoc::shuffleRecords(CWordArray *values)
{
    int count = values->GetSize();
    if (count <= 0)
        return;

    CWordArray shuffled;
    shuffled.SetSize(count);

    int i;
    for (i = 0; i < count; ++i)
        shuffled[i] = 0xFFFF;

    for (i = 0; i < count; ++i) {
        int destination = rand() % count;
        if (shuffled[destination] == 0xFFFF) {
            shuffled[destination] = (*values)[i];
            (*values)[i] = 0xFFFF;
        }
    }

    for (i = count - 1; i >= 0; --i) {
        if ((*values)[i] != 0xFFFF) {
            int placed = 0;
            while (!placed) {
                int destination = rand() % count;
                if (shuffled[destination] == 0xFFFF) {
                    shuffled[destination] = (*values)[i];
                    (*values)[i] = 0xFFFF;
                    ++placed;
                }
            }
        }
    }

    for (i = 0; i < count; ++i)
        (*values)[i] = shuffled[i];
}

// Enable the MFC 2.5 release collection inlines before GAME.H disables
// inlines for afxwin.h; the original uses inline Add/GetSize/operator[].
#include <afxcoll.h>
#include "RUNTIME.H"

// Shuffle matching zones, then try each candidate's placement requirements.
int CDeskcppDoc::generateZone(int zoneType, int selectionIndex,
    int requiredId, int placementDepth)
{
    int zoneCount = this->zones.GetSize();
    int exhausted = 0;
    int i = 0;
    int itemId;
    int firstSelection = 0;
    int recordIndex;
    int zoneIndex;
    int candidateCount;
    int candidateIndex;
    int objectIndex;
    int objectCount;
    Zone *zone;

    if (selectionIndex == 0)
        firstSelection = 1;

    CWordArray candidates;
    candidates.SetSize(i);

    for (i = 0; i < zoneCount; i++) {
        zone = (Zone *)this->zones[i];
        switch (zoneType) {
        case ZONE_TYPE_EMPTY: case ZONE_TYPE_BLOCKADE_NORTH: case ZONE_TYPE_BLOCKADE_SOUTH: case ZONE_TYPE_BLOCKADE_EAST: case ZONE_TYPE_BLOCKADE_WEST: case ZONE_TYPE_GATEWAY_START: case ZONE_TYPE_GATEWAY_END:
        case ZONE_TYPE_GOAL: case ZONE_TYPE_TOWN: case ZONE_TYPE_TRADE: case ZONE_TYPE_USE:
            if ((int)zone->type == zoneType)
                candidates.Add(i);
            break;
        case ZONE_TYPE_FIND:
            if (zone->type == ZONE_TYPE_FIND || zone->type == ZONE_TYPE_FIND_UNIQUE_WEAPON)
                candidates.Add(i);
            break;
        }
    }

    if (candidates.GetSize() == 0)
        return -1;

    this->shuffleRecords(&candidates);
    candidateCount = candidates.GetSize();
    candidateIndex = 0;
    while (!exhausted) {
        zoneIndex = candidates[candidateIndex];
        zone = (Zone *)this->zones[zoneIndex];
        if (!this->isZoneExcluded(zoneIndex)
            || (zoneType == ZONE_TYPE_GOAL && this->questPick > 0)) {
            switch (zoneType) {
            case ZONE_TYPE_EMPTY:
                if (this->bareRoom == 0) {
                    if (zone->type == ZONE_TYPE_EMPTY)
                        return zoneIndex;
                } else {
                    objectCount = zone->objects.GetSize();
                    if (objectCount <= 0)
                        return zoneIndex;
                    // Original nonempty-candidate path scans but never returns this zone.
                    for (objectIndex = 0; objectIndex < objectCount; objectIndex++) {
                        if (((ZoneHotspot *)zone->objects[objectIndex])->type == ZOBJ_MAP_TRAVEL)
                            break;
                    }
                    if (objectIndex < objectCount)
                        break;
                }
                break;
            case ZONE_TYPE_BLOCKADE_NORTH:
                if (zone->type == ZONE_TYPE_BLOCKADE_NORTH && placeZoneObject(zoneIndex, placementDepth) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_BLOCKADE_SOUTH:
                if (zone->type == ZONE_TYPE_BLOCKADE_SOUTH && placeZoneObject(zoneIndex, placementDepth) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_BLOCKADE_EAST:
                if (zone->type == ZONE_TYPE_BLOCKADE_EAST && placeZoneObject(zoneIndex, placementDepth) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_BLOCKADE_WEST:
                if (zone->type == ZONE_TYPE_BLOCKADE_WEST && placeZoneObject(zoneIndex, placementDepth) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_GATEWAY_START:
                if (zone->type == ZONE_TYPE_GATEWAY_START && placeZoneObject(zoneIndex, placementDepth) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_GATEWAY_END:
                if (zone->type == ZONE_TYPE_GATEWAY_END && placeZoneObject(zoneIndex, placementDepth) == 1)
                    return zoneIndex;
                break;
            case ZONE_TYPE_GOAL:
                if (zone->type == ZONE_TYPE_GOAL
                    && this->hasLinkedRewardTile(
                        zoneIndex, requiredId) == 1) {
                    itemId = getReqId(zoneIndex, selectionIndex);
                    if (itemId >= 0) {
                        recordIndex = this->selectRecord(
                            itemId, requiredId, 10, firstSelection);
                        if (recordIndex >= 0) {
                            this->questIds[selectionIndex] = recordIndex;
                            if (setupGoalZone(zoneIndex, selectionIndex, placementDepth) == 1) {
                                this->usedRecs.Add(recordIndex);
                                this->addId(itemId, placementDepth);
                                return zoneIndex;
                            }
                            // Only type 10 rolls back an unsuccessful record selection.
                            this->questIds[selectionIndex] = -1;
                        }
                    }
                }
                break;
            case ZONE_TYPE_TOWN:
                if (zone->type == ZONE_TYPE_TOWN)
                    return zoneIndex;
                break;
            case ZONE_TYPE_TRADE:
                if (zone->type == ZONE_TYPE_TRADE
                    && this->hasLinkedRewardTile(
                        zoneIndex, requiredId) == 1) {
                    itemId = getReqId(zoneIndex, selectionIndex);
                    if (itemId >= 0) {
                        recordIndex = this->selectRecord(
                            itemId, requiredId, 15, firstSelection);
                        if (recordIndex >= 0) {
                            this->questIds[selectionIndex] = recordIndex;
                            if (setupTradeZone(zoneIndex, selectionIndex, placementDepth) == 1) {
                                this->usedRecs.Add(recordIndex);
                                this->addId(itemId, placementDepth);
                                return zoneIndex;
                            }
                        }
                    }
                }
                break;
            case ZONE_TYPE_USE:
                if (zone->type == ZONE_TYPE_USE
                    && this->hasLinkedRewardTile(
                        zoneIndex, requiredId) == 1) {
                    itemId = getReqId(zoneIndex, selectionIndex);
                    if (itemId >= 0) {
                        recordIndex = this->selectRecord(
                            itemId, requiredId, 16, firstSelection);
                        if (recordIndex >= 0) {
                            this->questIds[selectionIndex] = recordIndex;
                            if (configureUseZone(zoneIndex, selectionIndex, placementDepth) == 1) {
                                this->usedRecs.Add(recordIndex);
                                this->addId(itemId, placementDepth);
                                return zoneIndex;
                            }
                        }
                    }
                }
                break;
            case ZONE_TYPE_FIND:
                if ((zone->type == ZONE_TYPE_FIND || zone->type == ZONE_TYPE_FIND_UNIQUE_WEAPON)
                    && placeZoneChain(zoneIndex, requiredId, placementDepth) == 1)
                    return zoneIndex;
                break;
            }
        }
        candidateIndex++;
        if (candidateIndex >= candidateCount)
            exhausted++;
    }
    return -1;
}

#include "WORLD.H"

int CDeskcppDoc::zoneAvailable(int zoneIndex)
{
    int available = 1;
    Zone *zone = (Zone *)this->zones[zoneIndex];
    if (!zone)
        return 0;

    int count = zone->objects.GetSize();
    for (int i = 0; i < count; ++i) {
        ZoneHotspot *object = (ZoneHotspot *)zone->objects[i];
        switch (object->type) {
        case ZOBJ_ITEM:
        case ZOBJ_NPC:
        case ZOBJ_WEAPON:
            if (object->param >= 0) {
                int linkedId = object->param;
                if (this->containsObjectId(linkedId))
                    available = 0;
            }
            break;
        case ZOBJ_DOOR_IN:
            if (object->param >= 0) {
                int linkedId = object->param;
                available = zoneAvailable(linkedId);
            }
            break;
        }
        if (!available)
            break;
    }
    return available;
}

#include "ZENTITY.H"

void CDeskcppDoc::collectLinkedObjects(int zoneIndex)
{
    Zone *zone = (Zone *)zones.GetAt(zoneIndex);

    if (zone == 0)
        return;

    int count = zone->objects.GetSize();
    for (int index = 0; index < count; ++index) {
        ZoneHotspot *object =
            (ZoneHotspot *)zone->objects.GetAt(index);

        switch (object->type) {
        case ZOBJ_ITEM:
        case ZOBJ_NPC:
        case ZOBJ_WEAPON:
            if (object->param >= 0)
                this->addId(object->param, -1);
            break;

        case ZOBJ_DOOR_IN:
            if (object->param >= 0)
                collectLinkedObjects(object->param);
            break;
        }
    }
}
