#ifndef SPBTNB_H
#define SPBTNB_H

#include <afxext.h>

// Bitmap button of the speech dialog. Arrow keys pressed on it are
// forwarded to the dialog's scroll and OK buttons.
class CSpeechOkBt : public CBitmapButton
{
  public:
    CSpeechOkBt();
    ~CSpeechOkBt();

    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg UINT OnGetDlgCode();

  protected:
    DECLARE_MESSAGE_MAP()
};

#endif
