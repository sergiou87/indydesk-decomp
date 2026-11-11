#ifndef SPEEDDLG_H
#define SPEEDDLG_H

// "Game speed" slider box (dialog 215), scroll bar 143, range 1..90.
class CSpeedDlg : public CDialog
{
public:
    CSpeedDlg(CWnd* pParent = NULL);

    //{{AFX_DATA(CSpeedDlg)
    enum { IDD = 215 };
    //}}AFX_DATA
    int m_nSpeed;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    //{{AFX_MSG(CSpeedDlg)
    virtual BOOL OnInitDialog();
public:
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    //}}AFX_MSG
    protected:
    static AFX_MSGMAP AFXAPP_DATA messageMap;
    virtual AFX_MSGMAP* GetMessageMap() const;
};

#endif
