// Origin: none (shared declarations)
#ifndef DIFFDLG_H
#define DIFFDLG_H

class CDifficultyDlg : public CDialog
{
public:
    CDifficultyDlg(CWnd* pParent = NULL);
    enum { IDD = 111 };
    int m_nDifficulty;

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnHScroll(UINT scrollCode, UINT thumbPosition,
        CScrollBar* pScrollBar);
    DECLARE_MESSAGE_MAP()
};

#endif
