// Map/status display, modal speech, attack phases and inventory updates.
#include "RESOURCE.H"
#include <afxwin.h>
#include "RUNTIME.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "ZENTITY.H"

#define STATE (this->m_pState)

#define MAP_NEIGHBOR_UP      0x01
#define MAP_NEIGHBOR_DOWN    0x02
#define MAP_NEIGHBOR_RIGHT   0x04
#define MAP_NEIGHBOR_LEFT    0x08

#define IDI_MAP_DOWN_ABSENT              196U
#define IDI_MAP_DOWN_PRESENT             197U
#define IDI_MAP_LEFT_ABSENT              198U
#define IDI_MAP_LEFT_PRESENT             199U
#define IDI_MAP_RIGHT_ABSENT             200U
#define IDI_MAP_RIGHT_PRESENT            201U
#define IDI_MAP_UP_ABSENT                202U
#define IDI_MAP_UP_PRESENT               203U

#define ATTACK_KIND_WHIP        1
#define ATTACK_KIND_SWEEP       2
#define ATTACK_KIND_PROJECTILE  3

// Display assigned map neighbors; a supplied DC retains its caller's palette.
void CDeskcppView::drawMapStatus(CDC *dc)
{
    CDC *drawingDC = dc;
    CPalette *previousPalette;
    BOOL ownDC = FALSE;
    HICON icon;

    if (STATE == NULL)
        STATE = this->GetDocument();

    if (drawingDC == NULL) {
        drawingDC = GetDC();
        previousPalette = drawingDC->SelectPalette(STATE->palette, FALSE);
        ownDC = TRUE;
    }

    CRect iconRect = STATE->mapBoxRc;
    iconRect.left -= 4;
    iconRect.bottom += 4;

    unsigned char neighborFlags = STATE->neighborMask();
    CBrush brush(::GetSysColor(COLOR_BTNFACE));
    drawingDC->FillRect(iconRect, &brush);

    if (neighborFlags & MAP_NEIGHBOR_UP)
        icon = AfxGetApp()->LoadIcon(IDI_MAP_UP_PRESENT);
    else
        icon = AfxGetApp()->LoadIcon(IDI_MAP_UP_ABSENT);
    drawingDC->DrawIcon(STATE->mapBoxRc.left + 11,
        STATE->mapBoxRc.top, icon);

    if (neighborFlags & MAP_NEIGHBOR_LEFT)
        icon = AfxGetApp()->LoadIcon(IDI_MAP_LEFT_PRESENT);
    else
        icon = AfxGetApp()->LoadIcon(IDI_MAP_LEFT_ABSENT);
    drawingDC->DrawIcon(STATE->mapBoxRc.left - 3,
        STATE->mapBoxRc.top + 14, icon);

    if (neighborFlags & MAP_NEIGHBOR_DOWN)
        icon = AfxGetApp()->LoadIcon(IDI_MAP_DOWN_PRESENT);
    else
        icon = AfxGetApp()->LoadIcon(IDI_MAP_DOWN_ABSENT);
    drawingDC->DrawIcon(STATE->mapBoxRc.left + 11,
        STATE->mapBoxRc.top + 29, icon);

    if (neighborFlags & MAP_NEIGHBOR_RIGHT)
        icon = AfxGetApp()->LoadIcon(IDI_MAP_RIGHT_PRESENT);
    else
        icon = AfxGetApp()->LoadIcon(IDI_MAP_RIGHT_ABSENT);
    drawingDC->DrawIcon(STATE->mapBoxRc.left + 26,
        STATE->mapBoxRc.top + 14, icon);

    if (ownDC) {
        drawingDC->SelectPalette(previousPalette, FALSE);
        ReleaseDC(drawingDC);
    }
}

#undef STATE

#include "RUNTIME.H"
#include "SPEECH.H"

