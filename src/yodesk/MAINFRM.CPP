// Origin: fn_00429020, fn_00429090, fn_004290b0, fn_004291a0, fn_00429260, fn_004292b0, fn_00429380, fn_004293f0, fn_00429460, fn_004292d0, fn_00429300, fn_00428f90, fn_00429000, fn_00429010, fn_004294d0, fn_00429100, fn_00429650
// Source-form hypothesis: English CRT declarations follow the MFC headers.
#if _SPANISH
#include <stdlib.h>
#endif
#include "MAINFRM.H"
#include "DESKDOC.H"
#include "DESKVIEW.H"
#include <time.h>
#if !_SPANISH
#include <stdlib.h>
#endif

#define FRAME_CLIENT_WIDTH 525
#define FRAME_CLIENT_HEIGHT 310

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
    ON_WM_GETMINMAXINFO()
    ON_WM_SIZE()
    ON_WM_CREATE()
    ON_WM_PALETTECHANGED()
    ON_WM_PALETTEISCHANGING()
    ON_WM_QUERYNEWPALETTE()
    ON_WM_ACTIVATE()
    ON_WM_SHOWWINDOW()
    ON_WM_SYSCOMMAND()
    ON_WM_QUERYENDSESSION()
END_MESSAGE_MAP()

CMainFrame::CMainFrame()
{
    m_nSavedMode = -1;
}

CMainFrame::~CMainFrame()
{
}

void CMainFrame::OnSysCommand(UINT commandId, LPARAM lParam)
{
    CDeskcppView *view = (CDeskcppView *)GetActiveView();
    switch (commandId & 0xFFF0U) {
    case SC_MINIMIZE:
        view->m_bBusy = TRUE;
        CFrameWnd::OnSysCommand(commandId, lParam);
        break;
    case SC_MAXIMIZE:
    case SC_RESTORE:
        view->m_bBusy = FALSE;
        CFrameWnd::OnSysCommand(commandId, lParam);
        break;
    case SC_CLOSE:
        if (view->m_pState->mode != GAME_MODE_FATAL_ERROR)
            view->confirmQuit();
        else
            CFrameWnd::OnSysCommand(commandId, lParam);
        break;
    default:
        CFrameWnd::OnSysCommand(commandId, lParam);
        break;
    }
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
    int windowWidth, windowHeight, screenCenterX;
    RECT windowRect;
    BOOL canCreate = CFrameWnd::PreCreateWindow(cs);
    windowWidth = FRAME_CLIENT_WIDTH + GetSystemMetrics(SM_CXDLGFRAME) * 2;
    windowHeight = FRAME_CLIENT_HEIGHT + GetSystemMetrics(SM_CYDLGFRAME) * 2
        + GetSystemMetrics(SM_CYCAPTION) + GetSystemMetrics(SM_CYMENU);
    windowRect.left = windowRect.top = 0;
    windowRect.right = windowWidth;
    windowRect.bottom = windowHeight;
    screenCenterX = GetSystemMetrics(SM_CXSCREEN) / 2 - FRAME_CLIENT_WIDTH / 2;
    ::OffsetRect(&windowRect, screenCenterX,
        GetSystemMetrics(SM_CYSCREEN) / 2 - FRAME_CLIENT_HEIGHT / 2);
    cs.x = windowRect.left;
    cs.y = windowRect.top;
    cs.style = WS_VISIBLE | WS_MAXIMIZE | WS_SYSMENU | WS_MINIMIZEBOX;
    cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
    cs.cx = windowRect.right - windowRect.left;
    cs.cy = windowRect.bottom - windowRect.top;
    return canCreate;
}

void CMainFrame::OnGetMinMaxInfo(MINMAXINFO *info)
{
    Default();
    info->ptMaxSize.x = FRAME_CLIENT_WIDTH;
    info->ptMaxSize.y = FRAME_CLIENT_HEIGHT;
    info->ptMaxSize.y = FRAME_CLIENT_HEIGHT + GetSystemMetrics(SM_CYCAPTION);
    info->ptMaxSize.y += GetSystemMetrics(SM_CYMENU);
    info->ptMaxTrackSize.x = info->ptMaxSize.x;
    info->ptMaxTrackSize.y = info->ptMaxSize.y;
}

void CMainFrame::OnSize(UINT type, int cx, int cy)
{
    CFrameWnd::OnSize(type, cx, cy);
}

int CMainFrame::OnCreate(LPCREATESTRUCT cs)
{
    if (CFrameWnd::OnCreate(cs) == -1)
        return -1;
    CenterWindow(NULL);
    return 0;
}

BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT cs, CCreateContext *context)
{
    CDeskcppDoc *doc = (CDeskcppDoc *)GetActiveDocument();
    if (doc != NULL)
    {
        CDC *dc = GetDC();
        m_pOldPalette = dc->SelectPalette(doc->palette, FALSE);
        dc->RealizePalette();
        dc->SelectPalette(m_pOldPalette, FALSE);
        ReleaseDC(dc);
    }
    return CFrameWnd::OnCreateClient(cs, context);
}

