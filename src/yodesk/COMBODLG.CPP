// Origin: fn_00421d80, fn_00421db0
#include <afxwin.h>
#include "RESOURCE.H"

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
    ON_CBN_SELCHANGE(IDC_SELECTION, OnSelectionChange)
    ON_CBN_EDITCHANGE(IDC_SELECTION, OnEditChange)
END_MESSAGE_MAP()

void CComboSelectionDlg::OnSelectionChange()
{
    m_selectedChoice = ((CComboBox *)GetDlgItem(IDC_SELECTION))->GetCurSel() + 1;
}

void CComboSelectionDlg::OnEditChange()
{
    m_selectedChoice = ((CComboBox *)GetDlgItem(IDC_SELECTION))->GetCurSel() + 1;
}
} // namespace oda::yoda