// Publish the automatic dialog for callbacks, then restore interaction state.
int CDeskcppView::showInteraction(const CString& text, int anchorX, int anchorY,
    int unusedMode)
{
    CSpeechDlg dialog(this);
    this->m_pSpeechDlg = &dialog;
    this->m_bBusy = 1;
    dialog.m_strText = text;
    dialog.m_nAnchorX = anchorX;
    dialog.m_nAnchorY = anchorY;
    dialog.m_bSound = (int)this->m_hWaveMix;
    int savedMode = this->m_pState->mode;
    ::ReleaseCapture();
    this->m_pState->mode = GAME_MODE_DIALOG;
    int dialogResult = dialog.DoModal();
    if (savedMode == GAME_MODE_WALKING)
        this->m_pState->mode = GAME_MODE_IDLE;
    else
        this->m_pState->mode = savedMode;
    this->m_pSpeechDlg = NULL;
    this->m_bBusy = 0;
    this->steer = 0;
    this->kbCtl = 0;
    this->shift = 0;
    this->keyDn = 0;
    this->m_nMoveKey = -1;
    return dialogResult;
}

#include <afxwin.h>
#include "RUNTIME.H"

// Opposite highlight/shadow chords bevel the circular status display.
void CDeskcppView::drawStatusBorder(CDC *dc)
{
    BOOL ownDC = FALSE;
    CPalette *oldPalette;
    CPen *oldPen;
    CBrush *oldBrush;

    if (dc == NULL) {
        dc = CDC::FromHandle(::GetDC(this->m_hWnd));
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(
            this->m_pState->palette, FALSE);
        ownDC = TRUE;
    }

    CPen shadowPen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
    CPen highlightPen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNHIGHLIGHT));
    CBrush shadowBrush(::GetSysColor(COLOR_BTNSHADOW));
    CBrush highlightBrush(::GetSysColor(COLOR_BTNHIGHLIGHT));
    RECT borderRect;

    borderRect.left = this->m_pState->statusRc.left - 2;
    borderRect.right = this->m_pState->statusRc.right + 2;
    borderRect.top = this->m_pState->statusRc.top - 2;
    borderRect.bottom = this->m_pState->statusRc.bottom + 2;

    CPoint bottomLeft(borderRect.left, borderRect.bottom);
    CPoint topRight(borderRect.right, borderRect.top);

    oldPen = dc->SelectObject(&highlightPen);
    oldBrush = dc->SelectObject(&highlightBrush);
    dc->Chord(&borderRect, bottomLeft, topRight);

    dc->SelectObject(&shadowPen);
    dc->SelectObject(&shadowBrush);
    dc->Chord(&borderRect, topRight, bottomLeft);

    dc->SelectObject(oldPen);
    dc->SelectObject(oldBrush);

    if (ownDC) {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(this->m_hWnd, dc->m_hDC);
    }
}

#include "RUNTIME.H"

// Apply signed amounts across three 100-point bands; negative input is scaled.
void CDeskcppView::adjustStatus(int amount)
{
    int status = this->m_pState->status;
    int currentBand = this->m_pState->band;
    int newBand;

    if (amount < 0) {
        int scaledAmount = amount /
            (100 / this->m_pState->difficulty);
        if (scaledAmount > -1)
            scaledAmount = -1;
        status -= scaledAmount;
        if (status > 100) {
            status -= 100;
            ++currentBand;
            if (currentBand > 3) {
                newBand = 3;
                status = 100;
            } else {
                newBand = currentBand;
            }
        } else {
            newBand = currentBand;
        }
    } else {
        newBand = currentBand;
        if (amount == 0 || amount > 100 || amount > status || status > 100)
            TRACE2("adjustStatus: amount %d status %d\n", amount, status);
        status -= amount;
        if (status < 1) {
            status += 100;
            --newBand;
            if (newBand < 1) {
                newBand = 1;
                status = 1;
            }
        }
    }

    this->m_pState->status = status;
    this->m_pState->band = newBand;
    this->drawStatus(NULL);

    if (status > 99 && newBand >= 3 &&
        this->m_pState->result != 1) {
        this->m_pState->endState = -1;
    }
}

#include <afxwin.h>
#include "RUNTIME.H"
#include <stddef.h>
#include "TILE.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#include <afxcoll.inl>
#endif

