// microfx app/ — child controls (H4 M4, docs/phase-h4-sdl.md): the word-wrapping multiline
// EDIT behind the speech-bubble text (wndDialogText) and the CBitmapButton faces
// (close/up/down). Controls are HWND children of the view; they paint THEMSELVES into the
// shared screen DC — MfxPaintIfDirty calls MfxPaintChildren() after the view's WM_PAINT, so
// a full repaint re-lays them on top (Win32 z-order), and state changes repaint in place.
//
// Message flow: our dispatch engine falls through to CWnd::MfxCtlProc when no message-map
// entry matches — the control classes override it with their EM_*/BM_*/WM_SETTEXT behavior.
// TextDialog::Run's modal loop needs exactly: EM_GETLINECOUNT (wrap count at the create
// width), EM_LINESCROLL (first-visible-line step), WM_SETFONT/WM_SETREDRAW, and BM_GETSTATE
// (BST_PUSHED while a scroll button is held → auto-repeat via the view's timer 1).

#include <afxwin.h>
#include <microfx.h>
#include <mfxresources.h>
#include "mfxwnd.h"
#include <string.h>

// ── CEdit ────────────────────────────────────────────────────────────────────────────────────

BOOL CEdit::Create(DWORD dwStyle, const RECT &rect, CWnd *pParentWnd, UINT nID)
{
    return CWnd::Create(0, 0, dwStyle, rect, pParentWnd, nID);
}

// word wrap at the window width with the control font (Win32 multiline-edit shape: break at
// spaces, hard-break words wider than the line, honor \r\n)
void CEdit::MfxRecalcLines()
{
    m_mfxLineCount = 0;
    if (!MfxIsWnd(m_hWnd)) return;
    int nWidth = m_hWnd->rc.right - m_hWnd->rc.left;
    if (nWidth <= 0) nWidth = 130;
    // Win3.1 edit wrapping includes the right boundary; glyph painting stays clipped.
    if (MfxUsesWin16Resources()) ++nWidth;
    HDC hdc = MfxScreenDC();
    HGDIOBJ hOldFont = m_mfxFont ? ::SelectObject(hdc, (HGDIOBJ)m_mfxFont) : 0;

    const char *psz = (const char *)m_mfxText;
    int nLen = m_mfxText.GetLength();
    int nPos = 0;
    while (nPos <= nLen && m_mfxLineCount < 96) {
        if (nPos == nLen) { // trailing empty line only if no text
            if (m_mfxLineCount == 0) {
                m_mfxLineStart[0] = 0;
                m_mfxLineLen[0] = 0;
                m_mfxLineCount = 1;
            }
            break;
        }
        int nStart = nPos;
        int nFit = 0, nLastSpaceEnd = -1, nLastSpaceNext = -1;
        while (nPos + nFit < nLen) {
            char c = psz[nPos + nFit];
            if (c == '\r') {
                nLastSpaceEnd = nFit;
                nLastSpaceNext =
                    nFit + (nPos + nFit + 1 < nLen && psz[nPos + nFit + 1] == '\n' ? 2 : 1);
                break;
            }
            if (c == '\n') {
                nLastSpaceEnd = nFit;
                nLastSpaceNext = nFit + 1;
                break;
            }
            SIZE sz;
            GetTextExtentPoint32A(hdc, psz + nPos, nFit + 1, &sz);
            if (sz.cx > nWidth && nFit > 0) break;
            if (c == ' ') {
                nLastSpaceEnd = nFit;
                nLastSpaceNext = nFit + 1;
            }
            nFit++;
        }
        int nLineLen, nNext;
        if (nPos + nFit >= nLen) { // rest fits
            nLineLen = nLen - nPos;
            nNext = nLen + 1; // terminate outer loop
        } else if (nLastSpaceEnd >= 0 &&
                   (psz[nPos + nLastSpaceEnd] == '\r' || psz[nPos + nLastSpaceEnd] == '\n' ||
                    nLastSpaceEnd >= nFit - 1 || psz[nPos + nFit] != ' ')) {
            // wrap at the last break char (space/newline) inside the fitted run
            nLineLen = nLastSpaceEnd;
            nNext = nPos + nLastSpaceNext;
        } else { // no break char: hard-break the word
            nLineLen = nFit;
            nNext = nPos + nFit;
            while (nNext < nLen && psz[nNext] == ' ')
                nNext++; // eat wrap spaces
        }
        m_mfxLineStart[m_mfxLineCount] = nStart;
        m_mfxLineLen[m_mfxLineCount] = nLineLen;
        m_mfxLineCount++;
        nPos = nNext;
    }
    if (hOldFont) ::SelectObject(hdc, hOldFont);
    if (m_mfxLineCount == 0) m_mfxLineCount = 1;
}

