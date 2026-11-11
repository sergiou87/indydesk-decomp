// Speech bubble dialog with its three bitmap buttons, plus the small
// "please wait", difficulty, speed and world size dialogs.
#include <afxwin.h>
// These interface declarations preserve VC1.52's release vtable order.
class CSpeechUpBt;
class CSpeedDlg;
class CButton;
class CSpeechDnBt;
class CSpeechOkBt;
class CDifficultyDlg;
class CSpeechDlg;
class CWorldSizeDlg;
class CBitmapButton;
class CWaitDlg;

#include <afxext.h>
#include "SPEECHDN.H"
#include "WORLDDLG.H"
#include "RENDER.H"
#include "SPEECHUP.H"
#include "SPEECHOK.H"
#include "WAITDLG.H"
#include "DIFFDLG.H"
#include "WINGAPI.H"
#include "SPEEDDLG.H"
#include "SPEECH.H"
#include "RESOURCE.H"

#define IDC_SPEECH_TEXT       0x70
#define IDC_SPEECH_ACCEPT     0x71
#define IDC_SPEECH_UP         0x73
#define IDC_SPEECH_DOWN       0x72
#define IDC_WAIT_TEXT         0x80
#define IDC_DIFFICULTY        103
#define IDC_GAME_SPEED        143
#define IDC_WORLD_SIZE        144
#define MAX_SPEECH_LINES      5
#define BUTTON_STATE_PUSHED   0x0004



// Independent code-backed arrays preserve both storage and relocation order.
struct SpeechMessageTables {
#if _SPANISH
#pragma code_seg("SPEECH_UP_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEECH_UP_MAP_TEXT")) up[];
#pragma code_seg("WAIT_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("WAIT_MAP_TEXT")) wait[];
#pragma code_seg("SPEECH_DOWN_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEECH_DOWN_MAP_TEXT")) down[];
#pragma code_seg("SPEECH_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEECH_MAP_TEXT")) speech[];
#pragma code_seg("WORLD_SIZE_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("WORLD_SIZE_MAP_TEXT")) world[];
#pragma code_seg("SPEED_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEED_MAP_TEXT")) speed[];
#pragma code_seg("DIFFICULTY_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("DIFFICULTY_MAP_TEXT")) difficulty[];
#pragma code_seg("SPEECH_OK_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEECH_OK_MAP_TEXT")) ok[];
#else
#pragma code_seg("SPEED_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEED_MAP_TEXT")) speed[];
#pragma code_seg("DIFFICULTY_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("DIFFICULTY_MAP_TEXT")) difficulty[];
#pragma code_seg("SPEECH_OK_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEECH_OK_MAP_TEXT")) ok[];
#pragma code_seg("SPEECH_UP_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEECH_UP_MAP_TEXT")) up[];
#pragma code_seg("WAIT_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("WAIT_MAP_TEXT")) wait[];
#pragma code_seg("SPEECH_DOWN_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEECH_DOWN_MAP_TEXT")) down[];
#pragma code_seg("SPEECH_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("SPEECH_MAP_TEXT")) speech[];
#pragma code_seg("WORLD_SIZE_MAP_TEXT")
    static AFX_MSGMAP_ENTRY __based(__segname("WORLD_SIZE_MAP_TEXT")) world[];
#endif
};
#pragma code_seg()


AFX_MSGMAP* CSpeechDlg::GetMessageMap() const
    { return &CSpeechDlg::messageMap; }
AFX_MSGMAP AFXAPP_DATA CSpeechDlg::messageMap =
    { &(CDialog::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &(SpeechMessageTables::speech) };

#pragma code_seg("SPEECH_MAP_TEXT")
AFX_MSGMAP_ENTRY __based(__segname("SPEECH_MAP_TEXT")) SpeechMessageTables::speech[] =
{
    { EN_SETFOCUS, IDC_SPEECH_TEXT, AfxSig_vv, (AFX_PMSG)&CSpeechDlg::OnSetfocusText },
    { WM_CTLCOLOR, 0, AfxSig_hDWw,
      (AFX_PMSG)(AFX_PMSGW)
        (HBRUSH (AFX_MSG_CALL CWnd::*)(CDC*, CWnd*, UINT))
          &CSpeechDlg::OnCtlColor },
    { WM_PAINT, 0, AfxSig_vv,
      (AFX_PMSG)(AFX_PMSGW)(void (AFX_MSG_CALL CWnd::*)(void))
        &CSpeechDlg::OnPaint },
    { BN_CLICKED, IDC_SPEECH_ACCEPT, AfxSig_vv, (AFX_PMSG)&CSpeechDlg::OnAccept },
    { BN_CLICKED, IDC_SPEECH_UP, AfxSig_vv, (AFX_PMSG)&CSpeechDlg::OnUp },
    { BN_CLICKED, IDC_SPEECH_DOWN, AfxSig_vv, (AFX_PMSG)&CSpeechDlg::OnDown },
    { WM_TIMER, 0, AfxSig_vw,
      (AFX_PMSG)(AFX_PMSGW)(void (AFX_MSG_CALL CWnd::*)(UINT))
        &CSpeechDlg::OnTimer },
    { WM_KEYDOWN, 0, AfxSig_vwww,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, UINT, UINT))
          &CSpeechDlg::OnKeyDown },
    { WM_ACTIVATE, 0, AfxSig_vwWb,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, CWnd*, BOOL))
          &CSpeechDlg::OnActivate },
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
};
#pragma code_seg()


