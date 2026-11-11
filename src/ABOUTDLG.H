#ifndef ABOUTDLG_H
#define ABOUTDLG_H

// CAboutDlg dialog used for App About (DESKCPP.CPP). DESKCPP.CPP includes
// MAINFRM.H, this header, DESKDOC.H, then DESKVIEW.H: CL's order of the
// BASED_CODE message-map entry tables and of the ??_7 vtables is hash-like
// and depends on the headers, and only a few include orders give the
// original CAboutDlg table (1:00AC) before the CDeskcppApp table (1:00B6)
// together with the CDeskcppApp vtable before the CAboutDlg one.
class CAboutDlg : public CDialog
{
public:
    CAboutDlg(CWnd* pParent = NULL);

// Dialog Data
    //{{AFX_DATA(CAboutDlg)
    enum { IDD = 100 };
    //}}AFX_DATA

// Implementation
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
    //{{AFX_MSG(CAboutDlg)
    virtual BOOL OnInitDialog();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

#endif
