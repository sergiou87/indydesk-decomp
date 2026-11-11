#include "ZENTITY.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "ZACTION.H"
#include "GAME.H"
#include <stddef.h>
#include "RUNTIME.H"
#include "ENTITYVW.H"
#include "WORLD.H"
#include "RUNTIME.H"
#include <string.h>
#include "SPEECH.H"

enum { ZoneTileLayers = ZONE_LAYER_COUNT };

enum {
    RegionInside = 0,
    RegionTop = 2,
    RegionBottom = 3,
    RegionLeft = 4,
    RegionRight = 5,
    RegionCorner = 99
};

// id == -1 removes an entity from animation processing; active enables updates.
ZoneEntity::ZoneEntity()
{
    id = -1;
    x = -1;
    y = -1;
    damage = 0;
    active = 1;
    aiPhase = 0;
    secondaryX = 0;
    secondaryY = 0;
    shot_dx = 0;
    shot_dy = 0;
    auxStep = 0;
    behaviorCount = falling = 0;
    retreat = auxWord = 0;
    animIdx = 0;
}

ZoneEntity::~ZoneEntity()
{
}

Tile::Tile()
{
    flags = 0;
    name = "";
#if _SPANISH
    gender = 0;
#endif
}

Tile::~Tile()
{
}

ZoneHotspot::ZoneHotspot()
{
    type = ZOBJ_QUEST_ITEM;
    x = y = 0;
    enabled = 0;
    param = -1;
}

// Type, x/y/enabled words, then a type-dependent extra word.
void ZoneHotspot::readTypedRecord(CFile* file)
{
    int recordExtra;
    int recordWords[3];

    file->Read(&type, sizeof(type));
    file->Read(recordWords, sizeof(recordWords));
    x = recordWords[0];
    y = recordWords[1];
    enabled = recordWords[2];

    switch (type) {
    default:
        // Unknown types consume the extra word but discard its value.
        file->Read(&recordExtra, sizeof(recordExtra));
        param = -1;
        enabled = 1;
        break;

    case ZOBJ_QUEST_ITEM:
    case ZOBJ_QUEST_NPC:
    case ZOBJ_QUEST_WEAPON:
    case ZOBJ_MAP_ITEM:
        file->Read(&recordExtra, sizeof(recordExtra));
        param = recordExtra;
        enabled = 0;
        break;

    case ZOBJ_VEHICLE_TO:
    case ZOBJ_VEHICLE_BACK:
    case ZOBJ_ITEM:
    case ZOBJ_NPC:
    case ZOBJ_WEAPON:
    case ZOBJ_DOOR_IN:
    case ZOBJ_ITEM_LOCK:
        file->Read(&recordExtra, sizeof(recordExtra));
        param = recordExtra;
        enabled = 1;
        break;
    }
}

ZoneHotspot::~ZoneHotspot()
{
}

#include "ZONETYPE.H"

Zone::Zone(int zoneWidth, int zoneHeight)
{
    int column, row;

    width = zoneWidth;
    height = zoneHeight;
    entered = 0;
    // Original constructor uses [x][y], unlike the [y][x] cell accessors.
    for (column = 0; column < width; column++)
        for (row = 0; row < height; row++) {
            tiles[column][row][0] = -1;
            tiles[column][row][1] = -1;
            tiles[column][row][2] = -1;
        }
    type = ZONE_TYPE_EMPTY;
    savedState[0] = 0;
    savedState[1] = -1;
}

// Return the first enabled object at this tile, not every coincident object.
ZoneHotspot* Zone::findEnabledHotspot(int x, int y)
{
    ZoneHotspot* result = 0;
    int count = this->objects.GetSize();
    for (int objectIndex = 0; objectIndex < count; ++objectIndex)
    {
        ZoneHotspot* object = (ZoneHotspot *) this->objects[objectIndex];
        if (object->x == x && object->y == y && object->enabled == 1)
        {
            result = object;
            break;
        }
    }
    return result;
}

int Zone::classify(int x, int y)
{
    int result;

    if (x >= 0 && x < width && y >= 0 && y < height)
        result = RegionInside;
    else if (type == ZONE_TYPE_ROOM)
        result = 1;
    else if (x < 0 && y >= 0 && y < height)
        result = RegionLeft;
    else if (x >= width && y >= 0 && y < height)
        result = RegionRight;
    else if (y < 0 && x >= 0 && x < width)
        result = RegionTop;
    else if (y >= height && x >= 0 && x < width)
        result = RegionBottom;
    else
        result = RegionCorner;

    return result;
}

int Zone::cell(int x, int y, int layer)
{
    if (x < 0 || y < 0 || x >= width || y >= height ||
        layer < 0 || layer > ZoneTileLayers - 1)
        return -1;

    return tiles[y][x][layer];
}

void Zone::setCell(int x, int y, int layer, int value)
{
    if (x < 0 || y < 0 || x >= width || y >= height ||
        layer < 0 || layer > ZoneTileLayers - 1)
        return;

    tiles[y][x][layer] = value;
}

Zone::~Zone()
{
    int index, count;

    count = objects.GetSize();
    for (index = 0; index < count; index++)
        delete objects[index];
    objects.RemoveAll();

    count = actions.GetSize();
    for (index = 0; index < count; index++)
        delete actions[index];
    actions.RemoveAll();

    count = entities.GetSize();
    for (index = 0; index < count; index++)
        delete entities[index];
    entities.RemoveAll();

    reqIds.RemoveAll();
    outIds.RemoveAll();
    useIds.RemoveAll();
}