AFX_MSGMAP* CSpeechOkBt::GetMessageMap() const
    { return &CSpeechOkBt::messageMap; }
AFX_MSGMAP AFXAPP_DATA CSpeechOkBt::messageMap =
    { &(CBitmapButton::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &(SpeechMessageTables::ok) };

#pragma code_seg("SPEECH_OK_MAP_TEXT")
AFX_MSGMAP_ENTRY __based(__segname("SPEECH_OK_MAP_TEXT")) SpeechMessageTables::ok[] =
{
    { WM_KEYDOWN, 0, AfxSig_vwww,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, UINT, UINT))
          &CSpeechOkBt::OnKeyDown },
    { WM_GETDLGCODE, 0, AfxSig_wv,
      (AFX_PMSG)(AFX_PMSGW)(UINT (AFX_MSG_CALL CWnd::*)(void))
        &CSpeechOkBt::OnGetDlgCode },
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
};
#pragma code_seg()


AFX_MSGMAP* CSpeechUpBt::GetMessageMap() const
    { return &CSpeechUpBt::messageMap; }
AFX_MSGMAP AFXAPP_DATA CSpeechUpBt::messageMap =
    { &(CBitmapButton::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &(SpeechMessageTables::up) };

#pragma code_seg("SPEECH_UP_MAP_TEXT")
AFX_MSGMAP_ENTRY __based(__segname("SPEECH_UP_MAP_TEXT")) SpeechMessageTables::up[] =
{
    { WM_KEYDOWN, 0, AfxSig_vwww,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, UINT, UINT))
          &CSpeechUpBt::OnKeyDown },
    { WM_GETDLGCODE, 0, AfxSig_wv,
      (AFX_PMSG)(AFX_PMSGW)(UINT (AFX_MSG_CALL CWnd::*)(void))
        &CSpeechUpBt::OnGetDlgCode },
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
};
#pragma code_seg()


AFX_MSGMAP* CSpeechDnBt::GetMessageMap() const
    { return &CSpeechDnBt::messageMap; }
AFX_MSGMAP AFXAPP_DATA CSpeechDnBt::messageMap =
    { &(CBitmapButton::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &(SpeechMessageTables::down) };

#pragma code_seg("SPEECH_DOWN_MAP_TEXT")
AFX_MSGMAP_ENTRY __based(__segname("SPEECH_DOWN_MAP_TEXT")) SpeechMessageTables::down[] =
{
    { WM_KEYDOWN, 0, AfxSig_vwww,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, UINT, UINT))
          &CSpeechDnBt::OnKeyDown },
    { WM_GETDLGCODE, 0, AfxSig_wv,
      (AFX_PMSG)(AFX_PMSGW)(UINT (AFX_MSG_CALL CWnd::*)(void))
        &CSpeechDnBt::OnGetDlgCode },
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
};
#pragma code_seg()


/////////////////////////////////////////////////////////////////////////////
// Speech dialog buttons
// Original lifetime bug: a discarded base temporary in each constructor,
// and an explicit base destructor in addition to automatic base destruction.

CSpeechUpBt::CSpeechUpBt()
{
    CBitmapButton();
}

CSpeechUpBt::~CSpeechUpBt()
{
    CBitmapButton::~CBitmapButton();
}

CSpeechOkBt::CSpeechOkBt()
{
    CBitmapButton();
}

CSpeechOkBt::~CSpeechOkBt()
{
    CBitmapButton::~CBitmapButton();
}

CSpeechDnBt::CSpeechDnBt()
{
    CBitmapButton();
}

CSpeechDnBt::~CSpeechDnBt()
{
    CBitmapButton::~CBitmapButton();
}

