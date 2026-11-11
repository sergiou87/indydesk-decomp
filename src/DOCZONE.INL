// Linked-zone searches, placement, and owning item collections.
// Included by DESKDOC.CPP in translation-unit order.

#include "WORLD.H"
#include "ZENTITY.H"
#include "PUZZLE.H"

// Search this zone's item IDs, then follow type-9 objects to linked zones.
int CDeskcppDoc::hasRequiredTile(int zoneIndex, int id)
{
    int result = 0;
    Zone *zone = this->zoneAtIndex(zoneIndex);
    int index;
    int idCount;
    if (zone == 0)
        return 0;
    idCount = zone->reqIds.GetSize();
    for (index = 0; index < idCount; ++index) {
        if (zone->reqIds[index] == id) {
            result = 1;
            break;
        }
    }
    if (result == 0) {
        int objectCount = zone->objects.GetSize();
        for (index = 0; index < objectCount; ++index) {
            ZoneHotspot *object = (ZoneHotspot *)zone->objects[index];
            if (object != 0 && object->type == ZOBJ_DOOR_IN) {
                int linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = hasRequiredTile(linkedZoneIndex, id);
                if (result == 1)
                    break;
            }
        }
    }
    return result;
}

#include "WORLD.H"
int CDeskcppDoc::hasLinkedRewardTile(int zoneIndex, int id)
{
    int result = 0;
    Zone *zone = this->zoneAtIndex(zoneIndex);
    int index;
    int idCount;
    if (zone == 0)
        return 0;
    idCount = zone->outIds.GetSize();
    for (index = 0; index < idCount; ++index) {
        if (zone->outIds[index] == id) {
            result = 1;
            break;
        }
    }
    if (result == 0) {
        int objectCount = zone->objects.GetSize();
        for (index = 0; index < objectCount; ++index) {
            ZoneHotspot *object = (ZoneHotspot *)zone->objects[index];
            if (object != 0 && object->type == ZOBJ_DOOR_IN) {
                int linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = hasLinkedRewardTile(linkedZoneIndex, id);
                if (result == 1)
                    break;
            }
        }
    }
    return result;
}

#include "RUNTIME.H"

// Choose an unused interaction-tile ID, falling back to linked zones if none are available.
int CDeskcppDoc::getUseId(int zoneIndex)
{
    int result = -1;
    Zone *zone = this->zoneAtIndex(zoneIndex);

    if (zone == 0)
        return -1;

    int idCount = zone->useIds.GetSize();
    if (idCount > 0)
    {
        CWordArray candidates;
        for (int idIndex = 0; idIndex < idCount; idIndex++)
        {
            int id = (int)zone->useIds[idIndex];
            if (!this->containsObjectId(id))
                candidates.Add((WORD)id);
        }

        int candidateCount = candidates.GetSize();
        if (candidateCount <= 0)
            result = -1;
        else
            result = (int)candidates.GetAt(rand() % candidateCount);
    }

    if (result < 0)
    {
        int objectCount = zone->objects.GetSize();
        for (int objectIndex = 0; objectIndex < objectCount; objectIndex++)
        {
            ZoneHotspot *object = (ZoneHotspot *)
                zone->objects.GetAt(objectIndex);
            if (object != 0 && object->type == ZOBJ_DOOR_IN)
            {
                int linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = getUseId(linkedZoneIndex);
                if (result >= 0)
                    break;
            }
        }
    }

    return result;
}
#include "WORLD.H"

int CDeskcppDoc::containsTargetTile(int zoneIndex, int id)
{
    int result = 0;
    Zone *zone = this->zoneAtIndex(zoneIndex);
    int index;
    int idCount;

    if (zone == 0)
        return 0;

    idCount = zone->useIds.GetSize();
    // The -1 query tests this zone's list only; it does not follow links.
    if (id == -1)
        return idCount > 0;

    for (index = 0; index < idCount; ++index) {
        if (zone->useIds[index] == id) {
            result = 1;
            break;
        }
    }

    if (result == 0) {
        int objectCount = zone->objects.GetSize();
        for (index = 0; index < objectCount; ++index) {
            ZoneHotspot *object = (ZoneHotspot *)zone->objects[index];
            if (object != 0 && object->type == ZOBJ_DOOR_IN) {
                int linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = containsTargetTile(linkedZoneIndex, id);
                if (result == 1)
                    break;
            }
        }
    }

    return result;
}

