// Inventory items used on the actor or on nearby zone objects.
// Included by DESKVIEW.CPP.

#include "RUNTIME.H"

#include "PUZZLE.H"

#define DROP_STATE (this->m_pState)
#define DROP_CELL (DROP_STATE->worldCells[row][column])

// x/y are zone pixel coordinates; proximity and object tests use tile cells.
void CDeskcppView::dropItem(int x, int y, Tile *item)
{
    CDC *dc = GetDC();
    CPalette *oldPalette = dc->SelectPalette(DROP_STATE->palette, FALSE);
    int column = DROP_STATE->column;
    int row = DROP_STATE->row;
    DROP_STATE->selectedResource = item;
    int sound;
    int cx, cy;
    int ax, ay;
    cx = x / TILE_PIXEL_SIZE;
    cy = y / TILE_PIXEL_SIZE;
    ax = DROP_STATE->actorX / TILE_PIXEL_SIZE;
    ay = DROP_STATE->actorY / TILE_PIXEL_SIZE;
    sound = SOUND_ID_NO_GO;
    DROP_STATE->redrawActor();
    this->present(NULL);

    if (cx < ax - 1 || ax + 1 < cx || ay - 1 > cy || ay + 1 < cy) {
        this->playSound(SOUND_ID_NO_GO);
        dc->SelectPalette(oldPalette, FALSE);
        ReleaseDC(dc);
        return;
    }

    if (cx == ax && ay == cy) {
        sound = SOUND_ID_ITEM_USE;
        if (item->flags & TILE_FLAG_WEAPON) {
            int count = DROP_STATE->animations.GetSize();
            int found = FALSE;
            for (int i = 0; i < count; i++) {
                ActorAnimation *animation =
                    (ActorAnimation *)DROP_STATE->animations[i];
                if (animation != NULL) {
                    int resource = animation->slots[ANIMATION_SLOT_WEAPON_TILE];
                    if (resource >= 0 &&
                        DROP_STATE->resources[resource] == this->pDrag) {
                        if (DROP_STATE->animation == animation)
                            sound = 1;
                        DROP_STATE->animation = animation;
                        DROP_STATE->weaponCode = i + 8;
                        found++;
                        this->pDrag = NULL;
                        break;
                    }
                }
            }
            if (!found)
                DROP_STATE->animation = NULL;
            else if (!sound)
                this->playSound(SOUND_ID_ITEM_USE);
            this->drawWeapon(NULL);
            this->drawInformation(NULL);
        } else if (item->flags & TILE_FLAG_ITEM_HEALING) {
            if (DROP_STATE->band == 1 && DROP_STATE->status == 1) {
                this->playSound(SOUND_ID_NO_GO);
                this->drawInformation(NULL);
                dc->SelectPalette(oldPalette, FALSE);
                ReleaseDC(dc);
                return;
            } else {
                int id = DROP_STATE->findTile(item);
                int amount;
                switch (id) {
                case TILE_ID_YERBA_BUENA:
                    amount = 50;
                    break;
                case TILE_ID_FIRST_AID_KIT:
                    amount = 75;
                    break;
                case TILE_ID_BANANAS:
                    amount = 25;
                    break;
                default:
                    amount = 0;
                    break;
                }
                if (id == TILE_ID_BANANAS && cx == 3 && cy == 4 &&
                    DROP_STATE->zones[ZONE_ID_BANANA_EASTER_EGG] == DROP_STATE->activeZone) {
                    LPMIXWAVE wave = WaveMixOpenWave(this->m_hWaveMix,
                        MAKEINTRESOURCE(IDR_WAVE_BANANA_EASTER_EGG), AfxGetInstanceHandle(), 2);
                    MIXPLAYPARAMS params;
                    params.wSize = sizeof(MIXPLAYPARAMS);
                    params.hMixSession = this->m_hWaveMix;
                    params.iChannel = 0;
                    params.lpMixWave = wave;
                    params.hWndNotify = NULL;
                    params.wLoops = 0;
                    params.dwFlags = WMIX_USELRUCHANNEL;
                    WaveMixPlay(&params);
                    CString text("Ugh. Too much fruit!");
                    this->showInteraction(text,
                        cx * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2, cy * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2, 0);
                    WaveMixFreeWave(this->m_hWaveMix, wave);
                }
                this->adjustStatus(amount);
                removeInventoryItem(item);
                this->playSound(SOUND_ID_ITEM_USE);
            }
        } else if (item->flags & TILE_FLAG_ITEM_HARMFUL) {
            this->adjustStatus(-35);
            removeInventoryItem(item);
            this->playSound(SOUND_ID_PLAYER_HURT);
        } else {
            this->playSound(SOUND_ID_NO_GO);
            this->drawInformation(NULL);
            dc->SelectPalette(oldPalette, FALSE);
            ReleaseDC(dc);
            return;
        }
    } else {
        if (DROP_CELL.questStep >= 0 && DROP_CELL.objectiveComplete == 0) {
            int id = DROP_STATE->questIds[DROP_CELL.questStep];
            if (id >= 0) {
                Puzzle *record = (Puzzle *)DROP_STATE->puzzles[id];
                if (record != NULL &&
                    DROP_STATE->resources[DROP_CELL.requiredTileId] == item) {
                    switch (record->type) {
                    case PUZZLE_TYPE_USE: {
                        int tile = DROP_STATE->activeZone
                            ->cell(cx, cy, 1);
                        ZoneHotspot *object =
                            DROP_STATE->activeZone
                                ->findEnabledHotspot(cx, cy);
                        if (DROP_CELL.interactionTileId == tile && object != NULL &&
                            object->enabled == 1) {
                            sound = SOUND_ID_ITEM_USE;
                            int resourceId = DROP_CELL.rewardTileId;
                            if (resourceId >= 0) {
                                removeInventoryItem(item);
                                this->drawInformation(NULL);
                                DROP_CELL.objectiveComplete = 1;
                                CString text(record->completionText);
                                this->showInteraction(text,
                                    cx * TILE_PIXEL_SIZE - DROP_STATE->viewport.left + TILE_PIXEL_SIZE / 2,
                                    cy * TILE_PIXEL_SIZE - DROP_STATE->viewport.top + TILE_PIXEL_SIZE / 2, 1);
                                this->itemX = cx;
                                this->itemY = cy;
                                this->pickupTileId = resourceId;
                                this->pickupHotspot = NULL;
                                this->nStep = 0;
                                this->blink = 0;
                                DROP_CELL.rewardComplete = 1;
                                this->steer = 0;
                                DROP_STATE->mode = GAME_MODE_PICKUP;
                            }
                        } else
                            sound = SOUND_ID_NO_GO;
                        break;
                    }
                    case PUZZLE_TYPE_TRADE: {
                        int count = DROP_STATE->activeZone->objects.GetSize();
                        int found = 0;
                        int i = 0;
                        ZoneHotspot *object;
                        for (; i < count && !found; i++) {
                            object = (ZoneHotspot *)
                                DROP_STATE->activeZone->objects[i];
                            if (object->x == cx && object->y == cy &&
                                object->enabled != 0 && object->type == ZOBJ_ITEM_LOCK) {
                                DROP_CELL.objectiveComplete = 1;
                                found++;
                            }
                        }
                        if (found) {
                            sound = SOUND_ID_ITEM_USE;
                            if (!(item->flags & TILE_FLAG_ITEM_KEY)) {
                                removeInventoryItem(item);
                                this->drawInformation(NULL);
                            }
                            int resourceId = DROP_CELL.rewardTileId;
                            ZoneHotspot *target;
                            // Never set in the original: every target is scanned.
                            int done = 0;
                            if (resourceId >= 0) {
                                for (i = 0; i < count && !done; i++) {
                                    target = (ZoneHotspot *)
                                        DROP_STATE->activeZone->objects[i];
                                    if (target->x == cx && target->y == cy &&
                                        target->enabled != 0 && target->type == ZOBJ_QUEST_ITEM &&
                                        target->param == resourceId) {
                                        DROP_CELL.rewardComplete = 1;
                                        this->itemX = cx;
                                        this->itemY = cy;
                                        this->pickupTileId = resourceId;
                                        this->pickupHotspot = NULL;
                                        this->nStep = 0;
                                        this->blink = 0;
                                        this->steer = 0;
                                        DROP_STATE->mode = GAME_MODE_PICKUP;
                                    }
                                }
                            }
                        } else
                            sound = SOUND_ID_NO_GO;
                        break;
                    }
                    }
                }
            }
        } else if (DROP_CELL.requiredTileId >= 0 &&
            DROP_STATE->resources[DROP_CELL.requiredTileId] == item) {
            ZoneHotspot *object =
                DROP_STATE->activeZone->findEnabledHotspot(cx, cy);
            if (object != NULL && object->enabled == 1 && object->type == ZOBJ_ITEM_LOCK) {
                sound = SOUND_ID_ITEM_USE;
                DROP_CELL.objectiveComplete = 1;
                if (!(item->flags & TILE_FLAG_ITEM_KEY)) {
                    removeInventoryItem(item);
                    this->drawInformation(NULL);
                }
            }
        }
        int oldMode = DROP_STATE->mode;
        DROP_STATE->mode = GAME_MODE_SCRIPT;
        int result = DROP_STATE->activeZone->evaluateActions(
            ACTION_EVENT_USE_ITEM, cx, cy, 0, 0, 0, dc,
                DROP_STATE, this);
        unsigned long type = DROP_STATE->activeZone->type;
        if (type == ZONE_TYPE_GATEWAY_START || type == ZONE_TYPE_GATEWAY_END)
            this->tryExit();
        if (oldMode == GAME_MODE_DRAGGING) {
            if (DROP_STATE->mode != GAME_MODE_PICKUP && DROP_STATE->mode != GAME_MODE_ZONE_TRANSITION)
                DROP_STATE->mode = GAME_MODE_IDLE;
        } else if (DROP_STATE->mode != GAME_MODE_ZONE_TRANSITION && DROP_STATE->mode != GAME_MODE_PICKUP)
            DROP_STATE->mode = oldMode;
        if (!(result & ACTION_RESULT_SOUND_HANDLED))
            this->playSound(sound);
    }
    dc->SelectPalette(oldPalette, FALSE);
    ReleaseDC(dc);
}
