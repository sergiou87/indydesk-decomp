// mainfrm.cpp : implementation of the CMainFrame class
//

#include "MAINFRM.H"
#include "RUNTIME.H"

#define FRAME_CLIENT_WIDTH   509
#define FRAME_CLIENT_HEIGHT  314

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
    //{{AFX_MSG_MAP(CMainFrame)
    ON_WM_GETMINMAXINFO()
    ON_WM_SIZE()
    ON_WM_CREATE()
    ON_WM_PALETTECHANGED()
    ON_WM_PALETTEISCHANGING()
    ON_WM_QUERYNEWPALETTE()
    ON_WM_ACTIVATE()
    ON_WM_SHOWWINDOW()
    ON_WM_SYSCOMMAND()
    ON_WM_QUERYENDSESSION()
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

// Document declarations must follow the MFC maps to preserve VC1.52 data order.
#include "DESKDOC.H"
#include "DESKVIEW.H"

CMainFrame::CMainFrame()
{
    m_nSavedMode = -1;
}

CMainFrame::~CMainFrame()
{
    CDC* pDC = GetDC();
    pDC->RealizePalette();
    ReleaseDC(pDC);
}

void CMainFrame::OnSysCommand(UINT commandId, LPARAM lParam)
{
    CDeskcppView *pView = (CDeskcppView *)GetActiveView();
    switch (commandId & 0xFFF0U) {
    case SC_MINIMIZE:
        pView->m_bBusy = TRUE;
        CFrameWnd::OnSysCommand(commandId, lParam);
        break;
    case SC_MAXIMIZE:
    case SC_RESTORE:
        pView->m_bBusy = FALSE;
        CFrameWnd::OnSysCommand(commandId, lParam);
        break;
    case SC_CLOSE:
        if (pView->m_pState->mode != GAME_MODE_FATAL_ERROR)
            ((CDeskcppView *)pView)->confirmQuit();
        else
            CFrameWnd::OnSysCommand(commandId, lParam);
        break;
    default:
        CFrameWnd::OnSysCommand(commandId, lParam);
        break;
    }
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
    int windowWidth, windowHeight, screenCenterX;
    RECT windowRect;
    BOOL canCreate = CFrameWnd::PreCreateWindow(cs);
    windowWidth = FRAME_CLIENT_WIDTH + GetSystemMetrics(SM_CXDLGFRAME) * 2;
    windowHeight = FRAME_CLIENT_HEIGHT + GetSystemMetrics(SM_CYDLGFRAME) * 2
       + GetSystemMetrics(SM_CYCAPTION) + GetSystemMetrics(SM_CYMENU);
    windowRect.right = windowWidth;
    windowRect.bottom = windowHeight;
    windowRect.left = windowRect.top = 0;
    screenCenterX = GetSystemMetrics(SM_CXSCREEN) / 2;
    // Original placement offsets the origin, without subtracting half the size.
    ::OffsetRect(&windowRect, screenCenterX, GetSystemMetrics(SM_CYSCREEN) / 2);
    cs.x = windowRect.left;
    cs.y = windowRect.top;
    cs.cx = windowRect.right - windowRect.left;
    cs.cy = windowRect.bottom - windowRect.top;
    cs.style = WS_VISIBLE | WS_MAXIMIZE | WS_SYSMENU | WS_MINIMIZEBOX;
    return canCreate;
}

void CMainFrame::OnGetMinMaxInfo(MINMAXINFO *pMinMaxInfo)
{
    Default();
    pMinMaxInfo->ptMaxSize.x = FRAME_CLIENT_WIDTH;
    pMinMaxInfo->ptMaxSize.y = FRAME_CLIENT_HEIGHT;
    pMinMaxInfo->ptMaxSize.y += GetSystemMetrics(SM_CYCAPTION);
    pMinMaxInfo->ptMaxSize.y += GetSystemMetrics(SM_CYMENU);
    pMinMaxInfo->ptMaxTrackSize.x = pMinMaxInfo->ptMaxSize.x;
    pMinMaxInfo->ptMaxTrackSize.y = pMinMaxInfo->ptMaxSize.y;
}

void CMainFrame::OnSize(UINT nType, int cx, int cy)
{
    CFrameWnd::OnSize(nType, cx, cy);
}

int CMainFrame::OnCreate(LPCREATESTRUCT pCreateInfo)
{
    if (CFrameWnd::OnCreate(pCreateInfo) == -1)
        return -1;
    return 0;
}

BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT pCreateInfo, CCreateContext* pContext)
{
    CDeskcppDoc* pDoc = (CDeskcppDoc*)GetActiveDocument();
    if (pDoc != NULL) {
        CDC* pDC = GetDC();
        m_pOldPalette = pDC->SelectPalette(
            pDoc->palette, FALSE);
        pDC->RealizePalette();
        pDC->SelectPalette(m_pOldPalette, FALSE);
        ReleaseDC(pDC);
    }
    return CFrameWnd::OnCreateClient(pCreateInfo, pContext);
}

