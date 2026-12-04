// microfx app/ — the visible menu bar (H4 M5 tail, docs/phase-h4-sdl.md). Parses the game's own
// RT_MENU id=2 template (File/Options/Window/Help — the same resource the WIN32 build's real
// system menu bar reads). Original labels/command ids/shortcut hints/checkable items come
// straight from the game's data; the launcher adds its Game folders command to Options.
//
// Two coordinate worlds, kept strictly apart so no game drawing assumption ever moves:
//   - the BAR ITSELF lives in its own small chrome HDC/DIBSection (own palette, resynced to the
//     live game palette via SetDIBColorTable on every redraw — the same nearest-match pipeline
//     mfxdlg.cpp's dialogs already rely on for GetSysColor-based chrome). mfxpump.cpp composites
//     it into a window ABOVE the game's screen DC at present time; the game's screen DC/DIB never
//     changes size, so every existing coordinate assumption in src/ stays exactly as before.
//   - a clicked POPUP lives INSIDE the game's normal screen-DC coordinate space (y=0 == right
//     under the bar once composited) and rides the exact child-window / SetCapture / overlay-
//     repaint machinery mfxdlg.cpp already proved for modal dialogs — no new compositing path.
//
// Before a popup opens, every item's command id is queried via MfxQueryCmdUI (mfxwnd.cpp) — the
// same ON_UPDATE_COMMAND_UI handlers real MFC's CFrameWnd::OnInitMenuPopup would call. The game's
// own OnUpdateToggleSound/OnUpdateFileSave/OnUpdatePauseUi/etc already exist (src/DeskcppDoc.cpp,
// src/DeskcppView.cpp) and drive check/gray state — nothing about menu semantics is invented here.

#include <afxwin.h>
#include <microfx.h>
#include <mfxruntime.h>
#include "mfxwnd.h"
#include <string.h>
#include <stdlib.h>
#include "windows_text.h"

extern "C" const unsigned char *MfxFindResourceData(unsigned nType, unsigned nId, unsigned *pnSize);
#define RT_MENU_ID 4

// ── parsed menu tree (RT_MENU id 2: File/Options/Window/Help, standard MENUITEMTEMPLATE) ──────
struct MfxMenuItem {
    CString strCaption;
    CString strText;     // label, '&' mnemonic markers stripped; empty == separator
    CString strShortcut; // "Ctrl+A" etc (from the '\t' suffix), "" if none
    UINT nCmdId;
};
struct MfxMenuTop {
    CString strCaption;
    CString strText;
    int nFirst, nCount;
    int nBarX, nBarW; // measured bar-strip geometry (MfxMenuMeasureBar)
};

enum { MAX_TOP = 8, MAX_ITEMS = 40 };
static MfxMenuTop g_aTop[MAX_TOP];
static int g_nTop = 0;
static MfxMenuItem g_aItems[MAX_ITEMS];
static int g_nItems = 0;
static int g_bParsed = 0;

static WORD MfxMRdW(const BYTE *p)
{
    WORD v;
    memcpy(&v, p, 2);
    return v;
}

static CString MfxMWideToCStr(const WORD *pw, int nLen)
{
    char buf[128];
    int n = 0;
    while (n < nLen && n < 127) {
        WORD c = pw[n];
        buf[n] = oda::encode_windows_1252(static_cast<char16_t>(c));
        n++;
    }
    buf[n] = 0;
    return CString(buf);
}

// "&New World\tCtrl+N" -> text="New World", shortcut="Ctrl+N"
static void MfxMSplitShortcut(const CString &strIn, CString &strText, CString &strShort)
{
    int nTab = strIn.Find('\t');
    CString strLabel = (nTab < 0) ? strIn : strIn.Left(nTab);
    strShort = (nTab < 0) ? CString("") : strIn.Mid(nTab + 1);
    strText = MfxStripMnemonic(strLabel);
}

