#ifndef SPDLG_H
#define SPDLG_H

#include <afxext.h>

#include "SPEECHOK.H"
#include "SPEECHUP.H"
#include "SPEECHDN.H"

// Speech bubble (dialog 134) shown next to the speaker; text in edit 0x70.
class CSpeechDlg : public CDialog
{
public:
    CSpeechDlg(CWnd* pParent = NULL);

    enum { IDD = 134 };
    int m_n28;
    int m_bPainted;         // +0x2A
    int m_bInactive;        // +0x2C
    int m_bActive;          // +0x2E
    int m_nAnchorX;         // +0x30
    int m_nAnchorY;         // +0x32
    int m_nTailX;           // +0x34
    int m_nSide;            // +0x36
    int m_nLines;           // +0x38
    int m_nTopLine;         // +0x3A
    int m_nLineHeight;      // +0x3C
    int m_n3E;
    int m_nEditX;           // +0x40
    int m_nEditY;           // +0x42
    int m_nEditWidth;       // +0x44
    int m_nTextHeight;      // +0x46
    int m_nHeight;          // +0x48
    int m_nButtonX;         // +0x4A
    int m_n4C;
    CSpeechOkBt m_btnOK;    // +0x4E, control 0x71
    CSpeechUpBt m_btnUp;    // +0x82, control 0x73
    CSpeechDnBt m_btnDown;  // +0xB6, control 0x72
    CWnd* m_pParent;        // +0xEA
    int m_bSound;           // +0xEE
    CString m_strText;      // +0xF0

    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    void LayoutControls();

    afx_msg void OnSetfocusText();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnPaint();
    afx_msg void OnAccept();
    afx_msg void OnUp();
    afx_msg void OnDown();
    afx_msg void OnTimer(UINT nIDEvent);
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized);

protected:
    static AFX_MSGMAP AFXAPP_DATA messageMap;
    virtual AFX_MSGMAP* GetMessageMap() const;
};

#endif
