// Actor movement, zone-edge crossings and standing-frame refresh.
// Included by DESKVIEW.CPP.

#include "RUNTIME.H"
#include "DESKVIEW.H"

#define MOVE_STATE (this->m_pState)
#define MOVE_ZONE (MOVE_STATE->activeZone)
#define MOVE_REGION ((Zone __far *)MOVE_ZONE)
#define MOVE_FRAME() \
    MOVE_STATE->heroFrame = MOVE_STATE->actorAnim->selectDirectionFrame( \
        this->moveX, this->moveY, \
        &MOVE_STATE->resources, this->walkF)

// Requested dx/dy determine push/pull direction. Detour may correct the
// separate stepX/stepY before movement, interaction or zone-edge crossing.
void CDeskcppView::moveActor(int dx, int dy)
{
    int detourFlag = 0;
    ZoneHotspot *hitObject;
    int actorCellX;
    int actorCellY;
    int stepX = dx;
    int stepY = dy;
    int tileId;
    int objectHandled;
    int actionFlags;
    int targetCellY;
    int targetCellX;
    Tile *tile;
    int pushMode;
    unsigned long zoneType;
    Zone *zone;
    ZoneHotspot *object;

    if (this->inMov)
        return;
    if (this->m_hWaveMix && MOVE_STATE->soundEnabled)
        WaveMixPump();
    this->inMov = 1;
    this->m_bBusy = 1;
    if (MOVE_STATE->mode == GAME_MODE_ZONE_TRANSITION || MOVE_STATE->mode == GAME_MODE_SCRIPT)
        goto clear;
    if (this->exits == 1) {
        this->enableZoneHotspots();
        this->exits = 0;
    }
    actorCellX = MOVE_STATE->actorX / TILE_PIXEL_SIZE;
    actorCellY = MOVE_STATE->actorY / TILE_PIXEL_SIZE;

    goto next;
    do {
        if (this->shift) {
            if (dx == 0 || dy == 0)
                pushMode = 1;
            else
                pushMode = 0;
        }
        this->processCellObjects();
        if (stepX == 0 && stepY == 0) {
            this->refreshActorFrame();
            goto clear;
        }
        if (MOVE_STATE->hideHero == 0)
            this->redrawCell(actorCellX, actorCellY);
        tileId = MOVE_REGION->cell(actorCellX + stepX, actorCellY + stepY, 1);
        if (tileId == -1) {
            int kind = MOVE_REGION->classify(targetCellX, targetCellY);
            if (kind > 0) {
                switch (kind) {
                case 1:
                    this->playSound(SOUND_ID_NO_GO);
                    MOVE_STATE->redrawActor();
                    this->present(NULL);
                    goto end;
                case 2:
                {
                    int column;
                    int row;
                    int zoneIndex;
                    Zone *zone;
                    column = MOVE_STATE->column;
                    row = MOVE_STATE->row - 1;
                    zoneIndex = MOVE_STATE->zoneAt(column, row);
                    if (zoneIndex >= 0 && (zone = MOVE_STATE->zoneAtIndex(zoneIndex),
                        zone->cell(targetCellX, zone->height - 1, 1) == -1)) {
                        this->nStep = 0;
                        MOVE_STATE->activeZone = zone;
                        MOVE_STATE->redrawZone();
                        MOVE_FRAME();
                        MOVE_STATE->redrawActor();
                        MOVE_STATE->actorX = targetCellX << 5;
                        MOVE_STATE->actorY = (zone->height - 1) << 5;
                        MOVE_STATE->updateViewport();
                        MOVE_STATE->scrollX = 0;
                        MOVE_STATE->scrollDY = -1;
                        MOVE_STATE->mode = GAME_MODE_ZONE_TRANSITION;
                        MOVE_STATE->transition = 5;
                        MOVE_STATE->column = column;
                        MOVE_STATE->row = row;
                        if (this->kbCtl == 0)
                            this->moveX = this->moveY =
                                MOVE_STATE->unusedMoveStateA = MOVE_STATE->unusedMoveStateB = 0;
                        animateTransition();
                    } else
                        this->playSound(SOUND_ID_NO_GO);
                    break;
                }
                case 3:
                {
                    int column;
                    int row;
                    int zoneIndex;
                    Zone *zone;
                    column = MOVE_STATE->column;
                    row = MOVE_STATE->row + 1;
                    zoneIndex = MOVE_STATE->zoneAt(column, row);
                    if (zoneIndex >= 0 && (zone = MOVE_STATE->zoneAtIndex(zoneIndex))
                        ->cell(targetCellX, 0, 1) == -1) {
                        this->nStep = 0;
                        MOVE_STATE->activeZone = zone;
                        MOVE_STATE->redrawZone();
                        MOVE_FRAME();
                        MOVE_STATE->redrawActor();
                        MOVE_STATE->actorX = targetCellX << 5;
                        MOVE_STATE->actorY = 0;
                        MOVE_STATE->updateViewport();
                        MOVE_STATE->scrollX = 0;
                        MOVE_STATE->scrollDY = 1;
                        MOVE_STATE->mode = GAME_MODE_ZONE_TRANSITION;
                        MOVE_STATE->transition = 5;
                        MOVE_STATE->column = column;
                        MOVE_STATE->row = row;
                        if (this->kbCtl == 0)
                            this->moveX = this->moveY =
                                MOVE_STATE->unusedMoveStateA = MOVE_STATE->unusedMoveStateB = 0;
                        animateTransition();
                    } else
                        this->playSound(SOUND_ID_NO_GO);
                    break;
                }
                case 4:
                {
                    int column;
                    int row;
                    int zoneIndex;
                    Zone *zone;
                    column = MOVE_STATE->column - 1;
                    row = MOVE_STATE->row;
                    zoneIndex = MOVE_STATE->zoneAt(column, row);
                    if (zoneIndex >= 0 && (zone = MOVE_STATE->zoneAtIndex(zoneIndex),
                        zone->cell(zone->width - 1, targetCellY, 1) == -1)) {
                        this->nStep = 0;
                        MOVE_STATE->activeZone = zone;
                        MOVE_STATE->redrawZone();
                        MOVE_FRAME();
                        MOVE_STATE->redrawActor();
                        MOVE_STATE->actorX = (zone->width - 1) << 5;
                        MOVE_STATE->actorY = targetCellY << 5;
                        MOVE_STATE->updateViewport();
                        MOVE_STATE->scrollX = -1;
                        MOVE_STATE->scrollDY = 0;
                        MOVE_STATE->mode = GAME_MODE_ZONE_TRANSITION;
                        MOVE_STATE->transition = 5;
                        MOVE_STATE->column = column;
                        MOVE_STATE->row = row;
                        if (this->kbCtl == 0)
                            this->moveX = this->moveY =
                                MOVE_STATE->unusedMoveStateA = MOVE_STATE->unusedMoveStateB = 0;
                        animateTransition();
                        MOVE_STATE->scrollX = 0;
                    } else
                        this->playSound(SOUND_ID_NO_GO);
                    break;
                }
                case 5:
                {
                    int column;
                    int row;
                    int zoneIndex;
                    Zone *zone;
                    column = MOVE_STATE->column + 1;
                    row = MOVE_STATE->row;
                    zoneIndex = MOVE_STATE->zoneAt(column, row);
                    if (zoneIndex >= 0 && (zone = MOVE_STATE->zoneAtIndex(zoneIndex))
                        ->cell(0, targetCellY, 1) == -1) {
                        this->nStep = 0;
                        MOVE_STATE->activeZone = zone;
                        MOVE_STATE->redrawZone();
                        MOVE_FRAME();
                        MOVE_STATE->redrawActor();
                        MOVE_STATE->actorX = 0;
                        MOVE_STATE->actorY = targetCellY << 5;
                        MOVE_STATE->updateViewport();
                        MOVE_STATE->scrollX = 1;
                        MOVE_STATE->scrollDY = 0;
                        MOVE_STATE->mode = GAME_MODE_ZONE_TRANSITION;
                        MOVE_STATE->transition = 5;
                        MOVE_STATE->column = column;
                        MOVE_STATE->row = row;
                        if (this->kbCtl == 0)
                            this->moveX = this->moveY =
                                MOVE_STATE->unusedMoveStateA = MOVE_STATE->unusedMoveStateB = 0;
                        animateTransition();
                    } else
                        this->playSound(SOUND_ID_NO_GO);
                    break;
                }
                }
                goto end;
            }
            hitObject = MOVE_ZONE->findEnabledHotspot(targetCellX, targetCellY);
            if (hitObject == NULL || hitObject->type == ZOBJ_ITEM_LOCK) {
                MOVE_STATE->actorX = targetCellX << 5;
                MOVE_STATE->actorY = targetCellY << 5;
                MOVE_FRAME();
                MOVE_STATE->redrawActor();
                MOVE_STATE->updateViewport();
                if (pushMode) {
                    int pullX = -dx;
                    int pullY = -dy;
                    int behind = MOVE_REGION->cell(pullX + actorCellX, pullY + actorCellY, 1);
                    int here = MOVE_REGION->cell(actorCellX, actorCellY, 1);
                    if (behind >= 0 && here < 0 &&
                        (MOVE_STATE->resourceAt(behind)->flags & TILE_FLAG_DRAGGABLE)) {
                        MOVE_REGION->setCell(pullX + actorCellX, pullY + actorCellY, 1, -1);
                        MOVE_REGION->setCell(actorCellX, actorCellY, 1, behind);
                        this->playSound(SOUND_ID_PUSH);
                        this->redrawCell(pullX + actorCellX, pullY + actorCellY);
                        this->redrawCell(actorCellX, actorCellY);
                    }
                }
                this->present(NULL);
                goto end;
            }
            switch (hitObject->type) {
            case ZOBJ_QUEST_ITEM:
            case ZOBJ_QUEST_WEAPON:
            case ZOBJ_MAP_ITEM:
            case ZOBJ_ITEM:
            case ZOBJ_WEAPON:
            case ZOBJ_BONUS_ITEM:
                MOVE_FRAME();
                MOVE_STATE->redrawActor();
                this->present(NULL);
                if (hitObject->param < 0)
                    goto end;
                if (hitObject->param >= 0) {
                    this->itemX = targetCellX;
                    this->itemY = targetCellY;
                    this->pickupTileId = hitObject->param;
                    this->pickupHotspot = hitObject;
                    this->nStep = 0;
                    this->blink = 0;
                    MOVE_STATE->mode = GAME_MODE_PICKUP;
                    this->steer = 0;
                }
                goto end;
            case ZOBJ_VEHICLE_TO:
            case ZOBJ_VEHICLE_BACK:
                MOVE_STATE->actorX = targetCellX << 5;
                MOVE_STATE->actorY = targetCellY << 5;
                MOVE_FRAME();
                MOVE_STATE->redrawActor();
                MOVE_STATE->updateViewport();
                this->present(NULL);
                this->useExit((ZoneHotspot *)hitObject);
                goto end;
            case ZOBJ_DOOR_IN:
            case ZOBJ_DOOR_OUT:
                MOVE_STATE->actorX = targetCellX << 5;
                MOVE_STATE->actorY = targetCellY << 5;
                MOVE_FRAME();
                MOVE_STATE->redrawActor();
                MOVE_STATE->updateViewport();
                this->present(NULL);
                this->usePortal(hitObject);
                goto end;
            case ZOBJ_ITEM_LOCK:
                MOVE_STATE->actorX = targetCellX << 5;
                MOVE_STATE->actorY = targetCellY << 5;
                MOVE_FRAME();
                MOVE_STATE->redrawActor();
                MOVE_STATE->updateViewport();
                this->present(NULL);
                goto end;
            case ZOBJ_MAP_TRAVEL:
                MOVE_STATE->actorX = targetCellX << 5;
                MOVE_STATE->actorY = targetCellY << 5;
                MOVE_FRAME();
                MOVE_STATE->updateViewport();
                MOVE_STATE->redrawActor();
                this->present(NULL);
                if (MOVE_STATE->inventory.GetSize() > 0) {
                    InventoryEntry *item = (InventoryEntry *)MOVE_STATE->inventory[0];
                    if (item == NULL ||
                        item->tile == MOVE_STATE->resources[TILE_ID_MAP]) {
                        int pumpCount;
                        CDC *dc;
                        CPalette *oldPalette;

                        this->mapGo = 1;
                        this->playSound(SOUND_ID_ITEM_USE);
                        for (pumpCount = 0; pumpCount < 2000; pumpCount++)
                            if (this->m_hWaveMix && MOVE_STATE->soundEnabled)
                                WaveMixPump();
                        dc = CDC::FromHandle(::GetDC(m_hWnd));
                        oldPalette = dc->SelectPalette(MOVE_STATE->palette, FALSE);
                        this->pZone = MOVE_ZONE;
                        this->mapOn = 1;
                        MOVE_STATE->drawOverview(dc, this->blink, this->mapGo);
                        dc->SelectPalette(oldPalette, FALSE);
                        ::ReleaseDC(m_hWnd, dc->m_hDC);
                        this->steer = 0;
                        MOVE_STATE->mode = GAME_MODE_SCREEN;
                        MOVE_STATE->transition = SCREEN_KIND_OVERVIEW;
                    }
                }
                goto end;
            }
            goto end;
        }
        tile = MOVE_STATE->resourceAt(tileId);
        if (tile == NULL)
            goto end;
        MOVE_STATE->redrawActor();
        actionFlags = MOVE_ZONE->evaluateActions(ACTION_EVENT_BUMP,
            actorCellX, actorCellY, stepX, stepY, 0, NULL, MOVE_STATE, this);
        if (actionFlags & ACTION_RESULT_ZONE_CHANGE) {
            MOVE_STATE->transition = 1;
            this->nStep = 0;
            MOVE_STATE->mode = GAME_MODE_ZONE_TRANSITION;
            this->m_bBusy = 0;
            return;
        }
        zoneType = MOVE_ZONE->type;
        if (zoneType == 6 || zoneType == 7) {
            if (this->tryExit() == 1)
                goto end;
        }
        if (!(actionFlags & ACTION_RESULT_BUMP_HANDLED_MASK)) {
            if (tile->flags & TILE_FLAG_CHARACTER) {
                if (tile->flags & TILE_FLAG_CHARACTER_ENEMY) {
                    int id;
                    ActorAnimation *entityAnimation;

                    this->playSound(SOUND_ID_PLAYER_HURT);
                    id = findEntityId(actorCellX + stepX, actorCellY + stepY);
                    if (id < 0)
                        goto end;
                    entityAnimation = (ActorAnimation *)MOVE_STATE->animations[id];
                    if (entityAnimation == NULL)
                        goto end;
                    this->adjustStatus(-entityAnimation->damage);
                    goto end;
                }
                MOVE_STATE->activeUse = 1;
                MOVE_STATE->selectedResource = tile;
                interactAt(actorCellX, actorCellY, stepX, stepY);
                goto end;
            }
            if (pushMode && (tile->flags & TILE_FLAG_DRAGGABLE)) {
                int pushX = targetCellX + dx;
                int pushY = targetCellY + dy;
                ZoneHotspot *landed;

                if (MOVE_REGION->cell(pushX, pushY, 1) >= 0)
                    goto end;
                if (MOVE_REGION->cell(pushX, pushY, 0) < 0)
                    goto end;
                MOVE_REGION->setCell(targetCellX, targetCellY, 1, -1);
                this->redrawCell(actorCellX, actorCellY);
                MOVE_REGION->setCell(pushX, pushY, 1, tileId);
                this->redrawCell(pushX, pushY);
                this->playSound(SOUND_ID_PUSH);
                this->processCellObjects();
                landed = MOVE_ZONE->findEnabledHotspot(targetCellX, targetCellY);
                if (landed == NULL || landed->type == ZOBJ_ITEM_LOCK) {
                    MOVE_STATE->actorX = targetCellX << 5;
                    MOVE_STATE->actorY = targetCellY << 5;
                }
                MOVE_FRAME();
                MOVE_STATE->redrawActor();
                MOVE_STATE->updateViewport();
                this->present(NULL);
                goto end;
            }
            if (pushMode)
                goto end;
            objectHandled = 0;
            object = MOVE_ZONE->findEnabledHotspot(targetCellX, targetCellY);
            if (object != NULL && !(tile->flags & TILE_FLAG_OBJECT)) {
                switch (object->type) {
                case ZOBJ_QUEST_ITEM:
                case ZOBJ_QUEST_WEAPON:
                case ZOBJ_MAP_ITEM:
                case ZOBJ_ITEM:
                case ZOBJ_WEAPON:
                case ZOBJ_BONUS_ITEM:
                    MOVE_FRAME();
                    MOVE_STATE->redrawActor();
                    if (object->param >= 0) {
                        this->itemX = targetCellX;
                        this->itemY = targetCellY;
                        MOVE_REGION->setCell(targetCellX, targetCellY, 1, -1);
                        this->redrawCell(targetCellX, targetCellY);
                        this->pickupTileId = object->param;
                        this->pickupHotspot = object;
                        this->nStep = 0;
                        this->blink = 0;
                        objectHandled = 1;
                        MOVE_STATE->mode = GAME_MODE_PICKUP;
                        this->steer = 0;
                    }
                    this->present(NULL);
                    break;
                }
            }
            if (objectHandled)
                goto end;
            if (actionFlags & ACTION_RESULT_ACTOR_MOVED)
                goto end;
            switch (findZoneDetour(actorCellX, actorCellY, stepX, stepY,
                &MOVE_STATE->resources, detourFlag, MOVE_ZONE)) {
            case 0:
                this->refreshActorFrame();
                goto end;
            case 1:
                MOVE_STATE->actorX = targetCellX << 5;
                MOVE_STATE->actorY = targetCellY << 5;
                MOVE_FRAME();
                MOVE_STATE->redrawActor();
                this->present(NULL);
                goto end;
            case 2:
                stepX++;
                break;
            case 3:
                stepX--;
                break;
            case 4:
                stepY++;
                break;
            case 5:
                stepY--;
                break;
            default:
                this->refreshActorFrame();
                goto end;
            }
        } else {
            if (MOVE_STATE->mode == GAME_MODE_WALKING)
                MOVE_STATE->mode = GAME_MODE_IDLE;
            MOVE_STATE->redrawActor();
            this->present(NULL);
            goto end;
        }
next:
        targetCellX = actorCellX + stepX;
        targetCellY = actorCellY + stepY;
        pushMode = 0;
    } while (MOVE_STATE->ignoreCollisions == 0);

    if (MOVE_REGION->classify(targetCellX, targetCellY) == 0) {
        if (MOVE_STATE->hideHero == 0)
            this->redrawCell(actorCellX, actorCellY);
        MOVE_STATE->actorX = targetCellX << 5;
        MOVE_STATE->actorY = targetCellY << 5;
        MOVE_STATE->updateViewport();
        MOVE_STATE->redrawActor();
        this->present(NULL);
    } else {
        if (MOVE_STATE->hideHero == 0)
            this->redrawCell(actorCellX, actorCellY);
        this->refreshActorFrame();
    }
    goto end;
end:
    MOVE_STATE->unusedMoveStateA = MOVE_STATE->unusedMoveStateB = 0;
    if (this->kbCtl == 0) {
        this->moveY = 0;
        this->moveX = 0;
    }
    if (this->kbCtl == 0) {
        if (this->shift)
            this->OnMouseMove(MK_LBUTTON | MK_SHIFT, this->m_mouse);
        else
            this->OnMouseMove(MK_LBUTTON, this->m_mouse);
    }
    this->OnSetCursor(this, HTCLIENT, 0);
clear:
    this->m_bBusy = 0;
    this->inMov = 0;
}

// Standing-frame refresh
#include "GAME.H"

void CDeskcppView::refreshActorFrame()
{
    this->m_bBusy = 1;

    this->m_pState->heroFrame = this->m_pState->actorAnim->selectBaseFrame(
            this->moveX,
            this->moveY,
            &this->m_pState->resources);

    this->m_pState->redrawActor();
    this->present(NULL);
    this->m_bBusy = 0;
}
