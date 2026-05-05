// Origin: fn_00412820, fn_004128d0, fn_00413200, fn_00413380, fn_00413930, fn_004139d0, fn_00413a60
#include <afxwin.h>
#include <afxext.h>
#include "SCROLL.H"
#include "DESKDOC.H"
#include "ZENTITY.H"
#include "DESKVIEW.H"
#include <time.h>
#include <string.h>
#include "ANIM.H"
#include "PUZZLE.H"
#include "WAVMIX.H"
#include "WAVEPUMP.H"
#include <stdlib.h>
#include "DIFFDLG.H"
#include "SPEEDDLG.H"
#include "WORLDDLG.H"
#include "STATISTICS.H"
#include "TILE.H"
#include "WORLD.H"
#include <stdio.h>
#include "STATDLG.H"
#include <windows.h>
#include "CONVERSE.H"
#include "ITEMPLAC.H"
#include "RESOURCE.H"

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for unknown original header/file-scope declarations
// (30 since DESKVIEW.H declares the inline GetDocument, swept 0..255).
// Never referenced, emits no code or storage.
// Round te-objat-1: 30 -> 25 since DESKVIEW.H declares objectAt (five symbols).
// English round rm-header-1: nine move before SPDLG's SDK include, leaving
// sixteen here; method parameters and the TU total keep their phase.
// History declarations and the shared layout include consume existing slots.
// Spanish's remaining slots split around layout/modal definitions.
// RESOURCE.H replaces one more original header-declaration slot.
extern int symbolPhaseConverseHead001,
    symbolPhaseConverseHead002, symbolPhaseConverseHead003,
    symbolPhaseConverseHead004, symbolPhaseConverseHead005,
    symbolPhaseConverseHead006, symbolPhaseConverseHead007,
    symbolPhaseConverseHead008, symbolPhaseConverseHead009,
    symbolPhaseConverseHead010, symbolPhaseConverseHead011,
    symbolPhaseConverseHead012
#if _SPANISH
    , symbolPhaseConverseHead013
#endif
    ;

const char *conversationFontFace = "MS Sans Serif";
#if _SPANISH
CDeskcppDoc *g_pDoc = NULL;
#endif

ConversationController::ConversationController(CDeskcppView *view)
{
    m_pView = view;
    m_nLegacy = 0;
    m_bPainted = 0;
    m_hWaveMix = 0;
    m_nInactive = -1;
    m_bActive = 0;
    m_text = "";
    m_pParent = view;
    m_bFixedPosition = 0;
    m_bAtEnd = 0;
}

#if _SPANISH
#include "CONVLAY.INL"
#endif

// Preserve the original font/DC ownership quirks and message filtering.
// Complete native/EH/switch extents are provisional, not padded to fit.
#if _SPANISH
extern int symbolPhaseCell091, symbolPhaseCell092, symbolPhaseCell093, symbolPhaseCell094,
    symbolPhaseCell095, symbolPhaseCell096, symbolPhaseCell097, symbolPhaseCell098,
    symbolPhaseCell099, symbolPhaseCell100, symbolPhaseCell101, symbolPhaseCell102;

