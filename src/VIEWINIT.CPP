// One-time setup; later initial-update notifications reuse the view's resources.

#include "RESOURCE.H"
#include <afxwin.h>
#include "WINGAPI.H"
#include "DESKVIEW.H"
#include "DESKDOC.H"
#include "SCROLL.H"
#include "RUNTIME.H"

#define IDC_MOVE_WEST       0x6A
#define IDC_MOVE_EAST       0x6B
#define IDC_MOVE_NORTHWEST  0x71
#define IDC_MOVE_SOUTHWEST  0x73
#define IDC_MOVE_NORTH      0x6C
#define IDC_MOVE_NORTHEAST  0x72
#define IDC_MOVE_SOUTHEAST  0x74
#define IDC_MOVE_SOUTH      0x6D
#define IDC_MOVE_NEUTRAL    0x76
#define IDC_PICKUP          0xC2

void CDeskcppView::OnInitialUpdate()
{
    if (m_nInitialUpdateCount == 0)
    {
        CWinApp* pApp = AfxGetApp();
        m_hCursors[CURSOR_MOVE_WEST] = pApp->LoadCursor(IDC_MOVE_WEST);
        m_hCursors[CURSOR_MOVE_EAST] = pApp->LoadCursor(IDC_MOVE_EAST);
        m_hCursors[CURSOR_ARROW] = pApp->LoadStandardCursor(IDC_ARROW);
        m_hCursors[CURSOR_MOVE_NORTHWEST] = pApp->LoadCursor(IDC_MOVE_NORTHWEST);
        m_hCursors[CURSOR_MOVE_SOUTHWEST] = pApp->LoadCursor(IDC_MOVE_SOUTHWEST);
        m_hCursors[CURSOR_MOVE_NORTH] = pApp->LoadCursor(IDC_MOVE_NORTH);
        m_hCursors[CURSOR_MOVE_NORTHEAST] = pApp->LoadCursor(IDC_MOVE_NORTHEAST);
        m_hCursors[CURSOR_MOVE_SOUTHEAST] = pApp->LoadCursor(IDC_MOVE_SOUTHEAST);
        m_hCursors[CURSOR_MOVE_SOUTH] = pApp->LoadCursor(IDC_MOVE_SOUTH);
        m_hCursors[CURSOR_MOVE_NEUTRAL] = pApp->LoadCursor(IDC_MOVE_NEUTRAL);
        m_hCursors[CURSOR_PICKUP] = pApp->LoadCursor(IDC_PICKUP);
        unused = 1;
        moveX = moveY = 0;
        shift = 0;
        mapOn = 0;
        exits = 0;
        aMark = 0;
        pDrag = NULL;
        bDrag = 0;
        m_nDragX = m_nDragY = -1;
        unusedInit = 0;
        blink = 0;
        m_pState = GetDocument();
        m_nGameSpeed = m_pState->gameSpeed;

        TRY
        {
            m_pScrollBar = new CDeskScrollBar(this, m_pState->scrollRc);
        }
        CATCH_ALL(e)
        {
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL

        m_nTimer = SetTimer(IDT_GAME_UPDATE, m_nGameSpeed, NULL);
        inMov = 0;

        TRY
        {
            pIcon = new GameBitmapSurface(TILE_PIXEL_SIZE, TILE_PIXEL_SIZE);
        }
        CATCH_ALL(e)
        {
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL

        if (pIcon != NULL)
            pIcon->setColors(0, DIB_COLOR_COUNT,
                m_pState->colors);
        walkF = 0;
        steer = 0;
        keyDn = 0;
        m_nInitialUpdateCount++;
        noEvt = 0;
    }
}