static void MfxMenuParse()
{
    if (g_bParsed) return;
    g_bParsed = 1;
    unsigned nSize = 0;
    const BYTE *pData = MfxFindResourceData(RT_MENU_ID, 2, &nSize);
    if (!pData || nSize < 4) return;
    const BYTE *p = pData + 4; // skip wVersion(2)+cbHeaderSize(2), both 0 here
    const BYTE *pEnd = pData + nSize;

    while (p + 2 <= pEnd && g_nTop < MAX_TOP) {
        WORD wFlags = MfxMRdW(p);
        p += 2;
        if (!(wFlags & 0x10)) break; // every top-level entry in this menu is a POPUP
        const WORD *pText = (const WORD *)(const void *)p;
        int nLen = 0;
        while (p + 2 <= pEnd && MfxMRdW(p)) {
            p += 2;
            nLen++;
        }
        p += 2;
        MfxMenuTop &top = g_aTop[g_nTop];
        top.strCaption = MfxMWideToCStr(pText, nLen);
        top.strText = MfxStripMnemonic(top.strCaption);
        top.nFirst = g_nItems;
        top.nCount = 0;
        top.nBarX = top.nBarW = 0;

        for (;;) {
            if (p + 2 > pEnd || g_nItems >= MAX_ITEMS) break;
            WORD iFlags = MfxMRdW(p);
            p += 2;
            UINT nCmd = 0;
            if (!(iFlags & 0x10)) {
                nCmd = MfxMRdW(p);
                p += 2;
            } // plain item carries mtID
            const WORD *pItemText = (const WORD *)(const void *)p;
            int nItemLen = 0;
            while (p + 2 <= pEnd && MfxMRdW(p)) {
                p += 2;
                nItemLen++;
            }
            p += 2;
            MfxMenuItem &it = g_aItems[g_nItems++];
            it.strCaption = MfxMWideToCStr(pItemText, nItemLen);
            const auto tab = it.strCaption.Find('\t');
            if (tab >= 0) it.strCaption = it.strCaption.Left(tab);
            MfxMSplitShortcut(MfxMWideToCStr(pItemText, nItemLen), it.strText, it.strShortcut);
            it.nCmdId = nCmd;
            if (nCmd == 0xE143 || nCmd == ID_HELP_USING) {
                it.nCmdId = ID_HELP_USING;
                it.strCaption = MfxIsSpanish() ? "&Controles" : "&Controls";
                it.strText = MfxStripMnemonic(it.strCaption);
            }
            top.nCount++;
            if (iFlags & 0x80) break; // MF_END: last item of this popup
        }
        g_nTop++;
        if (wFlags & 0x80) break; // MF_END on the popup header: last top-level entry
    }
    const bool hasFolders = MfxGameFoldersAvailable();
    const int customCount = hasFolders ? 2 : 1;
    if (g_nItems + customCount > MAX_ITEMS) return;
    int options = -1;
    for (int i = 0; i < g_nTop; ++i)
        if (g_aTop[i].strText == "Options" || g_aTop[i].strText == "Opciones") options = i;
    if (options < 0) {
        if (g_nTop >= MAX_TOP) return;
        // The launcher has no original Options menu. Add it after Game, before Help.
        options = g_nTop > 1 ? 1 : g_nTop;
        const int first = options < g_nTop ? g_aTop[options].nFirst : g_nItems;
        for (int i = g_nTop; i > options; --i)
            g_aTop[i] = g_aTop[i - 1];
        ++g_nTop;
        g_aTop[options] = MfxMenuTop{};
        g_aTop[options].nFirst = first;
        g_aTop[options].strCaption = MfxIsSpanish() ? "&Opciones" : "&Options";
        g_aTop[options].strText = MfxStripMnemonic(g_aTop[options].strCaption);
    }
    auto &top = g_aTop[options];
    const int added = customCount + (top.nCount ? 1 : 0);
    if (g_nItems + added > MAX_ITEMS) return;
    const int position = top.nFirst;
    for (int i = g_nItems - 1; i >= position; --i)
        g_aItems[i + added] = g_aItems[i];
    g_nItems += added;
    int slot = position;
    if (hasFolders) {
        auto &folders = g_aItems[slot++];
        folders = MfxMenuItem{};
        folders.nCmdId = MFX_ID_GAME_FOLDERS;
        folders.strCaption = MfxIsSpanish() ? "Carpetas de &juegos..." : "Game &folders...";
        folders.strText = MfxStripMnemonic(folders.strCaption);
    }
    auto &display = g_aItems[slot++];
    display = MfxMenuItem{};
    display.nCmdId = MFX_ID_DISPLAY_OPTIONS;
    display.strCaption = MfxIsSpanish() ? "Opciones de &pantalla..." : "&Display options...";
    display.strText = MfxStripMnemonic(display.strCaption);
    if (top.nCount) g_aItems[slot] = MfxMenuItem{};
    top.nCount += added;
    for (int i = options + 1; i < g_nTop; ++i)
        g_aTop[i].nFirst += added;
}