#include "WORLD.H"

int CDeskcppDoc::findReqId(int zoneIndex, int id)
{
    int result = -1;
    Zone *zone = this->zoneAtIndex(zoneIndex);

    if (!zone)
        return -1;

    int idCount = zone->reqIds.GetSize();
    for (int idIndex = 0; idIndex < idCount; ++idIndex) {
        int candidateId = zone->reqIds[idIndex];
        if (candidateId == id) {
            result = candidateId;
            break;
        }
    }

    if (result < 0) {
        int objectCount = zone->objects.GetSize();
        for (int objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            ZoneHotspot *object = (ZoneHotspot *)zone->objects[objectIndex];
            if (object && object->type == ZOBJ_DOOR_IN) {
                int linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = findReqId(linkedZoneIndex, id);
                if (result >= 0)
                    break;
            }
        }
    }

    return result;
}

#include "RUNTIME.H"

// Activate a random type-0 object for the matching reward-tile ID.
int CDeskcppDoc::setAward(int zoneIndex, int id)
{
    int result = -1;
    CWordArray candidates;
    Zone *zone = this->zoneAtIndex(zoneIndex);
    int index;
    int objectIndex;
    int matchedId;
    int objectCount;
    int idCount;
    int linkedZoneIndex;
    ZoneHotspot *object;

    if (zone == 0)
        return -1;

    idCount = zone->outIds.GetSize();
    for (index = 0; index < idCount; ++index)
    {
        matchedId = (int)zone->outIds.GetAt(index);
        if (matchedId == id)
        {
            objectCount = zone->objects.GetSize();
            candidates.RemoveAll();
            objectIndex = 0;
            if (objectCount > 0)
            {
                do
                {
                    object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
                    if (object->type == ZOBJ_QUEST_ITEM)
                        candidates.Add((WORD)objectIndex);
                    ++objectIndex;
                } while (objectIndex < objectCount);
            }

            if (candidates.GetSize() > 0)
            {
                object = (ZoneHotspot *)zone->objects.GetAt(
                    candidates.GetAt(rand() % candidates.GetSize()));
                if (object != 0 && object->type == ZOBJ_QUEST_ITEM)
                {
                    result = matchedId;
                    object->param = matchedId;
                    object->enabled = 1;
                }
            }

            if (result >= 0)
                break;
        }
    }

    if (result == -1)
    {
        objectCount = zone->objects.GetSize();
        for (index = 0; index < objectCount; ++index)
        {
            object = (ZoneHotspot *)zone->objects.GetAt(index);
            if (object != 0 && object->type == ZOBJ_DOOR_IN)
            {
                linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = setAward(linkedZoneIndex, id);
                if (result >= 0)
                    break;
            }
        }
    }

    return result;
}

#include "RUNTIME.H"

// interaction-tile activation uses type-1 objects and also records the chosen ID.
int CDeskcppDoc::setUseId(int zoneIndex, int id)
{
    int result = -1;
    CWordArray candidates;
    Zone *zone = this->zoneAtIndex(zoneIndex);

    if (zone == NULL)
        return -1;

    int index;
    int objectCount;
    int idCount = zone->useIds.GetSize();
    for (index = 0; index < idCount; ++index)
    {
        int candidateId = (int)zone->useIds.GetAt(index);
        if (candidateId == id)
        {
            objectCount = zone->objects.GetSize();
            candidates.RemoveAll();
            int objectIndex = 0;
            if (objectCount > 0)
            {
                do
                {
                    if (((ZoneHotspot *)zone->objects.GetAt(objectIndex))->type == ZOBJ_QUEST_NPC)
                        candidates.Add((WORD)objectIndex);
                    ++objectIndex;
                } while (objectIndex < objectCount);
            }

            if (candidates.GetSize() > 0)
            {
                ZoneHotspot *object = (ZoneHotspot *)
                    zone->objects.GetAt(candidates.GetAt(rand() % candidates.GetSize()));
                if (object != NULL && object->type == ZOBJ_QUEST_NPC)
                {
                    result = candidateId;
                    object->param = candidateId;
                    object->enabled = 1;
                    this->useTileId = candidateId;
                }
            }

            if (result >= 0)
                break;
        }
    }

    if (result == -1)
    {
        objectCount = zone->objects.GetSize();
        for (index = 0; index < objectCount; ++index)
        {
            ZoneHotspot *object =
                (ZoneHotspot *)zone->objects.GetAt(index);
            if (object != NULL && object->type == ZOBJ_DOOR_IN)
            {
                int linkedZoneIndex = object->param;
                if (linkedZoneIndex >= 0)
                    result = setUseId(linkedZoneIndex, id);
                if (result >= 0)
                    break;
            }
        }
    }

    return result;
}