void Zone::enableLoadedHotspots()
{
    int count = this->objects.GetSize();
    for (int objectIndex = 0; objectIndex < count; ++objectIndex) {
        ZoneHotspot* object = (ZoneHotspot *)this->objects[objectIndex];
        switch (object->type) {
        case ZOBJ_ITEM:
        case ZOBJ_NPC:
        case ZOBJ_WEAPON:
        case ZOBJ_DOOR_IN:
        case ZOBJ_DOOR_OUT:
            object->enabled = 1;
            break;
        }
    }
}

// Accumulate damage; at the threshold, conditionally clear the old tile and invalidate id.
int Zone::damageEntity(int x, int y,
    CObArray* animations, int damage, CDeskcppDoc* state,
    CDeskcppView* view)
{
    int entityCount =
        this->entities.GetSize();
    int animationCount = animations->GetSize();

    for (int entityIndex = 0; entityIndex < entityCount; ++entityIndex) {
        ZoneEntity* entity =
            (ZoneEntity*)this->entities.GetAt(entityIndex);
        int animationId;
        if (entity != 0 && entity->active != 0 &&
            entity->x == x && entity->y == y &&
            (animationId = entity->id) < animationCount && animationId >= 0) {
            ActorAnimation* animation =
                (ActorAnimation*)animations->GetAt(animationId);
            entity->damage += damage;
            if (entity->damage >= animation->nHealth) {
                view->playSound(SOUND_ID_ENTITY_HIT);

                animation = (ActorAnimation*)
                    state->animations.GetAt(entity->id);
                if (animation->nEffect >= 0) {
                    ActorAnimation* chainedAnimation =
                        (ActorAnimation*)
                            state->animations.GetAt(animation->nEffect);
                    int resourceIndex = state->findTile(
                        chainedAnimation->selectFrame(0,
                            entity->shot_dx, entity->shot_dy, 0,
                            &state->resources));

                    if (this->cell(
                            entity->secondaryX, entity->secondaryY, 1) == resourceIndex) {
                        this->setCell(
                            entity->secondaryX, entity->secondaryY, 1, -1);
                        view->redrawCell(entity->secondaryX, entity->secondaryY);
                    }
                }

                entity->id = -1;
                return 1;
            }
            break;
        }
    }

    return 0;
}

#pragma intrinsic(strcmp)

// Optional IZON chunk; a different tag rewinds the complete eight-byte header.
void RoomTileReader::read(CFile* file)
{
    char tag[5];
    unsigned long chunkSize;
    int row;

    file->Read(tag, 4);
    tag[4] = '\0';
    file->Read(&chunkSize, sizeof(chunkSize));

    if (strcmp(tag, "IZON") != 0) {
        file->Seek(-8L, CFile::current);
        return;
    }

    file->Read(&((Zone *)this)->width, sizeof(((Zone *)this)->width));
    file->Read(&((Zone *)this)->height, sizeof(((Zone *)this)->height));
    file->Read(&((Zone *)this)->type, sizeof(((Zone *)this)->type));

    for (row = 0; row < ((Zone *)this)->width; ++row)
        file->Read(((Zone *)this)->tiles[row], ((Zone *)this)->height * ZoneTileLayers * sizeof(int));
}

// Save format: objects/state always present; full state adds tiles, entities and actions.
// Each entity contributes sixteen separate signed words, not its CObject prefix.
void Zone::readZone(CFile* file, int includeFullState)
{
    int index;
    int count;

    if (includeFullState) {
        file->Read(&this->savedState[0], sizeof(this->savedState[0]));
        file->Read(&this->savedState[1], sizeof(this->savedState[1]));
        file->Read(&this->savedState[2], sizeof(this->savedState[2]));
        file->Read(&this->savedState[3], sizeof(this->savedState[3]));

        for (index = 0; index < this->width; ++index)
            file->Read(this->tiles[index], this->height * ZoneTileLayers * sizeof(int));
    }

    file->Read(&this->entered, sizeof(this->entered));
    file->Read(&count, sizeof(count));
    for (index = 0; index < count; ++index) {
        ZoneHotspot* object = (ZoneHotspot*)this->objects[index];
        file->Read(&object->enabled, sizeof(object->enabled));
        file->Read(&object->param, sizeof(object->param));
    }

    if (includeFullState) {
        file->Read(&count, sizeof(count));
        for (index = 0; index < count; ++index) {
            ZoneEntity* entity = (ZoneEntity*)this->entities[index];
            file->Read(&entity->id, sizeof(entity->id));
            file->Read(&entity->x, sizeof(entity->x));
            file->Read(&entity->y, sizeof(entity->y));
            file->Read(&entity->damage, sizeof(entity->damage));
            file->Read(&entity->active, sizeof(entity->active));
            file->Read(&entity->aiPhase, sizeof(entity->aiPhase));
            file->Read(&entity->secondaryX, sizeof(entity->secondaryX));
            file->Read(&entity->secondaryY, sizeof(entity->secondaryY));
            file->Read(&entity->behaviorCount, sizeof(entity->behaviorCount));
            file->Read(&entity->falling, sizeof(entity->falling));
            file->Read(&entity->retreat, sizeof(entity->retreat));
            file->Read(&entity->auxWord, sizeof(entity->auxWord));
            file->Read(&entity->shot_dx, sizeof(entity->shot_dx));
            file->Read(&entity->shot_dy, sizeof(entity->shot_dy));
            file->Read(&entity->auxStep, sizeof(entity->auxStep));
            file->Read(&entity->animIdx, sizeof(entity->animIdx));
        }

        file->Read(&count, sizeof(count));
        for (index = 0; index < count; ++index)
            file->Read(&((ZoneAction*)this->actions[index])->state,
                sizeof(((ZoneAction*)this->actions[index])->state));
    }
}