// ── chrome bar: its own tiny DC/DIBSection, palette resynced to the live game DC every redraw ──
static int g_bChromeReady = 0;
static HDC g_hChromeDC = 0;
static HBITMAP g_hChromeDib = 0;
static int g_nChromeW = 0; // logical width (hit-testing space)
static HFONT g_hMenuFont = 0;
static int g_nMenuOpenTop = -1;
static int g_nBarFocus = -1;
static bool g_bAltArmed = false;

static void MfxMenuBevel(HDC hdc, RECT rc, int bSunken)
{
    COLORREF crHi = bSunken ? GetSysColor(COLOR_BTNSHADOW) : GetSysColor(COLOR_BTNHIGHLIGHT);
    COLORREF crLo = bSunken ? GetSysColor(COLOR_BTNHIGHLIGHT) : GetSysColor(COLOR_BTNSHADOW);
    HPEN hPenHi = ::CreatePen(PS_SOLID, 1, crHi);
    HPEN hPenLo = ::CreatePen(PS_SOLID, 1, crLo);
    HGDIOBJ hOld = ::SelectObject(hdc, (HGDIOBJ)hPenHi);
    ::MoveToEx(hdc, rc.left, rc.bottom - 1, 0);
    ::LineTo(hdc, rc.left, rc.top);
    ::LineTo(hdc, rc.right - 1, rc.top);
    ::SelectObject(hdc, (HGDIOBJ)hPenLo);
    ::MoveToEx(hdc, rc.right - 1, rc.top, 0);
    ::LineTo(hdc, rc.right - 1, rc.bottom - 1);
    ::LineTo(hdc, rc.left - 1, rc.bottom - 1);
    ::SelectObject(hdc, hOld);
    ::DeleteObject((HGDIOBJ)hPenHi);
    ::DeleteObject((HGDIOBJ)hPenLo);
}

static void MfxMenuMeasureBar()
{
    if (!g_hChromeDC || !g_hMenuFont) return;
    HGDIOBJ hOld = ::SelectObject(g_hChromeDC, (HGDIOBJ)g_hMenuFont);
    int x = 6;
    for (int i = 0; i < g_nTop; i++) {
        SIZE sz;
        ::GetTextExtentPoint32A(g_hChromeDC, (const char *)g_aTop[i].strText,
                                g_aTop[i].strText.GetLength(), &sz);
        g_aTop[i].nBarX = x;
        g_aTop[i].nBarW = (int)sz.cx + 16;
        x += g_aTop[i].nBarW;
    }
    ::SelectObject(g_hChromeDC, hOld);
}

static int MfxMenuHitBar(int x)
{
    for (int i = 0; i < g_nTop; i++)
        if (x >= g_aTop[i].nBarX - 4 && x < g_aTop[i].nBarX + g_aTop[i].nBarW - 4) return i;
    return -1;
}

