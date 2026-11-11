// Origin: none (shared declarations)
#ifndef SPEEDDLG_H
#define SPEEDDLG_H

namespace oda::yoda
{
class CSpeedDlg : public CDialog
{
  public:
    CSpeedDlg(CWnd *pParent = NULL);
    enum { IDD = 215 };
    int m_nSpeed;

  protected:
    virtual void DoDataExchange(CDataExchange *pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnHScroll(UINT scrollCode, UINT thumbPosition, CScrollBar *pScrollBar);
    DECLARE_MESSAGE_MAP()
};

} // namespace oda::yoda
#endif
