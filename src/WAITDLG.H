#ifndef WAITDLG_H
#define WAITDLG_H

// Modeless "please wait" box (dialog 206) shown while a world is built.
class CWaitDlg : public CDialog
{
public:
    CWaitDlg(CWnd* pParent = NULL);

    //{{AFX_DATA(CWaitDlg)
    enum { IDD = 206 };
    //}}AFX_DATA

    void SetText(const CString& text, int item);
    void Close();

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    //{{AFX_MSG(CWaitDlg)
    virtual BOOL OnInitDialog();
    //}}AFX_MSG
public:
protected:
    static AFX_MSGMAP AFXAPP_DATA messageMap;
    virtual AFX_MSGMAP* GetMessageMap() const;
};

#endif