void CSpeechUpBt::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    CSpeechDlg* pDlg = (CSpeechDlg*)GetParent();
    if (pDlg == NULL)
        return;
    switch (nChar)
    {
    case VK_UP:
        pDlg->m_btnUp.GetState();
        if (pDlg->m_btnUp.IsWindowEnabled())
            pDlg->OnUp();
        break;
    case VK_DOWN:
        pDlg->m_btnDown.GetState();
        if (pDlg->m_btnDown.IsWindowEnabled())
            pDlg->OnDown();
        break;
    case VK_SELECT:
        pDlg->m_btnOK.GetState();
        if (pDlg->m_btnOK.IsWindowEnabled())
            pDlg->OnAccept();
        break;
    }
}

void CSpeechDnBt::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    CSpeechDlg* pDlg = (CSpeechDlg*)GetParent();
    if (pDlg == NULL)
        return;
    switch (nChar)
    {
    case VK_UP:
        pDlg->m_btnUp.GetState();
        if (pDlg->m_btnUp.IsWindowEnabled())
            pDlg->OnUp();
        break;
    case VK_DOWN:
        pDlg->m_btnDown.GetState();
        if (pDlg->m_btnDown.IsWindowEnabled())
            pDlg->OnDown();
        break;
    case VK_SELECT:
        pDlg->m_btnOK.GetState();
        if (pDlg->m_btnOK.IsWindowEnabled())
            pDlg->OnAccept();
        break;
    }
}

void CSpeechOkBt::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    CSpeechDlg* pDlg = (CSpeechDlg*)GetParent();
    if (pDlg == NULL)
        return;
    switch (nChar)
    {
    case VK_UP:
        pDlg->m_btnUp.GetState();
        if (pDlg->m_btnUp.IsWindowEnabled())
            pDlg->OnUp();
        break;
    case VK_DOWN:
        pDlg->m_btnDown.GetState();
        if (pDlg->m_btnDown.IsWindowEnabled())
            pDlg->OnDown();
        break;
    case VK_SELECT:
        pDlg->m_btnOK.GetState();
        if (pDlg->m_btnOK.IsWindowEnabled())
            pDlg->OnAccept();
        break;
    }
}

UINT CSpeechUpBt::OnGetDlgCode()
{
    return DLGC_WANTARROWS;
}

UINT CSpeechDnBt::OnGetDlgCode()
{
    return DLGC_WANTARROWS;
}

UINT CSpeechOkBt::OnGetDlgCode()
{
    return DLGC_WANTARROWS;
}

/////////////////////////////////////////////////////////////////////////////
// CSpeechDlg

CSpeechDlg::CSpeechDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CSpeechDlg::IDD, pParent)
{
    m_pParent = pParent;
    m_bInactive = -1;
    m_bPainted = m_bSound = m_bActive = m_n28 = 0;
    m_strText = "";
}

void CSpeechDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_SPEECH_TEXT, m_strText);
}

BOOL CSpeechDlg::OnInitDialog()
{
    CEdit* pEdit;
    CDC* pDC;
    CRect controlRect;
    CRect dialogRect;
    TEXTMETRIC textMetrics;

    CDialog::OnInitDialog();

    pEdit = (CEdit*)GetDlgItem(IDC_SPEECH_TEXT);
    pEdit->SetSel(-1, 0);
    pEdit->HideCaret();
    m_nLines = pEdit->GetLineCount();

    pDC = pEdit->GetDC();
    pDC->GetTextMetrics(&textMetrics);
    m_nLineHeight = textMetrics.tmHeight;
    if (m_nLines < MAX_SPEECH_LINES)
        m_nTextHeight = m_nLines * m_nLineHeight;
    else
        m_nTextHeight = m_nLineHeight * MAX_SPEECH_LINES;
    m_nHeight = m_nTextHeight + 0x24;
    pEdit->ReleaseDC(pDC);

    pEdit->GetClientRect(&controlRect);
    m_nEditWidth = controlRect.right;
    GetWindowRect(&dialogRect);
    pEdit->GetWindowRect(&controlRect);
    m_nEditX = controlRect.left - dialogRect.left;
    m_nEditY = controlRect.top - dialogRect.top;

    if (m_nLines > MAX_SPEECH_LINES)
        SetTimer(IDT_SPEECH_SCROLL, 100, NULL);
    m_nTopLine = 0;

    m_btnOK.AutoLoad(IDC_SPEECH_ACCEPT, this);
    m_btnUp.AutoLoad(IDC_SPEECH_UP, this);
    m_btnDown.AutoLoad(IDC_SPEECH_DOWN, this);

    m_btnOK.GetWindowRect(&controlRect);
    m_nButtonX = controlRect.left - dialogRect.left;

    LayoutControls();
    return TRUE;
}

