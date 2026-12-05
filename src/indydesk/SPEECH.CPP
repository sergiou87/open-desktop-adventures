// Speech bubble dialog with its three bitmap buttons, plus the small
// "please wait", difficulty, speed and world size dialogs.
#include <afxwin.h>
#include <afxext.h>
#include "SPEECHDN.H"
#include "WORLDDLG.H"
#include "RENDER.H"
#include "SPEECHUP.H"
#include "SPEECHOK.H"
#include "WAITDLG.H"
#include "DIFFDLG.H"
#include "WINGAPI.H"
#include "SPEEDDLG.H"
#include "SPEECH.H"
#include "RESOURCE.H"
#include "game_layout.h"

#define IDC_SPEECH_TEXT 0x70
#define IDC_SPEECH_ACCEPT 0x71
#define IDC_SPEECH_UP 0x73
#define IDC_SPEECH_DOWN 0x72
#define IDC_WAIT_TEXT 0x80
#define IDC_DIFFICULTY 103
#define IDC_GAME_SPEED 143
#define IDC_WORLD_SIZE 144
#define MAX_SPEECH_LINES 5
#define BUTTON_STATE_PUSHED 0x0004

BEGIN_MESSAGE_MAP(CSpeechDlg, CDialog)
    ON_EN_SETFOCUS(IDC_SPEECH_TEXT, OnSetfocusText)
    ON_WM_CTLCOLOR()
    ON_WM_PAINT()
    ON_BN_CLICKED(IDC_SPEECH_ACCEPT, OnAccept)
    ON_BN_CLICKED(IDC_SPEECH_UP, OnUp)
    ON_BN_CLICKED(IDC_SPEECH_DOWN, OnDown)
    ON_WM_TIMER()
    ON_WM_KEYDOWN()
    ON_WM_ACTIVATE()
END_MESSAGE_MAP()

BEGIN_MESSAGE_MAP(CSpeechOkBt, CBitmapButton)
    ON_WM_KEYDOWN()
    ON_WM_GETDLGCODE()
END_MESSAGE_MAP()

BEGIN_MESSAGE_MAP(CSpeechUpBt, CBitmapButton)
    ON_WM_KEYDOWN()
    ON_WM_GETDLGCODE()
END_MESSAGE_MAP()

BEGIN_MESSAGE_MAP(CSpeechDnBt, CBitmapButton)
    ON_WM_KEYDOWN()
    ON_WM_GETDLGCODE()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// Speech dialog buttons
// Native C++ owns each MFC base exactly once; button handlers remain unchanged.
CSpeechUpBt::CSpeechUpBt() = default;
CSpeechUpBt::~CSpeechUpBt() = default;
CSpeechOkBt::CSpeechOkBt() = default;
CSpeechOkBt::~CSpeechOkBt() = default;
CSpeechDnBt::CSpeechDnBt() = default;
CSpeechDnBt::~CSpeechDnBt() = default;

void CSpeechUpBt::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    CSpeechDlg *pDlg = (CSpeechDlg *)GetParent();
    if (pDlg == NULL) return;
    switch (nChar) {
    case VK_UP:
        pDlg->m_btnUp.GetState();
        if (pDlg->m_btnUp.IsWindowEnabled()) pDlg->OnUp();
        break;
    case VK_DOWN:
        pDlg->m_btnDown.GetState();
        if (pDlg->m_btnDown.IsWindowEnabled()) pDlg->OnDown();
        break;
    case VK_SELECT:
        pDlg->m_btnOK.GetState();
        if (pDlg->m_btnOK.IsWindowEnabled()) pDlg->OnAccept();
        break;
    }
}

