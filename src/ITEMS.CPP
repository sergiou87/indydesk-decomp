#include "RESOURCE.H"
#include <afxwin.h>
#include <afxcoll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
class InventoryEntry;
class MapCell;
class ItemPlacement;
#include "DESKDOC.H"
#include "WORLD.H"
#include "RENDER.H"
#include "MAPCELL.H"

#include "ITEMPLAC.H"
#include "TILE.H"
#include "DESKVIEW.H"

#define MAP_NEIGHBOR_UP      0x01
#define MAP_NEIGHBOR_DOWN    0x02
#define MAP_NEIGHBOR_RIGHT   0x04
#define MAP_NEIGHBOR_LEFT    0x08

// World-map cells start with unresolved zone and selection IDs.
MapCell::MapCell()
{
    visited = objectiveComplete = rewardComplete = 0;
    zoneId = questStep = requiredTileId = rewardTileId = interactionTileId = -1;
    type = 0;
}

MapCell::~MapCell()
{
}

// Inventory entries borrow the tile; only the display-name CString is owned.
InventoryEntry::InventoryEntry()
{
    tile = NULL;
}

InventoryEntry::InventoryEntry(Tile *pTile, const char *pszName)
{
    tile = pTile;
    name = pszName;
}

InventoryEntry::~InventoryEntry()
{
}

ItemPlacement::ItemPlacement(int itemId, int ringDepthLimit)
{
    tileId = itemId;
    maxRingDepth = ringDepthLimit;
}

ItemPlacement::~ItemPlacement()
{
}

// Combine elapsed-time and sample contributions, each with its own clamp.
void CDeskcppDoc::updateTimingValue()
{
    time_t now = time(NULL);
    double elapsedSeconds = fabs(difftime(this->startSec, now));
    long delta = (long)elapsedSeconds / this->scale
        - 10L * this->scale;
    long timePart;

    if (delta >= 0)
        timePart = 300L - delta / 4L;
    else
        timePart = 300L + delta / 4L;

    if (timePart < 0)
        timePart = 0;
    if (timePart > 600)
        timePart = 600;

    int sampleCount = this->diffHist.GetSize();
    int sampleAverage;
    if (sampleCount == 0)
        sampleAverage = 1;
    else {
        int sampleTotal = 0;
        for (int sampleIndex = 0; sampleIndex < sampleCount; ++sampleIndex)
            sampleTotal += this->diffHist[sampleIndex];
        sampleAverage = sampleTotal / sampleCount;
        if (sampleAverage > 100)
            sampleAverage = 100;
    }

    long samplePart = 4L * sampleAverage;
    if (samplePart > 400)
        samplePart = 400;
    if (samplePart < 1)
        samplePart = 1;

    this->score = (int)(timePart + samplePart);
}

#include "ZONETYPE.H"
#include "ZENTITY.H"

int CDeskcppDoc::findVictoryZoneIndex()
{
    int count = this->zones.GetSize();
    for (int zoneIndex = 0; zoneIndex < count; ++zoneIndex) {
        if (((Zone *)this->zones[zoneIndex])->type == ZONE_TYPE_VICTORY)
            return zoneIndex;
    }
    return -1;
}

Zone *CDeskcppDoc::findDefeatZone()
{
    const int count = this->zones.GetSize();
    for (int zoneIndex = 0; zoneIndex < count; ++zoneIndex) {
        Zone *zone = (Zone *)this->zones[zoneIndex];
        if (zone->type == ZONE_TYPE_DEFEAT)
            return zone;
    }
    return 0;
}

int CDeskcppDoc::zoneAt(int column, int row)
{
    if (column < 0 || row < 0 || column > WORLD_GRID_LAST || row > WORLD_GRID_LAST)
        return -1;
    return this->worldCells[row][column].zoneId;
}