// Quarter boundaries in the original code read index 25 past this table.
static int quarterOffsets[25] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 11, 11,
    12, 12, 13, 13, 14, 14, 15, 15, 15, 16, 16 };

// Paint the current band's percentage using quarter-turn endpoint offsets.
void CDeskcppView::drawStatus(CDC *dc)
{
    BOOL ownDC = FALSE;
    CPalette *oldPalette;
    CPen *oldPen;
    CBrush *oldBrush;

    if (dc == NULL) {
        dc = CDC::FromHandle(::GetDC(this->m_hWnd));
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(
            this->m_pState->palette, FALSE);
        ownDC = TRUE;
    }

    CPen backgroundPen;
    CBrush backgroundBrush;
    CPen fillPen;
    CBrush fillBrush;

    CPoint startPoint(this->m_pState->statusRc.left + 16,
                     this->m_pState->statusRc.top - 1);

    if (this->m_pState->band == 1) {
        backgroundPen.CreatePen(PS_SOLID, 1, RGB(255, 255, 0));
        fillPen.CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
        backgroundBrush.CreateSolidBrush(RGB(255, 255, 0));
        fillBrush.CreateSolidBrush(RGB(0, 255, 0));
    } else if (this->m_pState->band == 2) {
        backgroundPen.CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
        fillPen.CreatePen(PS_SOLID, 1, RGB(255, 255, 0));
        backgroundBrush.CreateSolidBrush(RGB(255, 0, 0));
        fillBrush.CreateSolidBrush(RGB(255, 255, 0));
    } else if (this->m_pState->band == 3) {
        backgroundPen.CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        fillPen.CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
        backgroundBrush.CreateSolidBrush(RGB(0, 0, 0));
        fillBrush.CreateSolidBrush(RGB(255, 0, 0));
    }

    int status = this->m_pState->status;
    int centerX = this->m_pState->statusRc.left + 16;
    int centerY = this->m_pState->statusRc.top + 16;
    RECT statusRect;
    statusRect.top = this->m_pState->statusRc.top;
    statusRect.left = this->m_pState->statusRc.left;
    statusRect.right = this->m_pState->statusRc.right;
    statusRect.bottom = this->m_pState->statusRc.bottom;

    // Original zero-status path does not restore or release an acquired DC.
    if (this->m_pState->status == 0)
        return;

    CPoint endPoint;
    if (status == 100) {
        endPoint.x = startPoint.x;
        endPoint.y = startPoint.y;
    } else if (status > 0 && status < 25) {
        endPoint.x = centerX + quarterOffsets[status];
        endPoint.y = centerY - quarterOffsets[25 - status];
    } else if (status >= 25 && status < 50) {
        endPoint.x = centerX + quarterOffsets[50 - status];
        endPoint.y = centerY + quarterOffsets[status - 25];
    } else if (status >= 50 && status < 75) {
        endPoint.x = centerX - quarterOffsets[status - 50];
        endPoint.y = centerY + quarterOffsets[75 - status];
    } else if (status >= 75 && status < 100) {
        endPoint.x = centerX - quarterOffsets[100 - status];
        endPoint.y = centerY - quarterOffsets[status - 75];
    }

    oldPen = dc->SelectObject(&backgroundPen);
    oldBrush = dc->SelectObject(&backgroundBrush);
    dc->Pie(&statusRect, startPoint, startPoint);
    if (status != 100) {
        dc->SelectObject(&fillPen);
        dc->SelectObject(&fillBrush);
        dc->Pie(&statusRect, startPoint, endPoint);
    }
    dc->SelectObject(oldPen);
    dc->SelectObject(oldBrush);

    if (ownDC) {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(this->m_hWnd, dc->m_hDC);
    }
}

#define ATTACK_STATE (this->m_pState)
#define ATTACK_GAME (this->m_pState)
#define ATTACK_ZONE (ATTACK_STATE->activeZone)
#define ATTACK_FLAGS(tileId) \
    (ATTACK_STATE->resourceAt(tileId)->flags & TILE_FLAG_CHARACTER_ENEMY)