void CSpeechDnBt::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    CSpeechDlg *pDlg = (CSpeechDlg *)GetParent();
    if (pDlg == NULL) return;
    switch (nChar) {
    case VK_UP:
        pDlg->m_btnUp.GetState();
        if (pDlg->m_btnUp.IsWindowEnabled()) pDlg->OnUp();
        break;
    case VK_DOWN:
        pDlg->m_btnDown.GetState();
        if (pDlg->m_btnDown.IsWindowEnabled()) pDlg->OnDown();
        break;
    case VK_SELECT:
        pDlg->m_btnOK.GetState();
        if (pDlg->m_btnOK.IsWindowEnabled()) pDlg->OnAccept();
        break;
    }
}

void CSpeechOkBt::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    CSpeechDlg *pDlg = (CSpeechDlg *)GetParent();
    if (pDlg == NULL) return;
    switch (nChar) {
    case VK_UP:
        pDlg->m_btnUp.GetState();
        if (pDlg->m_btnUp.IsWindowEnabled()) pDlg->OnUp();
        break;
    case VK_DOWN:
        pDlg->m_btnDown.GetState();
        if (pDlg->m_btnDown.IsWindowEnabled()) pDlg->OnDown();
        break;
    case VK_SELECT:
        pDlg->m_btnOK.GetState();
        if (pDlg->m_btnOK.IsWindowEnabled()) pDlg->OnAccept();
        break;
    }
}

UINT CSpeechUpBt::OnGetDlgCode() { return DLGC_WANTARROWS; }

UINT CSpeechDnBt::OnGetDlgCode() { return DLGC_WANTARROWS; }

UINT CSpeechOkBt::OnGetDlgCode() { return DLGC_WANTARROWS; }

/////////////////////////////////////////////////////////////////////////////
// CSpeechDlg

CSpeechDlg::CSpeechDlg(CWnd *pParent /*=NULL*/) : CDialog(CSpeechDlg::IDD, pParent)
{
    m_pParent = pParent;
    m_bInactive = -1;
    m_bPainted = m_bSound = m_bActive = m_n28 = 0;
    m_strText = "";
}

void CSpeechDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, IDC_SPEECH_TEXT, m_strText);
}

BOOL CSpeechDlg::OnInitDialog()
{
    CEdit *pEdit;
    CDC *pDC;
    CRect controlRect;
    CRect dialogRect;
    TEXTMETRIC textMetrics;

    CDialog::OnInitDialog();

    pEdit = (CEdit *)GetDlgItem(IDC_SPEECH_TEXT);
    // Portable speech text is already read-only, without a selection or caret.
#ifndef ODA_PORTABLE
    pEdit->SetSel(-1, 0);
    pEdit->HideCaret();
#endif
    m_nLines = pEdit->GetLineCount();

    pDC = pEdit->GetDC();
    pDC->GetTextMetrics(&textMetrics);
    m_nLineHeight = textMetrics.tmHeight;
    if (m_nLines < MAX_SPEECH_LINES)
        m_nTextHeight = m_nLines * m_nLineHeight;
    else
        m_nTextHeight = m_nLineHeight * MAX_SPEECH_LINES;
    m_nHeight = m_nTextHeight + 0x24;
    pEdit->ReleaseDC(pDC);

    pEdit->GetClientRect(&controlRect);
    m_nEditWidth = controlRect.right;
    GetWindowRect(&dialogRect);
    pEdit->GetWindowRect(&controlRect);
    m_nEditX = controlRect.left - dialogRect.left;
    m_nEditY = controlRect.top - dialogRect.top;

    if (m_nLines > MAX_SPEECH_LINES) SetTimer(IDT_SPEECH_SCROLL, 100, NULL);
    m_nTopLine = 0;

    m_btnOK.AutoLoad(IDC_SPEECH_ACCEPT, this);
    m_btnUp.AutoLoad(IDC_SPEECH_UP, this);
    m_btnDown.AutoLoad(IDC_SPEECH_DOWN, this);

    m_btnOK.GetWindowRect(&controlRect);
    m_nButtonX = controlRect.left - dialogRect.left;

    LayoutControls();
    return TRUE;
}

