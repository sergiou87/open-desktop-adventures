// Origin: fn_00414380
#include <afxwin.h>

// Original 0x44c830 maps WM_PAINT to the supplied default handler.
// The declaring class name and remaining members are unknown; no instances.
// The SDK body and this partial metadata earn no application-body credit.
namespace oda::yoda
{
class CUnidentifiedPaintDialog : public CDialog
{
  private:
    CUnidentifiedPaintDialog();
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CUnidentifiedPaintDialog, CDialog)
    ON_WM_PAINT()
END_MESSAGE_MAP()
} // namespace oda::yoda
