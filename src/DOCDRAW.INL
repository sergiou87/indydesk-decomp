// Startup bitmap, overview, viewport, audio menus, and new-world UI.
// Included by DESKDOC.CPP in translation-unit order.

#include "RESOURCE.H"
void CDeskcppDoc::selectInitialZone()
{
    int count = zones.GetSize();
    for (int index = 0; index < count; ++index)
    {
        Zone *zone = (Zone *)zones[index];
        if (zone->type == ZONE_TYPE_LOADING)
        {
            activeZone = zone;
            this->redrawZone();
            return;
        }
    }
}

// Read 288 rows into the 576-byte-stride DIB; huge arithmetic crosses segments.
void CDeskcppDoc::readBitmapRows(CFile *file)
{
    if (!bitmap) {
        file->Seek(VIEWPORT_SIZE_LONG * VIEWPORT_SIZE, CFile::current);
        return;
    }

    unsigned char __huge *destination =
        bitmap->dibPixels();
    int remaining = VIEWPORT_SIZE;
    do {
        file->Read(destination, VIEWPORT_SIZE);
        destination += ZONE_BITMAP_SIZE;
    } while (--remaining);
}

int CDeskcppDoc::findZone(Zone *zone)
{
    int i;
    int count = this->zones.GetSize();
    for (i = 0; i < count; ++i) {
        if (this->zones[i] == zone)
            return i;
    }
    return -1;
}

