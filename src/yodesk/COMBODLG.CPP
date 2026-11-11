// Origin: fn_00421d80, fn_00421db0
#include <afxwin.h>

// Inferred name and minimum prefix only; original name and full lifetime unknown.
namespace oda::yoda
{
class CComboSelectionDlg : public CDialog
{
    CComboSelectionDlg();
    // Unrecovered storage [92,104); zero lifetime/data credit.
    unsigned char unrecovered_005C[12];
    int m_selectedChoice;

  public:
    afx_msg void OnSelectionChange();
    afx_msg void OnEditChange();
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CComboSelectionDlg, CDialog)
    ON_CBN_SELCHANGE(158, OnSelectionChange)
    ON_CBN_EDITCHANGE(158, OnEditChange)
END_MESSAGE_MAP()

void CComboSelectionDlg::OnSelectionChange()
{
    m_selectedChoice = ((CComboBox *)GetDlgItem(158))->GetCurSel() + 1;
}

void CComboSelectionDlg::OnEditChange()
{
    m_selectedChoice = ((CComboBox *)GetDlgItem(158))->GetCurSel() + 1;
}
} // namespace oda::yoda
