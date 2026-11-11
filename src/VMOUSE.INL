// Mouse input, drag-image compositing, cursors and background painting.
// Included by DESKVIEW.CPP.

#include "RESOURCE.H"

#define ZONE_ID_NO_VICTORY_RESUME 0x152

#define LB_STATE (this->m_pState)
#define LB_CELL (LB_STATE->worldCells[row][column])

void CDeskcppView::OnLButtonDown(UINT flags, CPoint point)
{
    this->invDn = 0;
    if (this->inMov != 0)
        return;

    if (flags & MK_SHIFT)
        this->shift = 1;
    else
        this->shift = 0;

    switch (LB_STATE->mode) {
    case GAME_MODE_WALKING:
        LB_STATE->mode = GAME_MODE_IDLE;
        break;

    case GAME_MODE_IDLE: {
        RECT area;
        RECT inventory;

        area.left = LB_STATE->playRect.left - 12;
        area.right = LB_STATE->playRect.right + 12;
        area.top = LB_STATE->playRect.top - 12;
        area.bottom = LB_STATE->playRect.bottom + 12;
        // Unused panel-bounds snapshot retained from the original.
        inventory = LB_STATE->scrollRc;
        if (::PtInRect(&LB_STATE->scrollRc, point))
            break;
        if (::PtInRect(&LB_STATE->itemsBox, point)) {
            this->invDn = 1;
            break;
        }
        if (!::PtInRect(&area, point))
            break;
        if (this->inMov != 0)
            break;
        int y = LB_STATE->viewport.top - LB_STATE->playRect.top + point.y;
        int x = LB_STATE->viewport.left - LB_STATE->playRect.left + point.x;
        // These already include viewport pixels; the original scales again.
        LB_STATE->clickX = x * TILE_PIXEL_SIZE;
        LB_STATE->clickY = y * TILE_PIXEL_SIZE;
        SetCapture();
        this->steer = 1;
        this->walkF++;
        LB_STATE->mode = GAME_MODE_WALKING;
        break;
    }

    case GAME_MODE_SCREEN:
        switch (LB_STATE->transition) {
        case SCREEN_KIND_VICTORY:
            if (this->nStep <= 50)
                break;
            if (LB_STATE->findZone(LB_STATE->savedZone) == ZONE_ID_NO_VICTORY_RESUME)
                break;
            LB_STATE->activeZone = LB_STATE->savedZone;
            LB_STATE->actorX = LB_STATE->savedX;
            LB_STATE->actorY = LB_STATE->savedY;
            LB_STATE->redrawZone();
            LB_STATE->updateViewport();
            LB_STATE->hideHero = 0;
            LB_STATE->redrawActor();
            LB_STATE->mode = GAME_MODE_IDLE;
            this->present(NULL);
            this->drawMapStatus(NULL);
            break;

        case SCREEN_KIND_OVERVIEW: {
            int column = (point.x + 12) / MAP_CELL_SIZE - 1;
            int row = (point.y + 12) / MAP_CELL_SIZE - 1;
            int x = column * MAP_CELL_SIZE + MAP_CELL_SIZE / 2;
            int y;

            if (row == 0)
                y = row * MAP_CELL_SIZE;
            else
                y = (row + 1) * MAP_CELL_SIZE;

            if (column >= 0 && row >= 0 &&
                column <= WORLD_GRID_LAST && row <= WORLD_GRID_LAST) {
                if (LB_CELL.visited == 0) {
                    LB_STATE->activeZone = this->pZone;
                    this->mapOn = 0;
                    LB_STATE->redrawZone();
                    LB_STATE->updateViewport();
                    LB_STATE->hideHero = 0;
                    LB_STATE->mode = GAME_MODE_IDLE;
                    this->present(NULL);
                    return;
                }

                switch (LB_CELL.type) {
                default:
                    LB_STATE->activeZone = this->pZone;
                    this->mapOn = 0;
                    LB_STATE->redrawZone();
                    LB_STATE->hideHero = 0;
                    LB_STATE->updateViewport();
                    LB_STATE->mode = GAME_MODE_IDLE;
                    this->present(NULL);
                    this->steer = 0;
                    this->mapGo = 0;
                    return;

                case ZONE_TYPE_EMPTY:
                    if (this->mapGo == 1 &&
                        ((InventoryEntry *)LB_STATE->inventory[0])->tile ==
                            (Tile *)LB_STATE->resources[TILE_ID_MAP]) {
                        Zone *zone =
                            (Zone *)LB_STATE->zones[LB_CELL.zoneId];
                        int count = zone->objects.GetSize();

                        if (count > 0) {
                            for (int i = 0; i < count; i++) {
                                ZoneHotspot *object = (ZoneHotspot *)zone->objects[i];

                                if (object->type == ZOBJ_MAP_TRAVEL && object->enabled == 1) {
                                    LB_STATE->actorX = object->x * TILE_PIXEL_SIZE;
                                    LB_STATE->actorY = object->y * TILE_PIXEL_SIZE;
                                    LB_STATE->activeZone = zone;
                                    LB_STATE->mode = GAME_MODE_IDLE;
                                    this->mapOn = 0;
                                    LB_STATE->hideHero = 0;
                                    LB_STATE->redrawZone();
                                    LB_STATE->updateViewport();
                                    this->present(NULL);
                                    LB_STATE->column = column;
                                    LB_STATE->row = row;
                                    this->drawMapStatus(NULL);
                                    this->mapGo = 0;
                                    this->steer = 0;
                                    return;
                                }
                            }
                        }
                    }
                    LB_STATE->activeZone = this->pZone;
                    this->mapOn = 0;
                    LB_STATE->redrawZone();
                    LB_STATE->hideHero = 0;
                    LB_STATE->updateViewport();
                    LB_STATE->mode = GAME_MODE_IDLE;
                    this->present(NULL);
                    this->steer = 0;
                    this->mapGo = 0;
                    return;

                case ZONE_TYPE_BLOCKADE_NORTH:
                case ZONE_TYPE_BLOCKADE_SOUTH:
                case ZONE_TYPE_BLOCKADE_EAST:
                case ZONE_TYPE_BLOCKADE_WEST:
                case ZONE_TYPE_GATEWAY_START:
                case ZONE_TYPE_GATEWAY_END: {
                    CString text;

                    if (LB_CELL.objectiveComplete == 1)
                        text.LoadString(IDS_HINT_OPEN);
                    else {
                        int id = LB_CELL.requiredTileId;

                        if (id >= 0) {
                            Tile *tile = (Tile *)LB_STATE->resources[id];

                            text.LoadString(IDS_HINT_REQUIRES);
                            CString name;
                            if (tile->flags & TILE_FLAG_ITEM_TOOL)
                                name.LoadString(IDS_HINT_REQUIRED_TOOL);
                            else if (tile->flags & TILE_FLAG_ITEM_PART)
                                name.LoadString(IDS_HINT_REQUIRED_PART);
                            else if (tile->flags & TILE_FLAG_ITEM_VALUABLE)
                                name.LoadString(IDS_HINT_REQUIRED_VALUABLE);
                            else if (tile->flags & TILE_FLAG_ITEM_KEY) {
                                if (id == TILE_ID_BAMBOO_POLE || id == TILE_ID_PLANK ||
                                    id == TILE_ID_TREE_BRANCH || id == TILE_ID_PADDLE)
                                    name.LoadString(IDS_HINT_REQUIRED_TOOL);
                                else
                                    name.LoadString(IDS_HINT_REQUIRED_KEY);
                            }
                            text += name;
                        }
                    }
                    this->showInteraction(text, x, y, 1);
                }
                    this->steer = 0;
                    return;

                case ZONE_TYPE_GOAL: {
                    CString text;

                    if (LB_CELL.rewardComplete == 1)
                        text.LoadString(IDS_VICTORY_STATUS);
                    else
                        text.LoadString(IDS_HINT_UNKNOWN);
                    this->showInteraction(text, x, y, 1);
                }
                    this->steer = 0;
                    return;

                case ZONE_TYPE_TOWN: {
                    CString text;

                    text.LoadString(IDS_TOWN_NAME);
                    this->showInteraction(text, x, y, 1);
                }
                    this->steer = 0;
                    return;

                case ZONE_TYPE_TRADE: {
                    CString text;

                    if (LB_CELL.objectiveComplete == 1 && LB_CELL.rewardComplete == 1)
                        text.LoadString(IDS_HINT_SOLVED);
                    else {
                        int id = LB_CELL.requiredTileId;

                        if (id >= 0) {
                            Tile *tile = (Tile *)LB_STATE->resources[id];

                            text.LoadString(IDS_HINT_REQUIRES);
                            CString name;
                            if (tile->flags & TILE_FLAG_ITEM_TOOL)
                                name.LoadString(IDS_HINT_REQUIRED_TOOL);
                            else if (tile->flags & TILE_FLAG_ITEM_PART)
                                name.LoadString(IDS_HINT_REQUIRED_PART);
                            else if (tile->flags & TILE_FLAG_ITEM_VALUABLE)
                                name.LoadString(IDS_HINT_REQUIRED_VALUABLE);
                            else if (tile->flags & TILE_FLAG_ITEM_KEY) {
                                if (id == TILE_ID_BAMBOO_POLE || id == TILE_ID_PLANK ||
                                    id == TILE_ID_TREE_BRANCH || id == TILE_ID_PADDLE)
                                    name.LoadString(IDS_HINT_REQUIRED_TOOL);
                                else
                                    name.LoadString(IDS_HINT_REQUIRED_KEY);
                            }
                            text += name;
                        }
                    }
                    this->showInteraction(text, x, y, 1);
                }
                    this->steer = 0;
                    return;

                case ZONE_TYPE_USE:
                    if (LB_CELL.requiredTileId >= 0) {
                        Tile *tile = (Tile *)LB_STATE->resources[LB_CELL.requiredTileId];
                        CString text;

                        if (LB_CELL.objectiveComplete == 1)
                            text.LoadString(IDS_HINT_SOLVED);
                        else {
                            text.LoadString(IDS_HINT_REQUIRES);
                            text += tile->name;
                            text += "...";
                        }
                        this->showInteraction(text, x, y, 1);
                    }
                    this->steer = 0;
                    return;

                case ZONE_TYPE_FIND: {
                    CString text;

                    if (LB_CELL.rewardComplete == 1)
                        text.LoadString(IDS_HINT_SOLVED);
                    else {
                        int id = LB_CELL.rewardTileId;

                        if (id >= 0) {
                            Tile *tile = (Tile *)LB_STATE->resources[id];

                            text.LoadString(IDS_HINT_FIND);
                            CString name;
                            if (tile->flags & TILE_FLAG_ITEM_LOCATOR)
                                name.LoadString(IDS_HINT_REWARD_MAP);
                            else if (tile->flags & TILE_FLAG_WEAPON)
                                name.LoadString(IDS_HINT_REWARD_WEAPON);
                            else if (tile->flags & TILE_FLAG_ITEM)
                                name.LoadString(IDS_HINT_REWARD_ITEM);
                            text += name;
                        }
                    }
                    this->showInteraction(text, x, y, 1);
                }
                    this->steer = 0;
                    return;
                }
            } else {
                LB_STATE->activeZone = this->pZone;
                this->mapOn = 0;
                LB_STATE->redrawZone();
                LB_STATE->updateViewport();
                LB_STATE->hideHero = 0;
                LB_STATE->mode = GAME_MODE_IDLE;
                this->present(NULL);
                this->steer = 0;
                this->mapGo = 0;
                return;
            }
        }
        }
        break;

    case GAME_MODE_PICKUP: {
        int y = (LB_STATE->viewport.top - LB_STATE->playRect.top + point.y) / TILE_PIXEL_SIZE;
        int x = (LB_STATE->viewport.left - LB_STATE->playRect.left + point.x) / TILE_PIXEL_SIZE;

        if (x == this->itemX && this->itemY == y) {
            this->objDn = 1;
            return;
        }
        this->objDn = 0;
        break;
    }
    }
}