void CDeskcppDoc::drawOverview(CDC *dc, int highlight, int mapMode)
{
    DRAW_BITMAP->clear(0x4C);

    for (int i = 1; i < MAP_ICON_BASE_COUNT; ++i) {
        if (this->overviewSprites[i] == 0)
            this->overviewSprites[i] = this->overviewSprites[MAP_ICON_PLAIN];
    }

    int row = 0;
    int pixelY = MAP_MARGIN;
    do {
        int column = 0;
        int pixelX = MAP_MARGIN;
        do {
            int index = this->mapDisplay(column, row, mapMode);
            if (index >= 0) {
                DRAW_BITMAP->copyPixels(
                    this->overviewSprites[index]->pixels,
                    MAP_CELL_SIZE, MAP_CELL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);

                if (this->column == column &&
                    this->row == row && highlight != 0) {
                    DRAW_BITMAP->copyTransparent(
                        this->overviewSprites[MAP_ICON_PLAYER]->pixels,
                        TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
                }
            }
            ++column;
            pixelX += MAP_CELL_SIZE;
        } while (pixelX < MAP_DRAW_LIMIT);
        ++row;
        pixelY += MAP_CELL_SIZE;
    } while (pixelY < MAP_DRAW_LIMIT);

    DRAW_BITMAP->blitTo(dc, this->playRect.left, this->playRect.top, VIEWPORT_SIZE, VIEWPORT_SIZE, 0, 0);
}

#undef DRAW_BITMAP

void CDeskcppDoc::updateViewport()
{
    if (activeZone->width == SCREEN_GRID_SIZE) {
        viewport.left = 0;
        viewport.top = 0;
        viewport.right = VIEWPORT_SIZE;
        viewport.bottom = VIEWPORT_SIZE;
    } else {
        if (actorX <= 128)
            viewport.left = 0;
        else if (actorX > 416)
            viewport.left = VIEWPORT_SIZE;
        else
            viewport.left = actorX - 128;

        if (actorY <= 128)
            viewport.top = 0;
        else if (actorY > 416)
            viewport.top = VIEWPORT_SIZE;
        else
            viewport.top = actorY - 128;

        viewport.right = viewport.left + VIEWPORT_SIZE;
        viewport.bottom = viewport.top + VIEWPORT_SIZE;
    }
}

// Draw successive one-pixel strokes, restoring the caller's selected pen.
void CDeskcppDoc::drawBevel(CDC *dc, const RECT *bounds, int style, int thickness)
{
    COLORREF shadow = ::GetSysColor(COLOR_BTNSHADOW);
    COLORREF highlight = ::GetSysColor(COLOR_BTNHIGHLIGHT);
    CPen *bottomRight;
    CPen *topLeft;

    if (style != 1)
    {
        bottomRight = ::new CPen(PS_SOLID, 1, highlight);
        topLeft = ::new CPen(PS_SOLID, 1, shadow);
    }
    else
    {
        bottomRight = ::new CPen(PS_SOLID, 1, shadow);
        topLeft = ::new CPen(PS_SOLID, 1, highlight);
    }

    int x1 = bounds->left;
    int y1 = bounds->top;
    int x2 = bounds->right;
    int y2 = bounds->top;
    CPen *previous = dc->SelectObject(topLeft);
    int i;

    for (i = 0; i < thickness; ++i)
    {
        dc->MoveTo(x1, y1);
        dc->LineTo(x2, y2);
        ++y1;
        ++y2;
        --x2;
    }

    x1 = bounds->left;
    y1 = bounds->top;
    x2 = bounds->left;
    y2 = bounds->bottom - 1;
    for (i = 0; i < thickness; ++i)
    {
        dc->MoveTo(x1, y1);
        dc->LineTo(x2, y2);
        ++x1;
        ++x2;
        --y2;
    }

    dc->SelectObject(bottomRight);
    x1 = bounds->left;
    y1 = bounds->bottom - 1;
    x2 = bounds->right;
    y2 = bounds->bottom - 1;
    for (i = 0; i < thickness; ++i)
    {
        dc->MoveTo(x1, y1);
        dc->LineTo(x2, y2);
        ++x1;
        --y1;
        --y2;
    }

    x1 = bounds->right - 1;
    y1 = bounds->bottom - 1;
    x2 = bounds->right - 1;
    y2 = bounds->top;
    for (i = 0; i < thickness; ++i)
    {
        dc->MoveTo(x1, y1);
        dc->LineTo(x2, y2);
        --x1;
        --x2;
        ++y2;
    }

    dc->SelectObject(previous);
    delete bottomRight;
    delete topLeft;
}

// Document sound/music menu handlers.

#include "DESKVIEW.H"

void CDeskcppDoc::OnSound()
{
    soundEnabled = !soundEnabled;
    POSITION pos = GetFirstViewPosition();
    CView *view = GetNextView(pos);
    if (view != NULL && soundEnabled &&
        ((CDeskcppView *)view)->m_hWaveMix == 0)
        ((CDeskcppView *)view)->initializeAudio();
}

void CDeskcppDoc::OnUpdateSound(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(soundEnabled);
}

void CDeskcppDoc::OnMusic()
{
    musicEnabled = !musicEnabled;
    if (!musicEnabled) {
        POSITION pos = GetFirstViewPosition();
        CView *view = GetNextView(pos);
        if (view != NULL)
            ((CDeskcppView *)view)->stopMusic();
    }
}

void CDeskcppDoc::OnUpdateMusic(CCmdUI* pCmdUI)
{
    pCmdUI->SetCheck(musicEnabled);
}

unsigned long CDeskcppDoc::randomPackedValue()
{
    unsigned long firstDraw, secondDraw, thirdDraw, fourthDraw;
    // Retained byte-packing scratch; final packing below uses the scalar draws.
    union {
        unsigned long value;
        unsigned char bytes[4];
    } result;
    POINT cursorPosition;

    result.value = 0;
    GetCursorPos(&cursorPosition);
    srand((unsigned int)(time(NULL) + clock()));

    firstDraw = rand();
    secondDraw = rand();
    thirdDraw = rand();
    fourthDraw = rand();

    switch (rand() % 3) {
    case 0:
        secondDraw <<= 8;
        secondDraw &= 0x0000FFFFUL;
        thirdDraw <<= 16;
        thirdDraw &= 0x00FF0000UL;
        fourthDraw <<= 24;
        fourthDraw &= 0xFF000000UL;
        break;
    case 1:
        thirdDraw <<= 8;
        thirdDraw &= 0x0000FFFFUL;
        fourthDraw <<= 16;
        fourthDraw &= 0x00FF0000UL;
        secondDraw <<= 24;
        secondDraw &= 0xFF000000UL;
        break;
    case 2:
        fourthDraw <<= 8;
        fourthDraw &= 0x0000FFFFUL;
        secondDraw <<= 16;
        secondDraw &= 0x00FF0000UL;
        thirdDraw <<= 24;
        thirdDraw &= 0xFF000000UL;
        break;
    }

    // Original first draw is unmasked and can overlap the following byte.
    return fourthDraw | thirdDraw | secondDraw | firstDraw;
}

// "New World" command: builds a fresh world behind a wait box.
void CDeskcppDoc::OnNewWorld()
{
    int answer;

    if (noPrompt == 0 && result == 0)
        answer = AfxMessageBox(IDS_MSG_CONFIRM_NEW_WORLD, MB_YESNO, 0);
    else
        answer = IDYES;

    if (answer == IDYES)
    {
        unsigned long newSeed = this->randomPackedValue();
        CWaitDlg* waitDlg = new CWaitDlg(AfxGetApp()->m_pMainWnd);
        CString progressText;
        progressText.LoadString(IDS_STATUS_BUILDING_WORLD);
        if (waitDlg != NULL)
            waitDlg->SetText(progressText, 1);

        AfxGetApp()->DoWaitCursor(1);
        int worldCreated = this->resetWorld(newSeed, 0);
        AfxGetApp()->DoWaitCursor(-1);

        if (waitDlg != NULL)
        {
            waitDlg->Close();
            delete waitDlg;
        }

        if (!worldCreated)
        {
            CString message;
            message.LoadString(IDS_MSG_UNRECOVERABLE_ERROR);
            mode = GAME_MODE_FATAL_ERROR;
            OnCloseDocument();
            ::FatalAppExit(0, message);
        }
    }
}