// GameData records contain seed, ID offset, count and offset IDs.
// Numbered keys stop on a leading '0'; readers parse but do not restore seed.
void CDeskcppDoc::readGoalHistory()
{
    CWinApp *app = AfxGetApp();
    CString keyPrefix("Wyoming");
    CString key;
    char keyNumber[30];
    int recordIndex = 0;
    int finished = 0;
    do {
        sprintf(keyNumber, "%d", recordIndex);
        recordIndex++;
        key = keyPrefix;
        key += keyNumber;
        CString recordText = app->GetProfileString("GameData", key, "0");
        if (recordText[0] == '0')
            finished++;
        else {
            CString field = recordText.Left(recordText.Find(","));
            CString remainingText;
            long savedSeed = atol(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            int idOffset = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            int entryCount = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            for (int entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                if (recordText.Find(",") > 0)
                    field = recordText.Left(recordText.Find(","));
                else
                    field = recordText;
                int storedId = atoi(field);
                this->goalLog.Add(storedId - idOffset);
                if (entryIndex < entryCount - 1) {
                    remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
                    recordText = remainingText;
                }
            }
        }
    } while (!finished);
    if (this->goalLog.GetSize() > 10)
        this->goalLog.RemoveAt(0);
}

void CDeskcppDoc::readExcludedZoneHistory()
{
    CWinApp *app = AfxGetApp();
    CString key;
    CString keyPrefix("Hawaii");
    char keyNumber[30];
    int recordIndex = 0;
    int finished = 0;
    do {
        sprintf(keyNumber, "%d", recordIndex);
        recordIndex++;
        key = keyPrefix;
        key += keyNumber;
        CString recordText = app->GetProfileString("GameData", key, "0");
        if (recordText[0] == '0')
            finished++;
        else {
            CString field = recordText.Left(recordText.Find(","));
            CString remainingText;
            long savedSeed = atol(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            int idOffset = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            field = recordText.Left(recordText.Find(","));
            int entryCount = atoi(field);
            remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
            recordText = remainingText;
            for (int entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                if (recordText.Find(",") > 0)
                    field = recordText.Left(recordText.Find(","));
                else
                    field = recordText;
                int storedId = atoi(field);
                this->excludedZones.Add(storedId - idOffset);
                if (entryIndex < entryCount - 1) {
                    remainingText = recordText.Right(recordText.GetLength() - recordText.Find(",") - 1);
                    recordText = remainingText;
                }
            }
        }
    } while (!finished);
}

// Writers emit groups of at most ten IDs, omitting the last ID's comma.

void CDeskcppDoc::writeGoalHistory()
{
    CWinApp *app = AfxGetApp();
    CString recordText;
    CString keyPrefix("Wyoming");
    char fieldText[30];
    int entryIndex;
    int idOffset = rand() % 255 + 1;
    int entryCount = this->goalLog.GetSize();
    if (entryCount > 10) {
        this->goalLog.RemoveAt(0);
        entryCount = this->goalLog.GetSize();
    }
    if (entryCount == 0) {
        this->goalLog.Add(0x86);
        entryCount = 1;
    }
    if (entryCount > 0) {
        int fullGroups = entryCount / 10;
        int remainingCount = entryCount % 10;
        int groupIndex;
        for (groupIndex = 0; groupIndex < fullGroups; groupIndex++) {
            sprintf(fieldText, "%ld,", this->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            strcpy(fieldText, "10,");
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < 10; entryIndex++) {
                if (entryIndex < 9)
                    sprintf(fieldText, "%d,", this->goalLog[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", this->goalLog[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            app->WriteProfileString("GameData", key, recordText);
        }
        if (remainingCount > 0) {
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            sprintf(fieldText, "%ld,", this->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            sprintf(fieldText, "%d,", remainingCount);
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < remainingCount; entryIndex++) {
                if (entryIndex < remainingCount - 1)
                    sprintf(fieldText, "%d,", this->goalLog[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", this->goalLog[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            app->WriteProfileString("GameData", key, recordText);
        }
    }
}

void CDeskcppDoc::finishWorldA()
{
    CWinApp *app = AfxGetApp();
    CString recordText;
    CString keyPrefix("Hawaii");
    char fieldText[30];
    int entryIndex;
    int idOffset = rand() % 255 + 1;
    int entryCount = this->excludedZones.GetSize();
    if (entryCount > 0) {
        int fullGroups = entryCount / 10;
        int remainingCount = entryCount % 10;
        int groupIndex;
        for (groupIndex = 0; groupIndex < fullGroups; groupIndex++) {
            sprintf(fieldText, "%ld,", this->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            strcpy(fieldText, "10,");
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < 10; entryIndex++) {
                if (entryIndex < 9)
                    sprintf(fieldText, "%d,", this->excludedZones[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", this->excludedZones[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            app->WriteProfileString("GameData", key, recordText);
        }
        if (remainingCount > 0) {
            sprintf(fieldText, "%d", groupIndex);
            CString key = keyPrefix + fieldText;
            sprintf(fieldText, "%ld,", this->seed);
            recordText = fieldText;
            sprintf(fieldText, "%d,", idOffset);
            recordText += fieldText;
            sprintf(fieldText, "%d,", remainingCount);
            recordText += fieldText;
            for (entryIndex = 0; entryIndex < remainingCount; entryIndex++) {
                if (entryIndex < remainingCount - 1)
                    sprintf(fieldText, "%d,", this->excludedZones[groupIndex * 10 + entryIndex] + idOffset);
                else
                    sprintf(fieldText, "%d", this->excludedZones[groupIndex * 10 + entryIndex] + idOffset);
                recordText += fieldText;
            }
            app->WriteProfileString("GameData", key, recordText);
        }
    }
}

// Remove empty-zone kinds from the exclusion list without reordering survivors.
void CDeskcppDoc::filterExcludedZones()
{
    int entryCount = this->excludedZones.GetSize();
    CWordArray keptIds;
    for (int entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        if (((Zone *)this->zones[
                this->excludedZones[entryIndex]])->type != ZONE_TYPE_EMPTY)
            keptIds.Add(this->excludedZones[entryIndex]);
    }
    this->excludedZones.RemoveAll();
    entryCount = keptIds.GetSize();
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++)
        this->excludedZones.Add(keptIds[entryIndex]);
}

// Restore enabled object tiles only where the object layer is empty.
void CDeskcppDoc::refreshObjectTiles(int zoneIndex)
{
    if (zoneIndex < 0)
        return;

    Zone *zone = (Zone *)this->zones[zoneIndex];
    if (zone == 0)
        return;

    int objectCount = zone->objects.GetSize();
    for (int objectIndex = 0; objectIndex < objectCount; objectIndex++) {
        ZoneHotspot *object = (ZoneHotspot *)zone->objects[objectIndex];
        switch (object->type) {
        case ZOBJ_QUEST_ITEM:
        case ZOBJ_QUEST_NPC:
        case ZOBJ_QUEST_WEAPON:
        case ZOBJ_MAP_ITEM:
        case ZOBJ_ITEM:
        case ZOBJ_NPC:
        case ZOBJ_WEAPON:
            if (object->enabled == 1 && object->param >= 0) {
                if (zone->cell(object->x, object->y, 1) < 0)
                    zone->setCell(object->x, object->y, 1, object->param);
            }
            break;

        case ZOBJ_BONUS_ITEM:
            if (object->enabled == 1) {
                object->param = TILE_ID_YERBA_BUENA;
                if (zone->cell(object->x, object->y, 1) < 0)
                    zone->setCell(object->x, object->y, 1, TILE_ID_YERBA_BUENA);
            }
            break;
        }
    }
}

// Return the first row-major map cell containing this zone.
int CDeskcppDoc::findZoneCell(int zoneIndex, int *column,
    int *row)
{
    int mapRow, mapColumn;

    if (zoneIndex >= 0 && zoneIndex < this->zones.GetSize()) {
        for (mapRow = 0; mapRow < WORLD_GRID_SIZE; ++mapRow) {
            for (mapColumn = 0; mapColumn < WORLD_GRID_SIZE; ++mapColumn) {
                if (this->worldCells[mapRow][mapColumn].zoneId == zoneIndex) {
                    *column = mapColumn;
                    *row = mapRow;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Neighbor flags describe assigned map cells, not collision-free movement.
unsigned char CDeskcppDoc::neighborMask()
{
    if (!this->activeZone)
        return 0;
    if (this->activeZone->type == ZONE_TYPE_ROOM ||
        this->activeZone->type == ZONE_TYPE_LOADING ||
        this->activeZone->type == ZONE_TYPE_VICTORY ||
        this->activeZone->type == ZONE_TYPE_DEFEAT)
        return 0;
    if (this->column < 0 || this->row < 0)
        return 0;

    unsigned char mask = 0;
    if (this->column > 0 &&
        this->worldCells[this->row][this->column - 1].zoneId >= 0)
        mask |= MAP_NEIGHBOR_LEFT;
    if (this->column < WORLD_GRID_LAST &&
        this->worldCells[this->row][this->column + 1].zoneId >= 0)
        mask |= MAP_NEIGHBOR_RIGHT;
    if (this->row > 0 &&
        this->worldCells[this->row - 1][this->column].zoneId >= 0)
        mask |= MAP_NEIGHBOR_UP;
    if (this->row < WORLD_GRID_LAST &&
        this->worldCells[this->row + 1][this->column].zoneId >= 0)
        mask |= MAP_NEIGHBOR_DOWN;
    return mask;
}

// Depth-first stream: two Win16 words (zone ID, tile flag), then zone data.
// Type-9 links must be acyclic and are visited in object order.
void CDeskcppDoc::writeLinkedZones(CFile *file, int zoneIndex,
    int includeTiles)
{
    Zone *zone = (Zone *)this->zones[zoneIndex];

    file->Write(&zoneIndex, sizeof(zoneIndex));
    int tilesFlag = includeTiles;
    file->Write(&tilesFlag, sizeof(tilesFlag));
    zone->writeZone(file, tilesFlag);

    int objectCount = zone->objects.GetSize();
    for (int objectIndex = 0; objectIndex < objectCount; objectIndex++) {
        ZoneHotspot *object = (ZoneHotspot *)zone->objects[objectIndex];
        if (object->type == ZOBJ_DOOR_IN) {
            int linkedIndex = object->param;
            if (linkedIndex >= 0)
                writeLinkedZones(file, linkedIndex, tilesFlag);
        }
    }
}

// The caller consumes this zone's header; child headers must match link IDs.
void CDeskcppDoc::readLinkedZones(CFile *file, int zoneIndex,
    int includeTiles)
{
    Zone *zone = (Zone *)this->zones[zoneIndex];
    zone->readZone(file, includeTiles);
    int objectCount = zone->objects.GetSize();
    int loadedIncludeTiles;
    for (int objectIndex = 0; objectIndex < objectCount; objectIndex++) {
        ZoneHotspot *object = (ZoneHotspot *)zone->objects[objectIndex];
        if (object->type == ZOBJ_DOOR_IN) {
            int expectedIndex = object->param;
            if (expectedIndex >= 0) {
                int loadedIndex;
                file->Read(&loadedIndex, sizeof(loadedIndex));
                file->Read(&loadedIncludeTiles, sizeof(loadedIncludeTiles));
                if (loadedIndex != expectedIndex)
                    return;
                readLinkedZones(file, expectedIndex, loadedIncludeTiles);
            }
        }
    }
}

// Document command availability and replay.

void CDeskcppDoc::OnUpdateFileSave(CCmdUI *pCmdUI)
{
    switch (this->mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_SCREEN:
    case GAME_MODE_PICKUP:
    case GAME_MODE_WORLD_START:
        pCmdUI->Enable(FALSE);
        break;
    default:
        if (this->result == 0)
            pCmdUI->Enable(TRUE);
        else
            pCmdUI->Enable(FALSE);
        break;
    }
}

void CDeskcppDoc::OnUpdateAppExit(CCmdUI *pCmdUI)
{
    if (this->mode != GAME_MODE_SCRIPT && this->mode != GAME_MODE_ZONE_TRANSITION)
        pCmdUI->Enable(TRUE);
    else
        pCmdUI->Enable(FALSE);
}

void CDeskcppDoc::OnUpdateWindowHideme(CCmdUI *pCmdUI)
{
    if (this->mode != GAME_MODE_SCRIPT && this->mode != GAME_MODE_ZONE_TRANSITION)
        pCmdUI->Enable(TRUE);
    else
        pCmdUI->Enable(FALSE);
}

void CDeskcppDoc::OnUpdateNewWorld(CCmdUI *pCmdUI)
{
    switch (this->mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_PICKUP:
    case GAME_MODE_WORLD_START:
        pCmdUI->Enable(FALSE);
        break;
    case GAME_MODE_SCREEN:
        if (this->transition == SCREEN_KIND_OVERVIEW || this->transition == SCREEN_KIND_LOADING)
            pCmdUI->Enable(FALSE);
        else
            pCmdUI->Enable(TRUE);
        break;
    default:
        pCmdUI->Enable(TRUE);
        break;
    }
}

void CDeskcppDoc::OnUpdateLoadGame(CCmdUI *pCmdUI)
{
    switch (this->mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_PICKUP:
    case GAME_MODE_WORLD_START:
        pCmdUI->Enable(FALSE);
        break;
    case GAME_MODE_SCREEN:
        if (this->transition == SCREEN_KIND_OVERVIEW || this->transition == SCREEN_KIND_LOADING)
            pCmdUI->Enable(FALSE);
        else
            pCmdUI->Enable(TRUE);
        break;
    default:
        pCmdUI->Enable(TRUE);
        break;
    }
}

void CDeskcppDoc::OnUpdateReplayWorld(CCmdUI *pCmdUI)
{
    switch (this->mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_PICKUP:
    case GAME_MODE_WORLD_START:
        pCmdUI->Enable(FALSE);
        break;
    case GAME_MODE_SCREEN:
        if (this->transition == SCREEN_KIND_OVERVIEW || this->transition == SCREEN_KIND_LOADING)
            pCmdUI->Enable(FALSE);
        else
            pCmdUI->Enable(TRUE);
        break;
    default:
        pCmdUI->Enable(TRUE);
        break;
    }
}

void CDeskcppDoc::OnReplayWorld()
{
    int savedMode = this->mode;
    int reply;

    this->mode = GAME_MODE_SUSPENDED;
    if (this->result == 0)
        reply = AfxMessageBox(IDS_MSG_CONFIRM_REPLAY_WORLD, MB_YESNO, 0);
    else
        reply = IDYES;

    if (reply == IDYES) {
        if (this->recordIndex > 0) {
            this->questPick = this->recordIndex;
        } else {
            this->readGoalHistory();
            int historyCount = this->goalLog.GetSize();
            if (historyCount > 0) {
                this->questPick = this->goalLog[historyCount - 1];
            } else {
                AfxMessageBox(IDS_MSG_NO_STORY_TO_REPLAY);
                // Original error path leaves gameplay suspended.
                return;
            }
        }
        this->usedRecs.RemoveAll();
        this->excludedZones.RemoveAll();
        this->busy = 1;
        if (!this->resetWorld(this->randomPackedValue(), 0)) {
            this->mode = GAME_MODE_FATAL_ERROR;
            return;
        }
        this->busy = 0;
    } else {
        this->mode = savedMode;
        this->questPick = -1;
    }
}

// Clear inventory/map and reload zone data after the reset animation.
// Loading a saved game skips generation; its caller restores the saved world.
int CDeskcppDoc::resetWorld(unsigned long seed, int loadingGame)
{
    int transitionStep, index, row, inventoryCount;

    this->hideHero = 1;
    this->animation = NULL;
    this->status = this->band = 1;
    this->endState = this->result = 0;
    this->mode = GAME_MODE_SCREEN;
    this->transition = SCREEN_KIND_LOADING;

    POSITION viewPosition = this->GetFirstViewPosition();
    CView *view = this->GetNextView(viewPosition);
    if (view != NULL) {
        clock_t frameDelay = 100;
        clock_t frameStart;
        for (transitionStep = 0; transitionStep < 5; transitionStep++) {
            ((CDeskcppView *)view)->runSequence(ZONE_ID_START, transitionStep);
            frameStart = clock();
            while (clock() < frameStart + frameDelay)
                ;
        }
        this->mode = GAME_MODE_SUSPENDED;
        ((CDeskcppView *)view)->nStep = 0;
        ((CDeskcppView *)view)->stopMusic();
        ((CDeskcppView *)view)->playSound(MUSIC_ID_FLOURISH);
    }
    this->selectInitialZone();
    this->actorX = this->actorY = 0;
    this->updateViewport();
    this->actorGuard = 1;
    this->mode = GAME_MODE_SCREEN;
    this->transition = SCREEN_KIND_LOADING;
    // Remaining setup assumes an attached view, even after the null test above.
    ((CDeskcppView *)view)->present(NULL);
    if (loadingGame == 0)
        ((CDeskcppView *)view)->nZone = ZONE_ID_START;

    inventoryCount = this->inventory.GetSize();
    for (index = 0; index < inventoryCount; index++)
        delete this->inventory[index];
    this->inventory.RemoveAll();
    this->UpdateAllViews(NULL);

    for (row = 0; row < WORLD_GRID_SIZE; row++) {
        for (index = 0; index < WORLD_GRID_SIZE; index++) {
            this->worldZones[row][index] = NULL;
            this->worldCells[row][index].zoneId = -1;
            this->worldCells[row][index].questStep = -1;
            this->worldCells[row][index].type = -1;
            this->worldCells[row][index].requiredTileId = -1;
            this->worldCells[row][index].rewardTileId = -1;
            this->worldCells[row][index].interactionTileId = -1;
            this->worldCells[row][index].visited = 0;
            this->worldCells[row][index].objectiveComplete = 0;
            this->worldCells[row][index].rewardComplete = 0;
        }
    }

    if (!this->loadZoneData())
        return 0;
    this->resetTmp = 0;
    if (loadingGame == 0) {
        int generated = 0;
        do {
            if (this->generateWorld(seed))
                generated++;
            else
                seed = randomPackedValue();
        } while (!generated);
        this->actorX = 0x160;
        this->actorY = 0xA0;
    }
    ((CDeskcppView *)view)->m_bBusy = 0;
    if (loadingGame == 0)
        this->mode = GAME_MODE_WORLD_START;
    this->revealMap = this->ignoreCollisions = 0;
    return 1;
}

Tile *CDeskcppDoc::resourceAt(int index)
{
    if (index >= 0 && index < resources.GetSize())
        return (Tile *)resources[index];
    return 0;
}

Zone *CDeskcppDoc::zoneAtIndex(int index)
{
    if (index >= 0 && index < this->zones.GetSize())
        return (Zone *)this->zones[index];
    return 0;
}

// Return the first tile-table index with this pointer, or -1 if absent.
int CDeskcppDoc::findTile(Tile *tile)
{
    int resourceIndex = -1;
    int count = this->resources.GetSize();

    for (int index = 0; index < count; ++index)
    {
        if (this->resources[index] == tile)
        {
            resourceIndex = index;
            break;
        }
    }

    return resourceIndex;
}

static inline Tile *tileAt(CDeskcppDoc *state, int tileId)
{
    return (Tile *)state->resources[tileId];
}

#include "BMPLIFE.H"

// Composite all three tile layers into the zone bitmap, in layer order.
void CDeskcppDoc::redrawZone()
{
    if (!this->activeZone)
    {
        this->bitmap->clear();
        return;
    }

    // This renderer uses width for rows and height for columns.
    for (int row = 0; row < this->activeZone->width; ++row)
    {
        int destY = row * TILE_PIXEL_SIZE;
        for (int column = 0; column < this->activeZone->height; ++column)
        {
            int destX = column * TILE_PIXEL_SIZE;
            int tileId;
            Tile *tile;

            tileId = this->activeZone->cell(column, row, 0);
            if (tileId >= 0)
                this->bitmap->copyPixels(
                    tileAt(this, tileId)->pixels,
                    TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY);

            tileId = this->activeZone->cell(column, row, 1);
            if (tileId >= 0)
            {
                tile = tileAt(this, tileId);
                if (tile->flags & TILE_FLAG_TRANSPARENT)
                    this->bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY, 0);
                else
                    this->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY);
            }

            tileId = this->activeZone->cell(column, row, 2);
            if (tileId >= 0)
            {
                tile = tileAt(this, tileId);
                if (tile->flags & TILE_FLAG_TRANSPARENT)
                    this->bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY, 0);
                else
                    this->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, destX, destY);
            }
        }
    }
}

// Mark placement sites in the 10x10 category grid and assign zero-based IDs.
int CDeskcppDoc::adjustGrid(int *grid, int *placementIds)
{
    int lastPlacementId, lastColumn, lastRow, found, swappedPlacementId;
    int leftClear, rightClear, upClear, downClear;
    int placementAttempts, stopPlacement;
    int scanPosition, scanFinished;
    int placementQuota, placementCount;
    int row, column, rowBase;
    int singleCount, directionalCount, baseCount;
    int *cellCode;

    singleCount = 0;
    directionalCount = 0;
    baseCount = 0;

    for (row = 0; row < WORLD_GRID_SIZE; ++row) {
        for (column = 0; column < WORLD_GRID_SIZE; ++column) {
            switch (grid[row * WORLD_GRID_SIZE + column]) {
            case WORLD_GRID_NORMAL:
            case WORLD_GRID_GATEWAY_PATH:
            case WORLD_GRID_BLOCKADE_PATH:
                ++baseCount;
                break;
            case WORLD_GRID_GATEWAY_START:
                ++singleCount;
                break;
            case WORLD_GRID_BLOCKADE_WEST:
            case WORLD_GRID_BLOCKADE_EAST:
            case WORLD_GRID_BLOCKADE_NORTH:
            case WORLD_GRID_BLOCKADE_SOUTH:
                ++directionalCount;
                break;
            }
        }
    }

    placementQuota = rand() % (baseCount / 5 + 1) + baseCount / 4
        - singleCount - directionalCount + 1;
    placementQuota -= 3;
    if (placementQuota < 4)
        placementQuota = 4;

    // Directional markers seed sites one or two cells into adjoining runs.
    placementCount = 0;
    for (row = 0; row < WORLD_GRID_SIZE; ++row) {
        for (column = 0; column < WORLD_GRID_SIZE; ++column) {
            switch (grid[row * WORLD_GRID_SIZE + column]) {
            case WORLD_GRID_BLOCKADE_WEST:
                if (grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_BLOCKADE_PATH)
                    break;
                if (column > 1 && grid[row * WORLD_GRID_SIZE + column - 2] == WORLD_GRID_BLOCKADE_PATH) {
                    grid[row * WORLD_GRID_SIZE + column - 2] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column - 2] = placementCount++;
                } else {
                    grid[row * WORLD_GRID_SIZE + column - 1] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column - 1] = placementCount++;
                }
                break;
            case WORLD_GRID_BLOCKADE_EAST:
                if (grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_BLOCKADE_PATH)
                    break;
                if (column < 8 && grid[row * WORLD_GRID_SIZE + column + 2] == WORLD_GRID_BLOCKADE_PATH) {
                    grid[row * WORLD_GRID_SIZE + column + 2] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column + 2] = placementCount++;
                } else {
                    grid[row * WORLD_GRID_SIZE + column + 1] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column + 1] = placementCount++;
                }
                break;
            case WORLD_GRID_BLOCKADE_NORTH:
                if (grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] != WORLD_GRID_BLOCKADE_PATH)
                    break;
                if (row * WORLD_GRID_SIZE > WORLD_GRID_SIZE && grid[row * WORLD_GRID_SIZE + column - 20] == WORLD_GRID_BLOCKADE_PATH) {
                    grid[row * WORLD_GRID_SIZE + column - 20] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column - 20] = placementCount++;
                } else {
                    grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] = placementCount++;
                }
                break;
            case WORLD_GRID_BLOCKADE_SOUTH:
                if (grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] != WORLD_GRID_BLOCKADE_PATH)
                    break;
                if (row * WORLD_GRID_SIZE < 80 && grid[row * WORLD_GRID_SIZE + column + 20] == WORLD_GRID_BLOCKADE_PATH) {
                    grid[row * WORLD_GRID_SIZE + column + 20] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column + 20] = placementCount++;
                } else {
                    grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = WORLD_GRID_QUEST_SITE;
                    placementIds[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] = placementCount++;
                }
                break;
            }
        }
    }

    // Follow each arrival gateway's path to its far endpoint.
    for (row = 0, rowBase = 0, cellCode = grid; rowBase < 100; ++row, rowBase += WORLD_GRID_SIZE) {
        for (column = 0; column < WORLD_GRID_SIZE; ++column, ++cellCode) {
            switch (*cellCode) {
            case WORLD_GRID_GATEWAY_END:
                switch (this->adjacentTile(column, row, grid)) {
                case WORLD_GRID_DIR_WEST:
                    scanPosition = column - 1;
                    scanFinished = 0;
                    do {
                        if (scanPosition < 0) {
                            scanPosition = 0;
                            ++scanFinished;
                        } else if (grid[scanPosition + rowBase] != WORLD_GRID_GATEWAY_PATH) {
                            ++scanPosition;
                            ++scanFinished;
                        } else {
                            --scanPosition;
                        }
                    } while (!scanFinished);
                    grid[scanPosition + rowBase] = WORLD_GRID_QUEST_SITE;
                    placementIds[scanPosition + rowBase] = placementCount++;
                    break;
                case WORLD_GRID_DIR_NORTH:
                    scanPosition = row - 1;
                    scanFinished = 0;
                    do {
                        if (scanPosition < 0) {
                            scanPosition = 0;
                            ++scanFinished;
                        } else if (grid[scanPosition * WORLD_GRID_SIZE + column] != WORLD_GRID_GATEWAY_PATH) {
                            ++scanPosition;
                            ++scanFinished;
                        } else {
                            --scanPosition;
                        }
                    } while (!scanFinished);
                    grid[scanPosition * WORLD_GRID_SIZE + column] = WORLD_GRID_QUEST_SITE;
                    placementIds[scanPosition * WORLD_GRID_SIZE + column] = placementCount++;
                    break;
                case WORLD_GRID_DIR_EAST:
                    scanPosition = column + 1;
                    scanFinished = 0;
                    do {
                        if (scanPosition > WORLD_GRID_LAST) {
                            scanPosition = WORLD_GRID_LAST;
                            ++scanFinished;
                        } else if (grid[rowBase + scanPosition] != WORLD_GRID_GATEWAY_PATH) {
                            --scanPosition;
                            ++scanFinished;
                        } else {
                            ++scanPosition;
                        }
                    } while (!scanFinished);
                    grid[rowBase + scanPosition] = WORLD_GRID_QUEST_SITE;
                    placementIds[rowBase + scanPosition] = placementCount++;
                    break;
                case WORLD_GRID_DIR_SOUTH:
                    scanPosition = row + 1;
                    scanFinished = 0;
                    do {
                        if (scanPosition > WORLD_GRID_LAST) {
                            scanPosition = WORLD_GRID_LAST;
                            ++scanFinished;
                        } else if (grid[scanPosition * WORLD_GRID_SIZE + column] != WORLD_GRID_GATEWAY_PATH) {
                            --scanPosition;
                            ++scanFinished;
                        } else {
                            ++scanPosition;
                        }
                    } while (!scanFinished);
                    grid[scanPosition * WORLD_GRID_SIZE + column] = WORLD_GRID_QUEST_SITE;
                    placementIds[scanPosition * WORLD_GRID_SIZE + column] = placementCount++;
                    break;
                }
                break;
            }
        }
    }

    // Prefer top/bottom edges early, then allow arbitrary candidate cells.
    stopPlacement = 0;
    placementAttempts = 0;
    do {
        if (placementCount >= placementQuota)
            ++stopPlacement;
        if (placementAttempts > 200)
            ++stopPlacement;

        if (placementAttempts < 50) {
            column = rand() % WORLD_GRID_SIZE;
            if (column > 0 && column < WORLD_GRID_LAST) {
                row = (rand() % 2) ? 0 : WORLD_GRID_LAST;
                goto tryPlacement;
            }
        } else {
            column = rand() % WORLD_GRID_SIZE;
        }
        row = rand() % WORLD_GRID_SIZE;

    tryPlacement:
        if (placementCount >= placementQuota)
            break;
        // Original continue skips the attempt-counter increment.
        if (this->cell(column, row) < 3 && placementAttempts < 150)
            continue;

        switch (grid[row * WORLD_GRID_SIZE + column]) {
        case WORLD_GRID_NORMAL:
        case WORLD_GRID_BLOCKADE_PATH:
            leftClear = 0;
            rightClear = 0;
            upClear = 0;
            downClear = 0;
            if (column == 0 || grid[row * WORLD_GRID_SIZE + column - 1] != WORLD_GRID_QUEST_SITE)
                leftClear = 1;
            if (column == WORLD_GRID_LAST || grid[row * WORLD_GRID_SIZE + column + 1] != WORLD_GRID_QUEST_SITE)
                rightClear = 1;
            if (row == 0 || grid[row * WORLD_GRID_SIZE + column - WORLD_GRID_SIZE] != WORLD_GRID_QUEST_SITE)
                upClear = 1;
            if (row == WORLD_GRID_LAST || grid[row * WORLD_GRID_SIZE + column + WORLD_GRID_SIZE] != WORLD_GRID_QUEST_SITE)
                downClear = 1;
            if (leftClear && rightClear && upClear && downClear) {
                grid[row * WORLD_GRID_SIZE + column] = WORLD_GRID_QUEST_SITE;
                placementIds[row * WORLD_GRID_SIZE + column] = placementCount;
                ++placementCount;
            }
            break;
        }
        if (placementCount >= placementQuota)
            break;
        ++placementAttempts;
    } while (!stopPlacement);

    // Move the last ID to a cell classified >= 3, swapping IDs if necessary.
    lastPlacementId = placementCount - 1;
    found = 0;
    for (row = 0; row < WORLD_GRID_SIZE; ++row) {
        for (column = 0; column < WORLD_GRID_SIZE; ++column) {
            if (placementIds[row * WORLD_GRID_SIZE + column] == lastPlacementId &&
                this->cell(column, row) < 3) {
                lastColumn = column;
                lastRow = row;
                found = 1;
                break;
            }
        }
        if (found)
            break;
    }

    if (found) {
        for (row = 0; row < WORLD_GRID_SIZE; ++row) {
            for (column = 0; column < WORLD_GRID_SIZE; ++column) {
                if (placementIds[row * WORLD_GRID_SIZE + column] >= 0 &&
                    this->cell(column, row) >= 3 &&
                    placementIds[row * WORLD_GRID_SIZE + column] != lastPlacementId) {
                    swappedPlacementId = placementIds[row * WORLD_GRID_SIZE + column];
                    placementIds[row * WORLD_GRID_SIZE + column] = lastPlacementId;
                    placementIds[lastRow * WORLD_GRID_SIZE + lastColumn] = swappedPlacementId;
                    found = 0;
                    break;
                }
            }
            if (!found)
                break;
        }
    }
    return placementCount;
}
