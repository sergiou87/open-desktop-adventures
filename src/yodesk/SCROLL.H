// Origin: none (shared declarations)
#ifndef SCROLL_H
#define SCROLL_H

#include <afxwin.h>

namespace oda::yoda
{
class CDeskScrollBar : public CScrollBar
{
  public:
    CDeskScrollBar(CWnd *parent, const RECT &rect);
    ~CDeskScrollBar();
    void relayVScroll(UINT code, UINT position, CScrollBar *scrollBar);
    afx_msg void OnVScroll(UINT code, UINT position, CScrollBar *scrollBar);

    int m_maximum;
    int m_position;

    DECLARE_MESSAGE_MAP()
};

} // namespace oda::yoda
#endif