// Inventory selection, drag completion and pending pickup

void CDeskcppView::OnLButtonUp(UINT flags, CPoint point)
{
    BOOL found;

    this->steer = 0;
    ::ReleaseCapture();

    if (flags & MK_SHIFT)
        this->shift = 1;
    else
        this->shift = 0;

    switch (LB_STATE->mode) {
    case GAME_MODE_IDLE: {
        RECT area;
        RECT inventory;

        area.left = LB_STATE->playRect.left - 12;
        area.right = LB_STATE->playRect.right + 12;
        area.top = LB_STATE->playRect.top - 12;
        area.bottom = LB_STATE->playRect.bottom + 12;
        // Unused panel-bounds snapshot retained from the original.
        inventory = LB_STATE->scrollRc;
        if (::PtInRect(&LB_STATE->scrollRc, point))
            return;
        if (::PtInRect(&LB_STATE->itemsBox, point)) {
            if (this->invDn == 0)
                break;
            this->invDn = 0;

            int index = point.y - LB_STATE->itemsBox.top;
            int position = this->m_pScrollBar->m_position;
            if (position < 0)
                position = 0;
            index /= TILE_PIXEL_SIZE;
            index += position;
            if (!(LB_STATE->inventory.GetSize() > index))
                break;
            if (this->m_bBusy != 0)
                break;

            Tile *tile =
                ((InventoryEntry *)LB_STATE->inventory[index])->tile;
            if (tile->flags == TILE_FLAGS_LOCATOR_ITEM) {
                if (this->bDrag == 1) {
                    this->bDrag = 0;
                    this->prepareDragImage(1);
                }
                this->mapGo = 0;
                CDC *dc = GetDC();
                CPalette *oldPalette = dc->SelectPalette(LB_STATE->palette, FALSE);
                this->pZone = LB_STATE->activeZone;
                this->mapOn = 1;
                LB_STATE->drawOverview(dc, this->blink, this->mapGo);
                dc->SelectPalette(oldPalette, FALSE);
                ReleaseDC(dc);
                LB_STATE->mode = GAME_MODE_SCREEN;
                LB_STATE->transition = SCREEN_KIND_OVERVIEW;
                this->steer = 0;
                return;
            }

            ::SetCursor(NULL);
            this->bDrag = 1;
            this->pDrag = tile;
            this->iDrag = index;
            unsigned char __huge *pixels = this->pIcon->dibPixels();
            _fmemcpy((void *)pixels, tile->pixels, sizeof(tile->pixels));
            LB_STATE->mode = GAME_MODE_DRAGGING;
            this->drawInformation(NULL);
            this->steer = 0;
            break;
        }
        if (::PtInRect(&area, point)) {
            if (this->inMov == 0)
                LB_STATE->mode = GAME_MODE_IDLE;
            this->steer = 0;
            break;
        }
        if (this->bDrag == 1) {
            this->bDrag = 0;
            this->prepareDragImage(1);
            this->m_nDragX = this->m_nDragY = -1;
            LB_STATE->mode = GAME_MODE_IDLE;
            this->iDrag = -1;
        }
        break;
    }

    case GAME_MODE_WALKING:
        if (this->inMov == 0)
            LB_STATE->mode = GAME_MODE_IDLE;
        this->steer = 0;
        break;

    case GAME_MODE_DRAGGING:
        if (this->bDrag == 1) {
            int x = LB_STATE->viewport.left - LB_STATE->playRect.left + point.x;
            int y = LB_STATE->viewport.top - LB_STATE->playRect.top + point.y;

            this->bDrag = 0;
            this->prepareDragImage(1);
            this->iDrag = -1;
            this->m_nDragX = this->m_nDragY = -1;
            LB_STATE->mode = GAME_MODE_IDLE;
            if (::PtInRect(&LB_STATE->weaponRect, point)) {
                if (!(this->pDrag->flags & TILE_FLAG_WEAPON)) {
                    this->playSound(SOUND_ID_NO_GO);
                    this->pDrag = NULL;
                    this->steer = 0;
                    this->drawInformation(NULL);
                    return;
                }

                BOOL same;
                int count = LB_STATE->animations.GetSize();
                found = FALSE;
                for (int i = 0; i < count; i++) {
                    ActorAnimation *animation =
                        (ActorAnimation *)LB_STATE->animations[i];
                    if (animation != NULL) {
                        int resource = animation->slots[ANIMATION_SLOT_WEAPON_TILE];
                        if (resource >= 0 &&
                            this->pDrag == (Tile *)LB_STATE->resources[resource]) {
                            same = FALSE;
                            if (LB_STATE->animation == animation)
                                same = TRUE;
                            LB_STATE->animation = animation;
                            LB_STATE->weaponCode = i + 8;
                            found++;
                            this->pDrag = NULL;
                            this->steer = 0;
                            this->drawInformation(NULL);
                            if (!same)
                                this->playSound(SOUND_ID_ITEM_USE);
                            break;
                        }
                    }
                }
                if (!found) {
                    this->playSound(SOUND_ID_NO_GO);
                    this->pDrag = NULL;
                    this->steer = 0;
                    this->drawInformation(NULL);
                    LB_STATE->animation = NULL;
                }
                this->drawWeapon(NULL);
                return;
            }
            if (::PtInRect(&LB_STATE->statusRc, point)) {
                if (this->pDrag->flags & TILE_FLAG_ITEM_HEALING) {
                    if (LB_STATE->status == 1 && LB_STATE->band == 1) {
                        this->playSound(SOUND_ID_NO_GO);
                        this->steer = 0;
                        this->pDrag = NULL;
                        this->drawInformation(NULL);
                        return;
                    }
                    int amount;
                    switch (LB_STATE->findTile(this->pDrag)) {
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
                    this->adjustStatus(amount);
                    this->playSound(SOUND_ID_ITEM_USE);
                    this->removeInventoryItem(this->pDrag);
                    this->steer = 0;
                    this->pDrag = NULL;
                    this->drawInformation(NULL);
                    return;
                }
                if (this->pDrag->flags & TILE_FLAG_ITEM_HARMFUL) {
                    this->adjustStatus(-35);
                    this->playSound(SOUND_ID_PLAYER_HURT);
                    this->removeInventoryItem(this->pDrag);
                    this->steer = 0;
                    return;
                }
            } else {
                this->redrawCell(LB_STATE->actorX / TILE_PIXEL_SIZE, LB_STATE->actorY / TILE_PIXEL_SIZE);
                this->present(NULL);
                this->steer = 0;
            }
            this->dropItem(x, y, this->pDrag);
            this->pDrag = NULL;
            this->drawInformation(NULL);
            this->steer = 0;
        }
        break;

    case GAME_MODE_PICKUP:
        if (this->objDn != 0 && this->m_bBusy == 0) {
            this->objDn = 0;
            int x = (LB_STATE->viewport.left - LB_STATE->playRect.left + point.x) / TILE_PIXEL_SIZE;
            int y = (LB_STATE->viewport.top - LB_STATE->playRect.top + point.y) / TILE_PIXEL_SIZE;
            if (x == this->itemX && this->itemY == y &&
                this->pickupTileId >= 0) {
                this->activateTile(
                    (Tile *)LB_STATE->resources[this->pickupTileId]);
                if (LB_STATE->worldCells[LB_STATE->row][LB_STATE->column].rewardTileId >= 0 &&
                    LB_STATE->worldCells[LB_STATE->row][LB_STATE->column].rewardTileId == this->pickupTileId)
                    LB_STATE->worldCells[LB_STATE->row][LB_STATE->column].rewardComplete = 1;
                if (this->pickupHotspot != NULL) {
                    this->pickupHotspot->enabled = 0;
                    LB_STATE->activeZone->setCell(
                        this->itemX, this->itemY, 1, -1);
                }
                this->drawCell(x, y, -1);
                this->present(NULL);
                LB_STATE->mode = GAME_MODE_IDLE;
                this->steer = 0;
            }
        }
        break;
    }
    Default();
}

#undef LB_CELL
#undef LB_STATE

// Restore the old drag background and composite the icon at the new cursor

void CDeskcppView::prepareDragImage(int restoreOnly)
{
    ::SetCursor(NULL);
    CDC *dc = GetDC();
    if (dc == NULL)
        return;
    CPalette *oldPalette = dc->SelectPalette(this->m_pState->palette, FALSE);

    CBitmap *bitmap;
    int bitsPixel;
    CDC memDC;
    BOOL created = memDC.CreateCompatibleDC(NULL);
    // Original failure paths leave the acquired DC/palette cleanup incomplete.
    if (!created)
        return;

    TRY {
        bitmap = new CBitmap;
    } CATCH_ALL(e) {
        AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
        AfxAbort();
    } END_CATCH_ALL

    if (!bitmap->Attach(::CreateBitmap(TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, 1,
            bitsPixel = memDC.GetDeviceCaps(BITSPIXEL), NULL)))
        return;
    if (bitsPixel != 1 && bitsPixel != 4 && bitsPixel != 8 &&
        bitsPixel != 16 && bitsPixel != 24 && bitsPixel != 32)
        TRACE1("prepareDragImage: unusual display depth %d\n", bitsPixel);
    CBitmap *oldBitmap = memDC.SelectObject(bitmap);

    if (this->m_nDragX >= 0 && this->m_nDragY >= 0 &&
        this->m_nDragX < 0x1FD && this->m_nDragY < 0x13A) {
        bitmap->SetBitmapBits(bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT_LONG,
            this->pBack);
        ::BitBlt(dc->m_hDC, this->m_nDragX, this->m_nDragY, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
            memDC.m_hDC, 0, 0, SRCCOPY);
    }
    this->m_nDragX = this->m_mouse.x - TILE_PIXEL_SIZE / 2;
    this->m_nDragY = this->m_mouse.y - TILE_PIXEL_SIZE / 2;

    if (restoreOnly == 0 && this->pDrag != NULL) {
        int left = this->m_mouse.x - TILE_PIXEL_SIZE / 2;
        if (left < 0)
            left = 0;
        int top = this->m_mouse.y - TILE_PIXEL_SIZE / 2;
        if (top < 0)
            top = 0;
        if (this->m_nDragX >= 0 && this->m_nDragY >= 0 &&
            this->m_nDragX < 0x1FD && this->m_nDragY < 0x13A) {
            if (bitsPixel <= 8) {
                this->pIcon->setColors(0, DIB_COLOR_COUNT, this->m_pState->colors);
                ::BitBlt(memDC.m_hDC, 0, 0, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, dc->m_hDC, left, top, SRCCOPY);
                bitmap->GetBitmapBits(bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT_LONG,
                    this->pIcon->dibPixels());
                int size = bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT;
                _fmemcpy(this->pBack, this->pIcon->dibPixels(), size);
                this->pIcon->copyTransparent(
                    this->pDrag->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, 0, 0, 0);
                bitmap->SetBitmapBits(bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT_LONG,
                    this->pIcon->dibPixels());
            } else if (this->pScrn != NULL) {
                ::BitBlt(memDC.m_hDC, 0, 0, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, dc->m_hDC, left, top, SRCCOPY);
                bitmap->GetBitmapBits(bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT_LONG,
                    this->pScrn);
                int size = bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT;
                _fmemcpy(this->pBack, this->pScrn, size);
                int index = 0;
                for (int y = 0; y < TILE_PIXEL_SIZE; y++) {
                    for (int x = 0; x < TILE_PIXEL_SIZE; x++) {
                        BYTE color = this->pDrag->pixels[index++];
                        if (color != 0) {
                            PALETTEENTRY entry;
                            ::GetPaletteEntries((HPALETTE)this->m_pState->palette->m_hObject,
                                color, 1, &entry);
                            memDC.SetPixel(x, y,
                                RGB(entry.peRed, entry.peGreen, entry.peBlue));
                        }
                    }
                }
            }
            ::BitBlt(dc->m_hDC, left, top, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, memDC.m_hDC, 0, 0, SRCCOPY);
        }
    }

    memDC.SelectObject(oldBitmap);
    dc->SelectPalette(oldPalette, FALSE);
    ReleaseDC(dc);
    delete bitmap;
}

// Cursor selection and drag cancellation

BOOL CDeskcppView::OnSetCursor(CWnd *window, UINT hitTest, UINT message)
{
    RECT bounds;

    if (this->curOn == 0) {
        Default();
        return TRUE;
    }

    if ((hitTest == HTNOWHERE || hitTest == (UINT)HTERROR) &&
        this->bDrag != 0)
        return FALSE;

    if (this->m_pState->actorGuard != 0 ||
        this->mapOn != 0 ||
        this->m_pState->mode == GAME_MODE_DIALOG ||
        this->m_pState->mode == GAME_MODE_SCREEN) {
        ::SetCursor(this->m_hCursors[CURSOR_ARROW]);
    } else if (this->m_pState->mode == GAME_MODE_PICKUP) {
        ::SetCursor(this->m_hCursors[CURSOR_PICKUP]);
    } else if (this->m_pState->mode == GAME_MODE_ZONE_TRANSITION) {
        ::SetCursor(NULL);
    } else if (hitTest != HTCLIENT &&
        this->steer == 0) {
        if (this->bDrag == 1) {
            this->bDrag = 0;
            this->prepareDragImage(0);
            this->prepareDragImage(1);
            this->iDrag = -1;
            this->drawInformation(NULL);
            ::SetCursor(this->m_hCursors[CURSOR_ARROW]);
            if (this->m_pState->mode == GAME_MODE_DRAGGING)
                this->m_pState->mode = GAME_MODE_IDLE;
        }
    } else if (this->bDrag == 1) {
        if ((((POINT &)this->m_mouse).x > 472 &&
             ((POINT &)this->m_mouse).y < 240) ||
            ((POINT &)this->m_mouse).y < 14) {
            this->bDrag = 0;
            this->prepareDragImage(0);
            this->prepareDragImage(1);
            this->iDrag = -1;
            this->drawInformation(NULL);
            ::SetCursor(this->m_hCursors[CURSOR_ARROW]);
            if (this->m_pState->mode == GAME_MODE_DRAGGING)
                this->m_pState->mode = GAME_MODE_IDLE;
            return TRUE;
        } else {
            this->prepareDragImage(0);
            goto hideCursor;
        }
    } else if (this->kbCtl == 1) {
hideCursor:
        ::SetCursor(NULL);
    } else {
        bounds.left = this->m_pState->playRect.left - 12;
        bounds.right = this->m_pState->playRect.right + 12;
        bounds.top = this->m_pState->playRect.top - 12;
        bounds.bottom = this->m_pState->playRect.bottom + 12;

        if (!::PtInRect(&bounds, ((POINT &)this->m_mouse)) &&
            this->steer == 0) {
            if (this->bDrag == 1)
                this->prepareDragImage(1);
            ::SetCursor(this->m_hCursors[CURSOR_ARROW]);
        } else {
            if (this->moveX == -1 &&
                this->moveY == -1)
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_NORTHWEST]);
            else if (this->moveX == -1 &&
                this->moveY == 0)
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_WEST]);
            else if (this->moveX == -1 &&
                this->moveY == 1)
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_SOUTHWEST]);
            else if (this->moveX == 0 &&
                this->moveY == -1)
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_NORTH]);
            else if (this->moveX == 0 &&
                this->moveY == 1)
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_SOUTH]);
            else if (this->moveX == 1 &&
                this->moveY == -1)
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_NORTHEAST]);
            else if (this->moveX == 1 &&
                this->moveY == 1)
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_SOUTHEAST]);
            else if (this->moveX == 1 &&
                this->moveY == 0)
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_EAST]);
            else
                ::SetCursor(this->m_hCursors[CURSOR_MOVE_NEUTRAL]);

            if (this->m_pState->actorAnim != NULL) {
                if (this->m_pState->mode == GAME_MODE_WALKING) {
                    this->m_pState->heroFrame = (Tile *)
                        this->m_pState->actorAnim
                        ->selectDirectionFrame(
                            this->moveX,
                            this->moveY,
                            &this->m_pState->resources,
                            this->walkF);
                    return TRUE;
                } else {
                    this->m_pState->heroFrame = (Tile *)
                        this->m_pState->actorAnim
                        ->selectBaseFrame(
                            this->moveX,
                            this->moveY,
                            &this->m_pState->resources);
                    return TRUE;
                }
            }
        }
    }

    return TRUE;
}