static void MfxMenuPaintBar()
{
    if (!g_bChromeReady) return;
    MFXDIB dibGame;
    if (MfxGetDCDib(MfxScreenDC(), &dibGame)) ::SetDIBColorTable(g_hChromeDC, 0, 256, dibGame.pPal);

    HDC hdc = g_hChromeDC;
    RECT rcAll = {0, 0, g_nChromeW, MFX_MENUBAR_H};
    CBrush brFace(GetSysColor(COLOR_3DFACE));
    ::FillRect(hdc, &rcAll, (HBRUSH)brFace.m_hObject);

    HPEN hPen = ::CreatePen(PS_SOLID, 1, GetSysColor(COLOR_BTNSHADOW));
    HGDIOBJ hOldPen = ::SelectObject(hdc, (HGDIOBJ)hPen);
    ::MoveToEx(hdc, 0, MFX_MENUBAR_H - 1, 0);
    ::LineTo(hdc, g_nChromeW, MFX_MENUBAR_H - 1);
    ::SelectObject(hdc, hOldPen);
    ::DeleteObject((HGDIOBJ)hPen);

    HGDIOBJ hOldF = ::SelectObject(hdc, (HGDIOBJ)g_hMenuFont);
    TEXTMETRIC tm;
    ::GetTextMetricsA(hdc, &tm);
    int nOldMode = ::SetBkMode(hdc, TRANSPARENT);
    for (int i = 0; i < g_nTop; i++) {
        int bOpen = (i == g_nMenuOpenTop || i == g_nBarFocus);
        RECT rcItem = {g_aTop[i].nBarX - 4, 1, g_aTop[i].nBarX + g_aTop[i].nBarW - 4,
                       MFX_MENUBAR_H - 1};
        if (bOpen) {
            CBrush brSel(GetSysColor(COLOR_HIGHLIGHT));
            ::FillRect(hdc, &rcItem, (HBRUSH)brSel.m_hObject);
        }
        COLORREF crOld = ::SetTextColor(hdc, bOpen ? GetSysColor(COLOR_HIGHLIGHTTEXT)
                                                   : GetSysColor(COLOR_WINDOWTEXT));
        int ty = (MFX_MENUBAR_H - 1 - tm.tmHeight) / 2;
        MfxDrawMnemonicText(hdc, g_aTop[i].nBarX, ty, g_aTop[i].strCaption,
                            bOpen ? GetSysColor(COLOR_HIGHLIGHTTEXT)
                                  : GetSysColor(COLOR_WINDOWTEXT));
        ::SetTextColor(hdc, crOld);
    }
    ::SetBkMode(hdc, nOldMode);
    if (hOldF) ::SelectObject(hdc, hOldF);
}

// ── popup (lives in game screen-DC coordinates; SetCapture-driven, same shape as mfxdlg.cpp) ───
class MfxMenuPopup : public CWnd
{
  public:
    int m_nTop, m_nHot, m_nRows;
    int m_aY[MAX_ITEMS], m_aH[MAX_ITEMS];
    int m_aEnabled[MAX_ITEMS], m_aChecked[MAX_ITEMS];
    HFONT m_hFont;
    MfxMenuPopup() : m_nTop(-1), m_nHot(-1), m_nRows(0), m_hFont(0) {}
    virtual void MfxCtlPaint();
    virtual LRESULT MfxCtlProc(UINT message, WPARAM wParam, LPARAM lParam);
};

static MfxMenuPopup *g_pPopup = 0;

static int MfxMenuHitRow(MfxMenuPopup *pPopup, POINT pt)
{
    if (!MfxIsWnd(pPopup->m_hWnd)) return -1;
    RECT rc = pPopup->m_hWnd->rc;
    if (pt.x < rc.left || pt.x >= rc.right || pt.y < rc.top || pt.y >= rc.bottom) return -1;
    int ly = pt.y - rc.top;
    for (int i = 0; i < pPopup->m_nRows; i++)
        if (ly >= pPopup->m_aY[i] && ly < pPopup->m_aY[i] + pPopup->m_aH[i]) return i;
    return -1;
}

static void MfxMenuCloseAll(bool keepBar = false)
{
    if (!keepBar) g_nBarFocus = -1;
    if (g_pPopup) {
        if (MfxIsWnd(g_pPopup->m_hWnd)) {
            ::ReleaseCapture();
            ::DestroyWindow(g_pPopup->m_hWnd);
        }
        delete g_pPopup;
        g_pPopup = 0;
    }
    if (g_nMenuOpenTop >= 0) {
        g_nMenuOpenTop = -1;
        MfxSetDirty();
        // The popup was drawn directly onto the shared game screen DC (same trick as mfxdlg.cpp
        // dialogs); only a real WM_PAINT (CView::OnDraw) clears its footprint. Waiting for the
        // NEXT natural pump-loop tick left a visible one-frame flash of the selected row's
        // highlight color — repaint synchronously, right now, instead of deferring it.
        MfxPaintIfDirty();
    }
}