#endif
BOOL ConversationController::RunModal()
{
    MSG msg;
    POINT point;
    RECT bounds;
    TEXTMETRIC metrics;
    m_pView->m_bBusy = TRUE;
    m_pView->m_edit.ShowWindow(SW_HIDE);
    m_pView->m_button1.ShowWindow(SW_HIDE);
    m_pView->m_button2.ShowWindow(SW_HIDE);
    m_pView->m_button3.ShowWindow(SW_HIDE);
    m_pView->m_edit.SetRedraw(FALSE);
    m_pView->m_button1.SetRedraw(FALSE);
    m_pView->m_button2.SetRedraw(FALSE);
    m_pView->m_button3.SetRedraw(FALSE);
    HDC bitmapDC = m_pView->m_pState->bitmap->dc;
    HFONT font = ::CreateFont(-8, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH, conversationFontFace);
    ::SelectObject(bitmapDC, font);
    ::GetTextMetrics(bitmapDC, &metrics);
    m_nLineHeight = metrics.tmHeight;
    m_nCharWidth = metrics.tmAveCharWidth;
    m_pView->m_edit.SetWindowText(m_text);
    m_nLineCount = m_pView->m_edit.GetLineCount();
    m_nLines = m_nLineCount;
    m_bScrollable = FALSE;
    if (m_nLines > 5) {
        m_bScrollable = TRUE;
        m_nBottomLine = 5;
        m_nLines = 5;
    }
    if (m_nLines == 1)
        m_nTextHeight = m_nLineHeight + 1;
    else if (m_nLines < 5)
        m_nTextHeight = m_nLineHeight * m_nLines;
    else
        m_nTextHeight = m_nLineHeight * 5;
    m_nEditWidth = m_nCharWidth * 26;
    m_nHeight = m_nTextHeight + 10;
    m_nWidth = m_nEditWidth + 40;
    m_nTopLine = 0;
    LayoutControls();
    m_pView->m_bConversationDone = FALSE;
    if (m_pView->m_state760 == 1)
        m_pView->m_bConversationDone = TRUE;

    bounds.top = m_bubble.top - m_pView->m_pState->viewport.top;
    bounds.left = m_bubble.left - m_pView->m_pState->viewport.left;
    bounds.right = bounds.left + m_nWidth;
    bounds.bottom = bounds.top + m_nHeight;
    while (!m_pView->m_bConversationDone) {
        if (::GetMessage(&msg, NULL, 0, 0) <= 0) {
            m_pView->m_bBusy = FALSE;
            return FALSE;
        }
        switch (msg.message) {
        case WM_NCLBUTTONDOWN:
            if (msg.wParam == HTCLOSE) {
                ::MessageBeep((UINT)-1);
                continue;
            }
            break;
        case WM_COMMAND:
            if (LOWORD(msg.wParam) != ID_APP_EXIT)
                break;
            continue;
        case WM_KEYDOWN:
            switch (msg.wParam) {
            case VK_RETURN:
            case VK_ESCAPE:
                m_pView->m_state364 = 1;
                m_pView->m_bConversationDone = TRUE;
                continue;
            case VK_UP:
                ::DispatchMessage(&msg);
                OnUp();
                if (m_bScrollable)
                    ::SetTimer(m_pView->m_hWnd, IDT_SPEECH_SCROLL, 100, NULL);
                continue;
            case VK_DOWN:
                ::DispatchMessage(&msg);
                OnDown();
                if (m_bScrollable)
                    ::SetTimer(m_pView->m_hWnd, IDT_SPEECH_SCROLL, 100, NULL);
                continue;
            default:
                break;
            }
            break;
        case WM_KEYUP:
            ::DispatchMessage(&msg);
            if (m_bScrollable)
                ::KillTimer(m_pView->m_hWnd, IDT_SPEECH_SCROLL);
            continue;
        case WM_TIMER:
            if (msg.wParam == IDT_SPEECH_SCROLL)
                OnTimer(IDT_SPEECH_SCROLL);
            continue;
        case WM_LBUTTONDOWN:
            m_pView->m_state364 = 0;
            m_pView->m_state740 = 1;
            point.x = msg.pt.x;
            point.y = msg.pt.y;
            ::ScreenToClient(m_pView->m_hWnd, &point);
            if (!::PtInRect(&bounds, point) && m_bFixedPosition) {
                if (m_bScrollable) {
                    if (m_bAtEnd)
                        m_pView->m_bConversationDone = TRUE;
                    continue;
                }
                m_pView->m_bConversationDone = TRUE;
                continue;
            }
            if (::PtInRect(&m_okBounds, point)) {
                if (m_bScrollable) {
                    if (m_bAtEnd)
                        m_pView->m_bConversationDone = TRUE;
                    continue;
                }
                m_pView->m_bConversationDone = TRUE;
                continue;
            }
            if (::PtInRect(&m_downBounds, point)) {
                ::DispatchMessage(&msg);
                OnDown();
                if (m_bScrollable)
                    ::SetTimer(m_pView->m_hWnd, IDT_SPEECH_SCROLL, 100, NULL);
                continue;
            }
            if (::PtInRect(&m_upBounds, point)) {
                ::DispatchMessage(&msg);
                OnUp();
                if (m_bScrollable)
                    ::SetTimer(m_pView->m_hWnd, IDT_SPEECH_SCROLL, 100, NULL);
                continue;
            }
            if (::PtInRect(&m_textBounds, point))
                continue;
            // Original falls through and converts the message point again.
        case WM_LBUTTONDBLCLK:
            point.x = msg.pt.x;
            point.y = msg.pt.y;
            ::ScreenToClient(m_pView->m_hWnd, &point);
            if (::PtInRect(&m_textBounds, point))
                continue;
            break;
        case WM_LBUTTONUP:
            ::DispatchMessage(&msg);
            if (m_bScrollable)
                ::KillTimer(m_pView->m_hWnd, IDT_SPEECH_SCROLL);
            continue;
        case WM_RBUTTONDOWN:
            point.x = msg.pt.x;
            point.y = msg.pt.y;
            ::ScreenToClient(m_pView->m_hWnd, &point);
            if (!::PtInRect(&bounds, point))
                break;
            continue;
        default:
            break;
        }
        ::DispatchMessage(&msg);
    }
    if (m_bScrollable)
        ::KillTimer(m_pView->m_hWnd, IDT_SPEECH_SCROLL);
    m_pView->m_edit.SetRedraw(FALSE);
    m_pView->m_button1.SetRedraw(FALSE);
    m_pView->m_button2.SetRedraw(FALSE);
    m_pView->m_button3.SetRedraw(FALSE);
    m_pView->m_edit.ShowWindow(SW_HIDE);
    m_pView->m_button1.ShowWindow(SW_HIDE);
    m_pView->m_button2.ShowWindow(SW_HIDE);
    m_pView->m_button3.ShowWindow(SW_HIDE);
    if (!m_bFixedPosition) {
        m_pView->redrawSquare();
        m_pView->m_pState->redrawActor();
        m_pView->present(NULL);
        m_pView->m_state760 = 0;
    }
    if (m_bFixedPosition) {
        CDC *dc = CDC::FromHandle(::GetDC(m_pView->m_hWnd));
        CPalette *oldPalette = dc->SelectPalette(m_pView->m_pState->palette, FALSE);
        m_pView->m_pState->drawOverview(dc, 0, m_pView->mapGo);
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(m_pView->m_hWnd, dc->m_hDC);
    }
    m_bScrollable = FALSE;
    m_pView->m_bConversationDone = FALSE;
    m_pView->m_bBusy = FALSE;
    return TRUE;
}