void CEdit::MfxCtlPaint()
{
    if (!IsWindowVisible()) return;
    HDC hdc = ::GetDC(m_hWnd);
    if (!hdc) return;
    MfxTouchHold(); // one present for the fill + all visible lines
    HGDIOBJ hOldFont = m_mfxFont ? ::SelectObject(hdc, (HGDIOBJ)m_mfxFont) : 0;
    TEXTMETRIC tm;
    GetTextMetricsA(hdc, &tm);
    RECT rc{};
    ::GetClientRect(m_hWnd, &rc);
    ::FillRect(hdc, &rc, (HBRUSH)::GetStockObject(WHITE_BRUSH)); // bubble interior is white
    int nVisible = tm.tmHeight > 0 ? (rc.bottom - rc.top) / (int)tm.tmHeight : 0;
    if (nVisible < 1) nVisible = 1;
    int nOldMode = ::SetBkMode(hdc, TRANSPARENT);
    COLORREF crOld = ::SetTextColor(hdc, RGB(0, 0, 0));
    for (int i = 0; i < nVisible; i++) {
        int nLine = m_mfxFirstLine + i;
        if (nLine >= m_mfxLineCount) break;
        ::TextOutA(hdc, rc.left, rc.top + i * (int)tm.tmHeight,
                   (const char *)m_mfxText + m_mfxLineStart[nLine], m_mfxLineLen[nLine]);
    }
    ::SetTextColor(hdc, crOld);
    ::SetBkMode(hdc, nOldMode);
    if (hOldFont) ::SelectObject(hdc, hOldFont);
    ::ReleaseDC(m_hWnd, hdc);
    MfxTouchRelease(MfxScreenDC());
}

LRESULT CEdit::MfxCtlProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_GETDLGCODE: return DLGC_WANTARROWS;
    case WM_SETTEXT:
        m_mfxText = lParam ? (LPCSTR)lParam : "";
        m_mfxFirstLine = 0;
        MfxRecalcLines();
        MfxCtlPaint();
        return TRUE;
    case WM_SETFONT:
        m_mfxFont = (HFONT)wParam;
        MfxRecalcLines();
        if (lParam && m_mfxRedraw) MfxCtlPaint();
        return 0;
    case WM_GETFONT: return (LRESULT)m_mfxFont;
    case WM_CHAR:
        if (MfxIsWnd(m_hWnd) && !(m_hWnd->style & ES_READONLY)) {
            CString text = m_mfxText;
            if (wParam == VK_BACK && !text.IsEmpty())
                text = text.Left(text.GetLength() - 1);
            else if (wParam >= 32 && wParam <= 255)
                text += static_cast<char>(wParam);
            SetWindowText(text);
        }
        return 0;
    case WM_LBUTTONDOWN:
        if (MfxIsWnd(m_hWnd) && m_hWnd->bEnabled) SetFocus();
        return 0;
    case WM_SETREDRAW:
        m_mfxRedraw = (int)wParam;
        if (m_mfxRedraw) MfxCtlPaint();
        return 0;
    case EM_GETLINECOUNT: MfxRecalcLines(); return m_mfxLineCount;
    case EM_LINESCROLL: {
        int nNew = m_mfxFirstLine + (int)lParam;
        if (nNew < 0) nNew = 0;
        if (nNew > m_mfxLineCount - 1) nNew = m_mfxLineCount - 1;
        m_mfxFirstLine = nNew;
        MfxCtlPaint();
        return TRUE;
    }
    case WM_PAINT: MfxCtlPaint(); return 0;
    }
    return 0;
}

// ── CScrollBar (M4e — the inventory scrollbar, SB_CTL) ──────────────────────────────────────
// Win95 chrome drawn with the public GDI surface: two bevelled arrow buttons, a checkered
// track, a bevelled thumb. Interaction sends WM_VSCROLL(SB_*) to the PARENT (Win32 SB_CTL
// behavior) — CDeskcppView::OnVScroll forwards to InvScrollBar's reflected handler, which
// SetScrollPos()es back into us and repaints the item list.