void Zone::writeZone(CFile* file, int includeFullState)
{
    int index;
    int count;

    if (includeFullState) {
        file->Write(&this->savedState[0], sizeof(this->savedState[0]));
        file->Write(&this->savedState[1], sizeof(this->savedState[1]));
        file->Write(&this->savedState[2], sizeof(this->savedState[2]));
        file->Write(&this->savedState[3], sizeof(this->savedState[3]));

        for (index = 0; index < this->width; ++index) {
            file->Write(this->tiles[index], this->height * ZoneTileLayers * sizeof(int));
        }
    }

    file->Write(&this->entered, sizeof(this->entered));
    count = this->objects.GetSize();
    file->Write(&count, sizeof(count));
    for (index = 0; index < count; ++index) {
        ZoneHotspot* object = (ZoneHotspot*)this->objects[index];
        file->Write(&object->enabled, sizeof(object->enabled));
        file->Write(&object->param, sizeof(object->param));
    }

    if (includeFullState) {
        count = this->entities.GetSize();
        file->Write(&count, sizeof(count));
        for (index = 0; index < count; ++index) {
            ZoneEntity* entity = (ZoneEntity*)this->entities[index];
            file->Write(&entity->id, sizeof(entity->id));
            file->Write(&entity->x, sizeof(entity->x));
            file->Write(&entity->y, sizeof(entity->y));
            file->Write(&entity->damage, sizeof(entity->damage));
            file->Write(&entity->active, sizeof(entity->active));
            file->Write(&entity->aiPhase, sizeof(entity->aiPhase));
            file->Write(&entity->secondaryX, sizeof(entity->secondaryX));
            file->Write(&entity->secondaryY, sizeof(entity->secondaryY));
            file->Write(&entity->behaviorCount, sizeof(entity->behaviorCount));
            file->Write(&entity->falling, sizeof(entity->falling));
            file->Write(&entity->retreat, sizeof(entity->retreat));
            file->Write(&entity->auxWord, sizeof(entity->auxWord));
            file->Write(&entity->shot_dx, sizeof(entity->shot_dx));
            file->Write(&entity->shot_dy, sizeof(entity->shot_dy));
            file->Write(&entity->auxStep, sizeof(entity->auxStep));
            file->Write(&entity->animIdx, sizeof(entity->animIdx));
        }

        count = this->actions.GetSize();
        file->Write(&count, sizeof(count));
        for (index = 0; index < count; ++index) {
            file->Write(&((ZoneAction*)this->actions[index])->state,
                sizeof(((ZoneAction*)this->actions[index])->state));
        }
    }
}

// ZAUX: one discarded word, counted id/x/y triples, then counted required-tile IDs.
void Zone::readEntitiesAndItems(CFile* file)
{
    int count;
    int entityIndex;
    int entityCount;
    int idIndex;
    int idCount;
    ZoneEntity* entity;

    file->Read(&count, sizeof(count));
    file->Read(&count, sizeof(count));
    if (count > 0) {
        entityCount = count;
        for (entityIndex = 0; entityIndex < entityCount; entityIndex++) {
            entity = new ZoneEntity;
            file->Read(&entity->id, sizeof(entity->id));
            file->Read(&entity->x, sizeof(entity->x));
            file->Read(&entity->y, sizeof(entity->y));
            this->entities.Add(entity);
        }
    }

    file->Read(&count, sizeof(count));
    if (count > 0) {
        idCount = count;
        for (idIndex = 0; idIndex < idCount; idIndex++) {
            int id;
            file->Read(&id, sizeof(id));
            this->reqIds.Add(id);
        }
    }
}

// Append the counted signed-word IDs from ZAX2.
void Zone::readRewardItems(CFile* file)
{
    int count;
    int idIndex;
    int idCount;
    int id;

    file->Read(&count, sizeof(count));
    if (count > 0) {
        idCount = count;
        for (idIndex = 0; idIndex < idCount; idIndex++) {
            file->Read(&id, sizeof(id));
            this->outIds.Add(id);
        }
    }
}

// Append the counted signed-word IDs from ZAX3.
void Zone::readTriggerItems(CFile* file)
{
    int count;
    int idIndex;
    int idCount;
    int id;

    file->Read(&count, sizeof(count));
    if (count > 0) {
        idCount = count;
        for (idIndex = 0; idIndex < idCount; idIndex++) {
            file->Read(&id, sizeof(id));
            this->useIds.Add(id);
        }
    }
}

enum { TileBlocksMovement = TILE_FLAG_OBJECT };

