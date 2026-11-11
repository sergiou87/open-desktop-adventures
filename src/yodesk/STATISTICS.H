// Origin: none (shared declarations)
#ifndef STATISTICS_H
#define STATISTICS_H

#include <afxwin.h>

namespace oda::yoda
{
class CDeskcppDoc;

class CStatisticsDlg : public CDialog
{
  public:
    CStatisticsDlg(CWnd *parent, CDeskcppDoc *document);
    enum { IDD = 225 };
    // Unknown storage [92,96); original lifetime does not touch it; zero data credit.
    unsigned char unrecovered_005C[4];
    CDeskcppDoc *m_pDocument;
    CString m_strLosses;
    CString m_strWins;
    CString m_strHighScore;
    CString m_strLastScore;

  protected:
    virtual void DoDataExchange(CDataExchange *pDX);
    virtual BOOL OnInitDialog();
    DECLARE_MESSAGE_MAP()
};

} // namespace oda::yoda
#endif
