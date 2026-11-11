// deskcvw.cpp : implementation of the CDeskcppView class
//
// Game display, input, timer-driven movement, inventory and zone transitions.
// The implementation includes below remain part of this translation unit.

#include <afxwin.h>
class CGotoZoneDlg;

#include "DESKVIEW.H"
#include "RESOURCE.H"
#include "ZENTITY.H"
#include "SCROLL.H"
#include "WINGAPI.H"
#include "RUNTIME.H"
#include <string.h>
#include "RENDER.H"
#include "RUNTIME.H"
#include "ENTITYVW.H"
#include "TILE.H"
#include "ZONETYPE.H"

#define KEY_STATE_DOWN_MASK 0x8000

#if !_SPANISH
DWORD viewTicks;
#endif
LPMIXWAVE LoadedWaves[WAVE_SLOT_COUNT];

// Inventory-panel font.
const char *fontFace = "MS Sans Serif";
const char *EffectFileNames[14] = {"","","","","","","","","","","","","",""};

// MCI aliases of the game music and their open flags.
const char *MusicDeviceAliases[MCI_DEVICE_COUNT] = {
    "FLOURISH", "THEME", "DIED", "WIN", "EERIE"
};
WORD MusicDeviceOpen[MCI_DEVICE_COUNT] = {0};

/////////////////////////////////////////////////////////////////////////////
// CDeskcppView

// Keep the runtime-class name and three real message tables in release order.
struct ViewMessageTables {
    char className[sizeof("CDeskcppView")];
    AFX_MSGMAP_ENTRY gotoZone[1];
    AFX_MSGMAP_ENTRY view[22];
    AFX_MSGMAP_ENTRY scrollBar[2];
};

void PASCAL CDeskcppView::Construct(void* p)
    { new(p) CDeskcppView; }

// Ordinary MFC registration, using the class name owned by the shared block.
CRuntimeClass AFXAPP_DATA CDeskcppView::classCDeskcppView = {
    sharedMessageTables.className, sizeof(CDeskcppView), 0xFFFF,
    CDeskcppView::Construct, RUNTIME_CLASS(CView), NULL
};
static AFX_CLASSINIT _init_CDeskcppView(&CDeskcppView::classCDeskcppView);
CRuntimeClass* CDeskcppView::GetRuntimeClass() const
    { return &CDeskcppView::classCDeskcppView; }

AFX_MSGMAP* CDeskcppView::GetMessageMap() const
    { return &CDeskcppView::messageMap; }
AFX_MSGMAP AFXAPP_DATA CDeskcppView::messageMap =
    { &(CView::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &CDeskcppView::sharedMessageTables.view[0] };

ViewMessageTables BASED_CODE CDeskcppView::sharedMessageTables = {
"CDeskcppView",
{
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
},
{
    //{{AFX_MSG_MAP(CDeskcppView)
    ON_COMMAND(ID_WINDOW_HIDEME, OnWindowHideme)
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_SETCURSOR()
    ON_WM_MOUSEMOVE()
    ON_WM_ERASEBKGND()
    ON_WM_RBUTTONDOWN()
    ON_WM_KEYDOWN()
    ON_WM_KEYUP()
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_WM_VSCROLL()
    ON_COMMAND(ID_APP_EXIT, OnAppExit)
    ON_COMMAND(ID_OPTIONS_DIFFICULTY, OnOptionsDifficulty)
    ON_COMMAND(ID_OPTIONS_PAUSE, OnOptionsPause)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_PAUSE, OnUpdateOptionsPause)
    ON_COMMAND(ID_OPTIONS_SPEED, OnOptionsSpeed)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_SPEED, OnUpdateOptionsSpeed)
    ON_COMMAND(ID_OPTIONS_WORLDSIZE, OnOptionsWorldSize)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_WORLDSIZE, OnUpdateOptionsWorldSize)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_DIFFICULTY, OnUpdateOptionsDifficulty)
    //}}AFX_MSG_MAP
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
},
{
    { WM_VSCROLL, 0, AfxSig_vwwW,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, UINT, CScrollBar*))
          &CDeskScrollBar::OnVScroll },
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
}
};

AFX_MSGMAP* CDeskScrollBar::GetMessageMap() const
    { return &CDeskScrollBar::messageMap; }