HBRUSH CSpeechDlg::OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor)
{
    switch (nCtlColor) {
    default: return CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    case CTLCOLOR_MSGBOX:
    case CTLCOLOR_EDIT: {
        HBRUSH hbrWhite = (HBRUSH)::GetStockObject(WHITE_BRUSH);
        pDC->SetBkColor(RGB(255, 255, 255));
        return hbrWhite;
    }
    case CTLCOLOR_LISTBOX:
    case CTLCOLOR_BTN:
    case CTLCOLOR_SCROLLBAR:
    case CTLCOLOR_STATIC: return CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    case CTLCOLOR_DLG: return (HBRUSH)::GetStockObject(NULL_BRUSH);
    }
}

void CSpeechDlg::OnAccept()
{
    ::KillTimer(m_hWnd, IDT_SPEECH_SCROLL);
    OnOK();
}

void CSpeechDlg::OnUp()
{
    CEdit *pEdit = (CEdit *)GetDlgItem(IDC_SPEECH_TEXT);
    if (m_nTopLine == 0) {
        if (m_nLines > MAX_SPEECH_LINES) {
            m_btnDown.EnableWindow(TRUE);
            m_btnDown.ShowWindow(SW_SHOW);
        }
    } else {
        pEdit->LineScroll(-1);
        if (--m_nTopLine == 0) m_btnUp.EnableWindow(FALSE);
        if (m_nLines - m_nTopLine > MAX_SPEECH_LINES) {
            m_btnDown.EnableWindow(TRUE);
            m_btnDown.ShowWindow(SW_SHOW);
        }
    }
}

void CSpeechDlg::OnDown()
{
    ((CEdit *)GetDlgItem(IDC_SPEECH_TEXT))->LineScroll(1);
    m_nTopLine++;
    if (m_nTopLine >= m_nLines - MAX_SPEECH_LINES) m_nTopLine = m_nLines - MAX_SPEECH_LINES;
    if (m_nTopLine > 0) {
        m_btnUp.EnableWindow(TRUE);
        m_btnUp.ShowWindow(SW_SHOW);
    }
    if (m_nLines - m_nTopLine <= MAX_SPEECH_LINES) {
        m_btnOK.EnableWindow(TRUE);
        m_btnOK.SetFocus();
        m_btnDown.EnableWindow(FALSE);
    }
}