static void MfxMenuOpenTop(int nTop)
{
    if (nTop < 0 || nTop >= g_nTop) return;
    MfxMenuCloseAll();
    g_nMenuOpenTop = nTop;
    g_nBarFocus = nTop;

    MfxMenuTop &top = g_aTop[nTop];
    HWND hRoot = MfxRootWnd();
    int gameW = hRoot ? hRoot->rc.right - hRoot->rc.left : 640;

    HDC hdc = MfxScreenDC();
    HGDIOBJ hOldF = ::SelectObject(hdc, (HGDIOBJ)g_hMenuFont);
    TEXTMETRIC tm;
    ::GetTextMetricsA(hdc, &tm);
    int rowH = tm.tmHeight + 6, sepH = 7;

    MfxMenuPopup *pPopup = new MfxMenuPopup;
    pPopup->m_nTop = nTop;
    pPopup->m_hFont = g_hMenuFont;
    pPopup->m_nRows = top.nCount;

    int y = 3, width = 60;
    for (int i = 0; i < top.nCount; i++) {
        MfxMenuItem &it = g_aItems[top.nFirst + i];
        int bSep = it.strText.IsEmpty();
        int h = bSep ? sepH : rowH;
        pPopup->m_aY[i] = y;
        pPopup->m_aH[i] = h;
        y += h;
        if (!bSep) {
            SIZE szT;
            ::GetTextExtentPoint32A(hdc, (const char *)it.strText, it.strText.GetLength(), &szT);
            int w = (int)szT.cx + 36;
            if (it.strShortcut.GetLength()) {
                SIZE szS;
                ::GetTextExtentPoint32A(hdc, (const char *)it.strShortcut,
                                        it.strShortcut.GetLength(), &szS);
                w += (int)szS.cx + 16;
            }
            if (w > width) width = w;
        }
    }
    int height = y + 3;
    ::SelectObject(hdc, hOldF);

    int x = top.nBarX - 4;
    if (x + width > gameW) x = gameW - width;
    if (x < 0) x = 0;
    RECT rc = {x, 0, x + width, height};
    pPopup->Create(0, 0, WS_VISIBLE, rc, AfxGetMainWnd(), 0);

    // per-item CN_UPDATE_COMMAND_UI (real MFC's CFrameWnd::OnInitMenuPopup shape, mfxwnd.cpp)
    for (int i = 0; i < top.nCount; i++) {
        MfxMenuItem &it = g_aItems[top.nFirst + i];
        pPopup->m_aEnabled[i] = 1;
        pPopup->m_aChecked[i] = 0;
        if (it.strText.IsEmpty() || !it.nCmdId) continue;
        CCmdUI cmdui;
        cmdui.m_nID = it.nCmdId;
        MfxQueryCmdUI(&cmdui);
        pPopup->m_aEnabled[i] = cmdui.m_bEnabled;
        pPopup->m_aChecked[i] = cmdui.m_nCheck;
    }

    g_pPopup = pPopup;
    ::SetCapture(pPopup->m_hWnd);
    MfxSetDirty();
}