#include "RUNTIME.H"

int CDeskcppDoc::setupGoalZone(int zoneIndex,
    int selectionIndex, int auxiliary)
{
    Zone *zone;
    int requiredId;
    int nextId;
    int hasInteractionTile;
    int candidateId;
    int hasRequiredTile;
    int hasRewardTile;
    int chosenRewardTileId;

    zone = (Zone *)
        this->zones.GetAt(zoneIndex);
    if (zone == 0)
        return 0;
    if (zone->type != ZONE_TYPE_GOAL)
        return 0;

    requiredId = ((Puzzle *)
        this->puzzles.GetAt(
            this->questIds[selectionIndex]))->id;
    nextId = ((Puzzle *)
        this->puzzles.GetAt(
            this->questIds[selectionIndex + 1]))->id;

    if (!this->zoneAvailable(zoneIndex))
        return 0;

    hasInteractionTile = 0;
    candidateId = getUseId(zoneIndex);
    if (candidateId >= 0)
        hasInteractionTile = this->containsTargetTile(zoneIndex,
            candidateId);

    hasRequiredTile = this->hasRequiredTile(zoneIndex, requiredId);
    hasRewardTile = this->hasLinkedRewardTile(zoneIndex, nextId);
    if (!hasRequiredTile || !hasRewardTile)
        return 0;

    if (hasInteractionTile) {
        if (setUseId(zoneIndex, candidateId) >= 0) {
            this->useTileId = candidateId;
            this->awardTile = nextId;
            this->reqTileId = requiredId;
            this->questStep = selectionIndex;
            this->collectLinkedObjects(zoneIndex);
            return 1;
        }
        return 0;
    }

    candidateId = this->findReqId(zoneIndex, requiredId);
    chosenRewardTileId = setAward(zoneIndex, nextId);
    if (candidateId < 0 || chosenRewardTileId < 0)
        return 0;

    this->useTileId = -1;
    this->awardTile = nextId;
    this->reqTileId = requiredId;
    this->questStep = selectionIndex;
    this->collectLinkedObjects(zoneIndex);
    this->addId(requiredId, auxiliary);
    this->addId(nextId, auxiliary);
    return 1;
}

#include "RUNTIME.H"

int CDeskcppDoc::configureUseZone(int zoneIndex,
    int selectionIndex, int auxiliary)
{
    Zone *zone;
    Puzzle *requiredRecord;
    Puzzle *nextRecord;
    int index;
    int requiredIndex;
    int requiredId;
    int optionalId;
    int requiredPresent;
    int optionalPresent;

    if (zoneIndex < 0)
        return 0;

    zone = (Zone *)
        this->zones.GetAt(zoneIndex);
    if (zone == 0)
        return 0;
    if (zone->type != ZONE_TYPE_USE)
        return 0;
    if (!this->zoneAvailable(zoneIndex))
        return 0;

    requiredIndex = (int)this->questIds
        .GetAt(selectionIndex);
    if (selectionIndex <
            this->questIds.GetSize() - 1)
        index = (int)this->questIds
            [selectionIndex + 1];
    else
        index = -1;

    requiredRecord = (Puzzle *)
        this->puzzles.GetAt(requiredIndex);
    if (requiredRecord == 0)
        return 0;

    if (index >= 0) {
        nextRecord = (Puzzle *)
            this->puzzles.GetAt(index);
        if (nextRecord == 0)
            return 0;
    }

    requiredId = requiredRecord->id;
    optionalId = -1;
    if (index >= 0)
        optionalId = nextRecord->id;

    index = getUseId(zoneIndex);
    if (index < 0)
        return 0;

    // The next reward-tile requirement is optional; the current required-tile requirement is not.
    optionalPresent = 1;
    requiredPresent = this->hasRequiredTile(
        zoneIndex, requiredId);
    if (optionalId >= 0)
        optionalPresent = this->hasLinkedRewardTile(
            zoneIndex, optionalId);

    if (!requiredPresent || !optionalPresent)
        return 0;
    if (setUseId(zoneIndex, index) >= 0) {
        this->useTileId = index;
        this->awardTile = optionalId;
        this->reqTileId = requiredId;
        this->questStep = selectionIndex;
        this->addId(index, auxiliary);
        this->collectLinkedObjects(zoneIndex);
        return 1;
    }
    return 0;
}