// Resolve a whip, sweep or ranged phase in tile coordinates.
// Valid arms evaluate event 3 even when no damage succeeds.
void CDeskcppView::attackTiles(int column, int row, int dx, int dy, int phase)
{
    BOOL hasAnimation = FALSE;
    BOOL isWhip = FALSE;
    BOOL isSweepWeapon = FALSE;
    Tile *savedResource;
    ActorAnimation *weapon;
    int damage;
    int attackKind;
    int targetTile;
    int weaponTileId;
    int nearTile, secondTile, thirdTile;

    CDC *dc = NULL;
    CPalette *oldPalette;

    if (dc == NULL)
        dc = GetDC();
    oldPalette = dc->SelectPalette(ATTACK_STATE->palette, FALSE);

    savedResource = ATTACK_STATE->selectedResource;
    weapon = ATTACK_STATE->animation;
    ATTACK_STATE->selectedResource =
        (Tile *)ATTACK_STATE->resources[weapon->slots[ANIMATION_SLOT_WEAPON_TILE]];

    damage = weapon->damage;
    if (ATTACK_STATE->difficulty < 50)
        damage = (10 - ATTACK_STATE->difficulty / 5) * damage;
    if (damage < 1)
        damage = 1;

    weaponTileId = weapon->slots[ANIMATION_SLOT_WEAPON_TILE];

    if (weaponTileId == TILE_ID_WHIP)
        isWhip = TRUE;
    if (weaponTileId == TILE_ID_MACHETE || weaponTileId == TILE_ID_AZTEC_SWORD)
        isSweepWeapon = TRUE;

    if (weapon->selectFrame(1, -1, 0, 0,
            &ATTACK_STATE->resources) != NULL)
        hasAnimation = TRUE;

    // Unsupported weapons retain the original uninitialized attackKind path.
    if (isWhip)
        attackKind = ATTACK_KIND_WHIP;
    else if (isSweepWeapon)
        attackKind = ATTACK_KIND_SWEEP;
    else if (hasAnimation)
        attackKind = ATTACK_KIND_PROJECTILE;

    targetTile = ATTACK_ZONE->cell(column + dx, row + dy, 1);

    switch (phase) {
    case 1:
        switch (attackKind) {
        case ATTACK_KIND_WHIP:
        case ATTACK_KIND_PROJECTILE:
            targetTile = ATTACK_ZONE->cell(column + dx, row + dy, 1);
            if (targetTile >= 0 && ATTACK_FLAGS(targetTile)
                && ATTACK_ZONE->damageEntity(column + dx, row + dy,
                    &ATTACK_STATE->animations, damage, ATTACK_GAME,
                    this)) {
                ATTACK_ZONE->setCell(column + dx, row + dy, 1, -1);
                this->redrawCell(column + dx, row + dy);
            }
            ATTACK_ZONE->evaluateActions(ACTION_EVENT_USE_ITEM, column + dx, row + dy, 0, 0, 0,
                dc, ATTACK_GAME, this);
            break;
        case ATTACK_KIND_SWEEP: {
            int offsetX, offsetY;

            offsetY = offsetX = 0;
            if (dx != 0 && dy == 0) {
                targetTile = ATTACK_ZONE->cell(column + dx, row - 1, 1);
                offsetX = dx;
                offsetY = -1;
            } else if (dy != 0 && dx == 0) {
                targetTile = ATTACK_ZONE->cell(column - 1, row + dy, 1);
                offsetX = -1;
                offsetY = dy;
            }
            if (targetTile >= 0 && ATTACK_FLAGS(targetTile)
                && ATTACK_ZONE->damageEntity(column + offsetX, row + offsetY,
                    &ATTACK_STATE->animations, damage, ATTACK_GAME,
                    this)) {
                ATTACK_ZONE->setCell(column + offsetX, row + offsetY, 1, -1);
                this->redrawCell(column + offsetX, row + offsetY);
            }
            ATTACK_ZONE->evaluateActions(ACTION_EVENT_USE_ITEM, column + offsetX, row + offsetY, 0, 0, 0,
                dc, ATTACK_GAME, this);
            break;
        }
        }
        break;
    case 2:
        switch (attackKind) {
        case ATTACK_KIND_WHIP:
            targetTile = ATTACK_ZONE->cell(column + dx * 2, row + dy * 2, 1);
            if (targetTile >= 0 && ATTACK_FLAGS(targetTile)
                && ATTACK_ZONE->damageEntity(column + dx * 2, row + dy * 2,
                    &ATTACK_STATE->animations, damage, ATTACK_GAME,
                    this)) {
                ATTACK_ZONE->setCell(column + dx * 2, row + dy * 2, 1, -1);
                this->redrawCell(column + dx * 2, row + dy * 2);
            }
            ATTACK_ZONE->evaluateActions(ACTION_EVENT_USE_ITEM, column + dx * 2, row + dy * 2, 0, 0, 0,
                dc, ATTACK_GAME, this);
            break;
        case ATTACK_KIND_SWEEP: {
            int offsetX, offsetY;

            offsetY = offsetX = 0;
            if (dx != 0 && dy == 0) {
                targetTile = ATTACK_ZONE->cell(column + dx, row, 1);
                offsetX = dx;
                offsetY = 0;
            } else if (dy != 0 && dx == 0) {
                targetTile = ATTACK_ZONE->cell(column, row + dy, 1);
                offsetX = dx;
                offsetY = dy;
            }
            if (targetTile >= 0 && ATTACK_FLAGS(targetTile)
                && ATTACK_ZONE->damageEntity(column + offsetX, row + offsetY,
                    &ATTACK_STATE->animations, damage, ATTACK_GAME,
                    this)) {
                ATTACK_ZONE->setCell(column + offsetX, row + offsetY, 1, -1);
                this->redrawCell(column + offsetX, row + offsetY);
            }
            ATTACK_ZONE->evaluateActions(ACTION_EVENT_USE_ITEM, column + offsetX, row + offsetY, 0, 0, 0,
                dc, ATTACK_GAME, this);
            break;
        }
        case ATTACK_KIND_PROJECTILE: {
            nearTile = ATTACK_ZONE->cell(column + dx, row + dy, 1);
            secondTile = ATTACK_ZONE->cell(column + dx * 2, row + dy * 2, 1);
            if (nearTile < 0 && secondTile >= 0 && ATTACK_FLAGS(secondTile)
                && ATTACK_ZONE->damageEntity(column + dx * 2, row + dy * 2,
                    &ATTACK_STATE->animations, damage, ATTACK_GAME,
                    this)) {
                ATTACK_ZONE->setCell(column + dx * 2, row + dy * 2, 1, -1);
                this->redrawCell(column + dx * 2, row + dy * 2);
            }
            ATTACK_ZONE->evaluateActions(ACTION_EVENT_USE_ITEM, column + dx * 2, row + dy * 2, 0, 0, 0,
                dc, ATTACK_GAME, this);
            break;
        }
        }
        break;
    case 3:
        switch (attackKind) {
        case ATTACK_KIND_WHIP:
            targetTile = ATTACK_ZONE->cell(column + dx, row + dy, 1);
            if (targetTile >= 0 && ATTACK_FLAGS(targetTile)
                && ATTACK_ZONE->damageEntity(column + dx, row + dy,
                    &ATTACK_STATE->animations, damage, ATTACK_GAME,
                    this)) {
                ATTACK_ZONE->setCell(column + dx, row + dy, 1, -1);
                this->redrawCell(column + dx, row + dy);
            }
            ATTACK_ZONE->evaluateActions(ACTION_EVENT_USE_ITEM, column + dx, row + dy, 0, 0, 0,
                dc, ATTACK_GAME, this);
            break;
        case ATTACK_KIND_SWEEP: {
            int offsetX, offsetY;

            offsetY = offsetX = 0;
            if (dx != 0 && dy == 0) {
                targetTile = ATTACK_ZONE->cell(column + dx, row + 1, 1);
                offsetX = dx;
                offsetY = 1;
            } else if (dy != 0 && dx == 0) {
                targetTile = ATTACK_ZONE->cell(column + 1, row + dy, 1);
                offsetX = 1;
                offsetY = dy;
            }
            if (targetTile >= 0 && ATTACK_FLAGS(targetTile)
                && ATTACK_ZONE->damageEntity(column + offsetX, row + offsetY,
                    &ATTACK_STATE->animations, damage, ATTACK_GAME,
                    this)) {
                ATTACK_ZONE->setCell(column + offsetX, row + offsetY, 1, -1);
                this->redrawCell(column + offsetX, row + offsetY);
            }
            ATTACK_ZONE->evaluateActions(ACTION_EVENT_USE_ITEM, column + offsetX, row + offsetY, 0, 0, 0,
                dc, ATTACK_GAME, this);
            break;
        }
        case ATTACK_KIND_PROJECTILE: {
            nearTile = ATTACK_ZONE->cell(column + dx, row + dy, 1);
            secondTile = ATTACK_ZONE->cell(column + dx * 2, row + dy * 2, 1);
            thirdTile = ATTACK_ZONE->cell(column + dx * 3, row + dy * 3, 1);
            if (nearTile < 0 && secondTile < 0 && thirdTile >= 0 && ATTACK_FLAGS(thirdTile)
                && ATTACK_ZONE->damageEntity(column + dx * 3, row + dy * 3,
                    &ATTACK_STATE->animations, damage, ATTACK_GAME,
                    this)) {
                ATTACK_ZONE->setCell(column + dx * 3, row + dy * 3, 1, -1);
                this->redrawCell(column + dx * 3, row + dy * 3);
            }
            ATTACK_ZONE->evaluateActions(ACTION_EVENT_USE_ITEM, column + dx * 3, row + dy * 3, 0, 0, 0,
                dc, ATTACK_GAME, this);
            break;
        }
        }
        break;
    }

    ATTACK_STATE->selectedResource = savedResource;
    dc->SelectPalette(oldPalette, FALSE);
    ReleaseDC(dc);
}