static const int MFX_SB_BTN = 16; // arrow button height (Win95 metric)

BOOL CScrollBar::Create(DWORD dwStyle, const RECT &rect, CWnd *pParentWnd, UINT nID)
{
    return CWnd::Create(0, 0, dwStyle, rect, pParentWnd, nID);
}

static void MfxSbBevelRect(HDC hdc, RECT rc, bool sunken = false)
{
    CBrush brFace(GetSysColor(15)); // COLOR_3DFACE
    ::FillRect(hdc, &rc, (HBRUSH)brFace.m_hObject);
    HPEN hPenHi = ::CreatePen(PS_SOLID, 1, GetSysColor(sunken ? 16 : 20));
    HPEN hPenLo = ::CreatePen(PS_SOLID, 1, GetSysColor(sunken ? 20 : 16));
    HGDIOBJ hOld = ::SelectObject(hdc, (HGDIOBJ)hPenHi);
    ::MoveToEx(hdc, rc.left, rc.bottom - 1, 0);
    ::LineTo(hdc, rc.left, rc.top);
    ::LineTo(hdc, rc.right - 1, rc.top);
    ::SelectObject(hdc, (HGDIOBJ)hPenLo);
    ::LineTo(hdc, rc.right - 1, rc.bottom - 1);
    ::LineTo(hdc, rc.left - 1, rc.bottom - 1);
    ::SelectObject(hdc, hOld);
    ::DeleteObject((HGDIOBJ)hPenHi);
    ::DeleteObject((HGDIOBJ)hPenLo);
}

static void MfxSbArrow(HDC hdc, RECT rc, int bDown, bool vertical)
{
    if (!vertical) rc = {rc.top, rc.left, rc.bottom, rc.right};
    int cx = (rc.left + rc.right) / 2;
    int cy = (rc.top + rc.bottom) / 2 + (bDown ? 2 : -2);
    for (int i = 0; i < 4; i++) {
        int y = bDown ? cy - i : cy + i;
        for (int x = cx - i; x <= cx + i; x++)
            ::SetPixel(hdc, vertical ? x : y, vertical ? y : x, RGB(0, 0, 0));
    }
}

// thumb geometry: the thumb top y (control-relative) or -1 when there is no range
static int MfxSbThumbTop(HWND h)
{
    int nH = h->style & SBS_VERT ? h->rc.bottom - h->rc.top : h->rc.right - h->rc.left;
    int nTravel = nH - 3 * MFX_SB_BTN; // track minus the 16px thumb
    int nRange = h->nScrollMax - h->nScrollMin;
    if (nRange <= 0 || nTravel <= 0) return -1;
    return MFX_SB_BTN + (h->nScrollPos - h->nScrollMin) * nTravel / nRange;
}

void CScrollBar::MfxCtlPaint()
{
    if (!IsWindowVisible()) return;
    HDC hdc = MfxScreenDC();
    MfxTouchHold();
    RECT rc = m_hWnd->rc;
    const bool vertical = m_hWnd->style & SBS_VERT;
    // track: the Win95 50% checker of white / 3D-face
    COLORREF crFace = GetSysColor(15);
    for (int y = rc.top; y < rc.bottom; y++)
        for (int x = rc.left; x < rc.right; x++)
            ::SetPixel(hdc, x, y, ((x ^ y) & 1) ? RGB(255, 255, 255) : crFace);
    RECT rcUp = rc, rcDn = rc;
    if (vertical) {
        rcUp.bottom = rc.top + MFX_SB_BTN;
        rcDn.top = rc.bottom - MFX_SB_BTN;
    } else {
        rcUp.right = rc.left + MFX_SB_BTN;
        rcDn.left = rc.right - MFX_SB_BTN;
    }
    MfxSbBevelRect(hdc, rcUp);
    MfxSbArrow(hdc, rcUp, 0, vertical);
    MfxSbBevelRect(hdc, rcDn);
    MfxSbArrow(hdc, rcDn, 1, vertical);
    int nThumbTop = MfxSbThumbTop(m_hWnd);
    if (nThumbTop >= 0) {
        RECT rcThumb =
            vertical
                ? RECT{rc.left, rc.top + nThumbTop, rc.right, rc.top + nThumbTop + MFX_SB_BTN}
                : RECT{rc.left + nThumbTop, rc.top, rc.left + nThumbTop + MFX_SB_BTN, rc.bottom};
        MfxSbBevelRect(hdc, rcThumb);
        if (g_mfxFocus == m_hWnd && !MfxConsoleTheme()) {
            const RECT focus{rcThumb.left + 3, rcThumb.top + 3, rcThumb.right - 3,
                             rcThumb.bottom - 3};
            MfxDrawFocusRect(hdc, focus);
        }
    }
    // Console focus frame for dialog sliders, not the games' own inventory scrollbar.
    if (g_mfxFocus == m_hWnd && MfxConsoleTheme() && m_hWnd->hParent &&
        m_hWnd->hParent->nId != AFX_IDW_PANE_FIRST)
        MfxDrawConsoleFocus(hdc, rc);
    MfxTouchRelease(hdc);
}