#include "RUNTIME.H"

int CDeskcppDoc::assignRequiredTile(int zoneIndex, int recordIndex,
    int auxiliary, int id)
{
    int result = 0;
    int idFound = 0;
    int objectIndex;
    int idCount;
    int idIndex;
    int objectCount;
    Zone *zone;
    ZoneHotspot *object;
    ZoneHotspot *linkedObject;

    if (zoneIndex < 0)
        return 0;

    zone = (Zone *)
        this->zones.GetAt(zoneIndex);
    idCount = zone->reqIds.GetSize();
    for (idIndex = 0; idIndex < idCount; ++idIndex) {
        if (zone->reqIds.GetAt(idIndex) == (WORD)id) {
            idFound = 1;
            break;
        }
    }

    if (idFound) {
        objectCount = zone->objects.GetSize();
        for (objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
            if (object->type == ZOBJ_ITEM_LOCK) {
                addId(id, auxiliary);
                reqTileId = id;
                object->param = id;
                object->enabled = 1;
                result = 1;
                break;
            }
        }
    }

    if (result == 0) {
        objectCount = zone->objects.GetSize();
        for (objectIndex = 0; objectIndex < objectCount; ++objectIndex) {
            linkedObject = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
            if (linkedObject->type == ZOBJ_DOOR_IN) {
                result = assignRequiredTile(linkedObject->param, recordIndex, auxiliary,
                    id);
                if (result == 1)
                    break;
            }
        }
    }

    return result;
}

#include "RUNTIME.H"

int CDeskcppDoc::setAwardId(int zoneIndex, int recordIndex, int auxiliary,
    int id)
{
    int result = 0;
    int candidateFound;
    int idFound;
    int idIndex;
    int objectIndex;
    int count;
    Zone *zone;
    ZoneHotspot *object;

    candidateFound = idFound = 0;
    if (zoneIndex < 0)
        return 0;

    zone = (Zone *)
        this->zones.GetAt(zoneIndex);
    count = zone->outIds.GetSize();
    for (idIndex = 0; idIndex < count; ++idIndex) {
        if (zone->outIds.GetAt(idIndex) == (WORD)id) {
            idFound = 1;
            break;
        }
    }

    if (idFound) {
        count = zone->objects.GetSize();
        CWordArray candidates;
        candidates.RemoveAll();

        objectIndex = 0;
        if (count > 0) {
            do {
                if (((ZoneHotspot *)zone->objects.GetAt(objectIndex))->type == ZOBJ_QUEST_ITEM) {
                    candidateFound = 1;
                    candidates.Add((WORD)objectIndex);
                }
                ++objectIndex;
            } while (objectIndex < count);
        }

        if (candidateFound) {
            count = candidates.GetSize();
            object = (ZoneHotspot *)
                zone->objects.GetAt(candidates.GetAt(rand() % count));
            this->addId(id, auxiliary);
            this->awardTile = id;
            object->param = id;
            object->enabled = 1;
            result = 1;
        }
    }

    if (result == 0) {
        count = zone->objects.GetSize();
        for (objectIndex = 0; objectIndex < count; ++objectIndex) {
            object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
            if (object->type == ZOBJ_DOOR_IN) {
                result = setAwardId(object->param, recordIndex, auxiliary, id);
                if (result == 1)
                    break;
            }
        }
    }

    return result;
}

#include "RUNTIME.H"

