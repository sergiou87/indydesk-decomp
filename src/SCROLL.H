#ifndef FOURTEENTH_PROBE_H
#define FOURTEENTH_PROBE_H

#include "RUNTIME.H"

class CDeskScrollBar;

// Owned inventory scrollbar; forwards scroll messages to the real view.
class CDeskScrollBar : public CScrollBar {
public:
    CDeskScrollBar(CWnd *parent, const RECT &rect);
    ~CDeskScrollBar();
    void relayVScroll(UINT code, UINT position, CScrollBar *scrollBar);
    afx_msg void OnVScroll(UINT code, UINT position, CScrollBar *scrollBar);

    int m_maximum;
    int m_position;

    DECLARE_MESSAGE_MAP()
};

#endif
