// Origin: none (shared declarations)
#ifndef WORLDDLG_H
#define WORLDDLG_H

// Stored WorldSize choices; all retain the same world-grid dimensions.
#define WORLD_SIZE_SMALL             1
#define WORLD_SIZE_MEDIUM            2
#define WORLD_SIZE_LARGE             3

namespace oda::yoda
{
class CWorldSizeDlg : public CDialog
{
  public:
    CWorldSizeDlg(CWnd *pParent = NULL);
    enum { IDD = 218 };
    int m_nWorldSize;

  protected:
    virtual void DoDataExchange(CDataExchange *pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnHScroll(UINT scrollCode, UINT thumbPosition, CScrollBar *pScrollBar);
    DECLARE_MESSAGE_MAP()
};

} // namespace oda::yoda
#endif