int CDeskcppDoc::setupTradeZone(int zoneIndex,
    int selectionIndex, int auxiliary)
{
    Zone *zone;
    int requiredIndex;
    int nextIndex;
    int requiredId = -1;
    int optionalId = -1;
    int result;

    if (zoneIndex < 0)
        return 0;

    zone = (Zone *)
        this->zones.GetAt(zoneIndex);
    if (zone == 0)
        return 0;
    if (zone->type != 0xFUL)
        return 0;
    if (zone->useIds.GetSize() > 0)
        return 0;

    requiredIndex = (int)this->questIds
        .GetAt(selectionIndex);
    if (requiredIndex >= 0)
        requiredId = ((Puzzle *)
            this->puzzles.GetAt(requiredIndex))->id;

    // Original inclusive bound can read one entry past the selection list.
    if (selectionIndex <=
            this->questIds.GetSize() - 1) {
        nextIndex = (int)this->questIds
            .GetAt(selectionIndex + 1);
        if (nextIndex >= 0)
            optionalId = ((Puzzle *)
                this->puzzles.GetAt(nextIndex))->id;
    }

    this->addId(requiredId, auxiliary);
    this->addId(optionalId, auxiliary);

    if (!this->zoneAvailable(zoneIndex)) {
        // Original rollback repeats required-ID removal instead of removing both IDs.
        removeInventoryId(requiredId);
        removeInventoryId(requiredId);
        return 0;
    }

    result = this->assignRequiredTile(zoneIndex,
            requiredIndex, auxiliary, requiredId)
        ? setAwardId(zoneIndex, requiredIndex, auxiliary, optionalId) != 0 : 0;

    if (result) {
        this->questStep = selectionIndex;
        this->collectLinkedObjects(zoneIndex);
    }

    return result;
}

#include "RUNTIME.H"
#include "TILE.H"

// Tile capability flags select the object kind used for reward-tile placement.
int CDeskcppDoc::placeZoneChain(int zoneIndex, int tileId,
    int placementDepth)
{
    int result = 0;
    int idFound = 0;
    int index;
    int objectIndex;
    int count;
    Zone *zone;
    ZoneHotspot *object;

    if (zoneIndex < 0)
        return 0;
    if (this->zoneAvailable(zoneIndex)) {
        zone = (Zone *)
            this->zones.GetAt(zoneIndex);
        if (zone == 0)
            return 0;
        if (zone->reqIds.GetSize() > 0 || zone->useIds.GetSize() > 0)
            return 0;
        {
            count = zone->outIds.GetSize();
            for (index = 0; index < count; ++index) {
                if (zone->outIds.GetAt(index) == (WORD)tileId) {
                    idFound = 1;
                    break;
                }
            }

            if (idFound) {
                CWordArray candidates;
                candidates.RemoveAll();

                Tile *tile = (Tile *)
                    this->resources.GetAt(tileId);
                unsigned long kind = ZOBJ_QUEST_ITEM;
                if (tile->flags & TILE_FLAG_WEAPON)
                    kind = ZOBJ_QUEST_WEAPON;
                else if (tile->flags & TILE_FLAG_ITEM_LOCATOR)
                    kind = ZOBJ_MAP_ITEM;
                else if (tile->flags & TILE_FLAG_ITEM)
                    kind = ZOBJ_QUEST_ITEM;

                count = zone->objects.GetSize();
                index = 0;
                if (count > 0) {
                    do {
                        if (((ZoneHotspot *)zone->objects.GetAt(index))->type == kind) {
                            candidates.Add((WORD)index);
                            result = 1;
                        }
                        ++index;
                    } while (index < count);
                }

                if (result == 1) {
                    count = candidates.GetSize();
                    ZoneHotspot *chosen = (ZoneHotspot *)
                        zone->objects.GetAt(candidates.GetAt(rand() % count));
                    chosen->param = tileId;
                    chosen->enabled = 1;
                    this->addId(tileId, placementDepth);
                    this->awardTile = tileId;
                }
            }
            else {
                count = zone->objects.GetSize();
                for (objectIndex = 0; objectIndex < count; ++objectIndex) {
                    object = (ZoneHotspot *)zone->objects.GetAt(objectIndex);
                    if (object->type == ZOBJ_DOOR_IN) {
                        int linkedZoneIndex = object->param;
                        if (linkedZoneIndex >= 0)
                            result = placeZoneChain(linkedZoneIndex, tileId, placementDepth);
                        if (result == 1)
                            break;
                    }
                }
            }

            if (result == 1)
                this->collectLinkedObjects(zoneIndex);
            return result;
        }
    }
    return 0;
}

// Enable the MFC 2.5 release collection inlines before GAME.H disables
// inlines for afxwin.h; the original uses inline Add/GetSize/operator[].
#include <afxcoll.h>
#include "RUNTIME.H"