void CSpeechDlg::LayoutControls()
{
    RECT initialClient;
    RECT parentRect;
    RECT clientRect;
    RECT buttonRect;
    CWnd *pParent;
    CWnd *pTextCtrl;
    int windowX, windowY;
    int halfBubbleWidth;

    GetClientRect(&initialClient);
    pParent = GetParent();
    if (pParent == NULL) {
        CenterWindow(NULL);
        return;
    }

    pParent->GetWindowRect(&parentRect);
    parentRect.top += ::GetSystemMetrics(SM_CYCAPTION) + ::GetSystemMetrics(SM_CYBORDER) +
                      ::GetSystemMetrics(SM_CYMENU);
    parentRect.left += ::GetSystemMetrics(SM_CXBORDER);

    GetClientRect(&clientRect);
#ifdef __PSP__
    const RECT play = oda::layout::current().play;
    int clampedAnchorX = m_nAnchorX;
    int clampedAnchorY = m_nAnchorY;
    if (clampedAnchorX < 0) clampedAnchorX = 0;
    if (clampedAnchorX > ODA_UI_PLAY_SIZE) clampedAnchorX = ODA_UI_PLAY_SIZE;
    if (clampedAnchorY < 0) clampedAnchorY = 0;
    if (clampedAnchorY > ODA_UI_PLAY_SIZE) clampedAnchorY = ODA_UI_PLAY_SIZE;
    const int screenAnchorX = oda::layout::logical_to_play_x(play, clampedAnchorX);
    const int screenAnchorY = oda::layout::logical_to_play_y(play, clampedAnchorY);
    int editHeight = m_nTextHeight - 10;
    if (m_nLines == 1)
        editHeight = m_nTextHeight + 2;
    else if (m_nLines == 2)
        editHeight = m_nTextHeight - 2;
    else if (m_nLines == 3)
        editHeight = m_nTextHeight - 4;
    const int bubbleBottom = editHeight + ((m_nLines == 1) ? m_nEditY + 8 : m_nEditY + 4);
    const int tailHeight = 16;
    halfBubbleWidth = clientRect.right / 2;
    windowX = screenAnchorX - halfBubbleWidth;
    if (windowX < 0) windowX = 0;
    if (windowX + clientRect.right - 10 > play.right - 2)
        windowX = play.right - 2 - (clientRect.right - 10);
    if (windowX < 0) windowX = 0;
    m_nTailX = screenAnchorX;
    if (screenAnchorY - 8 - (bubbleBottom + tailHeight) >= 0) {
        m_nSide = 1;
        windowY = screenAnchorY - 8 - (bubbleBottom + tailHeight);
    } else {
        m_nSide = 2;
        windowY = screenAnchorY + 10;
    }
    if (windowY + bubbleBottom > play.bottom - 2) windowY = play.bottom - 2 - bubbleBottom;
    if (windowY < 0) windowY = 0;
    windowX += parentRect.left;
    windowY += parentRect.top;
    SetWindowPos(pParent, windowX, windowY, -1, -1, SWP_NOSIZE | SWP_NOZORDER);
#else
    // Anchor is playfield-relative; edge branches retain the fixed tail offsets.
    halfBubbleWidth = clientRect.right / 2;
    if (m_nAnchorX - halfBubbleWidth < 16) {
        windowX = 6;
        if (m_nAnchorX < 32)
            m_nTailX = 20;
        else
            m_nTailX = m_nAnchorX + 8;
    } else if (m_nAnchorX + halfBubbleWidth > 284) {
        windowX = 284 - clientRect.right;
        if (m_nAnchorX > 256)
            m_nTailX = 268;
        else
            m_nTailX = m_nAnchorX + 8;
    } else {
        windowX = m_nAnchorX - halfBubbleWidth;
        m_nTailX = m_nAnchorX + 8;
    }

    if (m_nAnchorY >= m_nHeight) {
        windowY = m_nAnchorY - m_nHeight;
        m_nSide = 1;
    } else {
        windowY = m_nAnchorY + 30;
        m_nSide = 2;
    }

    windowX += parentRect.left + 16 + oda::layout::play_shift_x();
    windowY += parentRect.top + oda::layout::play_shift_y();
    if (m_nSide == 1) {
        switch (m_nLines) {
        default:
            SetWindowPos(pParent, windowX, windowY + 8, -1, -1, SWP_NOSIZE | SWP_NOZORDER);
            break;
        case 1:
            SetWindowPos(pParent, windowX, windowY - 8, -1, -1, SWP_NOSIZE | SWP_NOZORDER);
            break;
        case 2:
        case 3: SetWindowPos(pParent, windowX, windowY, -1, -1, SWP_NOSIZE | SWP_NOZORDER); break;
        }
    } else {
        SetWindowPos(pParent, windowX, windowY, -1, -1, SWP_NOSIZE | SWP_NOZORDER);
    }
#endif

    pTextCtrl = GetDlgItem(IDC_SPEECH_TEXT);
    switch (m_nLines) {
    default:
        pTextCtrl->SetWindowPos(this, m_nEditX, m_nEditY + 4, m_nEditWidth, m_nTextHeight - 10,
                                SWP_NOZORDER);
        m_btnOK.EnableWindow(FALSE);
        m_btnUp.EnableWindow(FALSE);
        m_btnDown.EnableWindow(TRUE);
        m_btnDown.ShowWindow(SW_SHOW);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnDown.SetWindowPos(this, m_nButtonX + buttonRect.left + 6, 3 * m_nLineHeight + 2,
                               m_nLineHeight, m_nLineHeight, SWP_NOSIZE | SWP_NOZORDER);
        m_btnUp.SetWindowPos(this, m_nButtonX + buttonRect.left + 6, 2 * (m_nLineHeight + 1),
                             m_nLineHeight, m_nLineHeight, SWP_NOSIZE | SWP_NOZORDER);
        m_btnOK.SetWindowPos(this, m_nButtonX + buttonRect.left + 6, 4 * m_nLineHeight + 2,
                             m_nLineHeight, m_nLineHeight, SWP_NOSIZE | SWP_NOZORDER);
        break;

    case 1:
        pTextCtrl->SetWindowPos(this, m_nEditX, m_nEditY + 8, m_nEditWidth, m_nTextHeight + 2,
                                SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this, m_nButtonX + buttonRect.left + 6, m_nLineHeight + 4,
                             m_nLineHeight, m_nLineHeight, SWP_NOSIZE | SWP_NOZORDER);
        break;

    case 2:
        pTextCtrl->SetWindowPos(this, m_nEditX, m_nEditY + 4, m_nEditWidth, m_nTextHeight - 2,
                                SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this, m_nButtonX + buttonRect.left + 6, 2 * (m_nLineHeight - 3),
                             m_nLineHeight, m_nLineHeight, SWP_NOSIZE | SWP_NOZORDER);
        break;

    case 3:
        pTextCtrl->SetWindowPos(this, m_nEditX, m_nEditY + 4, m_nEditWidth, m_nTextHeight - 4,
                                SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this, m_nButtonX + buttonRect.left + 6, 3 * m_nLineHeight - 8,
                             m_nLineHeight, m_nLineHeight, SWP_NOSIZE | SWP_NOZORDER);
        break;

    case 4:
        pTextCtrl->SetWindowPos(this, m_nEditX, m_nEditY + 4, m_nEditWidth, m_nTextHeight - 10,
                                SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this, m_nButtonX + buttonRect.left + 6, 4 * (m_nLineHeight - 3),
                             m_nLineHeight, m_nLineHeight, SWP_NOSIZE | SWP_NOZORDER);
        break;

    case MAX_SPEECH_LINES:
        pTextCtrl->SetWindowPos(this, m_nEditX, m_nEditY + 4, m_nEditWidth, m_nTextHeight - 10,
                                SWP_NOZORDER);
        m_btnOK.EnableWindow(TRUE);
        m_btnUp.EnableWindow(FALSE);
        m_btnUp.ShowWindow(SW_HIDE);
        m_btnDown.EnableWindow(FALSE);
        m_btnDown.ShowWindow(SW_HIDE);
        m_btnOK.GetClientRect(&buttonRect);
        m_btnOK.SetWindowPos(this, m_nButtonX + buttonRect.left + 6, 4 * m_nLineHeight + 2,
                             m_nLineHeight, m_nLineHeight, SWP_NOSIZE | SWP_NOZORDER);
        break;
    }
}

