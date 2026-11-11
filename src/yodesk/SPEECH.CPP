// Origin: fn_00412820, fn_004128d0, fn_00413200, fn_00413380, fn_00413930, fn_004139d0, fn_00413a60, fn_00413af0, fn_00413b60, fn_00413bd0, fn_00413be0, fn_00413bf0, fn_00413c40, fn_00413dd0, fn_00413e40, fn_00413eb0, fn_00413ec0, fn_00413ed0, fn_00413f20, fn_004140b0, fn_00414120, fn_00414190, fn_004141a0, fn_004141b0, fn_00414200, fn_00414380
#include <afxwin.h>
#if !_SPANISH
#include <afxext.h>
// English paint/speech/slider family; Spanish retains its separate units.
#include "PAINTMAP.CPP"
#include "CONVERSE.CPP"
#endif
#include "DIFFDLG.H"
#include "SPEEDDLG.H"
#include "WORLDDLG.H"

#define IDC_DIFFICULTY 103
#define IDC_GAME_SPEED 143
#define IDC_WORLD_SIZE 144

CDifficultyDlg::CDifficultyDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CDifficultyDlg::IDD, pParent)
{
}

void CDifficultyDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CDifficultyDlg, CDialog)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL CDifficultyDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar* pScrollBar = (CScrollBar*)GetDlgItem(IDC_DIFFICULTY);
    pScrollBar->SetScrollRange(1, 100, FALSE);
    pScrollBar->SetScrollPos(m_nDifficulty);
    return TRUE;
}

void CDifficultyDlg::OnHScroll(UINT scrollCode, UINT thumbPosition,
    CScrollBar* pScrollBar)
{
    if (GetDlgItem(IDC_DIFFICULTY) != pScrollBar)
        return;

#if !_SPANISH
    int pageStep;
#endif
    int difficulty = m_nDifficulty;
    int minimum = 1;
    int maximum = 100;
    ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
#if _SPANISH
    int pageStep = (maximum - minimum + 1) / 10;
#else
    pageStep = (maximum - minimum + 1) / 10;
#endif

    switch (scrollCode)
    {
    case SB_LINELEFT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty > minimum)
            --difficulty;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_LINERIGHT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty < maximum)
            ++difficulty;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_PAGELEFT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty - pageStep > minimum)
            difficulty = difficulty - pageStep;
        else
            difficulty = minimum;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_PAGERIGHT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty + pageStep < maximum)
            difficulty = difficulty + pageStep;
        else
            difficulty = maximum;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_THUMBPOSITION:
    case SB_THUMBTRACK:
        difficulty = (int)thumbPosition;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_LEFT:
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, minimum, TRUE);
        difficulty = minimum;
        break;

    case SB_RIGHT:
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, maximum, TRUE);
        difficulty = maximum;
        break;
    }

    m_nDifficulty = difficulty;
}

CSpeedDlg::CSpeedDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CSpeedDlg::IDD, pParent)
{
}

void CSpeedDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CSpeedDlg, CDialog)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL CSpeedDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar* pScrollBar = (CScrollBar*)GetDlgItem(IDC_GAME_SPEED);
    pScrollBar->SetScrollRange(1, 90, FALSE);
    pScrollBar->SetScrollPos(m_nSpeed);
    return TRUE;
}

void CSpeedDlg::OnHScroll(UINT scrollCode, UINT thumbPosition,
    CScrollBar* pScrollBar)
{
    CWnd* pWnd = GetDlgItem(IDC_GAME_SPEED);
    if (pWnd == pScrollBar)
    {
        int speed = m_nSpeed;
        int minimum = 1;
        int maximum = 90;
        int pageStep;

        ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
        pageStep = (maximum - minimum + 1) / 10;

        switch (scrollCode)
        {
        case SB_LINELEFT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (minimum < speed)
                --speed;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_LINERIGHT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (maximum > speed)
                ++speed;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_PAGELEFT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (speed - pageStep > minimum)
                speed = speed - pageStep;
            else
                speed = minimum;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_PAGERIGHT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (pageStep + speed < maximum)
                speed = pageStep + speed;
            else
                speed = maximum;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            speed = (int)thumbPosition;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_LEFT:
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, minimum, TRUE);
            speed = minimum;
            break;

        case SB_RIGHT:
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, maximum, TRUE);
            speed = maximum;
            break;
        }

        m_nSpeed = speed;
    }
}

CWorldSizeDlg::CWorldSizeDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CWorldSizeDlg::IDD, pParent)
{
}

void CWorldSizeDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CWorldSizeDlg, CDialog)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL CWorldSizeDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar* pScrollBar = (CScrollBar*)GetDlgItem(IDC_WORLD_SIZE);
    pScrollBar->SetScrollRange(1, 3, TRUE);
    pScrollBar->SetScrollPos(m_nWorldSize);
    return TRUE;
}

void CWorldSizeDlg::OnHScroll(UINT scrollCode, UINT thumbPosition,
    CScrollBar* pScrollBar)
{
    CWnd* pWnd = GetDlgItem(IDC_WORLD_SIZE);
    if (pWnd == pScrollBar)
    {
        int worldSize = m_nWorldSize;
        int minimum = 1;
        int maximum = 3;
        int pageStep;

        ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
        pageStep = 1;

        switch (scrollCode)
        {
        case SB_LINELEFT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (minimum < worldSize)
                --worldSize;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_LINERIGHT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (maximum > worldSize)
                ++worldSize;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_PAGELEFT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (worldSize - pageStep > minimum)
                worldSize = worldSize - pageStep;
            else
                worldSize = minimum;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_PAGERIGHT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (pageStep + worldSize < maximum)
                worldSize = pageStep + worldSize;
            else
                worldSize = maximum;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            worldSize = (int)thumbPosition;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_LEFT:
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, minimum, TRUE);
            worldSize = minimum;
            break;

        case SB_RIGHT:
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, maximum, TRUE);
            worldSize = maximum;
            break;
        }

        m_nWorldSize = worldSize;
    }
}