LRESULT CScrollBar::MfxCtlProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!MfxIsWnd(m_hWnd)) return 0;
    if (message == WM_GETDLGCODE) return DLGC_WANTARROWS;
    if (MfxScrollKey(m_hWnd, message, wParam)) return 0;
    HWND hParent = m_hWnd->hParent;
    RECT rc = m_hWnd->rc;
    const bool vertical = m_hWnd->style & SBS_VERT;
    const int length = vertical ? rc.bottom - rc.top : rc.right - rc.left;
    const int coordinate =
        vertical ? (int)(short)HIWORD(lParam) - rc.top : (int)(short)LOWORD(lParam) - rc.left;
    const auto notification = vertical ? WM_VSCROLL : WM_HSCROLL;
    switch (message) {
    case WM_LBUTTONDOWN: {
        if (!m_hWnd->bEnabled) return 0;
        // A non-tabstop scrollbar on a game view is operated by mouse only; keyboard input
        // still belongs to the view. Dialog sliders and tab-focusable scrollbars keep focus.
        if (!(m_hWnd->style & WS_TABSTOP) && MfxIsWnd(hParent) &&
            dynamic_cast<CView *>(hParent->pWnd))
            ::SetFocus(hParent);
        else
            SetFocus();
        int y = coordinate;
        int nH = length;
        int nThumbTop = MfxSbThumbTop(m_hWnd);
        UINT nCode = (UINT)-1;
        if (y < MFX_SB_BTN)
            nCode = SB_LINEUP;
        else if (y >= nH - MFX_SB_BTN)
            nCode = SB_LINEDOWN;
        else if (nThumbTop >= 0 && y >= nThumbTop && y < nThumbTop + MFX_SB_BTN) {
            m_mfxDragging = 1;
            m_mfxDragOffset = y - nThumbTop;
            ::SetCapture(m_hWnd);
            return 0;
        } else if (nThumbTop >= 0)
            nCode = (y < nThumbTop) ? SB_PAGEUP : SB_PAGEDOWN;
        if (nCode != (UINT)-1) {
            // InvScrollBar's reflected OnVScroll repaints the WHOLE item list as many small
            // BitBlts; unbatched, each one fires a separate full-window present (playtest:
            // ~2s stall per arrow click). One Hold/Release around the synchronous send
            // collapses that to a single present, like MfxCtlPaint already does for our own
            // drawing above.
            MfxTouchHold();
            MfxSendMsg(hParent, notification, MAKELONG(nCode, 0), (LPARAM)m_hWnd);
            MfxTouchRelease(MfxScreenDC());
        }
        return 0;
    }
    case WM_MOUSEMOVE:
        if (m_mfxDragging) {
            int y = coordinate - m_mfxDragOffset - MFX_SB_BTN;
            int nTravel = length - 3 * MFX_SB_BTN;
            int nRange = m_hWnd->nScrollMax - m_hWnd->nScrollMin;
            if (nTravel > 0 && nRange > 0) {
                int nPos = m_hWnd->nScrollMin + (y * nRange + nTravel / 2) / nTravel;
                if (nPos < m_hWnd->nScrollMin) nPos = m_hWnd->nScrollMin;
                if (nPos > m_hWnd->nScrollMax) nPos = m_hWnd->nScrollMax;
                MfxTouchHold();
                MfxSendMsg(hParent, notification, MAKELONG(SB_THUMBTRACK, nPos), (LPARAM)m_hWnd);
                MfxTouchRelease(MfxScreenDC());
            }
        }
        return 0;
    case WM_LBUTTONUP:
        if (m_mfxDragging) {
            m_mfxDragging = 0;
            ::ReleaseCapture();
            MfxTouchHold();
            MfxSendMsg(hParent, notification, MAKELONG(SB_THUMBPOSITION, m_hWnd->nScrollPos),
                       (LPARAM)m_hWnd);
            MfxTouchRelease(MfxScreenDC());
        }
        return 0;
    case WM_PAINT: MfxCtlPaint(); return 0;
    }
    return 0;
}