void MfxMenuPopup::MfxCtlPaint()
{
    if (!MfxIsWnd(m_hWnd)) return;
    HDC hdc = MfxScreenDC();
    RECT rc = m_hWnd->rc;
    MfxTouchHold();
    CBrush brFace(GetSysColor(COLOR_3DFACE));
    ::FillRect(hdc, &rc, (HBRUSH)brFace.m_hObject);
    MfxMenuBevel(hdc, rc, 0);

    MfxMenuTop &top = g_aTop[m_nTop];
    HGDIOBJ hOldF = ::SelectObject(hdc, (HGDIOBJ)m_hFont);
    TEXTMETRIC tm;
    ::GetTextMetricsA(hdc, &tm);
    int nOldMode = ::SetBkMode(hdc, TRANSPARENT);
    for (int i = 0; i < m_nRows; i++) {
        MfxMenuItem &it = g_aItems[top.nFirst + i];
        RECT rcRow = {rc.left + 2, rc.top + m_aY[i], rc.right - 2, rc.top + m_aY[i] + m_aH[i]};
        if (it.strText.IsEmpty()) { // separator: an etched line, mid-row
            HPEN hPen = ::CreatePen(PS_SOLID, 1, GetSysColor(COLOR_BTNSHADOW));
            HGDIOBJ hOldPen = ::SelectObject(hdc, (HGDIOBJ)hPen);
            int ySep = rcRow.top + (rcRow.bottom - rcRow.top) / 2;
            ::MoveToEx(hdc, rcRow.left + 2, ySep, 0);
            ::LineTo(hdc, rcRow.right - 2, ySep);
            ::SelectObject(hdc, hOldPen);
            ::DeleteObject((HGDIOBJ)hPen);
            continue;
        }
        int bHot = (i == m_nHot) && m_aEnabled[i];
        if (bHot) {
            CBrush brSel(GetSysColor(COLOR_HIGHLIGHT));
            ::FillRect(hdc, &rcRow, (HBRUSH)brSel.m_hObject);
        }
        COLORREF crText = !m_aEnabled[i] ? GetSysColor(COLOR_GRAYTEXT)
                          : bHot         ? GetSysColor(COLOR_HIGHLIGHTTEXT)
                                         : GetSysColor(COLOR_WINDOWTEXT);
        COLORREF crOld = ::SetTextColor(hdc, crText);
        int ty = rcRow.top + (m_aH[i] - tm.tmHeight) / 2;
        if (m_aChecked[i]) { // checkmark glyph, left gutter
            HPEN hPen = ::CreatePen(PS_SOLID, 1, crText);
            HGDIOBJ hOldPen = ::SelectObject(hdc, (HGDIOBJ)hPen);
            int cx = rcRow.left + 9, cy = rcRow.top + m_aH[i] / 2;
            ::MoveToEx(hdc, cx - 3, cy, 0);
            ::LineTo(hdc, cx - 1, cy + 3);
            ::LineTo(hdc, cx + 4, cy - 4);
            ::SelectObject(hdc, hOldPen);
            ::DeleteObject((HGDIOBJ)hPen);
        }
        MfxDrawMnemonicText(hdc, rcRow.left + 20, ty, it.strCaption, crText);
        if (it.strShortcut.GetLength()) {
            SIZE sz;
            ::GetTextExtentPoint32A(hdc, (const char *)it.strShortcut, it.strShortcut.GetLength(),
                                    &sz);
            ::TextOutA(hdc, rcRow.right - 8 - (int)sz.cx, ty, (const char *)it.strShortcut,
                       it.strShortcut.GetLength());
        }
        ::SetTextColor(hdc, crOld);
    }
    ::SetBkMode(hdc, nOldMode);
    if (hOldF) ::SelectObject(hdc, hOldF);
    MfxTouchRelease(hdc);
}