HBRUSH CSpeechDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    switch (nCtlColor)
    {
    default:
        return CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    case CTLCOLOR_MSGBOX:
    case CTLCOLOR_EDIT:
        {
            HBRUSH hbrWhite = (HBRUSH)::GetStockObject(WHITE_BRUSH);
            pDC->SetBkColor(RGB(255, 255, 255));
            return hbrWhite;
        }
    case CTLCOLOR_LISTBOX:
    case CTLCOLOR_BTN:
    case CTLCOLOR_SCROLLBAR:
    case CTLCOLOR_STATIC:
        return CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    case CTLCOLOR_DLG:
        return (HBRUSH)::GetStockObject(NULL_BRUSH);
    }
}

void CSpeechDlg::OnAccept()
{
    ::KillTimer(m_hWnd, IDT_SPEECH_SCROLL);
    OnOK();
}

void CSpeechDlg::OnUp()
{
    CEdit* pEdit = (CEdit*)GetDlgItem(IDC_SPEECH_TEXT);
    if (m_nTopLine == 0)
    {
        if (m_nLines > MAX_SPEECH_LINES)
        {
            m_btnDown.EnableWindow(TRUE);
            m_btnDown.ShowWindow(SW_SHOW);
        }
    }
    else
    {
        pEdit->LineScroll(-1);
        if (--m_nTopLine == 0)
            m_btnUp.EnableWindow(FALSE);
        if (m_nLines - m_nTopLine > MAX_SPEECH_LINES)
        {
            m_btnDown.EnableWindow(TRUE);
            m_btnDown.ShowWindow(SW_SHOW);
        }
    }
}

void CSpeechDlg::OnDown()
{
    ((CEdit*)GetDlgItem(IDC_SPEECH_TEXT))->LineScroll(1);
    m_nTopLine++;
    if (m_nTopLine >= m_nLines - MAX_SPEECH_LINES)
        m_nTopLine = m_nLines - MAX_SPEECH_LINES;
    if (m_nTopLine > 0)
    {
        m_btnUp.EnableWindow(TRUE);
        m_btnUp.ShowWindow(SW_SHOW);
    }
    if (m_nLines - m_nTopLine <= MAX_SPEECH_LINES)
    {
        m_btnOK.EnableWindow(TRUE);
        m_btnOK.SetFocus();
        m_btnDown.EnableWindow(FALSE);
    }
}