// Original helper has no bounds check and uses [x][y], unlike cell().
int Zone::isTileOpen(int x, int y, CObArray* tileList)
{
    int tileId = tiles[x][y][1];
    if (tileId < 0)
        return 1;
    return !(((Tile*)tileList->GetAt(tileId))->flags & TileBlocksMovement);
}

enum {
    DetourOutside = -1,
    DetourBlocked = 0,
    DetourStraight = 1,
    DetourAdjustRight = 2,
    DetourAdjustLeft = 3,
    DetourAdjustDown = 4,
    DetourAdjustUp = 5
};

// Try a one-tile step, using the tick low bit to choose the first side to try.
// The result tells the caller how to adjust dx/dy, not the final coordinates.
int FAR PASCAL findZoneDetour(int x, int y, int dx, int dy,
    CObArray* resources, int allowOccupiedDetour, Zone* zone)
{
    int sideBias;
    int foundDetour = 0;
    int nextX = dx + x;
    int nextY = dy + y;
    int intendedX, intendedY, candidate;

    if (nextX >= 0 && nextY >= 0 &&
        nextX < zone->width && nextY < zone->height) {
        sideBias = (GetTickCount() & 1) ? -1 : 1;
        intendedX = nextX;
        intendedY = nextY;

        if (zone->cell(nextX, nextY, 1) >= 0) {
            if (dx == 0 && dy != 0) {
                candidate = nextX - sideBias;
                if (candidate >= 0 &&
                    (zone->cell(candidate, nextY, 1) < 0 || allowOccupiedDetour)) {
                    nextX = candidate;
                    ++foundDetour;
                }
                if (!foundDetour) {
                    candidate = nextX + sideBias;
                    if (candidate < zone->width &&
                        (zone->cell(candidate, nextY, 1) < 0 || allowOccupiedDetour)) {
                        nextX = candidate;
                        ++foundDetour;
                    }
                }
            } else if (dy == 0 && dx != 0) {
                candidate = nextY - sideBias;
                if (candidate >= 0 &&
                    (zone->cell(nextX, candidate, 1) < 0 || allowOccupiedDetour)) {
                    nextY = candidate;
                    ++foundDetour;
                }
                if (!foundDetour) {
                    candidate = nextY + sideBias;
                    if (candidate < zone->height &&
                        (zone->cell(nextX, candidate, 1) < 0 || allowOccupiedDetour)) {
                        nextY = candidate;
                        ++foundDetour;
                    }
                }
            } else {
                if (dx < 0)
                    candidate = nextX + 1;
                else
                    candidate = nextX - 1;
                if (zone->cell(candidate, nextY, 1) < 0 || allowOccupiedDetour) {
                    nextX = candidate;
                    ++foundDetour;
                }
                if (!foundDetour) {
                    if (dy < 0)
                        candidate = nextY + 1;
                    else
                        candidate = nextY - 1;
                    if (zone->cell(nextX, candidate, 1) < 0 || allowOccupiedDetour) {
                        nextY = candidate;
                        ++foundDetour;
                    }
                }
            }

            if (!foundDetour)
                return DetourBlocked;
            if (intendedY > nextY)
                return DetourAdjustUp;
            if (intendedY < nextY)
                return DetourAdjustDown;
            if (intendedX > nextX)
                return DetourAdjustLeft;
            if (intendedX < nextX)
                return DetourAdjustRight;
            return DetourBlocked;
        }
        return DetourStraight;
    }
    return DetourOutside;
}