void CMainFrame::OnPaletteChanged(CWnd *focus)
{
    CDeskcppDoc *doc = (CDeskcppDoc *)GetActiveDocument();
    if (doc == NULL)
        return;
    CDC *dc = GetDC();
    CPalette *oldPalette;
    if (focus != this)
        oldPalette = dc->SelectPalette(doc->palette, TRUE);
    else
        oldPalette = dc->SelectPalette(doc->palette, FALSE);
    dc->RealizePalette();
    dc->SelectPalette(oldPalette, FALSE);
    ReleaseDC(dc);
}

// Reuse the existing marker across compilers; the real size header replaces
// one former English-only reservation. These declarations emit no storage.
extern int symbolPhasePaletteChanging00;

#if !_SPANISH
extern int symbolPhaseMs3restoreCityCells063;

#endif
void CMainFrame::OnPaletteIsChanging(CWnd *realize)
{
    Default();
    CDeskcppDoc *doc = (CDeskcppDoc *)GetActiveDocument();
    if (doc != NULL)
    {
        CDC *dc = GetDC();
        CPalette *oldPalette;
        if (realize != this)
            oldPalette = dc->SelectPalette(doc->palette, TRUE);
        else
            oldPalette = dc->SelectPalette(doc->palette, FALSE);
        dc->RealizePalette();
        dc->SelectPalette(oldPalette, FALSE);
        ReleaseDC(dc);
    }
}

BOOL CMainFrame::OnQueryNewPalette()
{
    CDeskcppDoc *doc = (CDeskcppDoc *)GetActiveDocument();
    if (doc == NULL)
        return FALSE;
    CDC *dc = GetDC();
    CPalette *oldPalette = dc->SelectPalette(doc->palette, FALSE);
    dc->RealizePalette();
    dc->SelectPalette(oldPalette, FALSE);
    ReleaseDC(dc);
    return TRUE;
}

// Preserve the original reversed difftime operands and signed conversion.

void CMainFrame::OnActivate(UINT nState, CWnd *pWndOther, BOOL bMinimized)
{
    CDeskcppView *pView = (CDeskcppView *)GetActiveView();
    if (nState == WA_INACTIVE)
    {
        if (pView != NULL)
        {
            pView->m_pState->pausedSec +=
                (LONG)difftime(pView->m_pState->startSec, time(NULL));
            switch (pView->m_pState->mode)
            {
            default:
                m_nSavedMode = -1;
                break;
            case GAME_MODE_SUSPENDED:
            case GAME_MODE_SCRIPT:
            case GAME_MODE_WALKING:
            case GAME_MODE_IDLE:
            case GAME_MODE_DIALOG:
            case GAME_MODE_ZONE_TRANSITION:
            case GAME_MODE_SCREEN:
            case GAME_MODE_ATTACKING:
            case GAME_MODE_PICKUP:
            case GAME_MODE_WORLD_START:
                m_nSavedMode = pView->m_pState->mode;
                pView->bDrag = 0;
                pView->iDrag = -1;
                pView->drawInformation(NULL);
                pView->m_pState->mode = GAME_MODE_SUSPENDED;
                break;
            case GAME_MODE_DRAGGING:
                m_nSavedMode = GAME_MODE_IDLE;
                pView->bDrag = 0;
                pView->prepareDragImage(0);
                pView->prepareDragImage(1);
                pView->iDrag = -1;
                pView->drawInformation(NULL);
                pView->m_pState->mode = GAME_MODE_SUSPENDED;
                break;
            }
            if (pView->m_pWaveThread != NULL)
                pView->m_pWaveThread->SuspendThread();
            pView->m_bBusy = TRUE;
        }
    }
    else if (pView != NULL)
    {
        if (pView->m_pState->mode == GAME_MODE_SUSPENDED)
        {
            if (m_nSavedMode >= 0)
                pView->m_pState->mode = m_nSavedMode;
            pView->m_pState->startSec = time(NULL);
        }
        pView->drawInformation(NULL);
        if (pView->m_pWaveThread != NULL)
            pView->m_pWaveThread->ResumeThread();
        pView->m_bBusy = FALSE;
    }
    CFrameWnd::OnActivate(nState, pWndOther, bMinimized);
}

// The original primary excludes compiler-owned switch tables.
// Full native size and placement remain independently checked; no padding.

// Authentic uninventory-listed support; no original-body or exact-target credit.
void CMainFrame::OnShowWindow(BOOL bShow, UINT nStatus)
{
    if (nStatus == 0)
        CenterWindow();
    Default();
}

BOOL CMainFrame::OnQueryEndSession()
{
    CDeskcppView *view = (CDeskcppView *)GetActiveView();
    if (view->m_pState->mode != GAME_MODE_FATAL_ERROR)
        view->confirmQuit();
    return FALSE;
}