AFX_MSGMAP AFXAPP_DATA CDeskScrollBar::messageMap =
    { &(CScrollBar::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &CDeskcppView::sharedMessageTables.scrollBar[0] };

// Document declarations must follow the MFC maps to preserve VC1.52 data order.
#include "DESKDOC.H"
#include "ZENTITY.H"

CDeskScrollBar::CDeskScrollBar(CWnd *parent, const RECT &rect)
{
    Create(WS_CHILD | WS_VISIBLE | SBS_VERT, rect, parent, IDC_INVENTORY_SCROLL);
    SetScrollRange(0, 1, FALSE);
    SetScrollPos(0, FALSE);
    ShowScrollBar();
    m_position = m_maximum = 0;
}

CDeskScrollBar::~CDeskScrollBar()
{
    DestroyWindow();
}

CDeskcppView::CDeskcppView()
{
    sMode = GAME_MODE_IDLE;
    theme = 0;
    kbCtl = 0;
    enter = 0;
    steer = 0;
    mciMk = 0;
    invDn = objDn = 0;
    nStep = -1;
    m_pState = NULL;
    m_pScrollBar = NULL;
    m_nInitialUpdateCount = 0;
    palCt = 0;
    keySt = 0;
    shift = 0;
    m_nDragX = m_nDragY = -1;
    ticks = 0;
    unused = 1;
    m_bBusy = 1;
    keyDn = 0;
    m_nMoveKey = -1;
    iDrag = -1;
    m_hWaveMix = 0;
#if !_SPANISH
    viewTicks = 0;
#endif
    mapGo = 0;
    curOn = 0;

    for (int musicIndex = 0; musicIndex < MCI_DEVICE_COUNT; musicIndex++)
        ASSERT(MusicDeviceAliases[musicIndex] != NULL);

    m_nGameSpeed = AfxGetApp()->GetProfileInt("OPTIONS", "GameSpeed", 140);
}

CDeskcppView::~CDeskcppView()
{
    char response[MCI_BUFFER_SIZE];
    char command[MCI_BUFFER_SIZE];
    int i;
    int j;

    // The original closes only four of the five MCI aliases.
    for (i = 0, j = 0; i < MCI_SHUTDOWN_COUNT; i++, j++) {
        if (MusicDeviceOpen[j]) {
            wsprintf(command, "close %s", MusicDeviceAliases[i]);
            mciSendString(command, response, sizeof(response), m_hWnd);
        }
    }
    if (m_hWaveMix) {
        WaveMixActivate(m_hWaveMix, FALSE);
        for (i = 0; i < WAVE_SLOT_COUNT; i++)
            if (LoadedWaves[i])
                WaveMixFreeWave(m_hWaveMix, LoadedWaves[i]);
        WaveMixCloseChannel(m_hWaveMix, 8, 1);
        WaveMixCloseSession(m_hWaveMix);
        m_hWaveMix = 0;
    }
    if (pBack)
        delete[] pBack;
    if (pScrn)
        delete[] pScrn;
    if (pIcon)
        delete pIcon;
}

// sub_22FA6: CDeskcppView::OnActivateView. Cancels a pending drag when the
// view loses activation and toggles the custom cursor.
void CDeskcppView::OnActivateView(BOOL activate, CView* activateView,
                                  CView* deactiveView)
{
    switch (activate) {
    case FALSE:
        if (m_pState->mode == GAME_MODE_DRAGGING && pDrag != NULL) {
            bDrag = 0;
            this->prepareDragImage(1);
            this->drawInformation(NULL);
            m_pState->mode = GAME_MODE_IDLE;
        }
        curOn = 0;
        break;
    case TRUE:
        curOn = 1;
        break;
    }
    CView::OnActivateView(activate, activateView, deactiveView);
}

// Update document UI regions, or initialize music and drag buffers.
void CDeskcppView::OnUpdate(CView* pSender, LPARAM lHint, CObject* pHint)
{
    if (lHint == VIEW_HINT_REDRAW_ALL) {
        RedrawWindow();
        return;
    }
    else if (lHint == VIEW_HINT_INFORMATION) {
        this->drawInformation(NULL);
        return;
    }
    else if (lHint == VIEW_HINT_WEAPON) {
        this->drawWeapon(NULL);
        return;
    }
    else if (lHint == VIEW_HINT_PLAY_AREA) {
        CDC* pDC = GetDC();
        CPalette* pOldPalette = pDC->SelectPalette(m_pState->palette, FALSE);
        this->present(pDC);
        pDC->SelectPalette(pOldPalette, FALSE);
        ReleaseDC(pDC);
        return;
    }
    else if (lHint == VIEW_HINT_STATUS) {
        drawStatusBorder(NULL);
        this->drawStatus(NULL);
        return;
    }
    else if (lHint == VIEW_HINT_INITIALIZE) {
        if (m_pState == NULL)
            m_pState = (CDeskcppDoc*)m_pDocument;
        {
            char command[MCI_BUFFER_SIZE];
            char response[MCI_BUFFER_SIZE];
            if (m_pState->mciMode == 30)
                wsprintf(command, "open sequencer!%s alias ", (LPCSTR)"themw3.mid");
            else
                wsprintf(command, "open sequencer!%s alias ", m_pState->audio[15]);
            strcat(command, MusicDeviceAliases[1]);
            DWORD result = mciSendString(command, response, sizeof(response), m_hWnd);
            if (result == 0) {
                MusicDeviceOpen[1] = 1;
                if (m_pState->mciMode > 30)
                    this->playMusic();
            }
        }
        nStep = 0;
        HDC hdc = ::GetDC(NULL);
        if (hdc == NULL)
            return;
        {
            long bitsPixel = ::GetDeviceCaps(hdc, BITSPIXEL);
            long size = bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT;
            TRY {
                pBack = new char[size];
                pScrn = new char[size];
            }
            CATCH_ALL(e) {
                AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                THROW_LAST();
                AfxAbort();
            }
            END_CATCH_ALL
        }
        ::ReleaseDC(NULL, hdc);
    }
}

// IDs 14..18 are MCI music aliases; ID 19 uses the extra WaveMix effect slot.
void CDeskcppView::playSound(int soundId)
{
    char command[MCI_BUFFER_SIZE];
    char response[MCI_BUFFER_SIZE];

    if (soundId >= MUSIC_ID_FLOURISH && soundId != SOUND_ID_ENTITY_HIT) {
        if (this->m_pState->musicEnabled &&
            MusicDeviceOpen[soundId - MUSIC_ID_FLOURISH] == 1) {
            wsprintf(command, "play %s from 1", MusicDeviceAliases[soundId - MUSIC_ID_FLOURISH]);
            mciSendString(command, response, sizeof(response),
                this->m_hWnd);
            return;
        }
        return;
    }
    if (soundId == SOUND_ID_ITEM_USE)
        this->m_pState->diffHist.Add(
            this->m_pState->difficulty);
    if (this->m_pState->soundEnabled &&
        this->m_hWaveMix) {
        MIXPLAYPARAMS params;
        params.wSize = sizeof(MIXPLAYPARAMS);
        params.hMixSession = this->m_hWaveMix;
        params.iChannel = 0;
        if (soundId < MUSIC_ID_FLOURISH)
            params.lpMixWave = LoadedWaves[soundId];
        else if (soundId == SOUND_ID_ENTITY_HIT)
            params.lpMixWave = LoadedWaves[SOUND_SLOT_ENTITY_HIT];
        params.hWndNotify = NULL;
        params.wLoops = 0;
        params.dwFlags = WMIX_USELRUCHANNEL;
        WaveMixPlay(&params);
    }
}

// Release-inline GetDocument()-style accessor for the view document at +1C.
static inline CDeskcppDoc *drawDocument(
    CDeskcppView *view)
{
    return view->GetDocument();
}

#define DRAW_STATE (this->m_pState)

// sub_233C2: CDeskcppView::OnDraw.
void CDeskcppView::OnDraw(CDC* dc)
{
    CPalette *old;
    RECT rect;

    if (this->m_pState == NULL)
        this->m_pState = drawDocument(this);
    if (!this->m_pState)
        return;

    old = dc->SelectPalette(DRAW_STATE->palette, FALSE);
    ::RealizePalette(dc->m_hDC);
    ::GetClientRect(m_hWnd, &rect);
    DRAW_STATE->drawBevel(dc, &rect, 1, 3);

    rect.left = DRAW_STATE->playRect.left - 3;
    rect.top = DRAW_STATE->playRect.top - 3;
    rect.right = DRAW_STATE->playRect.right + 3;
    rect.bottom = DRAW_STATE->playRect.bottom + 3;
    DRAW_STATE->drawBevel(dc, &rect, 0, 3);

    rect.left = DRAW_STATE->itemsBox.left - 2;
    rect.right = DRAW_STATE->itemsBox.right + 2;
    rect.top = DRAW_STATE->itemsBox.top - 2;
    rect.bottom = DRAW_STATE->itemsBox.bottom + 2;
    DRAW_STATE->drawBevel(dc, &rect, 0, 2);

    rect.left = DRAW_STATE->scrollRc.left - 2;
    rect.right = DRAW_STATE->scrollRc.right + 2;
    rect.top = DRAW_STATE->scrollRc.top - 2;
    rect.bottom = DRAW_STATE->scrollRc.bottom + 2;
    DRAW_STATE->drawBevel(dc, &rect, 0, 2);

    drawStatusBorder(dc);
    this->drawMapStatus(dc);
    this->drawStatus(dc);
    this->drawInformation(dc);
    this->drawWeapon(dc);

    // The original returns here without restoring the selected palette.
    if (!DRAW_STATE->bitmap)
        return;
    DRAW_STATE->bitmap->blitTo(dc, DRAW_STATE->playRect.left,
        DRAW_STATE->playRect.top, 0x120, 0x120,
        DRAW_STATE->viewport.left, DRAW_STATE->viewport.top);
    dc->SelectPalette(old, FALSE);

    if (this->m_pState && DRAW_STATE->loadCount == 0) {
        DRAW_STATE->mode = GAME_MODE_SCREEN;
        DRAW_STATE->transition = SCREEN_KIND_LOADING;
        m_bBusy = 0;
        DRAW_STATE->loadCount++;
        if (!DRAW_STATE->loadGameData()) {
            AfxMessageBox(IDS_MSG_NOT_ENOUGH_MEMORY, MB_ICONSTOP);
            DRAW_STATE->OnCloseDocument();
            AfxAbort();
        }
    }
}

#undef DRAW_STATE

// sub_23680: public relay so the parent view can forward WM_VSCROLL to this
// scroll bar's own handler (sub_23698).
void CDeskScrollBar::relayVScroll(UINT code, UINT position, CScrollBar *scrollBar)
{
    OnVScroll(code, position, scrollBar);
}

// sub_23698: WM_VSCROLL handler of the CScrollBar-derived child control.
void CDeskScrollBar::OnVScroll(UINT code, UINT position, CScrollBar *scrollBar)
{
    if (scrollBar == this) {
        BOOL handled = FALSE;

        switch (code) {
        case SB_LINEUP:
            if (--m_position < 0)
                m_position = 0;
            ++handled;
            break;
        case SB_LINEDOWN:
            if (++m_position > m_maximum)
                m_position = m_maximum;
            ++handled;
            break;
        case SB_PAGEUP:
            if ((m_position -= INVENTORY_VISIBLE_ITEMS) < 0)
                m_position = 0;
            ++handled;
            break;
        case SB_PAGEDOWN:
            if ((m_position += INVENTORY_VISIBLE_ITEMS) > m_maximum)
                m_position = m_maximum;
            ++handled;
            break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            m_position = position;
            if (m_position < 0)
                m_position = 0;
            if (m_position > m_maximum)
                m_position = m_maximum;
            ++handled;
            break;
        }

        if (handled) {
            int minPos;
            int maxPos;

            GetScrollPos();
            GetScrollRange(&minPos, &maxPos);
            int oldPos = SetScrollPos(m_position);
            CWnd* parent = GetParent();
            if (parent != NULL)
                ((CDeskcppView *)parent)->drawInformation(NULL);
        }
    }
}

// Rebuild all three layers in the off-screen bitmap, back to front.
// The original y bound is inclusive, unlike the x bound.
void CDeskcppView::redrawCell(int x, int y)
{
    if (x >= 0 &&
        x < this->m_pState->activeZone->width &&
        y >= 0 &&
        y <= this->m_pState->activeZone->height)
    {
        int pixelX = x * TILE_PIXEL_SIZE;
        int pixelY = y * TILE_PIXEL_SIZE;
        Tile *resource;

        resource = this->m_pState->resourceAt(
            this->m_pState->activeZone->cell(x, y, 0));
        if (resource)
        {
            this->m_pState->bitmap->copyPixels(resource->pixels,
                TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
        }

        resource = this->m_pState->resourceAt(
            this->m_pState->activeZone->cell(x, y, 1));
        if (resource)
        {
            if (resource->flags & TILE_FLAG_TRANSPARENT)
            {
                this->m_pState->bitmap->copyTransparent(resource->pixels,
                    TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
            }
            else
            {
                this->m_pState->bitmap->copyPixels(resource->pixels,
                    TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
            }
        }

        resource = this->m_pState->resourceAt(
            this->m_pState->activeZone->cell(x, y, 2));
        if (resource)
        {
            if (resource->flags & TILE_FLAG_TRANSPARENT)
            {
                this->m_pState->bitmap->copyTransparent(resource->pixels,
                    TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
            }
            else
            {
                this->m_pState->bitmap->copyPixels(resource->pixels,
                    TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
            }
        }
    }
}

void CDeskcppView::redrawRectangle(int left, int top, int right,
    int bottom)
{
    int x, y;

    for (y = top; y <= bottom; ++y) {
        for (x = left; x <= right; ++x) {
            this->redrawCell(x, y);
        }
    }
}

void CDeskcppView::redrawSquare()
{
    int y;
    int last = this->m_pState->activeZone->width - 1;
    int x;

    for (y = last; y >= 0; --y) {
        if (this->m_hWaveMix != 0)
            WaveMixPump();
        for (x = last; x >= 0; --x)
            this->redrawCell(x, y);
    }
}

// Zone-entry iris sequence
#include "SCROLL.H"
#include <string.h>
#include "TILE.H"

#pragma intrinsic(memset)

#define SEQ_STATE (this->m_pState)

// first is the destination zone index; second is the transition step.
// Close the old image, enter at step 5, then reveal the new image through 10.
void CDeskcppView::runSequence(int first, int second)
{
    Tile *tile;
    int column;
    int row;
    int mode;
    int result;
    CDC *dc;
    CPalette *oldPalette;

    TRY
    {
        tile = new Tile;
    }
    CATCH_ALL(e)
    {
        AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
        AfxAbort();
    }
    END_CATCH_ALL

    memset(tile->pixels, 0, sizeof(tile->pixels));

    column = SEQ_STATE->column;
    row = SEQ_STATE->row;

    dc = CDC::FromHandle(::GetDC(this->m_hWnd));
    oldPalette = dc->SelectPalette(SEQ_STATE->palette, FALSE);

    if (second < 5) {
        int offset;
        int x0 = second * TILE_PIXEL_SIZE + SEQ_STATE->viewport.left;
        int y0 = second * TILE_PIXEL_SIZE + SEQ_STATE->viewport.top;
        int count = SCREEN_GRID_SIZE - second * 2;
        int edge;
        int i;

        for (i = 0; i < count; i++) {
            edge = (count - 1) * TILE_PIXEL_SIZE;
            if (this->m_hWaveMix)
                WaveMixPump();
            offset = i * TILE_PIXEL_SIZE;
            SEQ_STATE->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
                x0 + offset, y0);
            SEQ_STATE->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
                x0 + offset, y0 + edge);
            SEQ_STATE->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
                x0, y0 + offset);
            SEQ_STATE->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
                x0 + edge, y0 + offset);
        }
        SEQ_STATE->bitmap->blitTo(dc,
            SEQ_STATE->playRect.left, SEQ_STATE->playRect.top,
            0x120, 0x120,
            SEQ_STATE->viewport.left, SEQ_STATE->viewport.top);
    } else if (second == 5) {
        Zone *saved = SEQ_STATE->activeZone;

        SEQ_STATE->activeZone =
            SEQ_STATE->zoneAtIndex(first);
        if (SEQ_STATE->activeZone == NULL)
            SEQ_STATE->activeZone = saved;

        if (SEQ_STATE->busy == 0) {
            int r;
            int c;
            int zone;

            column = -1;
            row = -1;
            for (r = 0; r < WORLD_GRID_SIZE; r++) {
                if (this->m_hWaveMix)
                    WaveMixPump();
                for (c = 0; c < WORLD_GRID_SIZE; c++) {
                    zone = SEQ_STATE->zoneAt(c, r);
                    if (SEQ_STATE->activeZone ==
                        SEQ_STATE->zoneAtIndex(zone)) {
                        column = c;
                        row = r;
                        break;
                    }
                }
            }
            if (column >= 0 && row >= 0) {
                SEQ_STATE->column = column;
                SEQ_STATE->row = row;
            }
            if (column >= 0 && row >= 0 &&
                SEQ_STATE->worldCells[row][column].type == ZONE_TYPE_GATEWAY_END)
                SEQ_STATE->worldCells[row][column].objectiveComplete = 1;
        }

        SEQ_STATE->zoneIdx = first;
        SEQ_STATE->updateViewport();
        SEQ_STATE->redrawZone();

        mode = SEQ_STATE->mode;
        result = 0;
        if (SEQ_STATE->busy == 0)
            result = SEQ_STATE->activeZone->evaluateActions(
                ACTION_EVENT_ENTER, 0, 0, 0, 0, 0, dc,
                    SEQ_STATE,
                    this);
        this->enter = 1;
        if (SEQ_STATE->busy == 0)
            result |= SEQ_STATE->activeZone->evaluateActions(
                ACTION_EVENT_ZONE_READY, 0, 0, 0, 0, 0, dc,
                    SEQ_STATE,
                    this);
        this->enter = 0;
        if (result & ACTION_RESULT_ACTOR_MOVED)
            SEQ_STATE->updateViewport();
        if (mode != GAME_MODE_WORLD_START)
            SEQ_STATE->mode = GAME_MODE_ZONE_TRANSITION;
        else
            SEQ_STATE->mode = GAME_MODE_WORLD_START;
        SEQ_STATE->activeZone->entered = 1;
        if (SEQ_STATE->busy == 0)
            this->initializeEntityTiles();
        this->redrawSquare();
        SEQ_STATE->worldCells[row][column].visited = 1;
    } else if (second == 10) {
        this->drawMapStatus(dc);
        mode = SEQ_STATE->mode;
        // Suppressed entry leaves result uninitialized in the original.
        if (this->noEvt == 0 && SEQ_STATE->busy == 0)
            result = SEQ_STATE->activeZone->evaluateActions(
                ACTION_EVENT_ZONE_READY, 0, 0, 0, 0, 0, dc,
                    SEQ_STATE,
                    this);
        if (result & ACTION_RESULT_ACTOR_MOVED)
            SEQ_STATE->updateViewport();
        this->noEvt = 0;
        if (mode != GAME_MODE_WORLD_START)
            SEQ_STATE->mode = GAME_MODE_ZONE_TRANSITION;
        else
            SEQ_STATE->mode = mode;
        if (result & ACTION_RESULT_TILES)
            this->redrawSquare();
    } else {
        int top = (10 - second) * TILE_PIXEL_SIZE;
        int left = top;
        int bottom = (second - 1) * TILE_PIXEL_SIZE;
        int right = bottom;

        SEQ_STATE->bitmap->blitTo(dc,
            SEQ_STATE->playRect.left + left,
            SEQ_STATE->playRect.top + top,
            right - left, bottom - top,
            SEQ_STATE->viewport.left + left,
            SEQ_STATE->viewport.top + top);
    }

    dc->SelectPalette(oldPalette, FALSE);
    ::ReleaseDC(this->m_hWnd, dc->m_hDC);
    delete tile;
}

#undef SEQ_STATE

// Present the play area
#include "RENDER.H"

// GAME.H disables the MFC inlines globally; this module uses the genuine
// CWnd::GetDC/ReleaseDC inline bodies.
#ifdef _AFXWIN_INLINE
#undef _AFXWIN_INLINE
#endif
#define _AFXWIN_INLINE inline

#define PRESENT_STATE (this->m_pState)
#define PRESENT_PALETTE \
    PRESENT_STATE->palette

void CDeskcppView::present(CDC *dc)
{
    CPalette *oldPalette = NULL;
    COLORREF pixel;
    int mode;
    COLORREF face;

    if (dc == NULL) {
        dc = GetDC();
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(PRESENT_PALETTE, FALSE);
    }

    mode = PRESENT_STATE->mode;
    pixel = ::GetPixel(dc->m_hDC, 0x132, 0x132);
    face = ::GetSysColor(COLOR_BTNFACE);
    if (pixel != 0xFFFFFFFFL && face != pixel)
        ::RedrawWindow(m_hWnd, NULL, NULL,
            RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);

    if ((mode == GAME_MODE_DIALOG && this->mapOn != 0) || mode == GAME_MODE_SCREEN
            || this->mapOn != 0)
        PRESENT_STATE->bitmap->blitTo(dc, 12, 12, 288, 288, 0, 0);
    else
        PRESENT_STATE->bitmap->blitTo(dc, 12, 12, 288, 288,
            PRESENT_STATE->viewport.left, PRESENT_STATE->viewport.top);

    if (oldPalette != NULL) {
        dc->SelectPalette(oldPalette, FALSE);
        ReleaseDC(dc);
    }
}

// ---- DRAWRES
#include "RENDER.H"

void CDeskcppView::drawTile(int y, int x, int layer,
    Tile *resource)
{
    if (!this->m_pState->bitmap || !resource)
        return;

    int limit = this->m_pState->activeZone->width;
    if (x < 0 || y < 0 || x >= limit || y >= limit)
        return;

    int pixelX = x * TILE_PIXEL_SIZE;
    int pixelY = y * TILE_PIXEL_SIZE;

    if (resource->flags & TILE_FLAG_TRANSPARENT) {
        this->m_pState->bitmap->copyTransparent(
            resource->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
            pixelX, pixelY, 0);
        return;
    }

    this->m_pState->bitmap->copyPixels(
        resource->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
        pixelX, pixelY);
}

// ---- DRAWCELL
#include "RENDER.H"
#include "TILE.H"

static inline Tile *tileAt(CDeskcppDoc *state, int id)
{
    return (Tile *)state->resources.GetAt(id);
}

void CDeskcppView::drawCell(int x, int y, int layer)
{
    if (!this->m_pState->bitmap)
        return;

    Zone *zone = this->m_pState->activeZone;
    int *cell = zone->tiles[y][x];
    int limit = zone->width;

    // The original computes the cell pointer first and uses one dimension
    // for both coordinate limits.
    if (x < 0 || y < 0 || x >= limit || y >= limit)
        return;

    int pixelX = x * TILE_PIXEL_SIZE;
    int pixelY = y * TILE_PIXEL_SIZE;

    if (layer < 0)
    {
        for (int i = 0; i < 3; i++)
        {
            int id = cell[i];
            if (id >= 0)
            {
                Tile *tile =
                    tileAt(this->m_pState, id);
                if (tile->flags & TILE_FLAG_TRANSPARENT)
                    this->m_pState->bitmap->copyTransparent(
                        tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
                else
                    this->m_pState->bitmap->copyPixels(
                        tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
            }
        }
        return;
    }

    int id = cell[layer];
    if (id < 0)
        return;

    Tile *tile =
        tileAt(this->m_pState, id);
    if (tile->flags & TILE_FLAG_TRANSPARENT)
        this->m_pState->bitmap->copyTransparent(
            tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
    else
        this->m_pState->bitmap->copyPixels(
            tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
}

// ---- ACTORACT
#include <afxwin.h>
#include "RUNTIME.H"

// Draw actor, adjacent impact and ranged frames, then apply the tile attack.
// mode is the action's animation step, not the document's game mode.
void CDeskcppView::performActorAction(int mode)
{
    int actorX;
    int actorY;
    int limit;
    int adjacentY;
    int coordinate;
    ActorAnimation *animation;
    Tile *actorFrame;
    Tile *adjacentFrame;
    Tile *rangedFrame;

    actorX = this->m_pState->actorX / TILE_PIXEL_SIZE;
    actorY = this->m_pState->actorY / TILE_PIXEL_SIZE;
    limit = this->m_pState->activeZone->width;
    adjacentY = actorY + this->atkDy;
    coordinate = actorX + this->atkDx;

    animation = this->m_pState->animation;
    if (animation == NULL)
        return;

    if (mode == 0)
        this->playSound(animation->nEffect);
    if (this->m_hWaveMix != 0)
        WaveMixPump();

    actorFrame = animation->selectFrame(
        mode % 2 + 1,
        this->atkDx,
        this->atkDy, 1,
        &this->m_pState->resources);
    adjacentFrame = animation->selectFrame(
        mode % 2 + 1,
        this->atkDx,
        this->atkDy, 2,
        &this->m_pState->resources);
    rangedFrame = animation->selectFrame(
        mode % 2 + 1,
        this->atkDx,
        this->atkDy, 0,
        &this->m_pState->resources);

    if (this->aStep < 3)
        this->drawCell(actorX, actorY, 0);

    if (this->atkDx != 0) {
        if (coordinate >= 0 && coordinate < limit)
            this->redrawCell(coordinate, actorY);
    } else if (this->atkDy != 0) {
        if (adjacentY >= 0 && adjacentY < limit)
            this->redrawCell(actorX, adjacentY);
    }

    if (mode < 3) {
        // These calls intentionally pass row before column to drawTile.
        this->drawTile(actorY, actorX, 1, actorFrame);
        this->drawCell(actorX, actorY, 2);
        if (this->atkDx != 0 && adjacentFrame) {
            if (coordinate >= 0 && coordinate < limit) {
                this->drawTile(
                    actorY, coordinate, 1, adjacentFrame);
                this->drawCell(coordinate, actorY, 2);
            }
        } else if (this->atkDy != 0 && adjacentFrame) {
            if (adjacentY >= 0 && adjacentY < limit) {
                this->drawTile(
                    adjacentY, actorX, 1, adjacentFrame);
                this->drawCell(actorX, adjacentY, 2);
            }
        }
    }

    if (rangedFrame) {
        if (mode > 0) {
            if (this->atkDx != 0) {
                coordinate = actorX +
                    this->atkDx * mode;
                if (coordinate >= 0 && coordinate < limit)
                    this->drawCell(coordinate, actorY, -1);
            } else if (this->atkDy != 0) {
                coordinate = actorY +
                    this->atkDy * mode;
                if (coordinate >= 0 && coordinate < limit)
                    this->drawCell(actorX, coordinate, -1);
            }
        }

        if (mode >= 0 && mode < 3) {
            if (this->atkDx != 0) {
                coordinate = actorX +
                    this->atkDx * (mode + 1);
                if (coordinate >= 0 && coordinate < limit &&
                    this->m_pState->activeZone->cell(
                            coordinate, actorY, 1) == -1 &&
                    this->m_pState->activeZone->cell(
                            actorX + this->atkDx,
                            actorY, 1) == -1 &&
                    this->m_pState->activeZone->cell(
                            coordinate - this->atkDx,
                            actorY, 1) == -1) {
                    this->drawCell(coordinate, actorY, 0);
                    this->drawCell(coordinate, actorY, 1);
                    this->drawTile(
                        actorY, coordinate, 1, rangedFrame);
                    this->drawCell(coordinate, actorY, 2);
                }
            } else if (this->atkDy != 0) {
                coordinate = actorY +
                    this->atkDy * (mode + 1);
                if (coordinate >= 0 && coordinate < limit &&
                    this->m_pState->activeZone->cell(
                            actorX, coordinate, 1) == -1 &&
                    this->m_pState->activeZone->cell(
                            actorX,
                            actorY + this->atkDy,
                            1) == -1 &&
                    this->m_pState->activeZone->cell(
                            actorX,
                            coordinate - this->atkDy,
                            1) == -1) {
                    this->drawCell(actorX, coordinate, 0);
                    this->drawCell(actorX, coordinate, 1);
                    this->drawTile(
                        coordinate, actorX, 1, rangedFrame);
                    this->drawCell(actorX, coordinate, 2);
                }
            }
        }
    }

    CDC *dc = GetDC();
    CPalette *previousPalette = dc->SelectPalette(
        this->m_pState->palette,
        FALSE);
    this->present(dc);
    dc->SelectPalette(previousPalette, FALSE);
    ReleaseDC(dc);
    attackTiles(actorX, actorY,
        this->atkDx,
        this->atkDy, mode);
}

// ---- INITENTS
#include "RUNTIME.H"
#include <stddef.h>

// Select each active entity's starting frame and install its layer-1 tile.
void CDeskcppView::initializeEntityTiles()
{
    ZoneEntity *entity;
    ActorAnimation *animation;
    int i;
    Zone *zone =
        this->m_pState->activeZone;
    int count = zone->entities.GetSize();

    if (count < 1)
        return;

    for (i = 0; i < count; ++i) {
        entity = (ZoneEntity *)
            zone->entities.GetAt(i);
        if (entity->id >= 0 && entity->active == 1) {
            animation = (ActorAnimation *)
                this->m_pState->animations.GetAt(entity->id);
            // Unused frame snapshot retained; the call also sets currentTileId.
            Tile *firstFrame = animation->selectBaseFrame(0, 0,
                &this->m_pState->resources);
            zone->setCell(
                entity->x, entity->y, 1, animation->currentTileId);
            this->drawCell(entity->x, entity->y, -1);
        }
    }
}

// ---- ENTITYXY
#include <afxcoll.h>
#include "GAME.H"

// Return the animation-table index of the first entity occupying this cell.
int CDeskcppView::findEntityId(int x, int y)
{
    Zone *zone = this->m_pState->activeZone;
    int entityCount = zone->entities.GetSize();
    int animationId = -1;
    int entityIndex;

    for (entityIndex = 0; entityIndex < entityCount; ++entityIndex) {
        ZoneEntity *entity =
            (ZoneEntity *)zone->entities.GetAt(entityIndex);
        if (entity->x == x && entity->y == y) {
            animationId = entity->id;
            break;
        }
    }

    return animationId;
}

#include "VENTITY.INL"

// Timer-driven game modes
#include <afxwin.h>
#include <stdio.h>
#include <string.h>
#include "SCROLL.H"
#include "DESKVIEW.H"

#define TS (this->m_pState)

void CDeskcppView::OnTimer(UINT id)
{
    int i;

    if (id != IDT_GAME_UPDATE_ALT && this->m_nTimer != id)
        return;
    if (this->m_bBusy)
        return;

    if (this->m_hWaveMix)
        WaveMixPump();
    if (this->steer && TS->mode == GAME_MODE_IDLE)
        TS->mode = GAME_MODE_WALKING;

    if (TS->endState) {
        if (TS->endState == 1) {
            TS->result = 1;
            TS->savedZone = TS->activeZone;
            TS->hideHero = 1;
            this->bDrag = 0;
            this->iDrag = -1;
            this->m_nDragX = this->m_nDragY = -1;
            this->pDrag = 0;
            this->m_bBusy = 1;
            TS->winCount++;
            if (TS->winCount > 11)
                TS->winCount = 11;
            AfxGetApp()->WriteProfileInt("OPTIONS", "Count", TS->winCount);
            int zone = TS->findVictoryZoneIndex();
            TS->savedX = TS->actorX;
            TS->savedY = TS->actorY;
            TS->actorX = TS->actorY = 0;
            TS->mode = GAME_MODE_SCREEN;
            TS->transition = SCREEN_KIND_VICTORY;
            TS->endState = 0;
            this->playSound(MUSIC_ID_VICTORY);
            for (i = 0; i < 11; i++)
                this->runSequence(zone, i);
            this->steer = 0;
            CDC *dc = GetDC();
            CPalette *old = dc->SelectPalette(TS->palette, FALSE);
            ::SetTextColor(TS->bitmap->dc, RGB(255, 255, 255));
            int oldMode = ::SetBkMode(TS->bitmap->dc, TRANSPARENT);
            TS->score = 0;
            TS->updateTimingValue();
            if (TS->score > 1000)
                TS->score = 1000;
            if (TS->score < 0)
                TS->score = -TS->score;
            char text[6];
            // Shared with the keyboard status dialog's numeric fields.
            sprintf(text, "%d", TS->score);
            ::TextOut(TS->bitmap->dc, 216, 232, text, strlen(text));
            ::SetBkMode(TS->bitmap->dc, oldMode);
            this->present(dc);
            this->drawMapStatus(dc);
            dc->SelectPalette(old, FALSE);
            ReleaseDC(dc);
            TS->mode = GAME_MODE_SCREEN;
            TS->transition = SCREEN_KIND_VICTORY;
            this->steer = 0;
            this->inMov = 0;
            this->m_bBusy = 0;
            this->nStep = 0;
            return;
        }
        else if (TS->endState == -1) {
            TS->result = -1;
            this->bDrag = 0;
            this->iDrag = -1;
            this->m_nDragX = this->m_nDragY = -1;
            this->pDrag = 0;
            TS->hideHero = 1;
            TS->savedZone = TS->activeZone;
            TS->activeZone = TS->findDefeatZone();
            TS->redrawZone();
            TS->savedX = TS->actorX;
            TS->savedY = TS->actorY;
            TS->actorX = TS->actorY = 0;
            TS->updateViewport();
            this->present(NULL);
            TS->mode = GAME_MODE_SCREEN;
            TS->transition = SCREEN_KIND_DEFEAT;
            TS->endState = 0;
            this->playSound(MUSIC_ID_DEFEAT);
            return;
        }
    }

    switch (TS->mode) {
    case GAME_MODE_SCRIPT:
        this->cyclePalette();
        break;
    case GAME_MODE_WALKING: // Movement
        this->cyclePalette();
        this->updateEntities();
        this->walkF++;
        if (this->walkF > 3)
            this->walkF = 0;
        if (this->keyDn && ((UINT &)this->m_nMoveKey) != -1) {
            switch (((UINT &)this->m_nMoveKey)) {
            case VK_PRIOR:
                this->moveX = 1;
                this->moveY = -1;
                this->steer = 0;
                ((UINT &)this->m_nMoveKey) = -1;
                this->keyDn = 0;
                break;
            case VK_NEXT:
                this->moveX = 1;
                this->moveY = 1;
                this->steer = 0;
                ((UINT &)this->m_nMoveKey) = -1;
                this->keyDn = 0;
                break;
            case VK_END:
                this->moveX = -1;
                this->moveY = 1;
                this->steer = 0;
                ((UINT &)this->m_nMoveKey) = -1;
                this->keyDn = 0;
                break;
            case VK_HOME:
                this->moveX = -1;
                this->moveY = -1;
                this->steer = 0;
                ((UINT &)this->m_nMoveKey) = -1;
                this->keyDn = 0;
                break;
            case VK_LEFT:
                this->moveX = -1;
                ((UINT &)this->m_nMoveKey) = -1;
                this->steer = 0;
                this->keyDn = 0;
                this->moveY = 0;
                break;
            case VK_UP:
                this->moveX = 0;
                this->moveY = -1;
                ((UINT &)this->m_nMoveKey) = -1;
                this->keyDn = 0;
                this->steer = 0;
                break;
            case VK_RIGHT:
                this->moveX = 1;
                this->moveY = 0;
                this->steer = 0;
                ((UINT &)this->m_nMoveKey) = -1;
                this->keyDn = 0;
                break;
            case VK_DOWN:
                this->moveX = 0;
                ((UINT &)this->m_nMoveKey) = -1;
                this->keyDn = 0;
                this->steer = 0;
                this->moveY = 1;
                break;
            default:
                this->keyDn = 0;
                ((UINT &)this->m_nMoveKey) = -1;
                break;
            }
        }
        this->moveActor(this->moveX, this->moveY);
        if (!this->steer)
            ::ReleaseCapture();
        break;
    case GAME_MODE_IDLE: // Idle gameplay and cell events
        this->cyclePalette();
        this->updateEntities();
        this->refreshActorFrame();
        this->processCellObjects();
        {
            int x = TS->actorX / TILE_PIXEL_SIZE;
            int y = TS->actorY / TILE_PIXEL_SIZE;
            int r = TS->activeZone->evaluateActions(ACTION_EVENT_STAND,
                x, y, 0, 0, 0, NULL,
                TS, this);
        }
        {
            unsigned long type = TS->activeZone->type;
            if (type == ZONE_TYPE_GATEWAY_START || type == ZONE_TYPE_GATEWAY_END)
                this->tryExit();
        }
        break;
    case GAME_MODE_DRAGGING: // Inventory drag
        this->cyclePalette();
        this->prepareDragImage(0);
        break;
    case GAME_MODE_DIALOG:
        this->steer = 0;
        break;
    case GAME_MODE_ZONE_TRANSITION: // Zone-entry sequence
        switch (TS->transition) {
        case 1:
            this->runSequence(this->nZone, this->nStep);
            this->nStep++;
            if (this->nStep > 10) {
                TS->mode = GAME_MODE_IDLE;
                this->m_bBusy = 0;
            }
            break;
        case 2:
            this->runSequence(this->nZone, this->nStep);
            this->nStep++;
            if (this->nStep > 10) {
                TS->mode = GAME_MODE_IDLE;
                this->m_bBusy = 0;
            }
            break;
        case 3:
            this->runSequence(this->nZone, this->nStep);
            this->nStep++;
            if (this->nStep > 10) {
                TS->mode = GAME_MODE_IDLE;
                this->m_bBusy = 0;
            }
            break;
        case 4:
            this->runSequence(this->nZone, this->nStep);
            this->nStep++;
            if (this->nStep > 10) {
                TS->mode = GAME_MODE_IDLE;
                this->m_bBusy = 0;
            }
            break;
        }
        break;
    case GAME_MODE_SCREEN: // Terminal screens and world overview
        switch (TS->transition) {
        case SCREEN_KIND_VICTORY:
            this->nStep++;
            if (this->nStep > 51) {
                this->nStep = 51;
                return;
            }
            break;
        case SCREEN_KIND_OVERVIEW:
            this->nStep++;
            if (this->nStep >= 3) {
                this->blink = !this->blink;
                CDC *dc = GetDC();
                CPalette *old = dc->SelectPalette(TS->palette, FALSE);
                TS->drawOverview(dc, this->blink, this->mapGo);
                dc->SelectPalette(old, FALSE);
                ReleaseDC(dc);
                this->nStep = 0;
                return;
            }
            break;
        }
        break;
    case GAME_MODE_ATTACKING: // Actor attack animation
        this->cyclePalette();
        this->updateEntities();
        this->performActorAction(this->aStep);
        this->aStep++;
        if (this->aStep > 3 && TS->mode != GAME_MODE_PICKUP) {
            TS->mode = GAME_MODE_IDLE;
            return;
        }
        break;
    case GAME_MODE_PICKUP: // Pending pickup blink
        this->cyclePalette();
        this->nStep++;
        TS->redrawActor();
        if (this->nStep >= 2) {
            this->nStep = 0;
            // Assignment toggles the blink before choosing draw or restore.
            if (this->blink = !this->blink) {
                this->drawTile(this->itemY,
                    this->itemX, 2, (Tile *)TS->resources.GetAt(this->pickupTileId));
                this->present(NULL);
                return;
            }
            else {
                this->drawCell(this->itemX,
                    this->itemY, -1);
                this->present(NULL);
                return;
            }
        }
        break;
    case GAME_MODE_WORLD_START: // New or loaded game's entry sequence
        if (this->nStep == 0) {
            if (TS->busy == 0)
                this->initializeAudio();
            this->bDrag = 0;
            this->iDrag = -1;
            this->m_nDragX = this->m_nDragY = -1;
            this->pDrag = 0;
            if (TS->busy)
                this->drawWeapon(NULL);
            ::SetScrollRange(this->m_pScrollBar->m_hWnd, SB_CTL, 0, 1, FALSE);
            this->m_pScrollBar->m_maximum = 0;
            this->m_pScrollBar->m_position = 0;
            ::SetScrollPos(this->m_pScrollBar->m_hWnd, SB_CTL, 0, TRUE);
            this->mapOn = 0;
            this->drawInformation(NULL);
            this->drawStatus(NULL);
            if (TS->busy) {
                int count = TS->inventory.GetSize();
                if (count > INVENTORY_VISIBLE_ITEMS) {
                    count -= INVENTORY_VISIBLE_ITEMS;
                    ::SetScrollRange(this->m_pScrollBar->m_hWnd, SB_CTL, 0, count, TRUE);
                    this->m_pScrollBar->m_maximum = count;
                }
                else {
                    ::SetScrollRange(this->m_pScrollBar->m_hWnd, SB_CTL, 0, 1, TRUE);
                    this->m_pScrollBar->m_maximum = 0;
                }
            }
            TS->hideHero = 0;
            TS->actorGuard = 0;
        }
        this->runSequence(this->nZone, this->nStep);
        this->nStep++;
        if (this->nStep > 10) {
            TS->mode = GAME_MODE_IDLE;
            this->m_bBusy = 0;
            this->drawMapStatus(NULL);
            TS->busy = 0;
            if (TS->mciMode == 30 && this->theme == 0) {
                this->theme = 1;
                this->playMusic();
                return;
            }
        }
        break;
    case GAME_MODE_FATAL_ERROR:
        {
            CString message;
            TS->OnCloseDocument();
            message.LoadString(IDS_MSG_UNRECOVERABLE_ERROR);
            ::FatalAppExit(0, message);
        }
        break;
    }
}

#undef TS

// ---- OBJAT
#include "WORLD.H"

// Original leftover helper: every entry overwrites the result, so only the
// last object's comparison survives. This is not an any-object search.
int CDeskcppView::objectAt(int dx, int dy, int x, int y)
{
    int result = 0;
    int count;
    int i;
    ZoneHotspot *object;
    int type;

    count = this->m_pState->activeZone->objects.GetSize();
    if (count == 0)
        return 0;

    for (i = 0; i < count; ++i) {
        object = (ZoneHotspot *)this->m_pState->activeZone->objects[i];
        // The original tests only the low word of the type field.
        type = (int)object->type;
        switch (type) {
        default:
            result = 0;
            break;
        case ZOBJ_QUEST_ITEM:
        case ZOBJ_QUEST_WEAPON:
        case ZOBJ_MAP_ITEM:
        case ZOBJ_ITEM:
        case ZOBJ_WEAPON:
            if (object->x - x == dx && object->y - y == dy)
                result = object->enabled == 1;
            else
                result = 0;
            break;
        case ZOBJ_ITEM_LOCK:
            result = 0;
            break;
        }
    }
    return result;
}

// ---- USEEXIT
#include "WORLD.H"

// Type 3 finds a reciprocal type-4 exit; type 4 finds type 3.
int CDeskcppView::useExit(ZoneHotspot *object)
{
    int column;
    int row;

    if (object->enabled == 0)
        return 0;

    this->m_bBusy = 1;
    if (object->type == ZOBJ_VEHICLE_TO) {
        int zoneIndex = object->param;
        if (this->m_pState->findZoneCell(zoneIndex, &column, &row)) {
            Zone *zone = this->m_pState->zoneAtIndex(zoneIndex);
            if (zone != 0) {
                int count = zone->objects.GetSize();
                int x = 0;
                int y = 0;
                int found = 0;
                for (int i = 0; i < count; ++i) {
                    ZoneHotspot *entry = (ZoneHotspot *)zone->objects[i];
                    if (entry->type == ZOBJ_VEHICLE_BACK) {
                        found = 1;
                        x = entry->x;
                        y = entry->y;
                        break;
                    }
                }
                if (!found)
                    goto notFound;
                if (zone->entered == 0)
                    this->m_pState->refreshObjectTiles(zoneIndex);
                this->m_pState->actorX = x * TILE_PIXEL_SIZE;
                this->m_pState->actorY = y * TILE_PIXEL_SIZE;
                this->m_pState->transition = 1;
                this->nZone = zoneIndex;
                this->nStep = 0;
                this->m_pState->mode = GAME_MODE_ZONE_TRANSITION;
                this->m_bBusy = 0;
                return 1;
            }
        }
        this->m_bBusy = 0;
        return 0;
    } else if (object->type == ZOBJ_VEHICLE_BACK) {
        int zoneIndex = object->param;
        if (this->m_pState->findZoneCell(zoneIndex, &column, &row)) {
            Zone *zone = this->m_pState->zoneAtIndex(zoneIndex);
            if (zone != 0) {
                int count = zone->objects.GetSize();
                int x = 0;
                int y = 0;
                int found = 0;
                for (int i = 0; i < count; ++i) {
                    ZoneHotspot *entry = (ZoneHotspot *)zone->objects[i];
                    if (entry->type == ZOBJ_VEHICLE_TO) {
                        found = 1;
                        x = entry->x;
                        y = entry->y;
                        break;
                    }
                }
                if (!found)
                    goto notFound;
                this->m_pState->actorX = x * TILE_PIXEL_SIZE;
                this->m_pState->actorY = y * TILE_PIXEL_SIZE;
                this->m_pState->transition = 2;
                this->nZone = zoneIndex;
                this->nStep = 0;
                this->m_pState->mode = GAME_MODE_ZONE_TRANSITION;
                this->m_bBusy = 0;
                return 1;
            }
        }
        this->m_bBusy = 0;
        return 0;
    }
notFound:
    this->m_bBusy = 0;
    return 0;
}

// ---- USEPORT
#include "WORLD.H"

#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#endif

// Type 9 saves the origin and links the destination's type-10 return portal.
// Type 10 restores that zone's saved tile coordinates.
void CDeskcppView::usePortal(ZoneHotspot *hotspot)
{
    if (hotspot->enabled == 0)
        return;

    this->m_bBusy = 1;
    if (hotspot->type == ZOBJ_DOOR_IN) {
        int zoneIndex = hotspot->param;
        if (zoneIndex < 0) {
            this->m_bBusy = 0;
            return;
        }
        Zone *zone = this->m_pState->zoneAtIndex(zoneIndex);
        if (zone == 0) {
            this->m_bBusy = 0;
            return;
        }
        this->m_pState->activeZone->savedState[2] = hotspot->x;
        this->m_pState->activeZone->savedState[3] = hotspot->y;
        int returnIndex = this->m_pState->findZone(this->m_pState->activeZone);
        int count = zone->objects.GetSize();
        int x = 0;
        int y = 0;
        int found = 0;
        for (int i = 0; i < count; ++i) {
            ZoneHotspot *entry = (ZoneHotspot *)zone->objects[i];
            if (entry->type == ZOBJ_DOOR_OUT) {
                entry->param = returnIndex;
                x = entry->x;
                y = entry->y;
                found = 1;
                break;
            }
        }
        if (found) {
            if (zone->entered == 0)
                this->m_pState->refreshObjectTiles(zoneIndex);
            this->m_pState->actorX = x * TILE_PIXEL_SIZE;
            this->m_pState->actorY = y * TILE_PIXEL_SIZE;
            this->m_pState->transition = 3;
            this->nZone = zoneIndex;
            this->nStep = 0;
            this->m_pState->mode = GAME_MODE_ZONE_TRANSITION;
            this->m_bBusy = 0;
            return;
        }
    } else if (hotspot->type == ZOBJ_DOOR_OUT) {
        int zoneIndex = hotspot->param;
        if (zoneIndex < 0) {
            this->m_bBusy = 0;
            return;
        }
        Zone *zone = this->m_pState->zoneAtIndex(zoneIndex);
        if (zone == 0) {
            this->m_bBusy = 0;
            return;
        }
        int x = zone->savedState[2];
        int y = zone->savedState[3];
        this->m_pState->actorX = x * TILE_PIXEL_SIZE;
        this->m_pState->actorY = y * TILE_PIXEL_SIZE;
        this->m_pState->transition = 4;
        this->nZone = zoneIndex;
        this->nStep = 0;
        this->m_pState->mode = GAME_MODE_ZONE_TRANSITION;
        this->m_bBusy = 0;
        return;
    }
    this->m_bBusy = 0;
}

// ---- ENOBJ34
#include "GAME.H"

void CDeskcppView::enableZoneHotspots()
{
    int count = this->m_pState->activeZone->objects.GetSize();
    for (int i = 0; i < count; ++i)
    {
        ZoneHotspot *object = (ZoneHotspot *)this->m_pState->activeZone->objects[i];
        if (object->type == ZOBJ_VEHICLE_TO || object->type == ZOBJ_VEHICLE_BACK)
            object->enabled = 1;
    }
}

// ---- TRYEXIT
#include "WORLD.H"

int CDeskcppView::tryExit()
{
    int result = 0;
    int count;
    int x;
    int y;
    int i;
    ZoneHotspot *object;

    if (this->m_pState->mode == GAME_MODE_ZONE_TRANSITION || this->m_pState->mode == GAME_MODE_SCREEN)
        return 0;

    count = this->m_pState->activeZone->objects.GetSize();
    if (count == 0)
        return 0;

    this->m_bBusy = 1;
    x = this->m_pState->actorX / TILE_PIXEL_SIZE;
    y = this->m_pState->actorY / TILE_PIXEL_SIZE;

    for (i = 0; i < count; ++i) {
        object = (ZoneHotspot *)this->m_pState->activeZone->objects[i];
        if (object->enabled) {
            switch ((int)object->type) {
            case ZOBJ_VEHICLE_TO:
                if (object->x == x && object->y == y)
                    result = useExit((ZoneHotspot *)object);
                break;
            case ZOBJ_VEHICLE_BACK:
                if (object->x == x && object->y == y)
                    result = useExit((ZoneHotspot *)object);
                break;
            }
        }
    }

    this->m_bBusy = 0;
    return result;
}

// ---- CELLOBJ
#include "RENDER.H"

// Synchronize enabled objects with layer 1 and activate pickups under actor.
void CDeskcppView::processCellObjects()
{
    int count;
    int actorTileX;
    int actorTileY;
    int index;
    ZoneHotspot *object;
    int tile;
    Tile *resource;

    if (this->m_pState->mode == GAME_MODE_ZONE_TRANSITION ||
        this->m_pState->mode == GAME_MODE_SCREEN)
        return;

    count = this->m_pState->activeZone->objects.GetSize();
    if (count == 0)
        return;

    this->m_bBusy = 1;
    actorTileX = this->m_pState->actorX / TILE_PIXEL_SIZE;
    actorTileY = this->m_pState->actorY / TILE_PIXEL_SIZE;

    for (index = 0; index < count; ++index) {
        object = (ZoneHotspot *)this->m_pState->activeZone->objects[index];
        if (object->enabled == 0)
            continue;

        switch ((unsigned int)object->type) {
        case ZOBJ_QUEST_ITEM:
        case ZOBJ_QUEST_WEAPON:
        case ZOBJ_ITEM:
        case ZOBJ_WEAPON:
            if (object->x == actorTileX && object->y == actorTileY) {
                Tile *resource;
                int tile;
                tile = this->m_pState->activeZone->cell(
                    object->x, object->y, 1);
                if (tile < 0) {
                    this->m_bBusy = 0;
                    return;
                }
                resource = (Tile *)
                    this->m_pState->resources.GetAt(tile);
                if (!(resource->flags & TILE_FLAG_ITEM) && !(resource->flags & TILE_FLAG_WEAPON)) {
                    this->m_bBusy = 0;
                    return;
                }
                activateTile(resource);
                this->m_pState->activeZone->setCell(
                    object->x, object->y, 1, -1);
                object->enabled = 0;
                drawCell(object->x, object->y, -1);
                present(0);
            } else {
                tile = this->m_pState->activeZone->cell(
                    object->x, object->y, 1);
                if (tile < 0) {
                    this->m_pState->activeZone->setCell(
                        object->x, object->y, 1, object->param);
                    drawCell(object->x, object->y, -1);
                    present(0);
                }
            }
            break;

        case ZOBJ_QUEST_NPC:
            tile = this->m_pState->activeZone->cell(
                object->x, object->y, 1);
            if (tile >= 0)
                break;

            // This signed map word is at +0x0E, not the zoneId field.
            if (this->m_pState->worldCells[this->m_pState->row][this->m_pState->column].interactionTileId < 0)
                break;

            this->m_pState->activeZone->setCell(
                object->x, object->y, 1,
                this->m_pState->worldCells[this->m_pState->row][this->m_pState->column].interactionTileId);
            drawCell(object->x, object->y, -1);
            present(0);
            break;

        case ZOBJ_MAP_ITEM:
            if (object->x == actorTileX && object->y == actorTileY) {
                tile = this->m_pState->activeZone->cell(
                    object->x, object->y, 1);
                if (tile < 0)
                    break;
                resource = (Tile *)
                    this->m_pState->resources.GetAt(tile);
                if (!(resource->flags & TILE_MASK_ITEM_OR_LOCATOR))
                    break;
                activateTile(resource);
                this->m_pState->activeZone->setCell(
                    object->x, object->y, 1, -1);
                object->enabled = 0;
                drawCell(object->x, object->y, -1);
                present(0);
            } else {
                tile = this->m_pState->activeZone->cell(
                    object->x, object->y, 1);
                if (tile < 0) {
                    this->m_pState->activeZone->setCell(
                        object->x, object->y, 1, object->param);
                    drawCell(object->x, object->y, -1);
                    present(0);
                }
            }
            break;
        }
    }

    this->m_bBusy = 0;
}

// ---- DRAWINFO
#include "RUNTIME.H"
#include "RENDER.H"

// GAME.H disables the MFC inlines globally; this module uses the genuine
// CFont/CRect/CDC/CObArray inline bodies.
#ifndef _AFXWIN_INLINE
#define _AFXWIN_INLINE inline
#endif
#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#endif

extern const char *fontFace;

#define STATE (this->m_pState)

void CDeskcppView::drawInformation(CDC *dc)
{
    BOOL ownDC = FALSE;
    CPalette *oldPalette;

    if (dc == NULL) {
        dc = CDC::FromHandle(::GetDC(m_hWnd));
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(STATE->palette, FALSE);
        ownDC = TRUE;
    }

    HFONT font = ::CreateFont(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH, fontFace);
    CFont *oldFont = dc->SelectObject(CFont::FromHandle(font));
    int count = STATE->inventory.GetSize();
    dc->SetBkMode(TRANSPARENT);
    int first = this->m_pScrollBar->m_position;
    if (first < 0)
        first = 0;

    RECT rect;
    for (int i = 0; i < INVENTORY_VISIBLE_ITEMS; i++) {
        InventoryEntry *item;
        if (i + first < count) {
            item = (InventoryEntry *)STATE->inventory[i + first];
            Tile *tile = item->tile;
            COLORREF color = ::GetSysColor(COLOR_BTNFACE);
            this->pIcon->clear((unsigned char)::GetNearestPaletteIndex(
                (HPALETTE)STATE->palette->m_hObject, color));
            if (this->iDrag - i != first)
                this->pIcon->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, 0, 0, 0);
        }
        CBrush brush(::GetSysColor(COLOR_BTNFACE));
        CBrush *oldBrush = dc->SelectObject(&brush);
        rect.top = STATE->itemsBox.top + i * TILE_PIXEL_SIZE;
        rect.bottom = rect.top + TILE_PIXEL_SIZE;
        rect.left = STATE->itemsBox.left;
        rect.right = rect.left + TILE_PIXEL_SIZE;
        if (i + first >= count)
            dc->PatBlt(rect.left, rect.top, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, PATCOPY);
        STATE->drawBevel(dc, &rect, 1, 1);
        if (i + first < count)
            this->pIcon->blitTo(dc, rect.left + 1, rect.top + 1,
                TILE_PIXEL_SIZE - 2, TILE_PIXEL_SIZE - 2, 1, 1);
        rect.left += TILE_PIXEL_SIZE + 1;
        rect.right = STATE->itemsBox.right;
        CRect text(rect);
        dc->PatBlt(text.left, text.top, text.Width(), text.Height(),
            PATCOPY);
        dc->SelectObject(oldBrush);
        STATE->drawBevel(dc, &rect, 1, 1);
        if (i + first < count)
            dc->TextOut(rect.left + 4, rect.top + 8, item->name);
    }
    rect.top = STATE->itemsBox.top;
    rect.left = STATE->itemsBox.left;
    rect.right = rect.left + TILE_PIXEL_SIZE;
    rect.bottom = rect.top + TILE_PIXEL_SIZE;
    STATE->drawBevel(dc, &rect, 1, 1);
    dc->SelectObject(oldFont);
    ::DeleteObject(font);
    if (ownDC) {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(m_hWnd, dc->m_hDC);
    }
}

// ---- INTERACT

// Keep the debug dialog ahead of the first real puzzle-model declaration.
#pragma pack(1)
class CGotoZoneDlg : public CDialog
{
// Construction
public:
	CGotoZoneDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	//{{AFX_DATA(CGotoZoneDlg)
	enum { IDD = 147 };
	int		m_nZone;
	//}}AFX_DATA

// Implementation
protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	// Generated message map functions
	//{{AFX_MSG(CGotoZoneDlg)
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};
#pragma pack()

#include "PUZZLE.H"

// Show the selected resource's record text and arm any resulting pickup.
void CDeskcppView::interactAt(int x, int y, int dx, int dy)
{
    int targetX = x + dx;
    int targetY = y + dy;
    Tile *selectedTile = this->m_pState->selectedResource;
    int mapColumn = this->m_pState->column;
    int mapRow = this->m_pState->row;

    if (selectedTile == this->m_pState->resources.GetAt(TILE_ID_MARCUS_DESK)) {
        if (this->m_pState->worldCells[mapRow][mapColumn].type == ZONE_TYPE_TOWN) {
            if (this->m_pState->worldCells[mapRow][mapColumn].objectiveComplete == 0) {
                int selectionCount = this->m_pState->questIds.GetSize();
                CString text(((Puzzle *)
                    this->m_pState->puzzles.GetAt(
                        this->m_pState->questIds.GetAt(selectionCount - 1)))->briefingText);
                int dialogResult;
                int resourceId;

                this->m_pState->redrawActor();
                this->present(NULL);
                if (this->m_pState->activeZone->cell(4, 1, 1)
                        == TILE_ID_MARCUS_BRODY) {
                    dialogResult = showInteraction(text,
                        targetX * TILE_PIXEL_SIZE - this->m_pState->viewport.left + TILE_PIXEL_SIZE / 2,
                        targetY * TILE_PIXEL_SIZE - this->m_pState->viewport.top - TILE_PIXEL_SIZE / 2,
                        1);
                } else {
                    dialogResult = showInteraction(text,
                        this->m_pState->actorX
                            - this->m_pState->viewport.left + TILE_PIXEL_SIZE / 2,
                        this->m_pState->actorY
                            - this->m_pState->viewport.top + TILE_PIXEL_SIZE / 2,
                        1);
                }

                if (dialogResult == 2) {
                    this->m_pState->activeUse = 0;
                    return;
                }

                this->m_pState->worldCells[mapRow][mapColumn].objectiveComplete = 1;
                resourceId = ((Puzzle *)
                    this->m_pState->puzzles.GetAt(
                        this->m_pState->questIds.GetAt(0)))->id;
                this->drawTile(targetY, targetX, 2,
                    (Tile *)this->m_pState->resources.GetAt(resourceId));
                this->present(NULL);
                this->itemX = targetX;
                this->itemY = targetY;
                this->pickupTileId = resourceId;
                this->pickupHotspot = 0;
                this->nStep = 0;
                this->blink = 0;
                this->m_pState->mode = GAME_MODE_PICKUP;
                this->steer = 0;
                this->m_pState->worldCells[mapRow][mapColumn].rewardComplete = 1;
            } else {
                int selectionCount = this->m_pState->questIds.GetSize();
                CString text(((Puzzle *)
                    this->m_pState->puzzles.GetAt(
                        this->m_pState->questIds.GetAt(selectionCount - 1)))->objectiveText);

                this->m_pState->redrawActor();
                this->present(NULL);
                if (this->m_pState->activeZone->cell(4, 1, 1)
                        == TILE_ID_MARCUS_BRODY) {
                    if (this->m_pState->result == 1)
                        text.LoadString(IDS_VICTORY_GREETING);
                    showInteraction(text,
                        targetX * TILE_PIXEL_SIZE - this->m_pState->viewport.left + TILE_PIXEL_SIZE / 2,
                        targetY * TILE_PIXEL_SIZE - this->m_pState->viewport.top - TILE_PIXEL_SIZE / 2,
                        1);
                } else {
                    if (this->m_pState->result == 1)
                        text.LoadString(IDS_VICTORY_RETURN_MARCUS);
                    showInteraction(text,
                        this->m_pState->actorX
                            - this->m_pState->viewport.left + TILE_PIXEL_SIZE / 2,
                        this->m_pState->actorY
                            - this->m_pState->viewport.top + TILE_PIXEL_SIZE / 2,
                        1);
                }
            }
        }
    } else if (this->m_pState->worldCells[mapRow][mapColumn].questStep >= 0
            && this->m_pState->questIds.GetAt(this->m_pState->worldCells[mapRow][mapColumn].questStep) >= 0
            && this->m_pState->worldCells[mapRow][mapColumn].interactionTileId >= 0
            && this->m_pState->resources.GetAt(this->m_pState->worldCells[mapRow][mapColumn].interactionTileId) == selectedTile) {
        int screenX = targetX * TILE_PIXEL_SIZE
            - this->m_pState->viewport.left + TILE_PIXEL_SIZE / 2;
        int screenY = targetY * TILE_PIXEL_SIZE
            - this->m_pState->viewport.top + TILE_PIXEL_SIZE / 2;

        if (this->m_pState->worldCells[mapRow][mapColumn].objectiveComplete == 0) {
            int index = this->m_pState->worldCells[mapRow][mapColumn].questStep;
            Puzzle *record = (Puzzle *)
                this->m_pState->puzzles.GetAt(this->m_pState->questIds.GetAt(index));

            if (record != NULL) {
                CString text(record->requestText);
                text += " ";
                index = this->m_pState->worldCells[mapRow][mapColumn].questStep + 1;
                text += ((Puzzle *)
                    this->m_pState->puzzles.GetAt(
                        this->m_pState->questIds.GetAt(index)))->objectiveText;
                this->m_pState->redrawActor();
                this->present(NULL);
                showInteraction(text, screenX, screenY, 1);
            }
        } else {
            Puzzle *record = (Puzzle *)
                this->m_pState->puzzles.GetAt(this->m_pState->questIds.GetAt(
                    this->m_pState->worldCells[mapRow][mapColumn].questStep));

            if (record != NULL) {
                CString text(record->completionText);
                this->m_pState->redrawActor();
                this->present(NULL);
                showInteraction(text, screenX, screenY, 1);
            }
        }
    }

    this->m_pState->activeUse = 0;
}

#include "VDROP.INL"

// ---- INITAUD
#include "RUNTIME.H"
#include "DESKVIEW.H"
#include <string.h>

// GAME.H disables the MFC inlines globally; this module uses the genuine
// CWnd/CDC/CRect inline bodies (SetCapture, PatBlt, GetDeviceCaps).
#ifdef _AFXWIN_INLINE
#undef _AFXWIN_INLINE
#endif
#define _AFXWIN_INLINE inline
#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#endif

// Scroll transition between adjacent zones

// Keep the Win16 scroll-copy loop's original optimizer workaround.
#pragma optimize("l", off)
void CDeskcppView::animateTransition()
{
    CDC *dc = CDC::FromHandle(::GetDC(
        this->m_hWnd));

    if (this->mciMk == 0) {
        CWinApp *app = afxCurrentWinApp;
        if (app->GetProfileInt("OPTIONS", "MIDILoad", -1) == (UINT)-1)
            app->WriteProfileInt("OPTIONS", "MIDILoad", 1);
        this->mciMk = 1;
    }

    CPalette *previousPalette = dc->SelectPalette(
        this->m_pState->palette, FALSE);
    int savedC38 = this->m_pState->hideHero;
    this->m_pState->hideHero = 1;

    int actions = this->m_pState->activeZone->evaluateActions(
        ACTION_EVENT_ENTER, -1, -1, -1, -1, -1, NULL,
            this->m_pState,
            this);
    if (this->m_pState->activeZone->entered == 0)
        this->initializeEntityTiles();
    if (actions & ACTION_RESULT_TILES)
        this->redrawSquare();

    int frame = 1;
    int previousExtent = 0;
    int extent = TILE_PIXEL_SIZE / 2;
    for (; frame <= VIEWPORT_SIZE / (TILE_PIXEL_SIZE / 2); ++frame) {
        if (this->m_hWaveMix != NULL &&
            this->m_pState->soundEnabled != 0)
            WaveMixPump();

        if (this->m_pState->scrollX > 0) {
            int stripExtent = extent;
            int sourceY = this->m_pState->playRect.top;
            int sourceX = this->m_pState->playRect.left + TILE_PIXEL_SIZE / 2;
            int destinationY = sourceY;
            int destinationX = this->m_pState->playRect.left;
            ::BitBlt(dc->m_hDC,
                destinationX, destinationY,
                VIEWPORT_SIZE - stripExtent, VIEWPORT_SIZE,
                dc == NULL ? NULL : dc->m_hDC,
                sourceX, sourceY, SRCCOPY);
            this->m_pState->bitmap->blitTo(dc,
                this->m_pState->playRect.left - stripExtent + (VIEWPORT_SIZE - 1),
                this->m_pState->playRect.top,
                stripExtent, VIEWPORT_SIZE, 0,
                this->m_pState->viewport.top);
        } else if (this->m_pState->scrollX < 0) {
            int stripExtent;
            int sourceY = this->m_pState->playRect.top;
            stripExtent = previousExtent;
            int sourceX = this->m_pState->playRect.left + stripExtent;
            int destinationY = sourceY;
            int destinationX = sourceX + TILE_PIXEL_SIZE / 2;
            ::BitBlt(dc->m_hDC,
                destinationX, destinationY,
                VIEWPORT_SIZE - TILE_PIXEL_SIZE / 2 - stripExtent, VIEWPORT_SIZE,
                dc == NULL ? NULL : dc->m_hDC,
                sourceX, sourceY, SRCCOPY);
            this->m_pState->bitmap->blitTo(dc,
                this->m_pState->playRect.left,
                this->m_pState->playRect.top,
                stripExtent + TILE_PIXEL_SIZE / 2, VIEWPORT_SIZE,
                ZONE_BITMAP_SIZE - TILE_PIXEL_SIZE / 2 - 1 - stripExtent,
                this->m_pState->viewport.top);
        } else if (this->m_pState->scrollDY < 0) {
            struct {
                HDC sourceDC;
                union {
                    CDeskcppDoc *document;
                    POINT destination;
                } geometry;
            } phase;
            // Borrow the document for source geometry, then reuse that
            // storage for the destination point.
            phase.geometry.document = this->m_pState;
            VERIFY(phase.geometry.document);
            int stripExtent;
            // Old document-specific inspector now has only its default case.
            switch (phase.geometry.document->hideHero) {
            default:
                stripExtent = previousExtent;
                break;
            }
            int sourceY = phase.geometry.document->playRect.top + stripExtent;
            int sourceX = phase.geometry.document->playRect.left;
            // Legacy debug-check bug: zero is a valid source coordinate.
            VERIFY(sourceX);
            phase.geometry.destination.y = sourceY + TILE_PIXEL_SIZE / 2;
            phase.geometry.destination.x = sourceX;
            phase.sourceDC = dc == NULL ? NULL : dc->m_hDC;
            ::BitBlt(dc->m_hDC,
                phase.geometry.destination.x, phase.geometry.destination.y,
                VIEWPORT_SIZE, VIEWPORT_SIZE - TILE_PIXEL_SIZE / 2 - stripExtent,
                phase.sourceDC,
                sourceX, sourceY, SRCCOPY);
            this->m_pState->bitmap->blitTo(dc,
                this->m_pState->playRect.left,
                this->m_pState->playRect.top,
                VIEWPORT_SIZE, stripExtent + TILE_PIXEL_SIZE / 2,
                this->m_pState->viewport.left,
                ZONE_BITMAP_SIZE - TILE_PIXEL_SIZE / 2 - 1 - stripExtent);
        } else if (this->m_pState->scrollDY > 0) {
            int stripExtent = extent;
            int sourceY = this->m_pState->playRect.top + TILE_PIXEL_SIZE / 2;
            int sourceX = this->m_pState->playRect.left;
            int destinationY = this->m_pState->playRect.top;
            int destinationX = sourceX;
            ::BitBlt(dc->m_hDC,
                destinationX, destinationY,
                VIEWPORT_SIZE, VIEWPORT_SIZE - stripExtent,
                dc == NULL ? NULL : dc->m_hDC,
                sourceX, sourceY, SRCCOPY);
            this->m_pState->bitmap->blitTo(dc,
                this->m_pState->playRect.left,
                this->m_pState->playRect.top - stripExtent + (VIEWPORT_SIZE - 1),
                VIEWPORT_SIZE, stripExtent,
                this->m_pState->viewport.left, 0);
        }

        clock_t current = clock();
        clock_t deadline = current + 50;
        if (current < deadline) {
            do {
                current = clock();
            } while (current < deadline);
        }

        previousExtent += TILE_PIXEL_SIZE / 2;
        extent += TILE_PIXEL_SIZE / 2;
    }

    this->m_pState->hideHero = savedC38;
    this->m_pState->activeZone->entered = 1;
    this->redrawSquare();
    ((MapCell *)&
        this->m_pState->worldCells
        [this->m_pState->row]
        [this->m_pState->column])
        ->visited = 1;
    drawMapStatus(dc);
    dc->SelectPalette(previousPalette, FALSE);
    ::ReleaseDC(this->m_hWnd, dc->m_hDC);
    this->m_pState->mode = GAME_MODE_IDLE;
}
#pragma optimize("", on)

// WaveMix effects and MCI music

void CDeskcppView::initializeAudio()
{
    int i;
    int skip;
    char command[MCI_BUFFER_SIZE];
    char response[MCI_BUFFER_SIZE];

    if (this->m_hWaveMix != 0)
        return;

    this->m_hWaveMix = WaveMixInit();
    if (this->m_hWaveMix == 0) {
        this->m_pState->soundEnabled = 0;
    } else {
        for (int i = 0; i < WAVE_PRELOAD_COUNT; ++i) {
            if (this->m_pState->audio[i].GetLength() > 0) {
                char filename[100];
                strcpy(filename,
                    this->m_pState->audio[i]);
                LoadedWaves[i] = WaveMixOpenWave(
                    this->m_hWaveMix,
                    filename, 0, 1UL);
            }
        }

        LoadedWaves[SOUND_SLOT_ENTITY_HIT] = WaveMixOpenWave(
            this->m_hWaveMix,
            "eep.wav", 0, 1UL);

        if (WaveMixOpenChannel(
                this->m_hWaveMix,
                8, 1UL) != 0) {
            for (i = 0; i < WAVE_SLOT_COUNT; ++i) {
                if (LoadedWaves[i] != 0)
                    WaveMixFreeWave(
                        this->m_hWaveMix,
                        LoadedWaves[i]);
            }
            WaveMixCloseSession(
                this->m_hWaveMix);
            this->m_hWaveMix = 0;
            this->m_pState->soundEnabled = 0;
        } else if (WaveMixActivate(
                this->m_hWaveMix,
                TRUE) != 0) {
            this->m_pState->soundEnabled = 0;
            WaveMixCloseChannel(
                this->m_hWaveMix,
                8, 1UL);
            for (i = 0; i < WAVE_SLOT_COUNT; ++i) {
                if (LoadedWaves[i] != 0)
                    WaveMixFreeWave(
                        this->m_hWaveMix,
                        LoadedWaves[i]);
            }
            WaveMixCloseSession(
                this->m_hWaveMix);
            this->m_hWaveMix = 0;
        }
    }

    for (i = MUSIC_ID_FLOURISH; i < MUSIC_ID_EERIE; ++i) {
        skip = (i == MUSIC_ID_THEME && MusicDeviceOpen[i - MUSIC_ID_FLOURISH] == 1);
        if (this->m_pState->audio[i].GetLength() > 0
                && !skip) {
            // The original variadic call passes all eight bytes of CString.
            wsprintf(command, "open sequencer!%s alias ",
                this->m_pState->audio[i]);
            strcat(command, MusicDeviceAliases[i - MUSIC_ID_FLOURISH]);
            if (mciSendString(command, response, sizeof(response),
                    this->m_hWnd) == 0)
                MusicDeviceOpen[i - MUSIC_ID_FLOURISH] = 1;
        }
    }

    wsprintf(command, "open sequencer!%s alias ", "eerie.mid");
    strcat(command, MusicDeviceAliases[4]);
    if (mciSendString(command, response, sizeof(response),
            this->m_hWnd) == 0)
        MusicDeviceOpen[4] = 1;
}

#include "VMOUSE.INL"

// PLAYMUS

void CDeskcppView::playMusic()
{
    char command[MCI_BUFFER_SIZE];
    char response[MCI_BUFFER_SIZE];

    if (this->m_pState) {
        if (!this->m_pState->musicEnabled)
            return;
    }

    // Legacy signed-value check after conversion to WORD; always true.
    if ((WORD)this->m_pState->musicEnabled >= 0 && MusicDeviceOpen[1]) {
        wsprintf(command, "play %s from 0", MusicDeviceAliases[1]);
        mciSendString(command, response, sizeof(response),
            this->m_hWnd);
    }
}

// STOPMUS

void CDeskcppView::stopMusic()
{
    char command[MCI_BUFFER_SIZE];
    char response[MCI_BUFFER_SIZE];

    if (this->m_pState) {
        wsprintf(command, "stop %s", MusicDeviceAliases[0]);
        mciSendString(command, response, sizeof(response),
            this->m_hWnd);

        wsprintf(command, "stop %s", MusicDeviceAliases[1]);
        mciSendString(command, response, sizeof(response),
            this->m_hWnd);

        wsprintf(command, "stop %s", MusicDeviceAliases[2]);
        mciSendString(command, response, sizeof(response),
            this->m_hWnd);

        wsprintf(command, "stop %s", MusicDeviceAliases[3]);
        mciSendString(command, response, sizeof(response),
            this->m_hWnd);

        wsprintf(command, "stop %s", MusicDeviceAliases[4]);
        mciSendString(command, response, sizeof(response),
            this->m_hWnd);
    }
}

// RBUTTON
void CDeskcppView::OnRButtonDown(UINT flags, CPoint point)
{
    switch (this->m_pState->mode) {
    case GAME_MODE_IDLE:
        if (this->m_pState->animation == NULL)
            return;

        if (this->moveX != 0 &&
            this->moveY != 0) {
            if ((this->moveX < 0 &&
                 this->moveY < 0) ||
                (this->moveX == 1 &&
                 this->moveY < 0)) {
                this->atkDx = 0;
                this->atkDy = -1;
            } else if (this->moveX < 0 &&
                       this->moveY == 1) {
                this->atkDx = -1;
                this->atkDy = 0;
            } else if (this->moveX == 1 &&
                       this->moveY == 1) {
                this->atkDx = 1;
                this->atkDy = 0;
            }
        } else {
            this->atkDx =
                this->moveX;
            this->atkDy =
                this->moveY;
        }

        if (this->atkDx != 0) {
            if (this->atkDx < 0) {
                if (this->m_pState->actorX < TILE_PIXEL_SIZE)
                    return;
            } else if (this->atkDx > 0) {
                if ((this->m_pState->activeZone->width
                    - 2) * TILE_PIXEL_SIZE < this->m_pState->actorX)
                    return;
            }
            aStep = 0;
            aMark = 1;
            this->m_pState->mode = GAME_MODE_ATTACKING;
            break;
        } else {
            if (this->atkDy == 0)
                return;
            if (this->atkDy < 0) {
                if (this->m_pState->actorY < TILE_PIXEL_SIZE)
                    return;
            } else if (this->atkDy > 0) {
                if ((this->m_pState->activeZone->height
                    - 2) * TILE_PIXEL_SIZE < this->m_pState->actorY)
                    return;
            }
            aStep = 0;
            aMark = 1;
            this->m_pState->mode = GAME_MODE_ATTACKING;
            break;
        }

    case GAME_MODE_SCREEN:
        if (this->m_pState->transition != SCREEN_KIND_OVERVIEW)
            return;

        this->m_pState->activeZone = pZone;
        this->mapOn = 0;
        this->m_pState->redrawZone();
        this->m_pState->hideHero = 0;
        this->m_pState->updateViewport();
        this->m_pState->mode = GAME_MODE_IDLE;
        this->present(NULL);
        this->steer = 0;
        this->mapGo = 0;
        break;
    }
}

// ---- @PICK
#include "RUNTIME.H"

// Legacy pickup helper. All-disabled lists leave found uninitialized.
void CDeskcppView::pickUpObjectAt(int dx, int dy, int x, int y)
{
    int count;
    int i;
    int found;
    ZoneHotspot *object;
    int item;
    Tile *tile;

    count = this->m_pState->activeZone->objects.GetSize();
    if (count == 0)
        return;

    for (i = 0; i < count; ++i) {
        object = (ZoneHotspot *)this->m_pState->activeZone->objects.GetAt(i);
        if (object->enabled != 0) {
            switch ((int)object->type) {
            default:
                found = -1;
                break;
            case ZOBJ_QUEST_ITEM:
            case ZOBJ_QUEST_WEAPON:
            case ZOBJ_MAP_ITEM:
            case ZOBJ_ITEM:
            case ZOBJ_WEAPON:
                if (object->x - x == dx && object->y - y == dy)
                    found = i;
                else
                    found = -1;
                break;
            case ZOBJ_DOOR_OUT:
                found = -1;
                break;
            }
            if (found >= 0)
                break;
        }
    }
    if (found < 0)
        return;

    object = (ZoneHotspot *)this->m_pState->activeZone->objects.GetAt(i);
    item = object->param;
    if (item < 0)
        return;

    tile = (Tile *)this->m_pState->resources.GetAt(item);
    if (this->m_pState->activeZone->cell(
            object->x, object->y, 1) == item) {
        this->m_pState->activeZone->setCell(
            object->x, object->y, 1, -1);
        // Original typo: x is supplied for both coordinates.
        this->drawCell(object->x, object->x, -1);
    }
    object->enabled = 0;
    this->drawTile(object->y, object->x, 2, tile);
    this->present(NULL);

    this->itemX = x + dx;
    this->itemY = y + dy;
    this->pickupTileId = item;
    this->pickupHotspot = object;
    this->nStep = 0;
    this->blink = 0;
    this->m_pState->mode = GAME_MODE_PICKUP;
}

// ---- LTACTOR
#include "RUNTIME.H"

void CDeskcppView::redrawActorCell()
{
    CDeskcppDoc *document = this->m_pState;
    // Original multiplies these pixel coordinates again rather than dividing.
    redrawCell(document->actorX * TILE_PIXEL_SIZE, document->actorY * TILE_PIXEL_SIZE);
}

#include "VMOVE.INL"

// ---- KEYDOWN
#include "RUNTIME.H"
#include <stdio.h>
#include "STATDLG.H"
#include "DESKVIEW.H"
#include "RUNTIME.H"

#ifdef _AFXWIN_INLINE
#undef _AFXWIN_INLINE
#endif
#define _AFXWIN_INLINE inline
#ifndef _AFXCOLL_INLINE
#define _AFXCOLL_INLINE inline
#endif

#define KD_STATE (this->m_pState)

void CDeskcppView::OnKeyDown(UINT keyCode, UINT repeatCount, UINT flags)
{
    int movementKey = 0;

    if (GetAsyncKeyState(VK_SHIFT) & KEY_STATE_DOWN_MASK)
        this->shift = 1;
    else
        this->shift = 0;

    switch (keyCode) {
    case VK_SPACE:
    case VK_INSERT:
        if (KD_STATE->mode == GAME_MODE_IDLE) {
            if (KD_STATE->animation == NULL)
                break;
            if (this->moveX != 0 && this->moveY != 0) {
                if ((this->moveX < 0 && this->moveY < 0) ||
                    (this->moveX == 1 && this->moveY < 0)) {
                    this->atkDx = 0;
                    this->atkDy = -1;
                } else if (this->moveX < 0 && this->moveY == 1) {
                    this->atkDx = -1;
                    this->atkDy = 0;
                } else if (this->moveX == 1 && this->moveY == 1) {
                    this->atkDx = 1;
                    this->atkDy = 0;
                }
            } else {
                this->atkDx = this->moveX;
                this->atkDy = this->moveY;
            }
            if (this->atkDx != 0) {
                if (this->atkDx < 0) {
                    if (KD_STATE->actorX < TILE_PIXEL_SIZE)
                        break;
                } else if (this->atkDx > 0) {
                    if ((KD_STATE->activeZone->width - 2) * TILE_PIXEL_SIZE < KD_STATE->actorX)
                        break;
                }
                this->aStep = 0;
                this->aMark = 1;
                KD_STATE->mode = GAME_MODE_ATTACKING;
            } else if (this->atkDy != 0) {
                if (this->atkDy < 0) {
                    if (KD_STATE->actorY < TILE_PIXEL_SIZE)
                        break;
                } else if (this->atkDy > 0) {
                    if ((KD_STATE->activeZone->height - 2) * TILE_PIXEL_SIZE < KD_STATE->actorY)
                        break;
                }
                this->aStep = 0;
                this->aMark = 1;
                KD_STATE->mode = GAME_MODE_ATTACKING;
            }
        } else if (KD_STATE->mode == GAME_MODE_PICKUP) {
            if (this->pickupTileId >= 0 && this->m_bBusy == 0) {
                this->activateTile(
                    (Tile *)KD_STATE->resources[this->pickupTileId]);
                if (KD_STATE->worldCells[KD_STATE->row][KD_STATE->column].rewardTileId >= 0 &&
                    KD_STATE->worldCells[KD_STATE->row][KD_STATE->column].rewardTileId == this->pickupTileId)
                    KD_STATE->worldCells[KD_STATE->row][KD_STATE->column].rewardComplete = 1;
                if (this->pickupHotspot != NULL) {
                    this->pickupHotspot->enabled = 0;
                    KD_STATE->activeZone->setCell(
                        this->itemX, this->itemY, 1, -1);
                }
                this->drawCell(
                    this->itemX, this->itemY, -1);
                this->present(NULL);
                KD_STATE->mode = GAME_MODE_IDLE;
                this->steer = 0;
            }
        }
        break;

    case VK_PRIOR:
    case VK_NEXT:
    case VK_END:
    case VK_HOME:
    case VK_LEFT:
    case VK_UP:
    case VK_RIGHT:
    case VK_DOWN:
        this->m_nMoveKey = keyCode;
        this->kbCtl = 1;
        movementKey = 1;
        break;

    case 'M':
        if (KD_STATE->mode == GAME_MODE_SCREEN && KD_STATE->transition == SCREEN_KIND_OVERVIEW) {
            KD_STATE->activeZone = this->pZone;
            this->mapOn = 0;
            KD_STATE->hideHero = 0;
            KD_STATE->mode = GAME_MODE_IDLE;
            KD_STATE->redrawZone();
            KD_STATE->updateViewport();
            this->present(NULL);
            this->mapGo = 0;
        } else if (KD_STATE->mode == GAME_MODE_IDLE && this->m_bBusy == 0 &&
                   KD_STATE->inventory.GetSize() >= 1 &&
                   ((InventoryEntry *)KD_STATE->inventory[0])->tile ==
                       KD_STATE->resources[TILE_ID_MAP]) {
            CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
            CPalette *oldPalette = dc->SelectPalette(KD_STATE->palette, FALSE);
            this->mapGo = 0;
            this->pZone = KD_STATE->activeZone;
            this->mapOn = 1;
            KD_STATE->drawOverview(
                dc, this->blink, this->mapGo);
            dc->SelectPalette(oldPalette, FALSE);
            ::ReleaseDC(m_hWnd, dc->m_hDC);
            KD_STATE->mode = GAME_MODE_SCREEN;
            KD_STATE->transition = SCREEN_KIND_OVERVIEW;
            this->steer = 0;
        }
        break;

    case VK_F8:
        if (GetAsyncKeyState(VK_CONTROL) & KEY_STATE_DOWN_MASK) {
            CStatusDlg dlg(NULL);
            char valueText[20];
            // Shared with the timer's score display.
            sprintf(valueText, "%d", KD_STATE->findZone(
                KD_STATE->activeZone));
            dlg.m_Zone = valueText;
            sprintf(valueText, "%d", KD_STATE->actorX / TILE_PIXEL_SIZE);
            dlg.m_X = valueText;
            sprintf(valueText, "%d", KD_STATE->actorY / TILE_PIXEL_SIZE);
            dlg.m_Y = valueText;
            sprintf(valueText, "%d", KD_STATE->recordIndex);
            dlg.m_GoalPuzzle = valueText;
            dlg.DoModal();
            this->keySt = 0;
        }
        break;

    default:
        Default();
        break;
    }

    if (movementKey) {
        if (KD_STATE->mode == GAME_MODE_IDLE)
            KD_STATE->mode = GAME_MODE_WALKING;
        this->keyDn = 1;
        if (this->kbCtl == 0) {
            if (this->shift)
                OnMouseMove(MK_SHIFT, this->m_mouse);
            else
                OnMouseMove(0, this->m_mouse);
        }
        OnSetCursor(this, HTCLIENT, 0);
    }
}

#undef KD_STATE

void CDeskcppView::OnKeyUp(UINT key, UINT repeat, UINT flags)
{
    if (GetAsyncKeyState(VK_SHIFT) & KEY_STATE_DOWN_MASK)
        this->shift = 1;
    else
        this->shift = 0;

    this->kbCtl = 0;
    this->keySt = 0;
    this->keyDn = 0;
    this->m_nMoveKey = -1;

    if (this->m_pState->mode == GAME_MODE_WALKING) {
        this->m_pState->mode = GAME_MODE_IDLE;
        this->steer = 0;
    }

    Default();
}

void CDeskcppView::OnDestroy()
{
    ::KillTimer(m_hWnd, IDT_GAME_UPDATE);
    delete m_pScrollBar;
    m_pScrollBar = NULL;
    CView::OnDestroy();
}

// Rotate matching PALETTEENTRY/RGBQUAD banks starting at palette index 160.
// The final two banks advance only on alternate ticks.
void CDeskcppView::cyclePalette()
{
    PALETTEENTRY savedEntry;
    RGBQUAD savedColor;
    CDC *dc;
    CPalette *previousPalette;
    int colorIndex;

    if (this->m_pState->cycleEnabled == 0)
        return;

    savedEntry = this->m_pState->palEntries[160 + 7];
    savedColor = this->m_pState->colors[160 + 7];
    for (colorIndex = 7; colorIndex > 0; --colorIndex) {
        this->m_pState->palEntries[160 + colorIndex] =
            this->m_pState->palEntries[160 + colorIndex - 1];
        this->m_pState->colors[160 + colorIndex] =
            this->m_pState->colors[160 + colorIndex - 1];
    }
    this->m_pState->colors[160 + 0] = savedColor;
    this->m_pState->palEntries[160 + 0] = savedEntry;

    savedEntry = this->m_pState->palEntries[160 + 68];
    savedColor = this->m_pState->colors[160 + 68];
    for (colorIndex = 4; colorIndex > 0; --colorIndex) {
        this->m_pState->palEntries[160 + 64 + colorIndex] =
            this->m_pState->palEntries[160 + 63 + colorIndex];
        this->m_pState->colors[160 + 64 + colorIndex] =
            this->m_pState->colors[160 + 63 + colorIndex];
    }
    this->m_pState->colors[160 + 64] = savedColor;
    this->m_pState->palEntries[160 + 64] = savedEntry;

    savedEntry = this->m_pState->palEntries[160 + 77];
    savedColor = this->m_pState->colors[160 + 77];
    for (colorIndex = 8; colorIndex > 0; --colorIndex) {
        this->m_pState->palEntries[160 + 69 + colorIndex] =
            this->m_pState->palEntries[160 + 68 + colorIndex];
        this->m_pState->colors[160 + 69 + colorIndex] =
            this->m_pState->colors[160 + 68 + colorIndex];
    }
    this->m_pState->colors[160 + 69] = savedColor;
    this->m_pState->palEntries[160 + 69] = savedEntry;

    if (((unsigned int &)this->palCt)++ % 2) {
        savedEntry = this->m_pState->palEntries[160 + 78];
        savedColor = this->m_pState->colors[160 + 78];
        // The observed loop also copies entry 84 before restoring slot 83.
        for (colorIndex = 0; colorIndex < 6; ++colorIndex) {
            this->m_pState->palEntries[160 + 78 + colorIndex] =
                this->m_pState->palEntries[160 + 79 + colorIndex];
            this->m_pState->colors[160 + 78 + colorIndex] =
                this->m_pState->colors[160 + 79 + colorIndex];
        }
        this->m_pState->colors[160 + 83] = savedColor;
        this->m_pState->palEntries[160 + 83] = savedEntry;

        savedEntry = this->m_pState->palEntries[160 + 84];
        this->m_pState->palEntries[160 + 84] =
            this->m_pState->palEntries[160 + 85];
        this->m_pState->palEntries[160 + 85] = savedEntry;

        savedColor = this->m_pState->colors[160 + 84];
        this->m_pState->colors[160 + 84] =
            this->m_pState->colors[160 + 85];
        this->m_pState->colors[160 + 85] = savedColor;
    }

    this->m_pState->bitmap->setColors(160, 86,
        this->m_pState->colors + 160);
    dc = GetDC();
    previousPalette = dc->SelectPalette(this->m_pState->palette, FALSE);
    this->m_pState->palette->AnimatePalette(
        160, 86, this->m_pState->palEntries + 160);
    dc->RealizePalette();
    dc->SelectPalette(previousPalette, FALSE);
    ReleaseDC(dc);
}

// ---- GOTODLG
#include <afxwin.h>

/////////////////////////////////////////////////////////////////////////////
// CGotoZoneDlg dialog ("Cheat! Go To Zone...")

CGotoZoneDlg::CGotoZoneDlg(CWnd* pParent)
	: CDialog(CGotoZoneDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CGotoZoneDlg)
	m_nZone = 0;
	//}}AFX_DATA_INIT
}

void CGotoZoneDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CGotoZoneDlg)
	DDX_Text(pDX, IDC_GOTO_ZONE, m_nZone);
	DDV_MinMaxInt(pDX, m_nZone, 0, 999);
	//}}AFX_DATA_MAP
}

AFX_MSGMAP* CGotoZoneDlg::GetMessageMap() const
    { return &CGotoZoneDlg::messageMap; }
AFX_MSGMAP AFXAPP_DATA CGotoZoneDlg::messageMap =
    { &(CDialog::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &CDeskcppView::sharedMessageTables.gotoZone[0] };

// ---- VIEWVSCR
#include <afxwin.h>
#include "SCROLL.H"
#include "DESKVIEW.H"

// sub_2CB56: CDeskcppView::OnVScroll (WM_VSCROLL). Forwards to the scroll-bar
// child at view+20 when present, otherwise to the base-class handler.
void CDeskcppView::OnVScroll(UINT code, UINT position, CScrollBar *scrollBar)
{
    if (m_pScrollBar != NULL) {
        m_pScrollBar->relayVScroll(code, position, scrollBar);
        return;
    }
    CView::OnVScroll(code, position, scrollBar);
}

// ---- QUITGAME
#include "RUNTIME.H"

void CDeskcppView::confirmQuit()
{
    if (this->m_pState->mode == GAME_MODE_DRAGGING) {
        this->bDrag = 0;
        this->prepareDragImage(1);
        this->iDrag = -1;
        this->m_nDragY = -1;
        this->m_nDragX = -1;
        this->m_pState->mode = GAME_MODE_IDLE;
        this->drawInformation(NULL);
    }

    if (AfxMessageBox(IDS_MSG_CONFIRM_QUIT, MB_YESNO, 0) == IDYES) {
        this->m_pState->OnCloseDocument();
        CWinApp *app = afxCurrentWinApp;
        if (this->m_pState->musicEnabled)
            app->WriteProfileInt("OPTIONS", "MIDILoad", 1);
        PostQuitMessage(0);
    }
}

// ---- APPEXIT
#include "RUNTIME.H"

// sub_2CC3E: CDeskcppView ID_APP_EXIT (E141h, AfxSig_vv) handler.
void CDeskcppView::OnAppExit()
{
    this->confirmQuit();
}

// ---- OPTDIFF
#include <afxwin.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "GAME.H"
#include "DIFFDLG.H"
#include "SPEEDDLG.H"

// sub_2CC4E: CDeskcppView command 8005h (AfxSig_vv), "Difficulty..." box.
void CDeskcppView::OnOptionsDifficulty()
{
    CDifficultyDlg difficultyDlg(this);

    m_bBusy = TRUE;
    int savedMode = m_pState->mode;
    m_pState->mode = GAME_MODE_SUSPENDED;
    difficultyDlg.m_nDifficulty = m_pState->difficulty;
    if (difficultyDlg.DoModal() == IDOK)
        m_pState->difficulty = difficultyDlg.m_nDifficulty;
    m_pState->mode = savedMode;
    m_bBusy = FALSE;
}

// sub_2CCCC: CDeskcppView command 8002h, "Pause" toggle.
void CDeskcppView::OnOptionsPause()
{
    if (m_pState->mode != GAME_MODE_SUSPENDED) {
        sMode = m_pState->mode;
        m_pState->mode = GAME_MODE_SUSPENDED;
    } else {
        m_pState->mode = sMode;
        sMode = GAME_MODE_IDLE;
    }
}

void CDeskcppView::OnUpdateOptionsPause(CCmdUI *ui)
{
    switch (m_pState->mode) {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_SCREEN:
    case GAME_MODE_PICKUP:
        ui->Enable(FALSE);
        break;
    default:
        ui->Enable(TRUE);
        break;
    }

    ui->SetCheck(m_pState->mode == GAME_MODE_SUSPENDED);
}

// sub_2CD7C: CDeskcppView command 800Ch, "Game speed..." box.
void CDeskcppView::OnOptionsSpeed()
{
    CSpeedDlg speedDlg(this);

    speedDlg.m_nSpeed = 186 - m_nGameSpeed;
    if (speedDlg.m_nSpeed < 1)
        speedDlg.m_nSpeed = 1;
    if (speedDlg.m_nSpeed > 90)
        speedDlg.m_nSpeed = 90;
    if (speedDlg.DoModal() == IDOK)
    {
        m_nGameSpeed = 186 - speedDlg.m_nSpeed;
        if (m_nGameSpeed > 185)
            m_nGameSpeed = 185;
        if (m_nGameSpeed < 96)
            m_nGameSpeed = 96;
        m_pState->gameSpeed = m_nGameSpeed;
        ::KillTimer(m_hWnd, IDT_GAME_UPDATE);
        m_nTimer = SetTimer(IDT_GAME_UPDATE, m_nGameSpeed, NULL);
    }
}

// Command UI: speed
#include "RENDER.H"

void CDeskcppView::OnUpdateOptionsSpeed(CCmdUI *ui)
{
    switch (m_pState->mode) {
    default:
        if (m_bBusy == 0)
            ui->Enable(TRUE);
        else
            ui->Enable(FALSE);
        break;
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_ATTACKING:
    case GAME_MODE_WORLD_START:
        ui->Enable(FALSE);
        break;
    }
}

// ---- OPTWORLD
#include <afxwin.h>
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include "WORLDDLG.H"

// sub_2CE9A: CDeskcppView command 800Dh, "World size..." box.
void CDeskcppView::OnOptionsWorldSize()
{
    CWorldSizeDlg worldSizeDlg(this);

    worldSizeDlg.m_nWorldSize = m_pState->worldSize;
    if (worldSizeDlg.DoModal() == IDOK)
        m_pState->worldSize = worldSizeDlg.m_nWorldSize;
}

// Command UI: world size
#include "RENDER.H"

void CDeskcppView::OnUpdateOptionsWorldSize(CCmdUI *ui)
{
    switch (m_pState->mode)
    {
    default:
        if (m_bBusy == 0)
            ui->Enable(TRUE);
        else
            ui->Enable(FALSE);
        break;

    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_ATTACKING:
    case GAME_MODE_WORLD_START:
        ui->Enable(FALSE);
        break;
    }
}

// Command UI: difficulty
#include "RENDER.H"

void CDeskcppView::OnUpdateOptionsDifficulty(CCmdUI *ui)
{
    switch (m_pState->mode)
    {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_ATTACKING:
    case GAME_MODE_WORLD_START:
        ui->Enable(FALSE);
        break;

    default:
        if (m_bBusy == 0)
            ui->Enable(TRUE);
        else
            ui->Enable(FALSE);
        break;
    }
}
