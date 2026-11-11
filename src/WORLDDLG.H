#ifndef WORLDDLG_H
#define WORLDDLG_H

// Stored WorldSize choices; all retain the same world-grid dimensions.
#define WORLD_SIZE_SMALL             1
#define WORLD_SIZE_MEDIUM            2
#define WORLD_SIZE_LARGE             3

// "World size" slider box (dialog 218), scroll bar 144, range 1..3.
class CWorldSizeDlg : public CDialog
{
public:
    CWorldSizeDlg(CWnd* pParent = NULL);

    //{{AFX_DATA(CWorldSizeDlg)
    enum { IDD = 218 };
    //}}AFX_DATA
    int m_nWorldSize;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    //{{AFX_MSG(CWorldSizeDlg)
    virtual BOOL OnInitDialog();
public:
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    //}}AFX_MSG
protected:
    static AFX_MSGMAP AFXAPP_DATA messageMap;
    virtual AFX_MSGMAP* GetMessageMap() const;
};

#endif
