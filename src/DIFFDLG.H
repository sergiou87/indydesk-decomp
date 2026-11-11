#ifndef DIFFDLG_H
#define DIFFDLG_H

// "Difficulty" slider box (dialog 111), scroll bar 103, range 1..100.
class CDifficultyDlg : public CDialog
{
public:
    CDifficultyDlg(CWnd* pParent = NULL);

    //{{AFX_DATA(CDifficultyDlg)
    enum { IDD = 111 };
    //}}AFX_DATA
    int m_nDifficulty;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    //{{AFX_MSG(CDifficultyDlg)
    virtual BOOL OnInitDialog();
public:
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    //}}AFX_MSG
protected:
    static AFX_MSGMAP AFXAPP_DATA messageMap;
    virtual AFX_MSGMAP* GetMessageMap() const;
};

#endif
