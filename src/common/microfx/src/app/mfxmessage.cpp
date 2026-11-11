// Keep UI dependencies out of the independently linkable MFC core.
#include <afxwin.h>
#include <microfx.h>

int AfxMessageBox(LPCSTR lpszText, UINT nType, UINT)
{
    fprintf(stderr, "microfx: AfxMessageBox: %s\n", lpszText ? lpszText : "(null)");
    CString strTitle;
    CWinApp *app = AfxGetApp();
    if (app && app->m_pszAppName)
        strTitle = app->m_pszAppName;
    else
        strTitle.LoadString(AFX_IDS_APP_TITLE);
    int n = MfxShowMessageBox(lpszText, strTitle, nType);
    if (n > 0) return n;
    return (nType & MB_YESNO) ? IDYES : IDOK;
}

int AfxMessageBox(UINT nIDPrompt, UINT nType, UINT nIDHelp)
{
    CString text;
    text.LoadString(nIDPrompt);
    return AfxMessageBox((LPCSTR)text, nType, nIDHelp);
}
