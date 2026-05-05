// Origin: fn_00412820, fn_004128d0, fn_00413200, fn_00413380, fn_00413930, fn_004139d0, fn_00413a60, fn_00413af0, fn_00413b60, fn_00413bd0, fn_00413be0, fn_00413bf0, fn_00413c40, fn_00413dd0, fn_00413e40, fn_00413eb0, fn_00413ec0, fn_00413ed0, fn_00413f20, fn_004140b0, fn_00414120, fn_00414190, fn_004141a0, fn_004141b0, fn_00414200, fn_00414380
#if !_SPANISH
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English round rm-header-1: nine of CONVERSE's 25 header stand-ins precede
// the SDK declarations instead. Recorded sweep 0..25: 9..14 restore
// RunModal's cached import registers without changing any other native body.
// Never referenced, emits no code or storage; the TU total is unchanged.
extern int symbolPhaseSpeechHeader000, symbolPhaseSpeechHeader001, symbolPhaseSpeechHeader002, symbolPhaseSpeechHeader003,
    symbolPhaseSpeechHeader004, symbolPhaseSpeechHeader005, symbolPhaseSpeechHeader006, symbolPhaseSpeechHeader007,
    symbolPhaseSpeechHeader008;
#endif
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
#if !_SPANISH
    // Unknown original locals; unused, zero credit (AGENTS.md).
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2,
        symbolPhaseLocal3, symbolPhaseLocal4, symbolPhaseLocal5,
        symbolPhaseLocal6, symbolPhaseLocal7, symbolPhaseLocal8,
        symbolPhaseLocal9, symbolPhaseLocal10, symbolPhaseLocal11,
        symbolPhaseLocal12;
#endif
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

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original declarations before the next function;
// English consumes 64 slots for the canonical document declarations: 184 here.
// The smaller period-32 count changes Speed's two CMP bytes.
// Never referenced, emits no code or storage.
extern int symbolPhaseSpeed0, symbolPhaseSpeed1, symbolPhaseSpeed2,
    symbolPhaseSpeed3, symbolPhaseSpeed4