// Evaluate conditions in order and combine matching actions' command results.
// Pickup leaves the new mode in place instead of restoring the caller's mode.
int Zone::evaluateActions(int event, int x, int y,
    int dx, int dy, int unused, CDC* dc,
    CDeskcppDoc* state, CDeskcppView* view)
{
    int resultFlags = 0;
    int actionCount = this->actions.GetSize();
    if (actionCount == 0)
        return 0;

    int savedMode = state->mode;
    state->mode = GAME_MODE_SCRIPT;

    for (int actionIndex = 0; actionIndex < actionCount; ++actionIndex) {
        if (view->m_hWaveMix != 0)
            WaveMixPump();
        if (state != 0 && state->endState != 0)
            break;

        ZoneAction* action =
            (ZoneAction*)
                this->actions[actionIndex];
        if (action->state == 1)
            continue;

        int matches = 1;
        int conditionCount = action->conditions.GetSize();
        for (int conditionIndex = 0; conditionIndex < conditionCount;
             ++conditionIndex) {
            if (!matches)
                break;
            ActionCondition *condition =
                (ActionCondition *)
                    action->conditions.GetAt(conditionIndex);

            switch (condition->opcode) {
            case ZCOND_CLICK_TILE:
                if (event == ACTION_EVENT_BUMP || event == ACTION_EVENT_USE_ITEM || event == ACTION_EVENT_ENTER ||
                    view->steer == 0)
                    matches = 0;
                else if (state->clickX != condition->operands[0] ||
                    state->clickY != condition->operands[1])
                    matches = 0;
                else if (this->tiles[y][x][condition->operands[2]] != condition->operands[3])
                    matches = 0;
                break;

            case ZCOND_STAND_ON_TILE:
                if (event != ACTION_EVENT_STAND)
                    matches = 0;
                else if (condition->operands[0] != x || condition->operands[1] != y ||
                    this->tiles[y][x][0] != condition->operands[2])
                    matches = 0;
                break;

            case ZCOND_BUMP_TILE:
                if (event != ACTION_EVENT_BUMP)
                    matches = 0;
                else if (condition->operands[0] - dx != x ||
                    condition->operands[1] - dy != y ||
                    this->tiles[y + dy][x + dx][1] != condition->operands[2])
                    matches = 0;
                break;

            case ZCOND_USE_ITEM:
                {
                    if (event != ACTION_EVENT_USE_ITEM || condition->operands[0] != x ||
                        condition->operands[1] != y ||
                        this->tiles[y][x]
                            [condition->operands[2]] !=
                            condition->operands[3]) {
                        matches = 0;
                        break;
                    }

                    int resourceIndex;
                    if (condition->operands[4] == -1)
                        resourceIndex = ((MapCell *)
                            &state->worldCells
                                [state->row]
                                [state->column])
                            ->requiredTileId;
                    else
                        resourceIndex = condition->operands[4];

                    if (resourceIndex >= 0 &&
                        state->resources[resourceIndex] !=
                            state->selectedResource)
                        matches = 0;
                }
                break;

            case ZCOND_FIRST_ENTER:
                {
                    if (event != ACTION_EVENT_ENTER ||
                        this->entered != 0 || state == 0) {
                        matches = 0;
                        break;
                    }

                    int column, row;
                    if (state->findZoneCell(
                            state->findZone(this),
                            &column, &row) != 0 &&
                        ((MapCell *)
                            &state->worldCells
                                [state->row]
                                [state->column])
                            ->visited == 1)
                        matches = 0;
                }
                break;

            case ZCOND_ENTER:
                if (event != ACTION_EVENT_ENTER)
                    matches = 0;
                break;

            case ZCOND_COUNTER_IS:
                // Original unsigned test cannot reject a negative event.
                if ((UINT)event < 0 || condition->operands[0] !=
                    this->savedState[0])
                    matches = 0;
                break;

            case ZCOND_DEBUG_NONNEGATIVE:
                if (condition->operands[0] < 0)
                    TRACE0("condition 7\n");
                break;

            case ZCOND_GAME_LOST:
                if (state->result != -1)
                    matches = 0;
                break;

            case ZCOND_GAME_WON:
                if (state->result != 1)
                    matches = 0;
                break;

            case ZCOND_HAS_ITEM:
                {
                    if (state == 0) {
                        matches = 0;
                        break;
                    }

                    int resourceIndex;
                    if (condition->operands[0] == -1)
                        resourceIndex = ((MapCell *)
                            &state->worldCells
                                [state->row]
                                [state->column])
                            ->rewardTileId;
                    else
                        resourceIndex = condition->operands[0];

                    Tile *resource = (Tile *)state->resources[resourceIndex];
                    int inventoryCount =
                        state->inventory.GetSize();
                    int found = 0;
                    for (int inventoryIndex = 0;
                         inventoryIndex < inventoryCount; ++inventoryIndex) {
                        if (((InventoryEntry*)
                                state->inventory[inventoryIndex])
                                ->tile == resource)
                            found = 1;
                    }
                    if (!found)
                        matches = 0;
                }
                break;

            case ZCOND_RANDOM_READY:
                if (this->savedState[1] < 0)
                    matches = 0;
                break;

            case ZCOND_RANDOM_GREATER:
                if (condition->operands[0] >=
                    this->savedState[1])
                    matches = 0;
                break;

            case ZCOND_RANDOM_IS:
                if (condition->operands[0] !=
                    this->savedState[1])
                    matches = 0;
                break;

            case ZCOND_RANDOM_LESS:
                if (condition->operands[0] <=
                    this->savedState[1])
                    matches = 0;
                break;

            case ZCOND_REWARD_COMPLETE:
                if (((MapCell *)
                        &state->worldCells
                            [state->row]
                            [state->column])
                        ->rewardComplete == 0)
                    matches = 0;
                break;

            case ZCOND_ZONE_READY:
                if (event != ACTION_EVENT_ZONE_READY)
                    matches = 0;
                break;

            case ZCOND_ENTITY_DEAD:
                {
                    // Original bound is >, not >=; negative indices are unchecked.
                    register int entityIndex = condition->operands[0];
                    if (entityIndex > this->entities.GetSize() ||
                        ((ZoneEntity *)this->entities[entityIndex])->id != -1)
                        matches = 0;
                }
                break;

            case ZCOND_ALL_ENTITIES_DEAD:
                {
                    int activeCount = 0;
                    int entityCount = this->entities.GetSize();
                    for (int entityIndex = 0;
                         entityIndex < entityCount; ++entityIndex) {
                        if (((ZoneEntity *)this->entities[entityIndex])->id >= 0)
                            ++activeCount;
                    }
                    if (activeCount != 0)
                        matches = 0;
                }
                break;

            case ZCOND_TILE_IS:
                if (this->tiles[condition->operands[2]]
                                                   [condition->operands[1]]
                                                   [condition->operands[3]] !=
                        condition->operands[0])
                    matches = 0;
                break;

            case ZCOND_REQUIRED_ITEM_IS:
                if (state == 0 ||
                    ((MapCell *)
                        &state->worldCells
                            [state->row]
                            [state->column])
                        ->requiredTileId != condition->operands[0])
                    matches = 0;
                break;

            case ZCOND_GOAL_ITEM_IS:
                if (state == 0 ||
                    state->goalTile !=
                        condition->operands[0])
                    matches = 0;
                break;

            case ZCOND_HEALTH_LESS:
                if (401 - 100 * state->band -
                        state->status >=
                        condition->operands[0])
                    matches = 0;
                break;

            default:
                break;
            }
        }

        if (matches && action->state == 0)
            resultFlags |= executeAction(actionIndex, dc, state, view);
    }

    if (resultFlags & ACTION_RESULT_PICKUP)
        return resultFlags;
    state->mode = savedMode;
    return resultFlags;
}