#include "DESKVIEW.H"

void CSpeechDlg::OnPaint()
{
    if (m_pParent != NULL) {
        if (m_bPainted > 0) {
            int wasActive = m_bActive;
            ShowWindow(SW_HIDE);
            ((CDeskcppView *)m_pParent)->present(NULL);
            if (wasActive) {
                ShowWindow(SW_SHOW);
                m_bActive = 0;
            } else {
                ShowWindow(SW_SHOWNOACTIVATE);
                m_bInactive = 0;
            }
        } else
            m_bPainted = 1;
    }

    CEdit *pEdit = (CEdit *)GetDlgItem(IDC_SPEECH_TEXT);
#ifndef ODA_PORTABLE
    pEdit->HideCaret();
    pEdit->SetSel(-1, 0);
#endif

    CPaintDC dc(this);
    CPen pen(PS_SOLID, 1, RGB(255, 255, 255));
    CBrush brush(RGB(255, 255, 255));
    CPoint cornerSize(16, 16);
    CRect editRect;
    CRect dialogRect;
    pEdit->GetClientRect(&editRect);
    GetClientRect(&dialogRect);
    dialogRect.top += 16;
    editRect.bottom += (m_nLines == 1) ? m_nEditY + 8 : m_nEditY + 4;
    dialogRect.left += 10;
    dialogRect.right -= 10;
    CPen *pOldPen = dc.SelectObject(&pen);
    CBrush *pOldBrush = dc.SelectObject(&brush);
    CRect bubble;
    bubble.left = dialogRect.left;
    bubble.top = dialogRect.top;
    bubble.right = dialogRect.right;
    bubble.bottom = editRect.bottom;
    dc.RoundRect(&bubble, cornerSize);

    CPoint tailPoints[3];
    CRect parentRect;
    GetParent()->GetWindowRect(&parentRect);
    parentRect.left += ::GetSystemMetrics(SM_CXBORDER);
    GetWindowRect(&dialogRect);
#ifdef __PSP__
    int tipX = (parentRect.left + m_nTailX) - dialogRect.left;
    if (tipX < bubble.left + 12) tipX = bubble.left + 12;
    if (tipX > bubble.right - 12) tipX = bubble.right - 12;
    tailPoints[0].x = tipX;
    tailPoints[1].x = tipX;
    tailPoints[2].x = (tipX >= (bubble.left + bubble.right) / 2) ? (tipX - 14) : (tipX + 14);
    if (m_nSide == 2) {
        tailPoints[0].y = bubble.top;
        tailPoints[1].y = bubble.top - 16;
        tailPoints[2].y = bubble.top;
    } else {
        tailPoints[0].y = bubble.bottom;
        tailPoints[1].y = bubble.bottom + 16;
        tailPoints[2].y = bubble.bottom;
    }
#else
    int parentOffsetX = dialogRect.left - parentRect.left - 4 - oda::layout::play_shift_x();
    if (m_nTailX >= 0x90) {
        if (m_nTailX > 0x100) {
            tailPoints[1].x = m_nTailX - parentOffsetX + 6;
            tailPoints[0].x = m_nTailX - parentOffsetX + 6;
            tailPoints[2].x = m_nTailX - parentOffsetX - 10;
        } else {
            tailPoints[1].x = m_nTailX - parentOffsetX;
            tailPoints[0].x = m_nTailX - parentOffsetX;
            tailPoints[2].x = m_nTailX - parentOffsetX - 16;
        }
    } else if (m_nTailX < 0x20) {
        tailPoints[1].x = m_nTailX - 10;
        tailPoints[0].x = m_nTailX - 10;
        tailPoints[2].x = m_nTailX + 6;
    } else {
        tailPoints[1].x = m_nTailX - parentOffsetX;
        tailPoints[0].x = m_nTailX - parentOffsetX;
        tailPoints[2].x = m_nTailX - parentOffsetX + 16;
    }
    switch (m_nSide) {
    case 1:
        tailPoints[0].y =
            (m_nTailX >= 0x20 && m_nTailX <= 0x100) ? bubble.bottom : bubble.bottom - 6;
        tailPoints[1].y = bubble.bottom + 16;
        tailPoints[2].y = bubble.bottom;
        break;
    case 2:
        tailPoints[0].y = (m_nTailX >= 0x20 && m_nTailX <= 0x100) ? bubble.top : bubble.top + 6;
        tailPoints[1].y = bubble.top - 16;
        tailPoints[2].y = bubble.top;
        break;
    }
#endif
    dc.Polygon(tailPoints, sizeof(tailPoints) / sizeof(tailPoints[0]));
    dc.SelectObject(pOldBrush);
    dc.SelectObject(pOldPen);
}