#if _SPANISH
extern int symbolPhaseConverseHead017, symbolPhaseConverseHead018, symbolPhaseConverseHead019, symbolPhaseConverseHead020,
    symbolPhaseConverseHead021, symbolPhaseConverseHead022, symbolPhaseConverseHead023, symbolPhaseConverseHead024;
#endif

#if !_SPANISH
#include "CONVLAY.INL"
#endif

// The original primary excludes trailing compiler-generated switch data.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English: one remains; the real right-edge accumulator consumes the other
// former Ms2 declaration. Never referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs2drawBubble000;
#endif

#if !_SPANISH
extern int symbolPhaseRandomPacked128;

#endif
void ConversationController::drawBubble(int x, int y, int unused)
{
#if !_SPANISH
    // English source-form hypothesis: accumulate the text rectangle's right edge.
    int textRight;
#endif
    HDC bitmapDC = m_pView->m_pState->bitmap->dc;
    HFONT font = ::CreateFont(-8, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH, conversationFontFace);
    ::SelectObject(bitmapDC, font);
    m_bubble.left = x;
    m_bubble.top = y;
    m_bubble.right = x + m_nWidth;
    m_bubble.bottom = y + m_nHeight;
    if (!m_bFixedPosition) {
        m_textBounds.left = x - m_pView->m_pState->viewport.left + 15;
        m_textBounds.top = y - m_pView->m_pState->viewport.top + 12;
    } else {
        m_textBounds.left = x + 15;
        m_textBounds.top = y + 12;
    }
#if _SPANISH
    m_textBounds.right = m_textBounds.left + m_nEditWidth;
#else
    textRight = m_textBounds.left;
    textRight += m_nEditWidth;
    m_textBounds.right = textRight;
#endif
    m_textBounds.bottom = m_textBounds.top + m_nTextHeight;

    CDC *screenDC = CDC::FromHandle(::GetDC(m_pView->m_hWnd));
    ::RoundRect(bitmapDC, m_bubble.left, m_bubble.top,
        m_bubble.right, m_bubble.bottom, 16, 16);
    ::ReleaseDC(m_pView->m_hWnd, screenDC->m_hDC);
    m_pView->m_edit.MoveWindow(m_textBounds.left, m_textBounds.top,
        m_nEditWidth, m_nTextHeight, TRUE);
    m_nLineCount = m_pView->m_edit.GetLineCount();
    CPoint tailPoints[3];
    int relativeTail;
    if (!m_bFixedPosition)
        relativeTail = m_nTailX - m_pView->m_pState->viewport.left;
    else
        relativeTail = m_nTailX;
    // The original retains equivalent off-screen branches from the dialog tail.
    if (relativeTail >= 144) {
        if (relativeTail > 256) {
            tailPoints[1].x = m_nTailX;
            tailPoints[0].x = m_nTailX;
            tailPoints[2].x = m_nTailX - 16;
        } else {
            tailPoints[1].x = m_nTailX;
            tailPoints[0].x = m_nTailX;
            tailPoints[2].x = m_nTailX - 16;
        }
    } else if (relativeTail < 32) {
        tailPoints[1].x = m_nTailX;
        tailPoints[0].x = m_nTailX;
        tailPoints[2].x = m_nTailX + 16;
    } else {
        tailPoints[1].x = m_nTailX;
        tailPoints[0].x = m_nTailX;
        tailPoints[2].x = m_nTailX + 16;
    }
    switch (m_nSide) {
    case 1:
        tailPoints[0].y = (relativeTail >= 32 && relativeTail <= 256)
            ? m_bubble.bottom - 1 : m_bubble.bottom - 1;
        tailPoints[1].y = m_bubble.bottom + 15;
        tailPoints[2].y = m_bubble.bottom - 1;
        break;
    case 2:
        tailPoints[0].y = (relativeTail >= 32 && relativeTail <= 256)
            ? m_bubble.top : m_bubble.top;
        tailPoints[1].y = m_bubble.top - 16;
        tailPoints[2].y = m_bubble.top;
        break;
    }
    ::Polygon(bitmapDC, tailPoints, 3);
    CDC *dc = CDC::FromHandle(bitmapDC);
    dc->SelectStockObject(WHITE_PEN);
    if (m_nSide == 2) {
        if (tailPoints[2].x < tailPoints[0].x) {
            dc->MoveTo(tailPoints[2].x + 1, tailPoints[2].y);
            dc->LineTo(tailPoints[0].x, tailPoints[0].y);
        } else {
            dc->MoveTo(tailPoints[0].x, tailPoints[0].y);
            dc->LineTo(tailPoints[2].x, tailPoints[2].y);
        }
    } else {
        if (tailPoints[2].x < tailPoints[0].x) {
            dc->MoveTo(tailPoints[2].x + 1, tailPoints[2].y);
            dc->LineTo(tailPoints[0].x, tailPoints[0].y);
        } else {
            dc->MoveTo(tailPoints[0].x, tailPoints[0].y);
            dc->LineTo(tailPoints[2].x, tailPoints[2].y);
        }
    }
    dc->SelectStockObject(BLACK_PEN);
    m_okBounds.top = m_textBounds.bottom - 15;
    m_okBounds.left = m_textBounds.left + m_nEditWidth + 12;
    m_okBounds.bottom = m_okBounds.top + 16;
    m_okBounds.right = m_okBounds.left + 16;
    m_downBounds.top = m_okBounds.top - m_nLineHeight - 4;
    m_downBounds.left = m_okBounds.left;
    m_downBounds.bottom = m_okBounds.top - 4;
    m_downBounds.right = m_okBounds.right;
    m_upBounds.left = m_okBounds.left;
    m_upBounds.top = m_downBounds.top - m_nLineHeight - 4;
    m_upBounds.bottom = m_downBounds.top - 4;
    m_upBounds.right = m_upBounds.left + 16;
    switch (m_nLines) {
    case 1:
        m_pView->m_button1.SetWindowPos(m_pView, m_okBounds.left,
            m_okBounds.top, 16, 16, SWP_NOZORDER);
        m_pView->m_button1.EnableWindow(TRUE);
        m_pView->m_button2.ShowWindow(SW_HIDE);
        m_pView->m_button2.EnableWindow(FALSE);
        m_pView->m_button3.ShowWindow(SW_HIDE);
        m_pView->m_button3.EnableWindow(FALSE);
        break;
    case 5:
        if (m_bScrollable) {
            m_pView->m_button3.SetWindowPos(m_pView, m_downBounds.left,
                m_downBounds.top, 16, 16, SWP_NOZORDER);
            m_pView->m_button2.SetWindowPos(m_pView, m_upBounds.left,
                m_upBounds.top, 16, 16, SWP_NOZORDER);
            m_pView->m_button1.SetWindowPos(m_pView, m_okBounds.left,
                m_okBounds.top, 16, 16, SWP_NOZORDER);
            m_pView->m_button1.EnableWindow(FALSE);
            m_pView->m_button1.ShowWindow(SW_SHOW);
            m_pView->m_button2.EnableWindow(FALSE);
            m_pView->m_button2.ShowWindow(SW_SHOW);
            m_pView->m_button3.EnableWindow(TRUE);
            m_pView->m_button3.ShowWindow(SW_SHOW);
            break;
        }
        // The original non-scrolling five-line case shares cases2..4.
    case 2:
    case 3:
    case 4:
        m_pView->m_button1.SetWindowPos(m_pView, m_okBounds.left,
            m_okBounds.top, 16, 16, SWP_NOZORDER);
        m_pView->m_button1.EnableWindow(TRUE);
        m_pView->m_button1.ShowWindow(SW_SHOW);
        m_pView->m_button2.EnableWindow(FALSE);
        m_pView->m_button2.ShowWindow(SW_HIDE);
        m_pView->m_button3.EnableWindow(FALSE);
        m_pView->m_button3.ShowWindow(SW_HIDE);
        break;
    default:
        break;
    }
    // Original pairs the borrowed bitmap DC with the view HWND.
    ::ReleaseDC(m_pView->m_hWnd, dc->m_hDC);
    m_pView->present(NULL);
    m_pView->m_edit.SetRedraw(TRUE);
    m_pView->m_edit.ShowWindow(SW_SHOW);
    m_pView->m_button1.ShowWindow(SW_SHOW);
}