void CSpeechDlg::LayoutControls()
{
    RECT initialClient;
    RECT parentRect;
    RECT clientRect;
    RECT buttonRect;
    CWnd* pParent;
    CWnd* pTextCtrl;
    int windowX, windowY;
    int halfBubbleWidth;

    GetClientRect(&initialClient);
    pParent = GetParent();
    if (pParent == NULL) {
        CenterWindow(NULL);
        return;
    }

    pParent->GetWindowRect(&parentRect);
    parentRect.top += ::GetSystemMetrics(SM_CYCAPTION)
                    + ::GetSystemMetrics(SM_CYBORDER)
                    + ::GetSystemMetrics(SM_CYMENU);
    parentRect.left += ::GetSystemMetrics(SM_CXBORDER);

    GetClientRect(&clientRect);
    // Anchor is playfield-relative; edge branches retain the fixed tail offsets.
    halfBubbleWidth = clientRect.right / 2;
    if (m_nAnchorX - halfBubbleWidth < 16) {
        windowX = 6;
        if (m_nAnchorX < 32)
            m_nTailX = 20;
        else
            m_nTailX = m_nAnchorX + 8;
    } else if (m_nAnchorX + halfBubbleWidth > 284) {
        windowX = 284 - clientRect.right;
        if (m_nAnchorX > 256)
            m_nTailX = 268;
        else
            m_nTailX = m_nAnchorX + 8;
    } else {
        windowX = m_nAnchorX - halfBubbleWidth;
        m_nTailX = m_nAnchorX + 8;
    }

    if (m_nAnchorY >= m_nHeight) {
        windowY = m_nAnchorY - m_nHeight;
        m_nSide = 1;
    } else {
        windowY = m_nAnchorY + 30;
        m_nSide = 2;
    }

    windowX += parentRect.left + 16;
    windowY += parentRect.top;
    if (m_nSide == 1) {
        switch (m_nLines) {
        default:
            SetWindowPos(pParent, windowX, windowY + 8, -1, -1,
                         SWP_NOSIZE | SWP_NOZORDER);
            break;
        case 1:
            SetWindowPos(pParent, windowX, windowY - 8, -1, -1,
                         SWP_NOSIZE | SWP_NOZORDER);
            break;
        case 2:
        case 3:
            SetWindowPos(pParent, windowX, windowY, -1, -1,
                         SWP_NOSIZE | SWP_NOZORDER);
            break;
        }
    } else {
        SetWindowPos(pParent, windowX, windowY, -1, -1,
                     SWP_NOSIZE | SWP_NOZORDER);
    }

    pTextCtrl = GetDlgItem(IDC_SPEECH_TEXT);
    switch (m_nLines) {
    default:
        pTextCtrl->SetWindowPos(this,
            m_nEditX,
            m_nEditY + 4,
            m_nEditWidth,
            m_nTextHeight - 10,
            SWP_NOZORDER);
        m_btnOK.EnableWindow(FALSE);
        m_btnUp.EnableWindow(FALSE);
        m_btnDown.EnableWindow(TRUE);
        m_btnDown.ShowWindow(SW_SHOW);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnDown.SetWindowPos(this,
            m_nButtonX + buttonRect.left + 6,
            3 * m_nLineHeight + 2,
            m_nLineHeight,
            m_nLineHeight,
            SWP_NOSIZE | SWP_NOZORDER);
        m_btnUp.SetWindowPos(this,
            m_nButtonX + buttonRect.left + 6,
            2 * (m_nLineHeight + 1),
            m_nLineHeight,
            m_nLineHeight,
            SWP_NOSIZE | SWP_NOZORDER);
        m_btnOK.SetWindowPos(this,
            m_nButtonX + buttonRect.left + 6,
            4 * m_nLineHeight + 2,
            m_nLineHeight,
            m_nLineHeight,
            SWP_NOSIZE | SWP_NOZORDER);
        break;

    case 1:
        pTextCtrl->SetWindowPos(this,
            m_nEditX,
            m_nEditY + 8,
            m_nEditWidth,
            m_nTextHeight + 2,
            SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this,
            m_nButtonX + buttonRect.left + 6,
            m_nLineHeight + 4,
            m_nLineHeight,
            m_nLineHeight,
            SWP_NOSIZE | SWP_NOZORDER);
        break;

    case 2:
        pTextCtrl->SetWindowPos(this,
            m_nEditX,
            m_nEditY + 4,
            m_nEditWidth,
            m_nTextHeight - 2,
            SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this,
            m_nButtonX + buttonRect.left + 6,
            2 * (m_nLineHeight - 3),
            m_nLineHeight,
            m_nLineHeight,
            SWP_NOSIZE | SWP_NOZORDER);
        break;

    case 3:
        pTextCtrl->SetWindowPos(this,
            m_nEditX,
            m_nEditY + 4,
            m_nEditWidth,
            m_nTextHeight - 4,
            SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this,
            m_nButtonX + buttonRect.left + 6,
            3 * m_nLineHeight - 8,
            m_nLineHeight,
            m_nLineHeight,
            SWP_NOSIZE | SWP_NOZORDER);
        break;

    case 4:
        pTextCtrl->SetWindowPos(this,
            m_nEditX,
            m_nEditY + 4,
            m_nEditWidth,
            m_nTextHeight - 10,
            SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this,
            m_nButtonX + buttonRect.left + 6,
            4 * (m_nLineHeight - 3),
            m_nLineHeight,
            m_nLineHeight,
            SWP_NOSIZE | SWP_NOZORDER);
        break;

    case MAX_SPEECH_LINES:
        pTextCtrl->SetWindowPos(this,
            m_nEditX,
            m_nEditY + 4,
            m_nEditWidth,
            m_nTextHeight - 10,
            SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this,
            m_nButtonX + buttonRect.left + 6,
            4 * m_nLineHeight + 2,
            m_nLineHeight,
            m_nLineHeight,
            SWP_NOSIZE | SWP_NOZORDER);
        break;
    }
}

#include "DESKVIEW.H"

