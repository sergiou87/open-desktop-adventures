// Origin: none (shared declarations)
#ifndef DESKCPP_H
#define DESKCPP_H

#include <afxwin.h>

// Complete200-byte storage/lifetimes; startup uses the real MFC factories.
namespace oda::yoda
{
class CDeskcppApp : public CWinApp
{
  public:
    CDeskcppApp();
    CString m_strDataPath;
    int m_mci;
    virtual BOOL InitInstance();
    virtual BOOL OnIdle(LONG lCount);
    afx_msg void OnAppAbout();
    void WriteLog(const char *pszText);
    DECLARE_MESSAGE_MAP()
};

extern CString g_strOpenWld;
extern BOOL g_bOpenWld;

} // namespace oda::yoda
#endif