// ── CButton / CBitmapButton ──────────────────────────────────────────────────────────────────

BOOL CButton::Create(LPCSTR caption, DWORD dwStyle, const RECT &rect, CWnd *pParentWnd, UINT nID)
{
    return CWnd::Create(0, caption, dwStyle, rect, pParentWnd, nID);
}

void CButton::MfxCtlPaint()
{
    if (!IsWindowVisible() || !m_mfxRedraw) return;
    HDC dc = MfxScreenDC();
    RECT bounds = m_hWnd->rc;
    MfxTouchHold();
    if ((m_hWnd->style & BS_TYPEMASK) == BS_DEFPUSHBUTTON) {
        const auto pen = ::CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        const auto oldPen = ::SelectObject(dc, pen);
        const auto oldBrush = ::SelectObject(dc, ::GetStockObject(NULL_BRUSH));
        ::Rectangle(dc, bounds.left, bounds.top, bounds.right, bounds.bottom);
        ::SelectObject(dc, oldBrush);
        ::SelectObject(dc, oldPen);
        ::DeleteObject(pen);
        ++bounds.left;
        ++bounds.top;
        --bounds.right;
        --bounds.bottom;
    }
    CBrush face(GetSysColor(COLOR_BTNFACE));
    ::FillRect(dc, &bounds, (HBRUSH)face.m_hObject);
    MfxSbBevelRect(dc, bounds, m_mfxPushed);
    const auto font = m_mfxFont ? ::SelectObject(dc, m_mfxFont) : nullptr;
    CString caption;
    GetWindowText(caption);
    const auto label = MfxStripMnemonic(caption);
    SIZE size{};
    TEXTMETRIC metrics{};
    ::GetTextExtentPoint32A(dc, label, label.GetLength(), &size);
    ::GetTextMetricsA(dc, &metrics);
    const auto mode = ::SetBkMode(dc, TRANSPARENT);
    const auto color =
        ::SetTextColor(dc, GetSysColor(m_hWnd->bEnabled ? COLOR_BTNTEXT : COLOR_GRAYTEXT));
    const int textX = bounds.left + (bounds.right - bounds.left - size.cx) / 2 + m_mfxPushed;
    const int textY =
        bounds.top + (bounds.bottom - bounds.top - metrics.tmHeight) / 2 + m_mfxPushed;
    MfxDrawMnemonicText(dc, textX, textY, caption,
                        GetSysColor(m_hWnd->bEnabled ? COLOR_BTNTEXT : COLOR_GRAYTEXT));
    if (g_mfxFocus == m_hWnd && MfxConsoleTheme())
        MfxDrawConsoleFocus(dc, m_hWnd->rc);
    else if (g_mfxFocus == m_hWnd && !label.IsEmpty()) {
        RECT focus{textX - 1, textY - 1, textX + size.cx + 1, textY + metrics.tmHeight + 1};
        const RECT interior{bounds.left + 1, bounds.top + 1, bounds.right - 1, bounds.bottom - 1};
        if (::IntersectRect(&focus, &focus, &interior)) MfxDrawFocusRect(dc, focus);
    }
    ::SetTextColor(dc, color);
    ::SetBkMode(dc, mode);
    if (font) ::SelectObject(dc, font);
    MfxTouchRelease(dc);
}