#undef ATTACK_STATE
#undef ATTACK_GAME
#undef ATTACK_ZONE
#undef ATTACK_FLAGS

#include "DESKVIEW.H"

// sub_2E7CC: CDeskcppView::OnWindowHideme (ID 8001h "Hide Me!"); asks the
// parent frame to minimize itself.
void CDeskcppView::OnWindowHideme()
{
    ::PostMessage(GetParentFrame()->m_hWnd, WM_SYSCOMMAND, SC_MINIMIZE, 0L);
}

#define STATE (this->m_pState)

void CDeskcppView::drawWeapon(CDC *dc)
{
    // DC-local names affect Win16 CSE; preserve both complete release images.
    BOOL ownDC = FALSE;
    CPalette *previousPalette;

    if (dc == NULL) {
        dc = CDC::FromHandle(::GetDC(m_hWnd));
        if (dc == NULL)
            return;
        previousPalette = dc->SelectPalette(STATE->palette, FALSE);
        ownDC = TRUE;
    }

    RECT slotRect;
    slotRect.left = STATE->weaponRect.left - 2;
    slotRect.right = STATE->weaponRect.right + 2;
    slotRect.top = STATE->weaponRect.top - 2;
    slotRect.bottom = STATE->weaponRect.bottom + 2;
    STATE->drawBevel(dc, &slotRect, 0, 2);
    if (STATE->animation != NULL) {
        int tileId;
        Tile *weaponTile;
        // VC1.52 needs these original lvalue bindings for byte identity.
        ActorAnimation *&weapon = STATE->animation;
        (int &)tileId = weapon->slots[ANIMATION_SLOT_WEAPON_TILE];
        (CObject *&)weaponTile = STATE->resources.GetAt(tileId);
        COLORREF color = ::GetSysColor(COLOR_BTNFACE);
        this->pIcon->clear((unsigned char)::GetNearestPaletteIndex(
            (HPALETTE)STATE->palette->m_hObject, color));
        this->pIcon->copyTransparent(weaponTile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, 0, 0, 0);
        this->pIcon->blitTo(dc, slotRect.left + 3, slotRect.top + 3,
            TILE_PIXEL_SIZE - 2, TILE_PIXEL_SIZE - 2, 1, 1);
    }
    STATE->drawBevel(dc, &STATE->weaponRect, 1, 1);
    if (ownDC) {
        dc->SelectPalette(previousPalette, FALSE);
        ::ReleaseDC(m_hWnd, dc->m_hDC);
    }
}

