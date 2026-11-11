#include <afxwin.h>
#include "STATDLG.H"

// Ctrl+F8 diagnostics; the view supplies these strings before DoModal().
#define IDC_STATUS_GOAL   0x7F
#define IDC_STATUS_TILE_X 0x78
#define IDC_STATUS_TILE_Y 0x79
#define IDC_STATUS_ZONE   0x75

CStatusDlg::CStatusDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CStatusDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CStatusDlg)
    m_GoalPuzzle = "";
    m_X = "";
    m_Y = "";
    m_Zone = "";
    //}}AFX_DATA_INIT
}

void CStatusDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CStatusDlg)
    DDX_Text(pDX, IDC_STATUS_GOAL, m_GoalPuzzle);
    DDX_Text(pDX, IDC_STATUS_TILE_X, m_X);
    DDX_Text(pDX, IDC_STATUS_TILE_Y, m_Y);
    DDX_Text(pDX, IDC_STATUS_ZONE, m_Zone);
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CStatusDlg, CDialog)
    //{{AFX_MSG_MAP(CStatusDlg)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CStatusDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();
    return TRUE;
}
