// mainfrm.h : interface of the CMainFrame class
//
#ifndef MAINFRM_H
#define MAINFRM_H

#include <afxwin.h>

class CMainFrame : public CFrameWnd
{
protected: // create from serialization only
    CMainFrame();
    DECLARE_DYNCREATE(CMainFrame)

// Attributes
public:
    BYTE m_reserved5A[8];       // +0x5A..0x61 not yet observed
    CPalette* m_pOldPalette;    // +0x62, OnCreateClient
    int m_reserved66;           // +0x66 not yet observed
    int m_nSavedMode;           // +0x68, game mode saved by OnActivate

// Overrides
public:
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
protected:
    virtual BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext);

// Implementation
public:
    virtual ~CMainFrame();

// Generated message map functions
protected:
    //{{AFX_MSG(CMainFrame)
    afx_msg void OnGetMinMaxInfo(MINMAXINFO FAR* lpMMI);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnPaletteChanged(CWnd* pFocusWnd);
    afx_msg void OnPaletteIsChanging(CWnd* pRealizeWnd);
    afx_msg BOOL OnQueryNewPalette();
    afx_msg void OnActivate(UINT nState, CWnd* pWndOther, BOOL bMinimized);
    afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg BOOL OnQueryEndSession();
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

#endif