#undef STATE

#include "SCROLL.H"

#define STATE (this->m_pState)

// Add a tile unless its unique-inventory flag rejects an already-held copy.
void CDeskcppView::activateTile(Tile *tile)
{
    if (tile == NULL)
        return;

    int itemCount = STATE->inventory.GetSize();
    {
        BOOL alreadyHeld = FALSE;
        for (int itemIndex = 0; itemIndex < itemCount; itemIndex++) {
            InventoryEntry *inventoryItem =
                (InventoryEntry *)STATE->inventory[itemIndex];
            if (inventoryItem->tile == tile) {
                alreadyHeld = TRUE;
                break;
            }
        }
        if (alreadyHeld && (tile->flags & TILE_FLAG_ITEM_LOCATOR))
            return;
    }

    InventoryEntry *inventoryItem;
    TRY
    {
        inventoryItem = new InventoryEntry(tile, "");
    }
    CATCH_ALL(e)
    {
        AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
        AfxAbort();
    }
    END_CATCH_ALL

    this->playSound(SOUND_ID_ITEM_PICKUP);
    inventoryItem->name = tile->name;
    if (tile->flags == TILE_FLAGS_LOCATOR_ITEM)
        STATE->inventory.InsertAt(0, inventoryItem);
    else if (STATE->inventory.GetSize() > 1)
        STATE->inventory.InsertAt(2, inventoryItem);
    else
        STATE->inventory.Add(inventoryItem);

    itemCount = STATE->inventory.GetSize();
    if (itemCount > INVENTORY_VISIBLE_ITEMS) {
        ::SetScrollRange(this->m_pScrollBar->m_hWnd, SB_CTL, 0,
            itemCount - INVENTORY_VISIBLE_ITEMS, TRUE);
        this->m_pScrollBar->m_maximum = itemCount - INVENTORY_VISIBLE_ITEMS;
    } else {
        ::SetScrollRange(this->m_pScrollBar->m_hWnd, SB_CTL, 0, 1, TRUE);
        this->m_pScrollBar->m_maximum = 0;
    }

    this->OnUpdate(NULL, VIEW_HINT_INFORMATION, NULL);
}