LRESULT CButton::MfxCtlProc(UINT message, WPARAM wParam, LPARAM position)
{
    if (MfxButtonKey(m_hWnd, message, wParam)) return 0;
    switch (message) {
    case WM_GETDLGCODE:
        return DLGC_BUTTON |
               ((m_hWnd->style & BS_TYPEMASK) == BS_DEFPUSHBUTTON ? DLGC_DEFPUSHBUTTON
                                                                  : DLGC_UNDEFPUSHBUTTON);
    case WM_SETFONT: m_mfxFont = (HFONT)wParam; return 0;
    case WM_GETFONT: return (LRESULT)m_mfxFont;
    case WM_SETTEXT: MfxCtlPaint(); return TRUE;
    case BM_GETSTATE: return m_mfxPushed ? BST_PUSHED : 0;
    case BM_SETSTATE:
        m_mfxPushed = wParam ? 1 : 0;
        MfxCtlPaint();
        return 0;
    case WM_SETREDRAW:
        m_mfxRedraw = (int)wParam;
        if (m_mfxRedraw) MfxCtlPaint();
        return 0;
    case WM_LBUTTONDOWN:
        if (MfxIsWnd(m_hWnd) && m_hWnd->bEnabled) {
            SetFocus();
            ::SetCapture(m_hWnd);
            m_mfxPushed = 1;
            MfxCtlPaint();
        }
        return 0;
    case WM_LBUTTONUP:
        if (m_mfxPushed) {
            m_mfxPushed = 0;
            ::ReleaseCapture();
            MfxCtlPaint();
            // click completed over the button → BN_CLICKED to the parent, via the QUEUE so
            // a modal GetMessage loop sees it (the close button's view handler sets
            // bDialogCloseClicked)
            if (MfxIsWnd(m_hWnd) && m_hWnd->bEnabled) {
                const POINT pt{(short)LOWORD(position), (short)HIWORD(position)};
                if (pt.x >= m_hWnd->rc.left && pt.x < m_hWnd->rc.right && pt.y >= m_hWnd->rc.top &&
                    pt.y < m_hWnd->rc.bottom)
                    ::PostMessageA(m_hWnd->hParent, WM_COMMAND, MAKELONG(m_hWnd->nId, BN_CLICKED),
                                   (LPARAM)m_hWnd);
            }
        }
        return 0;
    case WM_PAINT: MfxCtlPaint(); return 0;
    }
    return 0;
}

BOOL CBitmapButton::AutoLoad(UINT id, CWnd *parent)
{
    if (!SubclassDlgItem(id, parent)) return FALSE;
    CString name;
    GetWindowText(name);
    if (name.IsEmpty() || !LoadBitmaps(name + "U", name + "D", name + "F", name + "X")) {
        fprintf(stderr, "microfx: cannot load bitmap-button faces for control %u (%s)\n", id,
                (LPCSTR)name);
        return FALSE;
    }
    SizeToContent();
    return TRUE;
}

void CBitmapButton::SizeToContent()
{
    MFXIMG image{};
    if (!MfxGetImage(m_bitmap.m_hObject, &image) || !m_hWnd) {
        fprintf(stderr, "microfx: bitmap-button sizing requires a loaded bitmap and window\n");
        return;
    }
    SetWindowPos(nullptr, 0, 0, image.nWidth, image.nHeight, SWP_NOMOVE | SWP_NOZORDER);
}

BOOL CBitmapButton::LoadBitmaps(LPCSTR pszUp, LPCSTR pszDown, LPCSTR pszFocus, LPCSTR pszDisabled)
{
    m_bitmap.Detach();
    m_bitmap.m_hObject = (HGDIOBJ)::LoadBitmapA(0, pszUp);
    m_bitmapSel.Detach();
    m_bitmapSel.m_hObject = (HGDIOBJ)::LoadBitmapA(0, pszDown);
    m_bitmapFocus.Detach();
    m_bitmapFocus.m_hObject = (HGDIOBJ)::LoadBitmapA(0, pszFocus);
    m_bitmapDisabled.Detach();
    m_bitmapDisabled.m_hObject = (HGDIOBJ)::LoadBitmapA(0, pszDisabled);
    return m_bitmap.m_hObject != 0;
}

void CBitmapButton::MfxCtlPaint()
{
    if (!IsWindowVisible()) return;
    HGDIOBJ h = m_bitmap.m_hObject; // U face
    if (!m_hWnd->bEnabled && m_bitmapDisabled.m_hObject)
        h = m_bitmapDisabled.m_hObject; // X
    else if (m_mfxPushed && m_bitmapSel.m_hObject)
        h = m_bitmapSel.m_hObject; // D
    else if (g_mfxFocus == m_hWnd && m_bitmapFocus.m_hObject)
        h = m_bitmapFocus.m_hObject; // F
    MFXIMG img;
    if (!MfxGetImage(h, &img)) return;
    MfxDrawImage(MfxScreenDC(), m_hWnd->rc.left, m_hWnd->rc.top, &img);
}