void CSpeechDlg::OnPaint()
{
    if (m_pParent != NULL)
    {
        if (m_bPainted > 0)
        {
            int wasActive = m_bActive;
            ShowWindow(SW_HIDE);
            ((CDeskcppView *)m_pParent)->present(NULL);
            if (wasActive)
            {
                ShowWindow(SW_SHOW);
                m_bActive = 0;
            }
            else
            {
                ShowWindow(SW_SHOWNOACTIVATE);
                m_bInactive = 0;
            }
        }
        else
            m_bPainted = 1;
    }

    CEdit* pEdit = (CEdit*)GetDlgItem(IDC_SPEECH_TEXT);
    pEdit->HideCaret();
    pEdit->SetSel(-1, 0);

    CPaintDC dc(this);
    CPen pen(PS_SOLID, 1, RGB(255, 255, 255));
    CBrush brush(RGB(255, 255, 255));
    CPoint cornerSize(16, 16);
    CRect editRect;
    CRect dialogRect;
    pEdit->GetClientRect(&editRect);
    GetClientRect(&dialogRect);
    dialogRect.top += 16;
    editRect.bottom += (m_nLines == 1) ? m_nEditY + 8 : m_nEditY + 4;
    dialogRect.left += 10;
    dialogRect.right -= 10;
    CPen* pOldPen = dc.SelectObject(&pen);
    CBrush* pOldBrush = dc.SelectObject(&brush);
    CRect bubble;
    bubble.left = dialogRect.left;
    bubble.top = dialogRect.top;
    bubble.right = dialogRect.right;
    bubble.bottom = editRect.bottom;
    dc.RoundRect(&bubble, cornerSize);

    CPoint tailPoints[3];
    CRect parentRect;
    GetParent()->GetWindowRect(&parentRect);
    parentRect.left += ::GetSystemMetrics(SM_CXBORDER);
    GetWindowRect(&dialogRect);
    int parentOffsetX = dialogRect.left - parentRect.left - 4;
    if (m_nTailX >= 0x90)
    {
        if (m_nTailX > 0x100)
        {
            tailPoints[1].x = m_nTailX - parentOffsetX + 6;
            tailPoints[0].x = m_nTailX - parentOffsetX + 6;
            tailPoints[2].x = m_nTailX - parentOffsetX - 10;
        }
        else
        {
            tailPoints[1].x = m_nTailX - parentOffsetX;
            tailPoints[0].x = m_nTailX - parentOffsetX;
            tailPoints[2].x = m_nTailX - parentOffsetX - 16;
        }
    }
    else if (m_nTailX < 0x20)
    {
        tailPoints[1].x = m_nTailX - 10;
        tailPoints[0].x = m_nTailX - 10;
        tailPoints[2].x = m_nTailX + 6;
    }
    else
    {
        tailPoints[1].x = m_nTailX - parentOffsetX;
        tailPoints[0].x = m_nTailX - parentOffsetX;
        tailPoints[2].x = m_nTailX - parentOffsetX + 16;
    }
    switch (m_nSide)
    {
    case 1:
        tailPoints[0].y = (m_nTailX >= 0x20 && m_nTailX <= 0x100)
            ? bubble.bottom : bubble.bottom - 6;
        tailPoints[1].y = bubble.bottom + 16;
        tailPoints[2].y = bubble.bottom;
        break;
    case 2:
        tailPoints[0].y = (m_nTailX >= 0x20 && m_nTailX <= 0x100)
            ? bubble.top : bubble.top + 6;
        tailPoints[1].y = bubble.top - 16;
        tailPoints[2].y = bubble.top;
        break;
    }
    dc.Polygon(tailPoints, sizeof(tailPoints) / sizeof(tailPoints[0]));
    dc.SelectObject(pOldBrush);
    dc.SelectObject(pOldPen);
}

void CSpeechDlg::OnSetfocusText()
{
    ((CEdit*)GetDlgItem(IDC_SPEECH_TEXT))->SetSel(-1, 0);
}

void CSpeechDlg::OnTimer(UINT nIDEvent)
{
    UINT buttonState;

    if (m_bSound)
        WaveMixPump();

    buttonState = m_btnDown.GetState();
    if (m_btnDown.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED))
    {
        OnDown();
        return;
    }

    buttonState = m_btnUp.GetState();
    if (m_btnUp.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED))
        OnUp();
}

void CSpeechDlg::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    UINT buttonState;

    switch (nChar)
    {
    case VK_UP:
        buttonState = m_btnUp.GetState();
        if (m_btnUp.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED))
        {
            OnUp();
            return;
        }
        break;
    case VK_DOWN:
        buttonState = m_btnDown.GetState();
        if (m_btnDown.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED))
        {
            OnDown();
            return;
        }
        break;
    case VK_SELECT:
        buttonState = m_btnOK.GetState();
        if (m_btnOK.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED))
        {
            OnAccept();
            return;
        }
        break;
    default:
        CDialog::OnKeyDown(nChar, nRepCnt, nFlags);
        return;
    }
    CDialog::OnKeyDown(nChar, nRepCnt, nFlags);
}

/////////////////////////////////////////////////////////////////////////////
// CWaitDlg

CWaitDlg::CWaitDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CWaitDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CWaitDlg)
    //}}AFX_DATA_INIT
    Create(CWaitDlg::IDD, pParent);
}

void CWaitDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CWaitDlg)
    //}}AFX_DATA_MAP
}

AFX_MSGMAP* CWaitDlg::GetMessageMap() const
    { return &CWaitDlg::messageMap; }