#if !_SPANISH
    , symbolPhaseSpeed5, symbolPhaseSpeed6, symbolPhaseSpeed7,
    symbolPhaseSpeed8, symbolPhaseSpeed9, symbolPhaseSpeed10,
    symbolPhaseSpeed11, symbolPhaseSpeed12, symbolPhaseSpeed13,
    symbolPhaseSpeed14, symbolPhaseSpeed15, symbolPhaseSpeed16,
    symbolPhaseSpeed17, symbolPhaseSpeed18, symbolPhaseSpeed19,
    symbolPhaseSpeed20, symbolPhaseSpeed21, symbolPhaseSpeed22,
    symbolPhaseSpeed23, symbolPhaseSpeed24, symbolPhaseSpeed25,
    symbolPhaseSpeed26, symbolPhaseSpeed27, symbolPhaseSpeed28,
    symbolPhaseSpeed29, symbolPhaseSpeed30, symbolPhaseSpeed31,
    symbolPhaseSpeed32, symbolPhaseSpeed33, symbolPhaseSpeed34,
    symbolPhaseSpeed35, symbolPhaseSpeed36, symbolPhaseSpeed37,
    symbolPhaseSpeed38, symbolPhaseSpeed39, symbolPhaseSpeed40,
    symbolPhaseSpeed41, symbolPhaseSpeed42, symbolPhaseSpeed43,
    symbolPhaseSpeed44, symbolPhaseSpeed45, symbolPhaseSpeed46,
    symbolPhaseSpeed47, symbolPhaseSpeed48, symbolPhaseSpeed49,
    symbolPhaseSpeed50, symbolPhaseSpeed51, symbolPhaseSpeed52,
    symbolPhaseSpeed53, symbolPhaseSpeed54, symbolPhaseSpeed55,
    symbolPhaseSpeed56, symbolPhaseSpeed57, symbolPhaseSpeed58,
    symbolPhaseSpeed59, symbolPhaseSpeed60, symbolPhaseSpeed61,
    symbolPhaseSpeed62, symbolPhaseSpeed63, symbolPhaseSpeed64,
    symbolPhaseSpeed65, symbolPhaseSpeed66, symbolPhaseSpeed67,
    symbolPhaseSpeed68, symbolPhaseSpeed69, symbolPhaseSpeed70,
    symbolPhaseSpeed71, symbolPhaseSpeed72, symbolPhaseSpeed73,
    symbolPhaseSpeed74, symbolPhaseSpeed75, symbolPhaseSpeed76,
    symbolPhaseSpeed77, symbolPhaseSpeed78, symbolPhaseSpeed79,
    symbolPhaseSpeed80, symbolPhaseSpeed81, symbolPhaseSpeed82,
    symbolPhaseSpeed83, symbolPhaseSpeed84, symbolPhaseSpeed85,
    symbolPhaseSpeed86, symbolPhaseSpeed87, symbolPhaseSpeed88,
    symbolPhaseSpeed89, symbolPhaseSpeed90, symbolPhaseSpeed91,
    symbolPhaseSpeed92, symbolPhaseSpeed93, symbolPhaseSpeed94,
    symbolPhaseSpeed95, symbolPhaseSpeed96, symbolPhaseSpeed97,
    symbolPhaseSpeed98, symbolPhaseSpeed99, symbolPhaseSpeed100,
    symbolPhaseSpeed101, symbolPhaseSpeed102, symbolPhaseSpeed103,
    symbolPhaseSpeed104, symbolPhaseSpeed105, symbolPhaseSpeed106,
    symbolPhaseSpeed107, symbolPhaseSpeed108, symbolPhaseSpeed109,
    symbolPhaseSpeed110, symbolPhaseSpeed111, symbolPhaseSpeed112,
    symbolPhaseSpeed113, symbolPhaseSpeed114, symbolPhaseSpeed115,
    symbolPhaseSpeed116, symbolPhaseSpeed117, symbolPhaseSpeed118,
    symbolPhaseSpeed119, symbolPhaseSpeed120, symbolPhaseSpeed121,
    symbolPhaseSpeed122, symbolPhaseSpeed123, symbolPhaseSpeed124,
    symbolPhaseSpeed125, symbolPhaseSpeed126, symbolPhaseSpeed127,
    symbolPhaseSpeed128, symbolPhaseSpeed129, symbolPhaseSpeed130,
    symbolPhaseSpeed131, symbolPhaseSpeed132, symbolPhaseSpeed133,
    symbolPhaseSpeed134, symbolPhaseSpeed135, symbolPhaseSpeed136,
    symbolPhaseSpeed137, symbolPhaseSpeed138, symbolPhaseSpeed139,
    symbolPhaseSpeed140, symbolPhaseSpeed141, symbolPhaseSpeed142,
    symbolPhaseSpeed143, symbolPhaseSpeed144, symbolPhaseSpeed145,
    symbolPhaseSpeed146, symbolPhaseSpeed147, symbolPhaseSpeed148,
    symbolPhaseSpeed149, symbolPhaseSpeed150, symbolPhaseSpeed151,
    symbolPhaseSpeed152, symbolPhaseSpeed153, symbolPhaseSpeed154,
    symbolPhaseSpeed155, symbolPhaseSpeed156, symbolPhaseSpeed157,
    symbolPhaseSpeed158, symbolPhaseSpeed159, symbolPhaseSpeed160,
    symbolPhaseSpeed161, symbolPhaseSpeed162, symbolPhaseSpeed163,
    symbolPhaseSpeed164, symbolPhaseSpeed165, symbolPhaseSpeed166,
    symbolPhaseSpeed167, symbolPhaseSpeed168, symbolPhaseSpeed169,
    symbolPhaseSpeed170, symbolPhaseSpeed171, symbolPhaseSpeed172,
    symbolPhaseSpeed173, symbolPhaseSpeed174, symbolPhaseSpeed175,
    symbolPhaseSpeed176, symbolPhaseSpeed177, symbolPhaseSpeed178,
    symbolPhaseSpeed179, symbolPhaseSpeed180, symbolPhaseSpeed181,
    symbolPhaseSpeed182, symbolPhaseSpeed183
#endif
    ;
void CSpeedDlg::OnHScroll(UINT scrollCode, UINT thumbPosition,
    CScrollBar* pScrollBar)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2, symbolPhaseLocal3,
        symbolPhaseLocal4, symbolPhaseLocal5, symbolPhaseLocal6, symbolPhaseLocal7,
        symbolPhaseLocal8, symbolPhaseLocal9, symbolPhaseLocal10, symbolPhaseLocal11;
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

#if !_SPANISH
// Unknown original declarations, zero credit; never referenced, no code/storage.
// Bounded last-callback sweep: 12 before, none inside; other bodies unchanged.
extern int symbolPhaseWorldSizeScroll00, symbolPhaseWorldSizeScroll01, symbolPhaseWorldSizeScroll02, symbolPhaseWorldSizeScroll03,
    symbolPhaseWorldSizeScroll04, symbolPhaseWorldSizeScroll05, symbolPhaseWorldSizeScroll06, symbolPhaseWorldSizeScroll07,
    symbolPhaseWorldSizeScroll08, symbolPhaseWorldSizeScroll09, symbolPhaseWorldSizeScroll10, symbolPhaseWorldSizeScroll11;
#endif

#if !_SPANISH
extern int symbolPhaseRandomPacked096, symbolPhaseRandomPacked097, symbolPhaseRandomPacked098, symbolPhaseRandomPacked099,
    symbolPhaseRandomPacked100, symbolPhaseRandomPacked101, symbolPhaseRandomPacked102, symbolPhaseRandomPacked103,
    symbolPhaseRandomPacked104, symbolPhaseRandomPacked105, symbolPhaseRandomPacked106, symbolPhaseRandomPacked107,
    symbolPhaseRandomPacked108, symbolPhaseRandomPacked109, symbolPhaseRandomPacked110;

#endif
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