void CSpeechDlg::OnSetfocusText()
{
#ifndef ODA_PORTABLE
    ((CEdit *)GetDlgItem(IDC_SPEECH_TEXT))->SetSel(-1, 0);
#endif
}

void CSpeechDlg::OnTimer(UINT nIDEvent)
{
    UINT buttonState;

    if (m_bSound) WaveMixPump();

    buttonState = m_btnDown.GetState();
    if (m_btnDown.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED)) {
        OnDown();
        return;
    }

    buttonState = m_btnUp.GetState();
    if (m_btnUp.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED)) OnUp();
}

void CSpeechDlg::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    UINT buttonState;

    switch (nChar) {
    case VK_UP:
        buttonState = m_btnUp.GetState();
        if (m_btnUp.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED)) {
            OnUp();
            return;
        }
        break;
    case VK_DOWN:
        buttonState = m_btnDown.GetState();
        if (m_btnDown.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED)) {
            OnDown();
            return;
        }
        break;
    case VK_SELECT:
        buttonState = m_btnOK.GetState();
        if (m_btnOK.IsWindowEnabled() && (buttonState & BUTTON_STATE_PUSHED)) {
            OnAccept();
            return;
        }
        break;
    default: CDialog::OnKeyDown(nChar, nRepCnt, nFlags); return;
    }
    CDialog::OnKeyDown(nChar, nRepCnt, nFlags);
}