AFX_MSGMAP AFXAPP_DATA CWaitDlg::messageMap =
    { &(CDialog::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &(SpeechMessageTables::wait) };

#pragma code_seg("WAIT_MAP_TEXT")
AFX_MSGMAP_ENTRY __based(__segname("WAIT_MAP_TEXT")) SpeechMessageTables::wait[] =
{
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
};
#pragma code_seg()


BOOL CWaitDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    CWnd* pParent = GetParent();
    if (pParent != NULL)
    {
        CRect parentRect;
        CRect dialogRect;
        pParent->GetWindowRect(&parentRect);
        GetWindowRect(&dialogRect);
        SetWindowPos(NULL,
            parentRect.left + 12 + (288 - dialogRect.Width()) / 2,
            parentRect.bottom - 24 - dialogRect.Height(),
            0, 0, SWP_NOSIZE | SWP_NOZORDER);
    }
    return TRUE;
}

// Status slot 1 is the only supported selector, not a raw control ID.
void CWaitDlg::SetText(const CString& text, int textSlot)
{
    CWnd* pTextCtrl;

    switch (textSlot)
    {
    case 1:
        pTextCtrl = GetDlgItem(IDC_WAIT_TEXT);
        pTextCtrl->SetWindowText(text);
        break;
    }
}

void CWaitDlg::Close()
{
    DestroyWindow();
}

void CSpeechDlg::OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized)
{
    switch (nState)
    {
    case WA_INACTIVE:
        m_bInactive = 0;
        m_bActive = 0;
        CDialog::OnActivate(nState, pWndOther, bMinimized);
        m_bActive = 0;
        break;
    default:
        m_bInactive = 0;
        m_bActive = 1;
        CDialog::OnActivate(nState, pWndOther, bMinimized);
        break;
    }
}
/////////////////////////////////////////////////////////////////////////////
// CDifficultyDlg

CDifficultyDlg::CDifficultyDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CDifficultyDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CDifficultyDlg)
    //}}AFX_DATA_INIT
}

void CDifficultyDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CDifficultyDlg)
    //}}AFX_DATA_MAP
}

AFX_MSGMAP* CDifficultyDlg::GetMessageMap() const
    { return &CDifficultyDlg::messageMap; }
AFX_MSGMAP AFXAPP_DATA CDifficultyDlg::messageMap =
    { &(CDialog::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &(SpeechMessageTables::difficulty) };

#pragma code_seg("DIFFICULTY_MAP_TEXT")
AFX_MSGMAP_ENTRY __based(__segname("DIFFICULTY_MAP_TEXT")) SpeechMessageTables::difficulty[] =
{
    { WM_HSCROLL, 0, AfxSig_vwwW,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, UINT, CScrollBar*))
          &CDifficultyDlg::OnHScroll },
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
};
#pragma code_seg()


BOOL CDifficultyDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar* pScrollBar = (CScrollBar*)GetDlgItem(IDC_DIFFICULTY);
    pScrollBar->SetScrollRange(1, 100, FALSE);
    pScrollBar->SetScrollPos(m_nDifficulty);
    return TRUE;
}

void CDifficultyDlg::OnHScroll(UINT scrollCode, UINT thumbPosition,
    CScrollBar* pScrollBar)
{
    if (CWnd::FromHandle(::GetDlgItem(m_hWnd, IDC_DIFFICULTY)) != pScrollBar)
        return;

    int difficulty = m_nDifficulty;
    int minimum = 1;
    int maximum = 100;
    ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
    int pageStep = (maximum - minimum + 1) / 10;

    switch (scrollCode)
    {
    case SB_LINELEFT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty > minimum)
            --difficulty;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_LINERIGHT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty < maximum)
            ++difficulty;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_PAGELEFT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty - pageStep > minimum)
            difficulty = difficulty - pageStep;
        else
            difficulty = minimum;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_PAGERIGHT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty + pageStep < maximum)
            difficulty = difficulty + pageStep;
        else
            difficulty = maximum;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_THUMBPOSITION:
    case SB_THUMBTRACK:
        difficulty = (int)thumbPosition;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_LEFT:
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, minimum, TRUE);
        difficulty = minimum;
        break;

    case SB_RIGHT:
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, maximum, TRUE);
        difficulty = maximum;
        break;
    }

    m_nDifficulty = difficulty;
}
/////////////////////////////////////////////////////////////////////////////
// CSpeedDlg

CSpeedDlg::CSpeedDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CSpeedDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CSpeedDlg)
    //}}AFX_DATA_INIT
}

void CSpeedDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CSpeedDlg)
    //}}AFX_DATA_MAP
}

AFX_MSGMAP* CSpeedDlg::GetMessageMap() const
    { return &CSpeedDlg::messageMap; }