void CMainFrame::OnPaletteChanged(CWnd* pFocusWnd)
{
    CDeskcppDoc* pDoc = (CDeskcppDoc*)GetActiveDocument();
    if (pDoc == NULL)
        return;
    CDC* pDC = GetDC();
    CPalette* pOldPalette;
    if (pFocusWnd != this)
        pOldPalette = pDC->SelectPalette(pDoc->palette, TRUE);
    else
        pOldPalette = pDC->SelectPalette(pDoc->palette, FALSE);
    pDC->RealizePalette();
    pDC->SelectPalette(pOldPalette, FALSE);
    ReleaseDC(pDC);
}

void CMainFrame::OnPaletteIsChanging(CWnd* pRealizeWnd)
{
    Default();
    CDeskcppDoc* pDoc = (CDeskcppDoc*)GetActiveDocument();
    if (pDoc != NULL) {
        CDC* pDC = GetDC();
        CPalette* pOldPalette;
        if (pRealizeWnd != this)
            pOldPalette = pDC->SelectPalette(pDoc->palette, TRUE);
        else
            pOldPalette = pDC->SelectPalette(pDoc->palette, FALSE);
        pDC->RealizePalette();
        pDC->SelectPalette(pOldPalette, FALSE);
        ReleaseDC(pDC);
    }
}

BOOL CMainFrame::OnQueryNewPalette()
{
    CDeskcppDoc* pDoc = (CDeskcppDoc*)GetActiveDocument();
    if (pDoc == NULL)
        return FALSE;
    CDC* pDC = GetDC();
    CPalette* pOldPalette = pDC->SelectPalette(
        pDoc->palette, FALSE);
    pDC->RealizePalette();
    pDC->SelectPalette(pOldPalette, FALSE);
    ReleaseDC(pDC);
    return TRUE;
}

void CMainFrame::OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized)
{
    CDeskcppView *pView = (CDeskcppView *)GetActiveView();

    if (nState == WA_INACTIVE) {
        if (pView != NULL) {
            switch (pView->m_pState->mode) {
            default:
                m_nSavedMode = -1;
                break;
            case GAME_MODE_SUSPENDED:
            case GAME_MODE_SCRIPT:
            case GAME_MODE_WALKING:
            case GAME_MODE_IDLE:
            case GAME_MODE_DIALOG:
            case GAME_MODE_ZONE_TRANSITION:
            case GAME_MODE_SCREEN:
            case GAME_MODE_ATTACKING:
            case GAME_MODE_PICKUP:
            case GAME_MODE_WORLD_START:
                m_nSavedMode = pView->m_pState->mode;
                pView->m_pState->mode = GAME_MODE_SUSPENDED;
                break;
            case GAME_MODE_DRAGGING:
                // Cancel the drag before suspending; resume with the actor idle.
                m_nSavedMode = GAME_MODE_IDLE;
                pView->bDrag = 0;
                ((CDeskcppView *)pView)->prepareDragImage(0);
                ((CDeskcppView *)pView)->prepareDragImage(1);
                pView->iDrag = -1;
                ((CDeskcppView *)pView)->drawInformation(NULL);
                pView->m_pState->mode = GAME_MODE_SUSPENDED;
                break;
            }
        }
    } else if (pView != NULL
            && pView->m_pState->mode == GAME_MODE_SUSPENDED
            && m_nSavedMode >= 0) {
        pView->m_pState->mode = m_nSavedMode;
    }

    if (::IsIconic(m_hWnd)) {
        if (pView != NULL) {
            pView->m_bBusy = TRUE;
            if (pView->m_pState->mode != GAME_MODE_DIALOG && pView->m_hWaveMix)
                WaveMixActivate(pView->m_hWaveMix, FALSE);
        }
    } else if (nState != WA_INACTIVE && pView != NULL) {
        pView->m_bBusy = FALSE;
        if (pView->m_pState->mode != GAME_MODE_DIALOG && pView->m_hWaveMix)
            WaveMixActivate(pView->m_hWaveMix, TRUE);
    }

    CFrameWnd::OnActivate(nState, pWndOther, bMinimized);
}

void CMainFrame::OnShowWindow(BOOL bShow, UINT nStatus)
{
    if (nStatus == 0)
        CenterWindow();
    Default();
}

BOOL CMainFrame::OnQueryEndSession()
{
    CView* pView = GetActiveView();
    if (((CDeskcppView *)pView)->m_pState->mode != GAME_MODE_FATAL_ERROR)
        ((CDeskcppView *)pView)->confirmQuit();
    // Original handler vetoes shutdown even after the quit prompt.
    return FALSE;
}