// Edge scrolling takes priority; near actor, use an inset dead zone and
// an outer heading box to select one of eight directions.
void CDeskcppView::OnMouseMove(UINT flags, CPoint point)
{
    int x;
    int margin;
    int edgeCount;
    int y;
    RECT actor;
    RECT inner;
    RECT outer;
    RECT viewport;
    RECT region;

    ((POINT &)this->m_mouse) = point;
    this->keyDn = 0;
    this->m_nMoveKey = -1;
    if (this->kbCtl == 1 && this->m_pState->mode == GAME_MODE_WALKING)
        this->m_pState->mode = GAME_MODE_IDLE;
    this->kbCtl = 0;

    if (!::PtInRect(&this->m_pState->playRect, ((POINT &)this->m_mouse)) &&
        this->steer == 0)
    {
        this->steer = 0;
        Default();
        return;
    }

    if (flags & MK_LBUTTON)
        this->steer = 1;
    else
        this->steer = 0;

    if (flags & MK_SHIFT)
        this->shift = 1;
    else
        this->shift = 0;

    x = ((POINT &)this->m_mouse).x;
    y = ((POINT &)this->m_mouse).y;
    viewport = this->m_pState->viewport;
    region = this->m_pState->playRect;
    this->moveX = this->moveY = 0;
    margin = 16;
    edgeCount = 0;

    if (x < region.left + margin)
    {
        ++edgeCount;
        this->moveX = -1;
    }
    else if (x > region.right - margin)
    {
        ++edgeCount;
        this->moveX = 1;
    }

    if (y < region.top + margin)
    {
        ++edgeCount;
        this->moveY = -1;
    }
    else if (y > region.bottom - margin)
    {
        ++edgeCount;
        this->moveY = 1;
    }

    if (!edgeCount)
    {
        actor.left = this->m_pState->actorX - viewport.left + region.left;
        actor.top = this->m_pState->actorY - viewport.top + region.top;
        actor.right = actor.left + TILE_PIXEL_SIZE;
        actor.bottom = actor.top + TILE_PIXEL_SIZE;

        inner.left = actor.left + 4;
        inner.right = actor.right - 4;
        inner.top = actor.top + 4;
        inner.bottom = actor.bottom - 4;

        outer.left = actor.left - 8;
        outer.right = actor.right + 8;
        outer.top = actor.top - 8;
        outer.bottom = actor.bottom + 8;

        if (::PtInRect(&outer, ((POINT &)this->m_mouse)))
        {
            if (!::PtInRect(&inner, ((POINT &)this->m_mouse)))
            {
                if (::PtInRect(&actor, ((POINT &)this->m_mouse)))
                {
                    if (x < inner.left && y < inner.top)
                    {
                        this->moveX = -1;
                        this->moveY = -1;
                    }
                    else if (x < inner.left && y > inner.bottom)
                    {
                        this->moveX = -1;
                        this->moveY = 1;
                    }
                    else if (x > inner.right && y < inner.top)
                    {
                        this->moveX = 1;
                        this->moveY = -1;
                    }
                    else if (x > inner.right && y > inner.bottom)
                    {
                        this->moveX = 1;
                        this->moveY = 1;
                    }
                    else if (x < inner.left)
                        this->moveX = -1;
                    else if (x > inner.right)
                        this->moveX = 1;
                    else if (y < inner.top)
                        this->moveY = -1;
                    else if (y > inner.bottom)
                        this->moveY = 1;
                }
                else
                {
                    if (x < actor.left && y < actor.top)
                    {
                        this->moveY = -1;
                        this->moveX = -1;
                    }
                    else if (x < actor.left && y > actor.bottom)
                    {
                        this->moveX = -1;
                        this->moveY = 1;
                    }
                    else if (x > actor.right && y < actor.top)
                    {
                        this->moveX = 1;
                        this->moveY = -1;
                    }
                    else if (x > actor.right && y > actor.bottom)
                    {
                        this->moveY = 1;
                        this->moveX = 1;
                    }
                    else if (x < actor.left)
                        this->moveX = -1;
                    else if (x > actor.right)
                        this->moveX = 1;
                    else if (y < actor.top)
                        this->moveY = -1;
                    else if (y > actor.bottom)
                        this->moveY = 1;
                }
            }
        }
        else
        {
            if (x < outer.left && y < outer.top)
            {
                this->moveX = -1;
                this->moveY = -1;
            }
            else if (x < outer.left && y > outer.bottom)
            {
                this->moveX = -1;
                this->moveY = 1;
            }
            else if (x > outer.right && y < outer.top)
            {
                this->moveX = 1;
                this->moveY = -1;
            }
            else if (x > outer.right && y > outer.bottom)
            {
                this->moveX = 1;
                this->moveY = 1;
            }
            else if (x < outer.left)
                this->moveX = -1;
            else if (x > outer.right)
                this->moveX = 1;
            else if (y < outer.top)
                this->moveY = -1;
            else if (y > outer.bottom)
                this->moveY = 1;
        }
    }
}

// Background painting
// GAME.H disables MFC inlines; expose only the genuine pinned bodies here so
// CDC::PatBlt and CRect::Width/Height expand inline as in the original.
#ifndef _AFXWIN_INLINE
#define _AFXWIN_INLINE inline
#endif

// sub_2A748: CDeskcppView::OnEraseBkgnd fills the clip box with COLOR_BTNFACE.
BOOL CDeskcppView::OnEraseBkgnd(CDC *dc)
{
    CBrush brush(::GetSysColor(COLOR_BTNFACE));
    CBrush *oldBrush = dc->SelectObject(&brush);
    CRect rect;

    dc->GetClipBox(&rect);
    dc->PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATCOPY);
    dc->SelectObject(oldBrush);
    return TRUE;
}