AFX_MSGMAP AFXAPP_DATA CSpeedDlg::messageMap =
    { &(CDialog::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &(SpeechMessageTables::speed) };

#pragma code_seg("SPEED_MAP_TEXT")
AFX_MSGMAP_ENTRY __based(__segname("SPEED_MAP_TEXT")) SpeechMessageTables::speed[] =
{
    { WM_HSCROLL, 0, AfxSig_vwwW,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, UINT, CScrollBar*))
          &CSpeedDlg::OnHScroll },
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
};
#pragma code_seg()


BOOL CSpeedDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar* pScrollBar = (CScrollBar*)GetDlgItem(IDC_GAME_SPEED);
    pScrollBar->SetScrollRange(1, 90, FALSE);
    pScrollBar->SetScrollPos(m_nSpeed);
    return TRUE;
}

void CSpeedDlg::OnHScroll(UINT scrollCode, UINT thumbPosition,
    CScrollBar* pScrollBar)
{
    if (CWnd::FromHandle(::GetDlgItem(m_hWnd, IDC_GAME_SPEED)) == pScrollBar)
    {
        int speed = m_nSpeed;
        int minimum = 1;
        int maximum = 90;
        int pageStep;

        ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
        pageStep = (maximum - minimum + 1) / 10;

        switch (scrollCode)
        {
        case SB_LINELEFT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (minimum < speed)
                --speed;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_LINERIGHT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (maximum > speed)
                ++speed;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_PAGELEFT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (speed - pageStep > minimum)
                speed = speed - pageStep;
            else
                speed = minimum;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_PAGERIGHT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (pageStep + speed < maximum)
                speed = pageStep + speed;
            else
                speed = maximum;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            speed = (int)thumbPosition;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_LEFT:
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, minimum, TRUE);
            speed = minimum;
            break;

        case SB_RIGHT:
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, maximum, TRUE);
            speed = maximum;
            break;
        }

        m_nSpeed = speed;
    }
}
/////////////////////////////////////////////////////////////////////////////
// CWorldSizeDlg

CWorldSizeDlg::CWorldSizeDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CWorldSizeDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CWorldSizeDlg)
    //}}AFX_DATA_INIT
}

void CWorldSizeDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CWorldSizeDlg)
    //}}AFX_DATA_MAP
}

AFX_MSGMAP* CWorldSizeDlg::GetMessageMap() const
    { return &CWorldSizeDlg::messageMap; }
AFX_MSGMAP AFXAPP_DATA CWorldSizeDlg::messageMap =
    { &(CDialog::messageMap),
      (AFX_MSGMAP_ENTRY FAR*) &(SpeechMessageTables::world) };

#pragma code_seg("WORLD_SIZE_MAP_TEXT")
AFX_MSGMAP_ENTRY __based(__segname("WORLD_SIZE_MAP_TEXT")) SpeechMessageTables::world[] =
{
    { WM_HSCROLL, 0, AfxSig_vwwW,
      (AFX_PMSG)(AFX_PMSGW)
        (void (AFX_MSG_CALL CWnd::*)(UINT, UINT, CScrollBar*))
          &CWorldSizeDlg::OnHScroll },
    { 0, 0, AfxSig_end, (AFX_PMSG)0 }
};
#pragma code_seg()


BOOL CWorldSizeDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar* pScrollBar = (CScrollBar*)GetDlgItem(IDC_WORLD_SIZE);
    pScrollBar->SetScrollRange(WORLD_SIZE_SMALL, WORLD_SIZE_LARGE, TRUE);
    pScrollBar->SetScrollPos(m_nWorldSize);
    return TRUE;
}

void CWorldSizeDlg::OnHScroll(UINT scrollCode, UINT thumbPosition,
    CScrollBar* pScrollBar)
{
    if (CWnd::FromHandle(::GetDlgItem(m_hWnd, IDC_WORLD_SIZE)) == pScrollBar)
    {
        int worldSize = m_nWorldSize;
        int minimum = WORLD_SIZE_SMALL;
        int maximum = WORLD_SIZE_LARGE;
        int pageStep;

        ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
        pageStep = 1;

        switch (scrollCode)
        {
        case SB_LINELEFT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (minimum < worldSize)
                --worldSize;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_LINERIGHT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (maximum > worldSize)
                ++worldSize;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_PAGELEFT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (worldSize - pageStep > minimum)
                worldSize = worldSize - pageStep;
            else
                worldSize = minimum;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_PAGERIGHT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (pageStep + worldSize < maximum)
                worldSize = pageStep + worldSize;
            else
                worldSize = maximum;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            worldSize = (int)thumbPosition;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_LEFT:
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, minimum, TRUE);
            worldSize = minimum;
            break;

        case SB_RIGHT:
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, maximum, TRUE);
            worldSize = maximum;
            break;
        }

        m_nWorldSize = worldSize;
    }
}