/////////////////////////////////////////////////////////////////////////////
// CWaitDlg

CWaitDlg::CWaitDlg(CWnd *pParent /*=NULL*/) : CDialog(CWaitDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CWaitDlg)
    //}}AFX_DATA_INIT
    Create(CWaitDlg::IDD, pParent);
}

void CWaitDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CWaitDlg)
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CWaitDlg, CDialog)
END_MESSAGE_MAP()

BOOL CWaitDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    CWnd *pParent = GetParent();
    if (pParent != NULL) {
        CRect parentRect;
        CRect dialogRect;
        pParent->GetWindowRect(&parentRect);
        GetWindowRect(&dialogRect);
        SetWindowPos(NULL,
                     parentRect.left + 12 + oda::layout::play_shift_x() +
                         (288 - dialogRect.Width()) / 2,
                     parentRect.bottom - 24 - oda::layout::play_bottom_shift() -
                         dialogRect.Height(),
                     0, 0, SWP_NOSIZE | SWP_NOZORDER);
    }
    return TRUE;
}

// Status slot 1 is the only supported selector, not a raw control ID.
void CWaitDlg::SetText(const CString &text, int textSlot)
{
    CWnd *pTextCtrl;

    switch (textSlot) {
    case 1:
        pTextCtrl = GetDlgItem(IDC_WAIT_TEXT);
        pTextCtrl->SetWindowText(text);
        break;
    }
}

void CWaitDlg::Close() { DestroyWindow(); }

void CSpeechDlg::OnActivate(UINT nState, CWnd *pWndOther, BOOL bMinimized)
{
    switch (nState) {
    case WA_INACTIVE:
        m_bInactive = 0;
        m_bActive = 0;
        CDialog::OnActivate(nState, pWndOther, bMinimized);
        m_bActive = 0;
        break;
    default:
        m_bInactive = 0;
        m_bActive = 1;
        CDialog::OnActivate(nState, pWndOther, bMinimized);
        break;
    }
}
/////////////////////////////////////////////////////////////////////////////
// CDifficultyDlg

CDifficultyDlg::CDifficultyDlg(CWnd *pParent /*=NULL*/) : CDialog(CDifficultyDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CDifficultyDlg)
    //}}AFX_DATA_INIT
}

void CDifficultyDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CDifficultyDlg)
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CDifficultyDlg, CDialog)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL CDifficultyDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar *pScrollBar = (CScrollBar *)GetDlgItem(IDC_DIFFICULTY);
    pScrollBar->SetScrollRange(1, 100, FALSE);
    pScrollBar->SetScrollPos(m_nDifficulty);
    return TRUE;
}

void CDifficultyDlg::OnHScroll(UINT scrollCode, UINT thumbPosition, CScrollBar *pScrollBar)
{
    if (GetDlgItem(IDC_DIFFICULTY) != pScrollBar) return;

    int difficulty = m_nDifficulty;
    int minimum = 1;
    int maximum = 100;
    ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
    int pageStep = (maximum - minimum + 1) / 10;

    switch (scrollCode) {
    case SB_LINELEFT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty > minimum) --difficulty;
        ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, difficulty, TRUE);
        break;

    case SB_LINERIGHT:
        difficulty = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
        if (difficulty < maximum) ++difficulty;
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
/////////////////////////////////////////////////////////////////////////////
// CSpeedDlg

CSpeedDlg::CSpeedDlg(CWnd *pParent /*=NULL*/) : CDialog(CSpeedDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CSpeedDlg)
    //}}AFX_DATA_INIT
}

void CSpeedDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CSpeedDlg)
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CSpeedDlg, CDialog)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL CSpeedDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar *pScrollBar = (CScrollBar *)GetDlgItem(IDC_GAME_SPEED);
    pScrollBar->SetScrollRange(1, 90, FALSE);
    pScrollBar->SetScrollPos(m_nSpeed);
    return TRUE;
}

void CSpeedDlg::OnHScroll(UINT scrollCode, UINT thumbPosition, CScrollBar *pScrollBar)
{
    if (GetDlgItem(IDC_GAME_SPEED) == pScrollBar) {
        int speed = m_nSpeed;
        int minimum = 1;
        int maximum = 90;
        int pageStep;

        ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
        pageStep = (maximum - minimum + 1) / 10;

        switch (scrollCode) {
        case SB_LINELEFT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (minimum < speed) --speed;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, speed, TRUE);
            break;

        case SB_LINERIGHT:
            speed = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (maximum > speed) ++speed;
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
/////////////////////////////////////////////////////////////////////////////
// CWorldSizeDlg

CWorldSizeDlg::CWorldSizeDlg(CWnd *pParent /*=NULL*/) : CDialog(CWorldSizeDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CWorldSizeDlg)
    //}}AFX_DATA_INIT
}

void CWorldSizeDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CWorldSizeDlg)
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CWorldSizeDlg, CDialog)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL CWorldSizeDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow();

    CScrollBar *pScrollBar = (CScrollBar *)GetDlgItem(IDC_WORLD_SIZE);
    pScrollBar->SetScrollRange(WORLD_SIZE_SMALL, WORLD_SIZE_LARGE, TRUE);
    pScrollBar->SetScrollPos(m_nWorldSize);
    return TRUE;
}

void CWorldSizeDlg::OnHScroll(UINT scrollCode, UINT thumbPosition, CScrollBar *pScrollBar)
{
    if (GetDlgItem(IDC_WORLD_SIZE) == pScrollBar) {
        int worldSize = m_nWorldSize;
        int minimum = WORLD_SIZE_SMALL;
        int maximum = WORLD_SIZE_LARGE;
        int pageStep;

        ::GetScrollRange(pScrollBar->m_hWnd, SB_CTL, &minimum, &maximum);
        pageStep = 1;

        switch (scrollCode) {
        case SB_LINELEFT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (minimum < worldSize) --worldSize;
            ::SetScrollPos(pScrollBar->m_hWnd, SB_CTL, worldSize, TRUE);
            break;

        case SB_LINERIGHT:
            worldSize = ::GetScrollPos(pScrollBar->m_hWnd, SB_CTL);
            if (maximum > worldSize) ++worldSize;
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