#define CELL (state->worldCells[state->row][state->column])

enum { TilePixelSize = TILE_PIXEL_SIZE, ScriptDelayTicks = 100 };

// Run the selected command list, accumulating effects for the caller.
// Disabling is deferred until normal completion; movement may return early.
int Zone::executeAction(int actionIndex, CDC* dc,
    CDeskcppDoc* state, CDeskcppView* view)
{
    int resultFlags = 0;
    int tileX = state->actorX / TilePixelSize;
    int tileY = state->actorY / TilePixelSize;
    int viewX = state->actorX - state->viewport.left;
    int viewY = state->actorY - state->viewport.top;
    ZoneAction* action =
        (ZoneAction*)this->actions[actionIndex];
    int commandCount = action->commands.GetSize();
    int disableAction = 0;
    MSG message;
    int commandIndex;

    for (commandIndex = 0; commandIndex < commandCount; commandIndex++) {
        if (view->m_hWaveMix)
            WaveMixPump();
        // Original probe filters only WM_CREATE and never removes a message.
        PeekMessage(&message, NULL, WM_CREATE, WM_CREATE, PM_NOREMOVE);

        ActionCommand* command =
            (ActionCommand*)action->commands.GetAt(commandIndex);
        switch (command->opcode) {
        case ZCMD_SET_TILE:
            this->tiles[command->operands[1]][command->operands[0]]
                [command->operands[2]] = command->operands[3];
            resultFlags |= ACTION_RESULT_TILES;
            break;

        case ZCMD_MOVE_TILE:
            {
                int tileId = this->tiles[command->operands[1]]
                    [command->operands[0]][command->operands[2]];
                this->tiles[command->operands[1]][command->operands[0]]
                    [command->operands[2]] = -1;
                this->tiles[command->operands[4]][command->operands[3]]
                    [command->operands[2]] = tileId;
                resultFlags |= ACTION_RESULT_TILES;
            }
            break;

        case ZCMD_REMOVE_TILE:
            this->tiles[command->operands[1]][command->operands[0]]
                [command->operands[2]] = -1;
            resultFlags |= ACTION_RESULT_TILES;
            break;

        case ZCMD_ENABLE_HOTSPOT:
            {
                int objectIndex = command->operands[0];
                int objectCount = this->objects.GetSize();
                if (objectIndex >= 0 && objectCount > objectIndex)
                    ((ZoneHotspot*)this->objects[objectIndex])->enabled = 1;
                resultFlags |= ACTION_RESULT_HOTSPOTS;
            }
            break;

        case ZCMD_DISABLE_HOTSPOT:
            {
                int objectIndex = command->operands[0];
                int objectCount = this->objects.GetSize();
                if (objectIndex >= 0 && objectCount > objectIndex) {
                    ((ZoneHotspot*)this->objects[objectIndex])->enabled = 0;
                    resultFlags |= ACTION_RESULT_HOTSPOTS;
                }
            }
            break;

        case ZCMD_SPEAK_ACTOR:
        case ZCMD_SPEAK_AT:
            {
                if (state->endState != 0)
                    break;
                CSpeechDlg dialog(view);
                if (command->opcode == ZCMD_SPEAK_ACTOR) {
                    dialog.m_nAnchorX = viewX + TilePixelSize / 2;
                    dialog.m_nAnchorY = viewY + TilePixelSize / 2;
                } else if (command->opcode == ZCMD_SPEAK_AT) {
                    dialog.m_nAnchorX = command->operands[0] * TilePixelSize -
                        state->viewport.left + TilePixelSize / 2;
                    dialog.m_nAnchorY = command->operands[1] * TilePixelSize -
                        state->viewport.top + TilePixelSize / 2;
                }
                // Replace the first marker with the cell resource's name.
                CString speechText;
                speechText = command->text;
                int markerPos = speechText.FindOneOf("\xA2");
                if (markerPos >= 0) {
                    int resourceIndex = CELL.requiredTileId;
                    if (resourceIndex >= 0) {
#if _SPANISH
                        Tile *resourceTile = (Tile*)
                            state->resources[CELL.requiredTileId];
                        CString resourceName(resourceTile->name);
#else
                        CString resourceName(((Tile*)
                            state->resources[CELL.requiredTileId])->name);
#endif
                        CString prefix = speechText.Left(markerPos);
                        char initial = resourceName[0];
                        if (initial >= 'A')
                            initial = toupper(initial);
#if _SPANISH
                        if (initial == 'A' || initial == 'E' || initial == 'I' ||
                            initial == 'O' || initial == 'U') {
                            TRACE("Vowel-starting item: %s\n", (LPCSTR)resourceName);
                        }
                        if (prefix[markerPos - 2] == 'n') {
                            if (resourceTile->gender == 1) {
                                prefix.SetAt(markerPos - 1, 'a');
                                prefix += " ";
                            }
                        } else if (prefix[markerPos - 2] == 'l') {
                            if (resourceTile->gender == 1) {
                                prefix.SetAt(markerPos - 3, 'l');
                                prefix.SetAt(markerPos - 2, 'a');
                            }
                        }
#else
                        if (initial == 'A' || initial == 'E' || initial == 'I' ||
                            initial == 'O' || initial == 'U') {
                            // Original article check assumes two preceding characters.
                            if (prefix[markerPos - 2] == 'A' || prefix[markerPos - 2] == 'a') {
                                prefix.SetAt(markerPos - 1, 'n');
                                prefix += " ";
                            }
                        }
#endif
                        prefix += resourceName;
                        prefix += speechText.Right(speechText.GetLength() - markerPos - 1);
                        speechText = prefix;
                    }
                }
                dialog.m_strText = speechText;
                int savedMode = state->mode;
                state->mode = GAME_MODE_DIALOG;
                dialog.DoModal();
                state->mode = savedMode;
                resultFlags |= ACTION_RESULT_SPEECH;
            }
            break;

        case ZCMD_WAIT:
            {
                clock_t now = clock();
                clock_t deadline = now + command->operands[0] * ScriptDelayTicks;
                while (deadline > now) {
                    if (view != NULL && view->m_hWaveMix)
                        WaveMixPump();
                    now = clock();
                    PeekMessage(&message, NULL, WM_CREATE, WM_CREATE, PM_NOREMOVE);
                }
            }
            break;

        case ZCMD_NO_OP:
        case ZCMD_NO_OP_ALT:
            break;

        case ZCMD_SET_COUNTER:
            this->savedState[0] = command->operands[0];
            break;

        case ZCMD_ADD_COUNTER:
            this->savedState[0] += command->operands[0];
            break;

        case ZCMD_PLAY_SOUND:
            if (view == NULL)
                break;
            view->playSound(command->operands[0]);
            PeekMessage(&message, NULL, WM_CREATE, WM_CREATE, PM_NOREMOVE);
            resultFlags |= ACTION_RESULT_SOUND_HANDLED;
            break;

        case ZCMD_PRESENT:
            view->present(dc);
            resultFlags |= ACTION_RESULT_PRESENTED;
            break;

        case ZCMD_RANDOMIZE:
            this->savedState[1] = rand() % command->operands[0] + 1;
            break;

        case ZCMD_HIDE_ACTOR:
            state->hideHero = 1;
            view->redrawActorCell();
            view->redrawCell(tileX, tileY);
            resultFlags |= ACTION_RESULT_ACTOR_VISIBILITY;
            break;

        case ZCMD_SHOW_ACTOR:
            state->hideHero = 0;
            view->redrawActorCell();
            view->redrawCell(tileX, tileY);
            resultFlags |= ACTION_RESULT_ACTOR_VISIBILITY;
            break;

        case ZCMD_DRAW_TILE:
            {
                Tile* tile =
                    (Tile*)state->resources[command->operands[2]];
                if (tile != NULL) {
                    state->bitmap->copyTransparent(
                        tile->pixels, TilePixelSize, TilePixelSize,
                        command->operands[0] * TilePixelSize,
                        command->operands[1] * TilePixelSize, 0);
                    resultFlags |= ACTION_RESULT_TILES;
                }
            }
            break;

        case ZCMD_REDRAW_CELL:
            view->redrawCell(command->operands[0], command->operands[1]);
            state->redrawActor();
            break;

        case ZCMD_SET_ACTOR_POSITION:
            view->redrawCell(state->actorX / TilePixelSize, state->actorY / TilePixelSize);
            state->actorX = command->operands[0] * TilePixelSize;
            state->actorY = command->operands[1] * TilePixelSize;
            tileX = command->operands[0];
            tileY = command->operands[1];
            if (view->enter == 0)
                state->redrawActor();
            state->updateViewport();
            viewX = state->actorX - state->viewport.left;
            viewY = state->actorY - state->viewport.top;
            resultFlags |= ACTION_RESULT_ACTOR_MOVED;
            if (view->enter != 0)
                return resultFlags;
            break;

        case ZCMD_REDRAW_RECT:
            view->redrawRectangle(
                command->operands[0], command->operands[1],
                command->operands[2], command->operands[3]);
            state->redrawActor();
            break;

        case ZCMD_REDRAW_VIEW:
            view->redrawSquare();
            state->redrawActor();
            break;

        case ZCMD_DISABLE_ACTION:
            disableAction = 1;
            break;

        case ZCMD_ENABLE_ENTITY:
            {
                ZoneEntity* entity =
                    (ZoneEntity*)this->entities[command->operands[0]];
                if (entity != NULL) {
                    entity->active = 1;
                    resultFlags |= ACTION_RESULT_ENTITIES;
                }
            }
            break;

        case ZCMD_DISABLE_ENTITY:
            {
                ZoneEntity* entity =
                    (ZoneEntity*)this->entities[command->operands[0]];
                if (entity != NULL) {
                    entity->active = 0;
                    resultFlags |= ACTION_RESULT_ENTITIES;
                }
            }
            break;

        case ZCMD_ENABLE_ALL_ENTITIES:
            {
                int entityCount = this->entities.GetSize();
                for (int entityIndex = 0; entityIndex < entityCount; entityIndex++) {
                    ZoneEntity* entity =
                        (ZoneEntity*)this->entities[entityIndex];
                    if (entity != NULL) {
                        entity->active = 1;
                        resultFlags |= ACTION_RESULT_ENTITIES;
                    }
                }
            }
            break;

        case ZCMD_DISABLE_ALL_ENTITIES:
            {
                int entityCount = this->entities.GetSize();
                for (int entityIndex = 0; entityIndex < entityCount; entityIndex++) {
                    ZoneEntity* entity =
                        (ZoneEntity*)this->entities[entityIndex];
                    if (entity != NULL)
                        entity->active = 0;
                }
                resultFlags |= ACTION_RESULT_ENTITIES;
            }
            break;

        case ZCMD_WALK_ACTOR:
            {
                int atTarget = 0;
                int walkX = command->operands[0];
                int targetX = command->operands[2];
                int walkY = command->operands[1];
                int targetY = command->operands[3];
                do {
                    if (view->m_hWaveMix)
                        WaveMixPump();
                    if (targetX == walkX && targetY == walkY)
                        atTarget++;
                    else {
                        if (targetY != walkY) {
                            int stepY = targetY - walkY;
                            if (stepY < 0)
                                stepY = -1;
                            else
                                stepY = 1;
                            walkY += stepY;
                            state->actorY = walkY * TilePixelSize;
                            viewY = state->actorY - state->viewport.top;
                        }
                        if (targetX != walkX) {
                            int stepX = targetX - walkX;
                            if (stepX < 0)
                                stepX = -1;
                            else
                                stepX = 1;
                            walkX += stepX;
                            state->actorX = walkX * TilePixelSize;
                            // Original horizontal offset uses top, not left.
                            viewX = state->actorX - state->viewport.top;
                        }
                        state->updateViewport();
                        view->present(dc);
                        clock_t now = clock();
                        clock_t deadline = now + command->operands[4] * ScriptDelayTicks;
                        while (now < deadline) {
                            if (view->m_hWaveMix)
                                WaveMixPump();
                            PeekMessage(&message, NULL, WM_CREATE, WM_CREATE, PM_NOREMOVE);
                            now = clock();
                        }
                    }
                    resultFlags |= ACTION_RESULT_ACTOR_MOVED;
                } while (atTarget == 0);
                view->present(dc);
            }
            break;

        case ZCMD_WIN_GAME:
            if (state != NULL) {
                state->endState = 1;
                resultFlags |= ACTION_RESULT_GAME_END;
            }
            break;

        case ZCMD_ADD_ITEM:
            if (state != NULL && command->operands[0] >= 0) {
                Tile* resource = (Tile*)state->resources[command->operands[0]];
                if (view != NULL) {
                    view->activateTile(resource);
                    resultFlags |= ACTION_RESULT_INVENTORY;
                }
            }
            break;

        case ZCMD_PICKUP_ITEM:
            if (state == NULL || view == NULL)
                break;
            view->itemX = command->operands[1];
            view->itemY = command->operands[2];
            if (command->operands[0] < 0) {
                view->pickupTileId = CELL.rewardTileId;
                if (view->pickupTileId < 0)
                    break;
            } else
                view->pickupTileId = command->operands[0];
            view->pickupHotspot = NULL;
            view->nStep = 0;
            view->blink = 0;
            state->mode = GAME_MODE_PICKUP;
            resultFlags |= ACTION_RESULT_PICKUP;
            break;

        case ZCMD_LOSE_GAME:
            if (view == NULL)
                break;
            view->adjustStatus(-300);
            if (state == NULL)
                break;
            state->endState = -1;
            resultFlags |= ACTION_RESULT_GAME_END;
            break;

        case ZCMD_REMOVE_ITEM:
            if (state == NULL)
                break;
            if (command->operands[0] >= 0) {
                Tile* itemResource = (Tile*)state->resources[command->operands[0]];
                if (view != NULL) {
                    view->removeInventoryItem(itemResource);
                    resultFlags |= ACTION_RESULT_INVENTORY;
                }
            } else {
                int resourceIndex = CELL.requiredTileId;
                if (resourceIndex >= 0) {
                    Tile* itemResource = (Tile*)state->resources[resourceIndex];
                    if (itemResource != NULL) {
                        // Original fallback does not check view for NULL.
                        view->removeInventoryItem(itemResource);
                        resultFlags |= ACTION_RESULT_INVENTORY;
                    }
                }
            }
            break;

        case ZCMD_COMPLETE_OBJECTIVE:
            CELL.objectiveComplete = 1;
            CELL.rewardComplete = 1;
            break;

        case ZCMD_CHANGE_ZONE:
            state->actorX = command->operands[1] * TilePixelSize;
            state->actorY = command->operands[2] * TilePixelSize;
            view->nZone = command->operands[0];
            resultFlags |= ACTION_RESULT_ZONE_CHANGE;
            break;

        case ZCMD_SUPPRESS_DEFAULT_SOUND:
            // Shares the result bit set by ZCMD_PLAY_SOUND.
            resultFlags |= ACTION_RESULT_SOUND_HANDLED;
            break;

        default:
            break;
        }
    }

    if (disableAction == 1)
        action->state = 1;
    return resultFlags;
}
