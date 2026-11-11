// Entity movement, projectile updates and tile animation.
// Included by DESKVIEW.CPP.

#include "RUNTIME.H"
#include <stdlib.h>

// Advance projectiles before movement, then replace the entities' layer-1
// tiles. Keep RNG calls in their original order within each movement mode.
void CDeskcppView::updateEntities()
{
    int resourceIndex;
    Tile * resource;
    ActorAnimation * animation;
    Zone *zone = this->m_pState->activeZone;
    int actorY;
    int actorX;
    int i;
    int dx;
    int dy;
    ActorAnimation * secondary;
    int restoreOrigin = 0;
    int count;
    ZoneEntity * entity;
    int moved;
    int phaseDy;
    int phaseDx;
    int launched = 0;

    ++this->ticks;
    count = zone->entities.GetSize();
    if (count < 1)
        return;

    actorX = this->m_pState->actorX / TILE_PIXEL_SIZE;
    actorY = this->m_pState->actorY / TILE_PIXEL_SIZE;
    this->m_bBusy = 1;

    for (i = 0; i < count; ++i) {
        entity = (ZoneEntity *)
            zone->entities.GetAt(i);

        if (entity->id < 0 || entity->active == 0) {
            if (entity->id < 0)
                continue;
            animation = (ActorAnimation *)
                this->m_pState->animations.GetAt(entity->id);
            if (animation->nEffect >= 0) {
                secondary = (ActorAnimation *)
                    this->m_pState->animations.GetAt(animation->nEffect);
                resource = secondary->selectFrame(
                    0, entity->shot_dx, entity->shot_dy, 0,
                    &this->m_pState->resources);
                resourceIndex = this->m_pState->findTile(resource);
                if (zone->cell(
                        entity->secondaryX, entity->secondaryY, 1) == resourceIndex) {
                    zone->setCell(
                        entity->secondaryX, entity->secondaryY, 1, -1);
                    this->redrawCell(
                        entity->secondaryX, entity->secondaryY);
                }
                entity->auxStep = 0;
                entity->secondaryX = entity->x;
                entity->secondaryY = entity->y;
                entity->shot_dx = 0;
                entity->shot_dy = 0;
                // Defensive completion check is redundant after direction reset.
                switch (entity->shot_dy) {
                case 0:
                    continue;
                default:
                    this->m_bBusy = 0;
                    return;
                }
            }
            continue;
        }

        animation = (ActorAnimation *)
            this->m_pState->animations.GetAt(entity->id);
        // Original ordering dereferences animation before testing it for NULL.
        if (animation->nEffect >= 0)
            secondary = (ActorAnimation *)
                this->m_pState->animations.GetAt(animation->nEffect);
        else
            secondary = 0;
        if (!animation)
            break;

        moved = 0;
        if (secondary) {
            if (entity->auxStep == 0) {
                if (abs(entity->x - actorX) >= 4 ||
                    abs(entity->y - actorY) >= 4 ||
                    entity->active == 0)
                    goto updateMovement;

                entity->secondaryX = entity->x;
                entity->secondaryY = entity->y;
                if (entity->x == actorX) {
                    if (entity->y > actorY)
                        entity->shot_dy = -1;
                    else if (entity->y < actorY)
                        entity->shot_dy = 1;
                    entity->shot_dx = 0;
                    if (animation->aiStyle == 4) {
                        if ((rand() % 4) == 0)
                            launched = 1;
                        else {
                            entity->shot_dy = 0;
                            goto updateMovement;
                        }
                    } else if (rand() % 7 == 3)
                        launched = 1;
                    else {
                        entity->shot_dy = 0;
                        goto updateMovement;
                    }
                } else if (entity->y == actorY) {
                    if (entity->x > actorX)
                        entity->shot_dx = -1;
                    else if (entity->x < actorX)
                        entity->shot_dx = 1;
                    entity->shot_dy = 0;
                    if (animation->aiStyle == 4) {
                        if ((rand() % 4) == 0)
                            launched = 1;
                        else {
                            entity->shot_dx = 0;
                            goto updateMovement;
                        }
                    } else if (rand() % 7 == 3)
                        launched = 1;
                    else {
                        entity->shot_dx = 0;
                        goto updateMovement;
                    }
                }
                resource = secondary->selectFrame(
                    0, entity->shot_dx, entity->shot_dy, 0,
                    &this->m_pState->resources);
            } else {
                resource = secondary->selectFrame(
                    0, entity->shot_dx, entity->shot_dy, 0,
                    &this->m_pState->resources);
                launched = 0;
            }

            ++entity->auxStep;
            if (findZoneDetour(
                    entity->secondaryX, entity->secondaryY,
                    entity->shot_dx, entity->shot_dy,
                    &this->m_pState->resources,
                    0, zone) != 1) {
                entity->shot_dx = 0;
                entity->shot_dy = 0;
                moved = 0;
            } else {
                if (entity->secondaryX + entity->shot_dx == actorX &&
                    entity->secondaryY + entity->shot_dy == actorY) {
                    entity->shot_dx = 0;
                    entity->shot_dy = 0;
                    playSound(secondary->nEffect);
                    adjustStatus(-animation->damage);
                    moved = 0;
                    playSound(SOUND_ID_PLAYER_HURT);
                } else {
                    entity->secondaryX += entity->shot_dx;
                    entity->secondaryY += entity->shot_dy;
                    moved = 1;
                    if (entity->auxStep == 1 && launched)
                        playSound(secondary->nEffect);
                }
            }

            if (moved && entity->auxStep < 4) {
                zone->setCell(
                    entity->secondaryX - entity->shot_dx,
                    entity->secondaryY - entity->shot_dy, 1, -1);
                this->redrawCell(
                    entity->secondaryX - entity->shot_dx,
                    entity->secondaryY - entity->shot_dy);
                zone->setCell(
                    entity->secondaryX, entity->secondaryY, 1,
                    this->m_pState->findTile(resource));
                this->redrawCell(
                    entity->secondaryX, entity->secondaryY);
            } else {
                resourceIndex = this->m_pState->findTile(resource);
                if (zone->cell(
                        entity->secondaryX - entity->shot_dx,
                        entity->secondaryY - entity->shot_dy, 1) == resourceIndex) {
                    zone->setCell(
                        entity->secondaryX - entity->shot_dx,
                        entity->secondaryY - entity->shot_dy, 1, -1);
                    this->redrawCell(
                        entity->secondaryX - entity->shot_dx,
                        entity->secondaryY - entity->shot_dy);
                }
                entity->auxStep = 0;
                entity->secondaryX = entity->x;
                entity->secondaryY = entity->y;
                entity->shot_dx = 0;
                entity->shot_dy = 0;
            }
        }

updateMovement:
        if (entity->active == 0)
            continue;

        switch (animation->aiStyle) {
        case 1:
            if (!(this->ticks % 2)) {
                dx = dy = 0;
                break;
            }
            if (entity->retreat != 0) {
                if (!(rand() % 2)) {
                    if (entity->x > actorX)
                        dx = 1;
                    else if (entity->x < actorX)
                        dx = -1;
                    else
                        dx = 0;
                    if (entity->y > actorY)
                        dy = 1;
                    else if (entity->y < actorY)
                        dy = -1;
                    else
                        dy = 0;
                } else {
                    dx = rand() % 3 - 1;
                    dy = rand() % 3 - 1;
                }
                ++entity->behaviorCount;
                if (entity->behaviorCount > 3) {
                    entity->retreat = 0;
                    entity->behaviorCount = 0;
                }
            } else {
                if (entity->x > actorX)
                    dx = -1;
                else if (entity->x < actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y > actorY)
                    dy = -1;
                else if (entity->y < actorY)
                    dy = 1;
                else
                    dy = 0;
            }
            switch (findZoneDetour(
                        entity->x, entity->y, dx, dy,
                        &this->m_pState->resources,
                        0, zone)) {
            case -1:
            case 0: dx = dy = 0; break;
            case 2: ++dx; break;
            case 3: --dx; break;
            case 4: ++dy; break;
            case 5: --dy; break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (!secondary) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
                ++entity->behaviorCount;
                if (entity->behaviorCount > 1) {
                    entity->retreat = 1;
                    entity->behaviorCount = 0;
                }
            }
            if (zone->cell(
                    entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                resourceIndex = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (resourceIndex >= 0 &&
                    !(this->m_pState->resourceAt(resourceIndex)->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            if (entity->retreat == 0) {
                ++entity->behaviorCount;
                if (entity->behaviorCount >= 15) {
                    entity->retreat = 1;
                    entity->behaviorCount = 0;
                }
            }
            break;

        case 2:
            if (!(this->ticks % 2)) {
                dy = dx = 0;
                break;
            }
            if (!(rand() % 2)) {
                dx = rand() % 3 - 1;
                dy = rand() % 3 - 1;
            } else {
                if (entity->x > actorX)
                    dx = -1;
                else if (entity->x < actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y > actorY)
                    dy = -1;
                else if (entity->y < actorY)
                    dy = 1;
                else
                    dy = 0;
            }
            switch (findZoneDetour(
                        entity->x, entity->y, dx, dy,
                        &this->m_pState->resources,
                        0, zone)) {
            case -1:
            case 0:
                dx = dy = 0;
                break;
            case 2:
                ++dx;
                break;
            case 3:
                --dx;
                break;
            case 4:
                ++dy;
                break;
            case 5:
                --dy;
                break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (!secondary) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (zone->cell(
                    entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                resourceIndex = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (resourceIndex >= 0 &&
                    !(this->m_pState->resourceAt(resourceIndex)->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 3:
            if (!(this->ticks % 2)) {
                dy = dx = 0;
                break;
            }
            if (abs(entity->x - actorX) < 2 &&
                abs(entity->y - actorY) < 2) {
                if (rand() % 2) {
                    if (entity->x > actorX)
                        dx = -1;
                    else if (entity->x < actorX)
                        dx = 1;
                    else
                        dx = 0;
                    if (entity->y > actorY)
                        dy = -1;
                    else if (entity->y < actorY)
                        dy = 1;
                    else
                        dy = 0;
                } else {
                    dx = rand() % 3 - 1;
                    dy = rand() % 3 - 1;
                }
            } else {
                dx = rand() % 3 - 1;
                dy = rand() % 3 - 1;
            }
            switch (findZoneDetour(
                        entity->x, entity->y, dx, dy,
                        &this->m_pState->resources,
                        0, zone)) {
            case -1:
            case 0: dx = dy = 0; break;
            case 2: ++dx; break;
            case 3: --dx; break;
            case 4: ++dy; break;
            case 5: --dy; break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (!secondary) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (zone->cell(
                    entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                resourceIndex = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (resourceIndex >= 0 &&
                    !(this->m_pState->resourceAt(resourceIndex)->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 4:
            if (entity->x > actorX)
                dx = -1;
            else if (entity->x < actorX)
                dx = 1;
            else
                dx = 0;
            if (entity->y > actorY)
                dy = -1;
            else if (entity->y < actorY)
                dy = 1;
            else
                dy = 0;
            moved = 0;
            break;

        case 5:
            if (entity->auxStep == 0) {
                entity->secondaryX = entity->x;
                entity->secondaryY = entity->y;
                entity->auxStep = 1;
            }
            if (entity->falling == 0) {
                entity->x = entity->secondaryX;
                entity->y = entity->secondaryY;
                entity->falling = 1;
            }
            if (!(this->ticks % 2)) {
                dy = dx = 0;
                break;
            }
            dx = 0;
            dy = 1;
            if (entity->x == actorX && entity->y == actorY && actorY == 0) {
                if (!secondary) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            } else if (entity->x == actorX && entity->y + dy == actorY) {
                if (!secondary) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (findZoneDetour(
                    entity->x, entity->y, 0, 1,
                    &this->m_pState->resources,
                    0, zone) == 1) {
                entity->x += dx;
                entity->y += dy;
                moved = 1;
            } else {
                resourceIndex = zone->cell(
                    entity->x, entity->y + dy, 1);
                if (resourceIndex != 0) {
                    if (this->m_pState->resourceAt(resourceIndex)->flags &
                        TILE_FLAG_CHARACTER_ENEMY) {
                        entity->y += dy;
                        moved = 1;
                    } else {
                        entity->falling = 0;
                        dx = dy = 0;
                        moved = 0;
                        restoreOrigin = 1;
                    }
                }
            }
            break;

        case 6:
            if (this->ticks % 3 != 0) {
                dy = dx = 0;
                break;
            }
            if (entity->aiPhase == 0) {
                if (this->ticks % 10 == 0)
                    entity->aiPhase = 1;
                else
                    entity->aiPhase = 0;
            }
            if (entity->aiPhase != 0) {
                if (entity->x > actorX)
                    dx = -1;
                else if (entity->x < actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y > actorY)
                    dy = -1;
                else if (entity->y < actorY)
                    dy = 1;
                else
                    dy = 0;
            } else {
                if (entity->x < actorX)
                    dx = -1;
                else if (entity->x > actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y < actorY)
                    dy = -1;
                else if (entity->y > actorY)
                    dy = 1;
                else
                    dy = 0;
            }
            if (abs(entity->x - actorX) < 6 && abs(entity->y - actorY) < 6) {
                dx = rand() % 3 - 1;
                dy = rand() % 3 - 1;
            }
            switch (findZoneDetour(
                        entity->x, entity->y, dx, dy,
                        &this->m_pState->resources,
                        0, zone)) {
            case -1:
            case 0: dx = dy = 0; break;
            case 2: ++dx; break;
            case 3: --dx; break;
            case 4: ++dy; break;
            case 5: --dy; break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (!secondary) {
                    if (this->ticks % 3 == 0)
                        playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
                ++entity->aiPhase;
                if (entity->aiPhase > 4)
                    entity->aiPhase = 0;
            }
            if (zone->cell(
                    entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                resourceIndex = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (resourceIndex >= 0 &&
                    !(this->m_pState->resourceAt(resourceIndex)->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;
        }

        if (animation) {
            if (dx == 0 && dy == 0) {
                if (entity->x < actorX)
                    dx = 1;
                else if (entity->x > actorX)
                    dx = -1;
                else
                    dx = 0;
                if (entity->y < actorY)
                    dy = 1;
                else if (entity->y > actorY)
                    dy = -1;
                else
                    dy = 0;
            } else if (moved) {
                zone->setCell(
                    entity->x - dx, entity->y - dy, 1, -1);
                this->redrawCell(
                    entity->x - dx, entity->y - dy);
            }

            if (!restoreOrigin) {
                if (animation->aiStyle == 5) {
                    switch (entity->animIdx) {
                    case 0: phaseDx = 0; phaseDy = -1; break;
                    case 1: phaseDx = 0; phaseDy = 1; break;
                    case 2: phaseDx = -1; phaseDy = 0; break;
                    case 3: phaseDx = -1; phaseDy = 1; break;
                    }
                    animation->selectBaseFrame(
                        phaseDx, phaseDy,
                        &this->m_pState->resources);
                    zone->setCell(
                        entity->x, entity->y, 1, animation->currentTileId);
                    ++entity->animIdx;
                    if (entity->animIdx > 3)
                        entity->animIdx = 0;
                } else {
                    animation->selectBaseFrame(
                        dx, dy,
                        &this->m_pState->resources);
                    zone->setCell(
                        entity->x, entity->y, 1, animation->currentTileId);
                }
            } else {
                zone->setCell(
                    entity->x, entity->y, 1, -1);
                this->redrawCell(entity->x, entity->y);
                entity->x = entity->secondaryX;
                entity->y = entity->secondaryY;
                restoreOrigin = 0;
                entity->animIdx = 0;
            }
        }
        this->redrawCell(entity->x, entity->y);
    }
    this->m_bBusy = 0;
}