void ConversationController::OnDown()
{
    if (m_nLineCount > m_nBottomLine)
    {
        m_pView->m_edit.LineScroll(1);
        ++m_nBottomLine;
    }

    if (m_nLineCount == m_nBottomLine)
    {
        m_pView->m_button3.EnableWindow(FALSE);
        m_pView->m_button1.EnableWindow(TRUE);
        m_pView->SetFocus();
        m_bAtEnd = TRUE;
    }
    else
        m_pView->m_button3.EnableWindow(TRUE);

    if (m_nBottomLine > 5)
        m_pView->m_button2.EnableWindow(TRUE);
}

void ConversationController::OnUp()
{
    if (m_nBottomLine > 5)
    {
        m_pView->m_edit.LineScroll(-1);
        --m_nBottomLine;
    }

    if (m_nBottomLine == 5)
    {
        m_pView->m_button2.EnableWindow(FALSE);
        m_pView->SetFocus();
    }
    else
        m_pView->m_button2.EnableWindow(TRUE);

    if (m_nLineCount > m_nBottomLine)
        m_pView->m_button3.EnableWindow(TRUE);
}

void ConversationController::OnTimer(UINT timerId)
{
    UINT buttonState;

    buttonState = m_pView->m_button3.GetState();
    if (m_pView->m_button3.IsWindowEnabled() && (buttonState & 4))
    {
        OnDown();
        return;
    }

    buttonState = m_pView->m_button2.GetState();
    if (m_pView->m_button2.IsWindowEnabled() && (buttonState & 4))
        OnUp();
}

// Layout checks.

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English count before the shared slider definitions (or TU end).
// Selected by the bounded 0..31 whole-family sweep.
// Never referenced; emits no code or storage. Spanish declarations stay intact.
#if !_SPANISH
extern int symbolPhaseEnglishTotal00, symbolPhaseEnglishTotal01, symbolPhaseEnglishTotal02, symbolPhaseEnglishTotal03,
    symbolPhaseEnglishTotal04, symbolPhaseEnglishTotal05, symbolPhaseEnglishTotal06;
#endif
