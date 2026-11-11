#ifndef SPBTNA_H
#define SPBTNA_H

#include <afxext.h>

// Bitmap button of the speech dialog. Arrow keys pressed on it are
// forwarded to the dialog's scroll and OK buttons.
class CSpeechUpBt : public CBitmapButton
{
public:
    CSpeechUpBt();
    ~CSpeechUpBt();

    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg UINT OnGetDlgCode();

protected:
    static AFX_MSGMAP AFXAPP_DATA messageMap;
    virtual AFX_MSGMAP* GetMessageMap() const;
};

#endif
