// Origin: none (shared declarations)
#ifndef MAINFRM_H
#define MAINFRM_H

#include <afxwin.h>

// Incomplete frame storage; the original runtime record specifies 216 bytes.
// Unread reservations remain zero-credit, even with the recovered methods.
// Construction is protected; runtime creation uses the real MFC macro.
namespace oda::yoda
{
class CMainFrame : public CFrameWnd
{
    // Unrecovered frame storage [188,204); zero lifetime/data credit.
    unsigned char unrecovered_00BC[16];
    CPalette *m_pOldPalette;
    // Unrecovered storage [208,212); zero lifetime/data credit.
    unsigned char unrecovered_00D0[4];

  public:
    int m_nSavedMode;

  protected:
    CMainFrame();
    DECLARE_DYNCREATE(CMainFrame)
  protected:
    virtual BOOL OnCreateClient(LPCREATESTRUCT cs, CCreateContext *context);
    afx_msg int OnCreate(LPCREATESTRUCT cs);

  public:
    virtual ~CMainFrame();
    virtual BOOL PreCreateWindow(CREATESTRUCT &cs);

  protected:
    afx_msg void OnGetMinMaxInfo(MINMAXINFO *info);
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg void OnPaletteChanged(CWnd *focus);
    afx_msg void OnPaletteIsChanging(CWnd *realize);
    afx_msg BOOL OnQueryNewPalette();
    afx_msg void OnActivate(UINT nState, CWnd *pWndOther, BOOL bMinimized);
    afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
    afx_msg void OnSysCommand(UINT commandId, LPARAM lParam);
    afx_msg BOOL OnQueryEndSession();
    DECLARE_MESSAGE_MAP()
};

} // namespace oda::yoda
#endif
