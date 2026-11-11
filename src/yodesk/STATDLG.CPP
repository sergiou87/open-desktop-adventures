// Origin: fn_00401000, fn_00401100, fn_004011c0, fn_00401200, fn_00401210
#include <afxwin.h>
#include "STATDLG.H"

#define IDC_STATUS_GOAL 0x7F
#define IDC_STATUS_TILE_X 0x78
#define IDC_STATUS_TILE_Y 0x79
#define IDC_STATUS_ZONE 0x75

namespace oda::yoda
{
CStatusDlg::CStatusDlg(CWnd *pParent /*=NULL*/) : CDialog(CStatusDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CStatusDlg)
    m_GoalPuzzle = "";
    m_X = "";
    m_Y = "";
    m_Zone = "";
    //}}AFX_DATA_INIT
}

void CStatusDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CStatusDlg)
    DDX_Text(pDX, IDC_STATUS_GOAL, m_GoalPuzzle);
    DDX_Text(pDX, IDC_STATUS_TILE_X, m_X);
    DDX_Text(pDX, IDC_STATUS_TILE_Y, m_Y);
    DDX_Text(pDX, IDC_STATUS_ZONE, m_Zone);
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CStatusDlg, CDialog)
    //{{AFX_MSG_MAP(CStatusDlg)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

// Three further CDialog subclasses lived here; none of their code is referenced in the
// shipped image, so only their empty message maps survive in .rdata (original
// 0x44c020, 0x44c040 and 0x44c060, each {&CDialog::messageMap, end entry}).
// Their real class names are unknown; these are placeholder names.
class CDeadDlgA : public CDialog
{
  public:
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CDeadDlgA, CDialog)
END_MESSAGE_MAP()

class CDeadDlgB : public CDialog
{
  public:
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CDeadDlgB, CDialog)
END_MESSAGE_MAP()

class CDeadDlgC : public CDialog
{
  public:
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CDeadDlgC, CDialog)
END_MESSAGE_MAP()

BOOL CStatusDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();
    return TRUE;
}
} // namespace oda::yoda