// Queue an unused required-tile ID and avoid reusing this zone's sole reward-tile ID.
int CDeskcppDoc::placeZoneObject(int zoneIndex, int placementDepth)
{
    CWordArray candidates;

    if (zoneIndex < 0)
        return 0;

    Zone *zone = (Zone *)
        this->zones.GetAt(zoneIndex);
    if (zone == NULL)
        return 0;

    int count = zone->reqIds.GetSize();
    if (count == 0)
        return 0;
    if (!this->zoneAvailable(zoneIndex))
        return 0;

    for (int idIndex = 0; idIndex < count; idIndex++) {
        int id = zone->reqIds[idIndex];
        if (!this->containsObjectId(id))
            candidates.Add(id);
    }

    if (candidates.GetSize() == 0)
        return 0;

    int candidateCount = candidates.GetSize();
    int chosenId = candidates[rand() % candidateCount];

    if (zone->outIds.GetSize() == 1) {
        int idE2 = zone->outIds[0];
        int found = 0;
        int placedCount =
            this->awardIds.GetSize();
        for (int placedIndex = 0; placedIndex < placedCount; placedIndex++) {
            if (this->awardIds[placedIndex] == idE2)
                found = 1;
        }
        if (found)
            return 0;
        this->awardIds.Add(idE2);
    }

    if (zone->type == ZONE_TYPE_GATEWAY_START)
        insertQueuedId(chosenId, 5);
    else
        insertQueuedId(chosenId, placementDepth);

    this->addId(chosenId, placementDepth);
    this->reqTileId = chosenId;
    this->collectLinkedObjects(zoneIndex);
    return 1;
}

#include "GAME.H"
#include "ITEMPLAC.H"

int CDeskcppDoc::containsObjectId(int id)
{
    int count = this->itemLedger.GetSize();
    if (count > 0) {
        for (int i = 0; i < count; ++i) {
            if (((ItemPlacement *)this->itemLedger[i])->tileId == id)
                return 1;
        }
    }
    return 0;
}

#include "RUNTIME.H"
#include "ITEMPLAC.H"

void CDeskcppDoc::insertQueuedId(int id, int auxiliary)
{
    ItemPlacement *entry = new ItemPlacement(id, auxiliary);
    if (entry != NULL)
        this->objects.InsertAt(0, entry);
}

#include "RUNTIME.H"

void CDeskcppDoc::removeQueuedId(int id)
{
    int count = this->objects.GetSize();

    for (int index = 0; index < count; ++index)
    {
        CObject *object =
            this->objects.GetAt(index);
        if (((ItemPlacement *)object)->tileId == id)
        {
            this->objects.RemoveAt(index, 1);
            delete object;
            return;
        }
    }
}

#include "RUNTIME.H"

void CDeskcppDoc::removeInventoryId(int id)
{
    int count = this->itemLedger.GetSize();

    for (int index = 0; index < count; ++index)
    {
        CObject *object =
            this->itemLedger.GetAt(index);
        if (((ItemPlacement *)object)->tileId == id)
        {
            this->itemLedger.RemoveAt(index, 1);
            delete object;
            return;
        }
    }
}

#include "WORLD.H"
#include "ITEMPLAC.H"

void CDeskcppDoc::addId(int id, int auxiliary)
{
    int count = this->itemLedger.GetSize();
    int found = 0;
    for (int index = 0; index < count; ++index)
    {
        CObject *object =
            this->itemLedger.GetAt(index);
        if (((ItemPlacement *)object)->tileId == id)
        {
            found = 1;
            break;
        }
    }
    if (!found)
    {
        ItemPlacement *entry = new ItemPlacement(id, auxiliary);
        if (entry != NULL)
            this->itemLedger.Add(entry);
    }
}

#include "GAME.H"

int CDeskcppDoc::isZoneExcluded(int zoneIndex)
{
    if (this->zones[zoneIndex] == 0)
        return 1;

    int count = this->excludedZones.GetSize();
    int found = 0;
    for (int i = 0; i < count; ++i) {
        if (this->excludedZones[i] == zoneIndex) {
            found = 1;
            break;
        }
    }
    return found;
}

#include "RUNTIME.H"

// GAME.H disables MFC inlines before afxcoll.h is seen; the original inlines
// CWordArray::Add (m_nSize read + SetAtGrow call), so enable the genuine
// collection inlines for this translation unit only.
#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

// Record a chosen zone in the generation exclusion list.
void CDeskcppDoc::excludeZone(int zoneIndex)
{
    this->excludedZones.Add((WORD)zoneIndex);
}