#undef STATE

// Observed child storage views only; the original child class is unknown.

// Delete the first wrapper referencing this tile, never the borrowed tile.
// Redraw information before reading the remaining count for the scroll range.
void CDeskcppView::removeInventoryItem(Tile *tileResource)
{
    int itemCount = this->m_pState->inventory.GetSize();
    for (int itemIndex = 0; itemIndex < itemCount; itemIndex++) {
        InventoryEntry *inventoryItem =
            (InventoryEntry *)this->m_pState->inventory[itemIndex];
        if (inventoryItem->tile == tileResource) {
            this->m_pState->inventory.RemoveAt(itemIndex, 1);
            delete inventoryItem;
            break;
        }
    }

    this->drawInformation(NULL);

    int remainingCount = this->m_pState->inventory.GetSize();
    if (remainingCount > INVENTORY_VISIBLE_ITEMS) {
        int scrollMax = remainingCount - INVENTORY_VISIBLE_ITEMS;
        ::SetScrollRange(this->m_pScrollBar->m_hWnd, SB_CTL, 0, scrollMax, TRUE);
        this->m_pScrollBar->m_maximum = scrollMax;
    } else {
        ::SetScrollRange(this->m_pScrollBar->m_hWnd, SB_CTL, 0, 1, TRUE);
        this->m_pScrollBar->m_maximum = 0;
    }
}
