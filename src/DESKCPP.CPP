// deskcpp.cpp : Defines the class behaviors for the application.
//

#include <afxwin.h>
#include "MAINFRM.H"
#include "ABOUTDLG.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include <direct.h>
#include <stdio.h>

#define MIN_FREE_BYTES              3500000L
#define MIN_FREE_RESOURCE_PERCENT   30

/////////////////////////////////////////////////////////////////////////////
// CDeskcppApp

BEGIN_MESSAGE_MAP(CDeskcppApp, CWinApp)
    //{{AFX_MSG_MAP(CDeskcppApp)
    ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
    //}}AFX_MSG_MAP
    // Standard file based document commands
    ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
    ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
    // Standard help commands
    ON_COMMAND(ID_HELP_INDEX, CWinApp::OnHelpIndex)
    ON_COMMAND(ID_HELP_USING, CWinApp::OnHelpUsing)
    ON_COMMAND(ID_HELP, CWinApp::OnHelpIndex)
    ON_COMMAND(ID_CONTEXT_HELP, CWinApp::OnHelpIndex)
    ON_COMMAND(ID_DEFAULT_HELP, CWinApp::OnHelpIndex)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CDeskcppApp construction

CDeskcppApp::CDeskcppApp()
{
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CDeskcppApp object

CDeskcppApp NEAR theApp;

/////////////////////////////////////////////////////////////////////////////
// CDeskcppApp initialization

#include "RESOURCE.H"

BOOL CDeskcppApp::InitInstance()
{
    if (m_hPrevInstance != NULL)
        return FALSE;

    CString strTitle;
    strTitle.LoadString(AFX_IDS_APP_TITLE);

    static CWnd* pWndPrev = CWnd::FindWindow(NULL, strTitle);
    if (pWndPrev != NULL)
    {
        CWnd* pWndChild = pWndPrev->GetLastActivePopup();
        pWndPrev->BringWindowToTop();
        if (pWndPrev->IsIconic())
            pWndPrev->ShowWindow(SW_RESTORE);
        if (pWndPrev != pWndChild)
            pWndChild->BringWindowToTop();
        return FALSE;
    }

    // Memory is in bytes; GDI and USER reserves are percentages.
    DWORD dwFreeBytes = ::GetFreeSpace(0);
    UINT nGdiFreePercent = ::GetFreeSystemResources(GFSR_GDIRESOURCES);
    UINT nUserFreePercent = ::GetFreeSystemResources(GFSR_USERRESOURCES);
    if (dwFreeBytes < MIN_FREE_BYTES
            || nGdiFreePercent < MIN_FREE_RESOURCE_PERCENT
            || nUserFreePercent < MIN_FREE_RESOURCE_PERCENT)
    {
        AfxMessageBox(IDS_MSG_NOT_ENOUGH_MEMORY);
        return FALSE;
    }

    WORD wWindowsVersion = LOWORD(::GetVersion());
    int nMinorVersion = HIBYTE(wWindowsVersion);
    if (LOBYTE(wWindowsVersion) == 3 && nMinorVersion < 20)
    {
        m_mci = 30;
        // The Win3.x workaround uses the persisted MIDI-load marker.
        int nPlayMusic = GetProfileInt("OPTIONS", "PlayMusic", -1);
        int nMidiLoad = GetProfileInt("OPTIONS", "MIDILoad", -1);
        if (nPlayMusic == 1 && nMidiLoad == -1)
        {
            AfxMessageBox(IDS_MSG_MIDI_PLAYBACK_DISABLED);
            WriteProfileInt("OPTIONS", "PlayMusic", 0);
        }
        else if (nMidiLoad == 1)
            WriteProfileInt("OPTIONS", "MIDILoad", -1);
    }
    else
        m_mci = 40;

    char szCurrentDir[300];
    _getcwd(szCurrentDir, sizeof szCurrentDir);
    m_strDataPath = szCurrentDir;
    if (m_strDataPath[m_strDataPath.GetLength() - 1] != '\\')
        m_strDataPath += "\\";
    m_strDataPath += "DESKTOP.DAW";

    HDC hDC = ::GetDC(NULL);
    int nBitsPerPixel = ::GetDeviceCaps(hDC, BITSPIXEL);
    ::ReleaseDC(NULL, hDC);
    if (nBitsPerPixel < 8)
    {
        AfxMessageBox(IDS_MSG_256_COLORS_REQUIRED);
        return FALSE;
    }

    SetDialogBkColor(::GetSysColor(COLOR_BTNFACE), 0);

    AddDocTemplate(new CSingleDocTemplate(2,
        RUNTIME_CLASS(CDeskcppDoc),
        RUNTIME_CLASS(CMainFrame),
        RUNTIME_CLASS(CDeskcppView)));

    OnFileNew();
    if (OpenDocumentFile("desktop.daw") == NULL)
    {
        AfxMessageBox(IDS_MSG_DATA_FILE_OPEN_ERROR_SHORT);
        return FALSE;
    }
    return TRUE;
}

BOOL CDeskcppApp::OnIdle(LONG lCount)
{
    return CWinApp::OnIdle(lCount);
}

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

CAboutDlg::CAboutDlg(CWnd* pParent) : CDialog(CAboutDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CAboutDlg)
    //}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CAboutDlg)
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
    //{{AFX_MSG_MAP(CAboutDlg)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

// App command to run the dialog
void CDeskcppApp::OnAppAbout()
{
    CAboutDlg aboutDlg(AfxGetApp()->m_pMainWnd);
    aboutDlg.DoModal();
}

// Trace output to indylog.txt, switched off in the shipped build. LINK drops
// the dead WriteLog but keeps its literals ("at", "indylog.txt").
#define LOG_ENABLED 0
static void WriteLog(const char* pszText);

BOOL CAboutDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();
    if (LOG_ENABLED)
        WriteLog("About box");
    return TRUE;
}

static void WriteLog(const char* pszText)
{
    FILE* pFile = fopen("indylog.txt", "at");
    if (pFile != NULL)
    {
        fputs(pszText, pFile);
        fclose(pFile);
    }
}