LRESULT MfxMenuPopup::MfxCtlProc(UINT message, WPARAM, LPARAM position)
{
    if (!MfxIsWnd(m_hWnd)) return 0;
    switch (message) {
    case WM_PAINT: MfxCtlPaint(); return 0;
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN: {
        const POINT point{(short)LOWORD(position), (short)HIWORD(position)};
        int nRow = MfxMenuHitRow(this, point);
        if (nRow != m_nHot) {
            m_nHot = nRow;
            MfxCtlPaint();
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        const POINT point{(short)LOWORD(position), (short)HIWORD(position)};
        int nRow = MfxMenuHitRow(this, point);
        UINT nCmd = 0;
        if (nRow >= 0) {
            MfxMenuTop &top = g_aTop[m_nTop];
            MfxMenuItem &it = g_aItems[top.nFirst + nRow];
            if (!it.strText.IsEmpty() && m_aEnabled[nRow]) nCmd = it.nCmdId;
        }
        HWND hRoot = MfxRootWnd();
        MfxMenuCloseAll(); // destroys `this` — no member access after this line
        if (nCmd && hRoot) ::PostMessageA(hRoot, WM_COMMAND, MAKELONG(nCmd, 0), 0);
        return 0;
    }
    }
    return 0;
}

// ── public API (mfxwnd.h), called only from mfxpump.cpp ────────────────────────────────────────
int MfxMenuTopCount()
{
    MfxMenuParse();
    return g_nTop;
}
CString MfxMenuTopText(int top) { return top >= 0 && top < g_nTop ? g_aTop[top].strText : ""; }
int MfxMenuItemCount(int top) { return top >= 0 && top < g_nTop ? g_aTop[top].nCount : 0; }
static const MfxMenuItem *MfxMenuItemAt(int top, int item)
{
    if (top < 0 || top >= g_nTop || item < 0 || item >= g_aTop[top].nCount) return nullptr;
    return &g_aItems[g_aTop[top].nFirst + item];
}
UINT MfxMenuItemCommand(int top, int item)
{
    const auto *entry = MfxMenuItemAt(top, item);
    return entry && !entry->strText.IsEmpty() ? entry->nCmdId : 0;
}
CString MfxMenuItemText(int top, int item)
{
    const auto *entry = MfxMenuItemAt(top, item);
    return entry ? entry->strCaption : "";
}

int MfxMenuBarHeight() { return oda::layout::current().menu ? ODA_UI_MENU_HEIGHT : 0; }

void MfxMenuInit()
{
    MfxMenuParse();
    if (!g_nTop || g_bChromeReady || !MFX_MENUBAR_H) return;
    HWND hRoot = MfxRootWnd();
    g_nChromeW = hRoot ? hRoot->rc.right - hRoot->rc.left : 640;
    g_hChromeDC = ::CreateCompatibleDC(0);
    struct {
        BITMAPINFOHEADER h;
        RGBQUAD pal[256];
    } bmi;
    memset(&bmi, 0, sizeof bmi);
    bmi.h.biSize = sizeof(BITMAPINFOHEADER);
    bmi.h.biWidth = g_nChromeW;
    bmi.h.biHeight = -MFX_MENUBAR_H;
    bmi.h.biPlanes = 1;
    bmi.h.biBitCount = 8;
    bmi.h.biClrUsed = 256;
    for (int i = 0; i < 256; i++)
        bmi.pal[i].rgbRed = bmi.pal[i].rgbGreen = bmi.pal[i].rgbBlue = (BYTE)i;
    void *pBits = 0;
    HBITMAP hDib = ::CreateDIBSection(g_hChromeDC, (BITMAPINFO *)&bmi, 0, &pBits, 0, 0);
    if (hDib) ::SelectObject(g_hChromeDC, hDib);
    g_hChromeDib = hDib;
    g_hMenuFont = ::CreateFontA(-11, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "MS Sans Serif");
    g_bChromeReady = 1;
    MfxMenuMeasureBar();
}

int MfxMenuGetChromeDib(MFXDIB *pOut)
{
    if (!g_bChromeReady) return 0;
    MfxMenuPaintBar();
    return MfxGetDCDib(g_hChromeDC, pOut);
}

void MfxMenuHandleMouse(UINT message, int x, int y)
{
    if (!g_bChromeReady) return;
    if (y >= MFX_MENUBAR_H) {
        if (!g_pPopup && (message == WM_LBUTTONDOWN || message == WM_RBUTTONDOWN))
            MfxMenuCloseAll();
        return;
    }
    int nHit = MfxMenuHitBar(x);
    if (message == WM_LBUTTONDOWN) {
        if (nHit < 0)
            MfxMenuCloseAll();
        else if (g_nMenuOpenTop == nHit)
            MfxMenuCloseAll();
        else
            MfxMenuOpenTop(nHit);
    } else if (message == WM_MOUSEMOVE) {
        if (g_pPopup && nHit >= 0 && nHit != g_nMenuOpenTop) MfxMenuOpenTop(nHit);
    }
}

int MfxMenuActive() { return g_pPopup != 0 || g_nBarFocus >= 0; }
void MfxMenuEscape()
{
    g_bAltArmed = false;
    MfxMenuCloseAll();
}

static void MfxMenuSelect(int step, bool edge = false)
{
    if (!g_pPopup || !g_pPopup->m_nRows) return;
    auto *popup = g_pPopup;
    auto &top = g_aTop[popup->m_nTop];
    int row = edge ? (step > 0 ? -1 : 0) : popup->m_nHot;
    if (row < 0 && step < 0) row = 0;
    for (int i = 0; i < popup->m_nRows; ++i) {
        row = (row + step + popup->m_nRows) % popup->m_nRows;
        if (popup->m_aEnabled[row] && g_aItems[top.nFirst + row].nCmdId &&
            !g_aItems[top.nFirst + row].strText.IsEmpty()) {
            popup->m_nHot = row;
            popup->MfxCtlPaint();
            return;
        }
    }
}

static void MfxMenuExecute()
{
    if (!g_pPopup || g_pPopup->m_nHot < 0) return;
    auto *popup = g_pPopup;
    const int row = popup->m_nHot;
    if (!popup->m_aEnabled[row]) return;
    const auto command = g_aItems[g_aTop[popup->m_nTop].nFirst + row].nCmdId;
    const auto root = MfxRootWnd();
    MfxMenuCloseAll();
    if (command && root) ::PostMessageA(root, WM_COMMAND, command, 0);
}

bool MfxMenuKey(UINT message, UINT key)
{
    if (!g_bChromeReady || !g_nTop || g_mfxModalDepth) return false;
    if (message == WM_CHAR) return MfxMenuActive() || (g_mfxKeyState[VK_MENU] & 0x80);
    const bool down = message == WM_KEYDOWN;
    if (key == VK_MENU) {
        if (down)
            g_bAltArmed = !(g_mfxKeyState[VK_CONTROL] & 0x80);
        else {
            if (g_bAltArmed) {
                if (MfxMenuActive())
                    MfxMenuCloseAll();
                else
                    g_nBarFocus = 0;
            }
            g_bAltArmed = false;
        }
        return true;
    }
    if (key == VK_F10 && !(g_mfxKeyState[VK_SHIFT] & 0x80)) {
        if (down) {
            if (MfxMenuActive())
                MfxMenuCloseAll();
            else
                g_nBarFocus = 0;
        }
        return true;
    }
    if ((g_mfxKeyState[VK_MENU] & 0x80) && !(g_mfxKeyState[VK_CONTROL] & 0x80)) {
        g_bAltArmed = false;
        if (down)
            for (int i = 0; i < g_nTop; ++i)
                if (MfxMnemonic(g_aTop[i].strCaption) == (int)key) {
                    MfxMenuOpenTop(i);
                    MfxMenuSelect(1, true);
                    return true;
                }
        if (!MfxMenuActive()) return true;
    }
    if (!MfxMenuActive()) return false;
    if (!down) return true;
    switch (key) {
    case VK_ESCAPE: MfxMenuCloseAll(g_pPopup != nullptr); return true;
    case VK_LEFT:
    case VK_RIGHT: {
        const auto top = (g_nBarFocus + (key == VK_LEFT ? g_nTop - 1 : 1)) % g_nTop;
        if (g_pPopup) {
            MfxMenuOpenTop(top);
            MfxMenuSelect(1, true);
        } else
            g_nBarFocus = top;
        return true;
    }
    case VK_UP:
    case VK_DOWN:
    case VK_RETURN:
        if (!g_pPopup) {
            MfxMenuOpenTop(g_nBarFocus);
            MfxMenuSelect(key == VK_UP ? -1 : 1, true);
        } else if (key == VK_RETURN)
            MfxMenuExecute();
        else
            MfxMenuSelect(key == VK_UP ? -1 : 1);
        return true;
    case VK_HOME: MfxMenuSelect(1, true); return true;
    case VK_END: MfxMenuSelect(-1, true); return true;
    default: break;
    }
    if (g_pPopup) {
        const auto &top = g_aTop[g_pPopup->m_nTop];
        int found = -1, matches = 0;
        for (int step = 1; step <= top.nCount; ++step) {
            const auto row = (g_pPopup->m_nHot + step + top.nCount) % top.nCount;
            if (g_pPopup->m_aEnabled[row] &&
                MfxMnemonic(g_aItems[top.nFirst + row].strCaption) == (int)key) {
                if (found < 0) found = row;
                ++matches;
            }
        }
        if (found >= 0) {
            g_pPopup->m_nHot = found;
            if (matches == 1)
                MfxMenuExecute();
            else
                g_pPopup->MfxCtlPaint();
        }
    }
    return true;
}

void MfxMenuShutdown()
{
    g_bAltArmed = false;
    MfxMenuCloseAll();
    if (g_hChromeDC) {
        ::DeleteDC(g_hChromeDC);
        g_hChromeDC = 0;
    }
    if (g_hChromeDib) {
        ::DeleteObject((HGDIOBJ)g_hChromeDib);
        g_hChromeDib = 0;
    }
    if (g_hMenuFont) {
        ::DeleteObject((HGDIOBJ)g_hMenuFont);
        g_hMenuFont = 0;
    }
    g_bChromeReady = 0;
    g_nChromeW = 0;
    for (int i = 0; i < g_nTop; ++i)
        g_aTop[i] = MfxMenuTop();
    for (int i = 0; i < g_nItems; ++i)
        g_aItems[i] = MfxMenuItem();
    g_nTop = g_nItems = 0;
    g_bParsed = 0;
}
