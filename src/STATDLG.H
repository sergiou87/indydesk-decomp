#ifndef STATDLG_H
#define STATDLG_H

// Developer status display. CString members mirror the dialog's E, X, Y
// and zone edit controls so ClassWizard DDX can fill them independently.
class CStatusDlg : public CDialog
{
public:
    CStatusDlg(CWnd* pParent = NULL);

    //{{AFX_DATA(CStatusDlg)
    enum { IDD = 191 };
    CString m_GoalPuzzle;
    CString m_X;
    CString m_Y;
    CString m_Zone;
    //}}AFX_DATA

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    //{{AFX_MSG(CStatusDlg)
    virtual BOOL OnInitDialog();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

#endif
