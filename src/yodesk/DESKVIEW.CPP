// Origin: fn_00401980, fn_00401a00, fn_00401a10, fn_00401a20, fn_00401a30, fn_00401a60, fn_00401b30, fn_00401b50, fn_00401bb0, fn_004020e0, fn_00402100, fn_00402290, fn_00402310, fn_00402500, fn_004025b0, fn_004027e0, fn_00402800, fn_00402900, fn_00402a70, fn_00402ab0, fn_00402af0, fn_00403220, fn_00403810, fn_00403930, fn_004039b0, fn_00403af0, fn_00403be0, fn_00404660, fn_00404710, fn_00404770, fn_00406970, fn_004078f0, fn_004079f0, fn_00407c30, fn_00407ca0, fn_00407eb0, fn_004080e0, fn_00408130, fn_00408290, fn_00408560, fn_00408990, fn_004091c0, fn_004097f0, fn_0040a530, fn_0040a8d0, fn_0040ac50, fn_0040b770, fn_0040c1e0, fn_0040c6c0, fn_0040caa0, fn_0040d040, fn_0040d100, fn_0040d110, fn_0040d130, fn_0040d2f0, fn_0040d310, fn_0040e5c0, fn_0040e610, fn_0040ed40, fn_0040ef70, fn_0040efe0, fn_0040f010, fn_0040f510, fn_0040f550, fn_0040f630, fn_0040f640, fn_0040f740, fn_0040f7c0, fn_0040f830, fn_0040f980, fn_0040f9f0, fn_0040fac0, fn_0040fba0, fn_0040fd80, fn_0040fdf0, fn_0040ff00, fn_0040ffc0, fn_00410010, fn_00410020
#include <afxwin.h>
#include <afxext.h>
// Standard AppWizard stdafx set. Spanish ends its PCH at afxext.h;
// English ends at afxcmn.h. Parsed inline volume places deferred SDK
// COMDATs and FuncInfo records (see compiler-findings).
#include <afxcmn.h>
#include <afxpriv.h>
#if !_SPANISH
// Source-form hypothesis: the standard MFC collection include also used by
// the supplied Scribble stdafx.h; its inline volume restores two SDK groups.
#include <afxtempl.h>
#endif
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
#include "BMPDECL.H"
#include "RESOURCE.H"

#define ID_OPTIONS_STATISTICS 0x800e

#define KEY_STATE_DOWN_MASK 0x8000

#define ZONE_ID_NO_VICTORY_RESUME 338

#define TILE_ID_LEGACY_HINT_BAMBOO_POLE  531
#define TILE_ID_LEGACY_HINT_PLANK        645
#define TILE_ID_LEGACY_HINT_TREE_BRANCH  1087
#define TILE_ID_LEGACY_HINT_PADDLE       1075

const char *informationFontFace = "MS Sans Serif";
BOOL g_bWavePumpShutdown = FALSE;
// Indy names this ctor-cleared leftover viewTicks; Yoda's .bss order puts it
// before the wave-pump event and LoadedWaves, which that name cannot produce.
DWORD gameTicks;
HANDLE g_hWavePumpEvent;
LPMIXWAVE LoadedWaves[WAVE_SLOT_COUNT];

IMPLEMENT_DYNCREATE(CDeskcppView, CView)

BEGIN_MESSAGE_MAP(CDeskcppView, CView)
    ON_COMMAND(ID_WINDOW_HIDEME, OnWindowHideme)
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_SETCURSOR()
    ON_WM_MOUSEMOVE()
    ON_WM_ERASEBKGND()
    ON_WM_RBUTTONDOWN()
    ON_WM_KEYDOWN()
    ON_WM_KEYUP()
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_WM_VSCROLL()
    ON_COMMAND(ID_APP_EXIT, OnAppExit)
    ON_COMMAND(ID_OPTIONS_DIFFICULTY, OnOptionsDifficulty)
    ON_COMMAND(ID_OPTIONS_PAUSE, OnOptionsPause)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_PAUSE, OnUpdateOptionsPause)
    ON_COMMAND(ID_OPTIONS_SPEED, OnOptionsSpeed)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_SPEED, OnUpdateOptionsSpeed)
    ON_COMMAND(ID_OPTIONS_WORLDSIZE, OnOptionsWorldSize)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_WORLDSIZE, OnUpdateOptionsWorldSize)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_DIFFICULTY, OnUpdateOptionsDifficulty)
    ON_COMMAND(IDC_CONVERSATION_CLOSE, OnCommand5001)
    ON_COMMAND(IDC_CONVERSATION_DOWN, OnCommand5003)
    ON_COMMAND(IDC_CONVERSATION_UP, OnCommand5002)
    ON_WM_CTLCOLOR()
    ON_WM_CHAR()
    ON_COMMAND(ID_OPTIONS_STATISTICS, OnOptionsStatistics)
    ON_UPDATE_COMMAND_UI(ID_OPTIONS_STATISTICS, OnUpdateOptionsStatistics)
END_MESSAGE_MAP()

BEGIN_MESSAGE_MAP(CDeskScrollBar, CScrollBar)
    ON_WM_VSCROLL()
END_MESSAGE_MAP()

UINT __cdecl WavePumpThread(LPVOID)
{
    while (!g_bWavePumpShutdown) {
        WaveMixPump();
        WaitForSingleObject(g_hWavePumpEvent, 100);
    }
    return 0;
}

CDeskScrollBar::CDeskScrollBar(CWnd *parent, const RECT &rect)
{
    Create(WS_CHILD | WS_VISIBLE | SBS_VERT, rect, parent, 101);
    SetScrollRange(0, 1, FALSE);
    SetScrollPos(0, FALSE);
    ShowScrollBar();
    m_position = m_maximum = 0;
}

CDeskScrollBar::~CDeskScrollBar()
{
    DestroyWindow();
}

CDeskcppView::CDeskcppView()
{
    m_state376 = 0;
    m_state384 = 0;
    theme = 0;
    kbCtl = 0;
    enter = 0;
    steer = 0;
    mciMk = 0;
    invDn = objDn = 0;
    sMode = GAME_MODE_IDLE;
    nStep = -1;
    m_pState = NULL;
    m_pScrollBar = NULL;
    m_nInitialUpdateCount = 0;
    palCt = 0;
    keySt = 0;
    shift = 0;
    m_nDragX = m_nDragY = -1;
    ticks = 0;
    keyDn = 0;
    m_nMoveKey = -1;
    unused = 1;
    m_bBusy = 1;
    iDrag = -1;
    m_hWaveMix = NULL;
    gameTicks = 0;
    mapGo = 0;
    curOn = 0;
    CWinApp *app = AfxGetApp();
    m_nGameSpeed = app->GetProfileInt("OPTIONS", "GameSpeed", 140);
    m_state344 = 0;
    m_state312 = 0;
    m_bConversationDone = 0;
    m_state736 = 0;
    m_state360 = 0;
    m_state364 = 0;
    m_state740 = 0;
    m_pWaveThread = NULL;
    m_state724 = 0;
    m_state728 = 0;
    m_state748 = 0;
    m_state768 = 0;
    m_state772 = 0;
    m_state776 = 0;
    m_state780 = 0;
    m_bLKeyLatched = FALSE;
    m_state744 = 1;
    m_state760 = 1;
}

CDeskcppView::~CDeskcppView()
{
    g_bWavePumpShutdown = 1;
    if (m_hWaveMix) {
        WaveMixActivate(m_hWaveMix, FALSE);
        for (int i = 0; i < WAVE_SLOT_COUNT; ++i)
            if (LoadedWaves[i])
                WaveMixFreeWave(m_hWaveMix, LoadedWaves[i]);
        WaveMixCloseChannel(m_hWaveMix, 8, 1);
        WaveMixCloseSession(m_hWaveMix);
        m_hWaveMix = NULL;
    }
    if (pBack)
        delete[] pBack;
    if (pScrn)
        delete[] pScrn;
    if (pIcon)
        delete pIcon;
}

void CDeskcppView::OnActivateView(BOOL activate, CView *activateView,
    CView *deactiveView)
{
    switch (activate)
    {
    case FALSE:
        if (m_pState->mode == GAME_MODE_DRAGGING && pDrag != NULL)
        {
            bDrag = 0;
            prepareDragImage(1);
            drawInformation(NULL);
            m_pState->mode = GAME_MODE_IDLE;
        }
        curOn = 0;
        break;
    case TRUE:
        curOn = 1;
        break;
    }
    CView::OnActivateView(activate, activateView, deactiveView);
}

// Original primary361 excludes near continuation/EH and supplied SDK cleanup.
// Whole native extent and placement remain visible debt, never padding credit.
void CDeskcppView::OnUpdate(CView *pSender, LPARAM lHint, CObject *pHint)
{
    if (lHint == 0)
    {
        RedrawWindow();
        return;
    }
    else if (lHint == 1)
    {
        drawInformation(NULL);
        return;
    }
    else if (lHint == 2)
    {
        drawWeapon(NULL);
        drawWeaponCharge(NULL);
        return;
    }
    else if (lHint == 3)
    {
        CDC *pDC = GetDC();
        CPalette *pOldPalette = pDC->SelectPalette(m_pState->palette, FALSE);
        present(pDC);
        pDC->SelectPalette(pOldPalette, FALSE);
        ReleaseDC(pDC);
        return;
    }
    else if (lHint == 4)
    {
        drawStatusBorder(NULL);
        drawStatus(NULL);
        return;
    }
    else if (lHint == 0x18F)
    {
        if (m_pState == NULL)
            m_pState = (CDeskcppDoc *)m_pDocument;
        if (m_hWaveMix == NULL)
        {
            initializeAudio();
            if (m_pState->musicEnabled == 1)
                playSound(MUSIC_ID_OPENING);
        }
        nStep = 0;
        HDC hdc = ::GetDC(NULL);
        if (hdc == NULL)
            return;
        {
            LONG bitsPixel = ::GetDeviceCaps(hdc, BITSPIXEL);
            LONG size = bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT;
            TRY
            {
                pBack = new char[size];
                pScrn = new char[size];
            }
            CATCH_ALL(e)
            {
                AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
                THROW_LAST();
                AfxAbort();
            }
            END_CATCH_ALL
        }
        ::ReleaseDC(NULL, hdc);
    }
}

void CDeskcppView::playSound(int soundId)
{
    if (!m_pState->soundEnabled && !m_pState->musicEnabled)
        return;
    if (soundId == SOUND_ID_ITEM_PICKUP && m_bSuppressSound3)
        return;

    if (soundId != MUSIC_ID_CANTINA &&
        (soundId < MUSIC_ID_FLOURISH || soundId > MUSIC_ID_VICTORY))
    {
        if (!m_pState->soundEnabled)
            return;
    }
    else if (!m_pState->musicEnabled)
        return;

    if (m_hWaveMix)
    {
        MIXPLAYPARAMS params;
        params.wSize = sizeof(MIXPLAYPARAMS);
        params.hMixSession = m_hWaveMix;
        params.iChannel = 0;
        if (soundId < 64)
            params.lpMixWave = LoadedWaves[soundId];
        // Original 0x40257e retains this unreachable special-effect case.
        else if (soundId == SOUND_ID_VADER)
            params.lpMixWave = LoadedWaves[SOUND_ID_ENTITY_HIT];
        params.hWndNotify = NULL;
        params.wLoops = 0;
        params.dwFlags = 2;
        WaveMixPlay(&params);
    }
}

void CDeskcppView::OnDraw(CDC *dc)
{
    CPalette *oldPalette;
    RECT rect;

    if (m_pState == NULL)
        m_pState = (CDeskcppDoc *)GetDocument();
    if (m_pState == NULL)
        return;
    if (m_pState->startupBitmapLoadStarted == 0) {
        ++m_pState->startupBitmapLoadStarted;
        m_pState->loadStartupBitmap();
    }
    oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
    ::RealizePalette(dc->m_hDC);
    ::GetClientRect(m_hWnd, &rect);

    rect.left = m_pState->playRect.left - 3;
    rect.top = m_pState->playRect.top - 3;
    rect.right = m_pState->playRect.right + 3;
    rect.bottom = m_pState->playRect.bottom + 3;
    m_pState->drawBevel(dc, &rect, 0, 3);
    rect.left = m_pState->itemsBox.left - 2;
    rect.right = m_pState->itemsBox.right + 2;
    rect.top = m_pState->itemsBox.top - 2;
    rect.bottom = m_pState->itemsBox.bottom + 2;
    m_pState->drawBevel(dc, &rect, 0, 2);
    rect.left = m_pState->scrollRc.left - 2;
    rect.right = m_pState->scrollRc.right + 2;
    rect.top = m_pState->scrollRc.top - 2;
    rect.bottom = m_pState->scrollRc.bottom + 2;
    m_pState->drawBevel(dc, &rect, 0, 2);

    drawStatusBorder(dc);
    drawMapStatus(dc);
    drawStatus(dc);
    drawInformation(dc);
    drawWeapon(dc);
    drawWeaponCharge(dc);
    // The original does not restore the selected palette without a bitmap.
    if (m_pState->bitmap == NULL)
        return;
    if (blink == 1)
        m_pState->bitmap->blitTo(dc, m_pState->playRect.left,
            m_pState->playRect.top, 288, 288, 0, 0);
    else
        m_pState->bitmap->blitTo(dc, m_pState->playRect.left,
            m_pState->playRect.top, 288, 288,
            m_pState->viewport.left, m_pState->viewport.top);
    dc->SelectPalette(oldPalette, FALSE);
    if (m_pState != NULL && m_pState->loadCount == 0) {
        m_pState->mode = GAME_MODE_SCREEN;
        m_pState->transition = 1;
        m_bBusy = 0;
        ++m_pState->loadCount;
        if (!m_pState->loadGameData()) {
            AfxMessageBox(IDS_MSG_NOT_ENOUGH_MEMORY, MB_ICONSTOP);
            m_pState->OnCloseDocument();
            AfxAbort();
        }
    }
}

// CDeskScrollBar position handling.

void CDeskScrollBar::relayVScroll(UINT code, UINT position, CScrollBar *scrollBar)
{
    OnVScroll(code, position, scrollBar);
}

void CDeskScrollBar::OnVScroll(UINT code, UINT position, CScrollBar *scrollBar)
{
    if (scrollBar == this) {
        BOOL handled = FALSE;

        switch (code) {
        case SB_LINEUP:
            if (--m_position < 0)
                m_position = 0;
            ++handled;
            break;
        case SB_LINEDOWN:
            if (++m_position > m_maximum)
                m_position = m_maximum;
            ++handled;
            break;
        case SB_PAGEUP:
            if ((m_position -= 7) < 0)
                m_position = 0;
            ++handled;
            break;
        case SB_PAGEDOWN:
            if ((m_position += 7) > m_maximum)
                m_position = m_maximum;
            ++handled;
            break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
            m_position = position;
            if (m_position < 0)
                m_position = 0;
            if (m_position > m_maximum)
                m_position = m_maximum;
            ++handled;
            break;
        }

        if (handled) {
            int minPos;
            int maxPos;
            int newPos;

            int curPos = GetScrollPos();
            GetScrollRange(&minPos, &maxPos);
            int oldPos = SetScrollPos(m_position);
            CWnd* parent = GetParent();
            if (parent != NULL)
                ((CDeskcppView *)parent)->drawInformation(NULL);
        }
    }
}

void CDeskcppView::redrawCell(short x, short y)
{
    // Preserve the original inclusive y bound.
    if (x >= 0 && x < m_pState->activeZone->width &&
        y >= 0 && y <= m_pState->activeZone->height)
    {
        short pixelX = x * TILE_PIXEL_SIZE;
        short pixelY = y * TILE_PIXEL_SIZE;
        Tile *resource;

        resource = (Tile *)m_pState->resourceAt(m_pState->activeZone->cell(x, y, 0));
        if (resource)
            m_pState->bitmap->copyPixels(resource->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);

        resource = (Tile *)m_pState->resourceAt(m_pState->activeZone->cell(x, y, 1));
        if (resource)
        {
            if (resource->flags & TILE_FLAG_TRANSPARENT)
                m_pState->bitmap->copyTransparent(resource->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
            else
                m_pState->bitmap->copyPixels(resource->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
        }

        resource = (Tile *)m_pState->resourceAt(m_pState->activeZone->cell(x, y, 2));
        if (resource)
        {
            if (resource->flags & TILE_FLAG_TRANSPARENT)
                m_pState->bitmap->copyTransparent(resource->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
            else
                m_pState->bitmap->copyPixels(resource->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
        }
    }
}

// Rectangle and square redraw helpers.

void CDeskcppView::redrawRectangle(int left, int top, int right, int bottom)
{
    int x, y;

    for (y = top; y <= bottom; ++y)
        for (x = left; x <= right; ++x)
            redrawCell(x, y);
}

void CDeskcppView::redrawSquare()
{
    int x, y, last;

    last = m_pState->activeZone->width - 1;
    for (y = last; y >= 0; --y)
        for (x = last; x >= 0; --x)
            redrawCell(x, y);
}

#include "CONVERSE.H"
#include "MMX.H"
#include "BMPLIFE.H"

int CDeskcppView::runSequence(short first, short second)
{
#if _SPANISH
    Tile *tile; short y0; short column, row, result, mode; CDC *dc; CPalette *oldPalette; int firstTransition;
#else
    // English source-form hypothesis (rs-model-1): model-chosen order.
    short y0; CDC *dc; CPalette *oldPalette; short result; Tile *tile;
    int firstTransition; short row; short column; short mode;
#endif

    TRY
    {
        tile = new Tile;
    }
    CATCH_ALL(e)
    {
        AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
        AfxAbort();
    }
    END_CATCH_ALL

    memset(tile->pixels, 0, sizeof(tile->pixels));
    column = (short)m_pState->mapColumn;
    row = (short)m_pState->mapRow;
    dc = CDC::FromHandle(::GetDC(m_hWnd));
    oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
    firstTransition = 0;

    if (second < 5) {
        short offset;
        short x0 = (short)(second * TILE_PIXEL_SIZE + m_pState->viewport.left);
        y0 = (short)(second * TILE_PIXEL_SIZE + m_pState->viewport.top);
        short count = SCREEN_GRID_SIZE - second * 2;
        short edge, i;
        for (i = 0; i < count; ++i) {
            edge = (count - 1) * TILE_PIXEL_SIZE;
            offset = i * TILE_PIXEL_SIZE;
            m_pState->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
                x0 + offset, y0);
            m_pState->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
                x0 + offset, y0 + edge);
            m_pState->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
                x0, y0 + offset);
            m_pState->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
                x0 + edge, y0 + offset);
        }
        m_pState->bitmap->blitTo(dc,
            m_pState->playRect.left, m_pState->playRect.top,
            288, 288, m_pState->viewport.left, m_pState->viewport.top);
    } else if (second == 5) {
        Zone *saved = m_pState->activeZone;
        m_pState->activeZone = m_pState->zoneAtIndex(first);
        if (m_pState->activeZone == NULL)
            m_pState->activeZone = saved;
        if (m_pState->busy == 0) {
            short r, c, zone;
            row = column = -1;
            for (r = 0; r < WORLD_GRID_SIZE; ++r) {
                for (c = 0; c < WORLD_GRID_SIZE; ++c) {
                    zone = m_pState->mapZoneAt(c, r);
                    if (m_pState->activeZone == m_pState->zoneAtIndex(zone)) {
                        column = c;
                        row = r;
                        break;
                    }
                }
            }
            if (column >= 0 && row >= 0) {
                m_pState->mapColumn = column;
                m_pState->mapRow = row;
            }
            if (column >= 0 && row >= 0 &&
                m_pState->worldCells[row][column].type == 7)
                m_pState->worldCells[row][column].objectiveComplete = 1;
        }
        m_pState->zoneIdx = first;
        m_pState->updateViewport();
        m_pState->redrawZone();
        mode = (short)m_pState->mode;
        result = 0;
        if (m_pState->busy == 0) {
            result = (short)m_pState->activeZone->evaluateActions(
                4, 0, 0, 0, 0, 0, dc, m_pState, this);
            if (result & ACTION_RESULT_ZONE_CHANGE)
                firstTransition = 1;
        }
        enter = 1;
        if (m_pState->busy == 0)
            result |= (short)m_pState->activeZone->evaluateActions(
                5, 0, 0, 0, 0, 0, dc, m_pState, this);
        enter = 0;
        if (result & ACTION_RESULT_ACTOR_MOVED)
            m_pState->updateViewport();
        if (mode != GAME_MODE_WORLD_START)
            m_pState->mode = GAME_MODE_ZONE_TRANSITION;
        else
            m_pState->mode = GAME_MODE_WORLD_START;
        m_pState->activeZone->entered = 1;
        if (m_pState->busy == 0)
            initializeEntityTiles();
        redrawSquare();
        // The original uses the saved indices without a new bounds check.
        m_pState->worldCells[row][column].visited = 1;
        if (!firstTransition && (result & ACTION_RESULT_ZONE_CHANGE)) {
            dc->SelectPalette(oldPalette, FALSE);
            ::ReleaseDC(m_hWnd, dc->m_hDC);
            delete tile;
            return 0;
        }
    } else if (second == 10) {
        drawMapStatus(dc);
        mode = (short)m_pState->mode;
        // Suppressed entry leaves result uninitialized in the original.
        if (m_state144 == 0 && m_pState->busy == 0)
            result = (short)m_pState->activeZone->evaluateActions(
                5, 0, 0, 0, 0, 0, dc, m_pState, this);
        if (result & ACTION_RESULT_ACTOR_MOVED)
            m_pState->updateViewport();
        m_state144 = 0;
        if (mode != GAME_MODE_WORLD_START)
            m_pState->mode = GAME_MODE_ZONE_TRANSITION;
        else
            m_pState->mode = mode;
        if (result & ACTION_RESULT_TILES)
            redrawSquare();
    } else {
        short top = (10 - second) * TILE_PIXEL_SIZE;
        short left = top;
        short bottom = (second - 1) * TILE_PIXEL_SIZE;
        short right = bottom;
        m_pState->bitmap->blitTo(dc,
            m_pState->playRect.left + left,
            m_pState->playRect.top + top,
            right - left, bottom - top,
            m_pState->viewport.left + left,
            m_pState->viewport.top + top);
    }
    dc->SelectPalette(oldPalette, FALSE);
    ::ReleaseDC(m_hWnd, dc->m_hDC);
    delete tile;
    return 1;
}

int CDeskcppView::runSequenceB(short first, short second)
{
    Tile *tile;
    short column, row, result;
    CDC *dc;
    CPalette *oldPalette;
    int firstTransition;

    TRY
    {
        tile = new Tile;
    }
    CATCH_ALL(e)
    {
        AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
        AfxAbort();
    }
    END_CATCH_ALL

    // This sibling retains the scratch lifetime but never draws its pixels.
    memset(tile->pixels, 0, sizeof(tile->pixels));
    column = (short)m_pState->mapColumn;
    row = (short)m_pState->mapRow;
    dc = CDC::FromHandle(::GetDC(m_hWnd));
    oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
    firstTransition = 0;

    if (second < 5) {
        // The original skips the other sequence's opening-ring drawing.
    } else if (second == 5) {
        Zone *saved = m_pState->activeZone;
        m_pState->activeZone = m_pState->zoneAtIndex(first);
        if (m_pState->activeZone == NULL)
            m_pState->activeZone = saved;
        if (m_pState->busy == 0) {
            short r, c, zone;
            row = column = -1;
            for (r = 0; r < WORLD_GRID_SIZE; ++r) {
                for (c = 0; c < WORLD_GRID_SIZE; ++c) {
                    zone = m_pState->mapZoneAt(c, r);
                    if (m_pState->activeZone == m_pState->zoneAtIndex(zone)) {
                        column = c;
                        row = r;
                        break;
                    }
                }
            }
            if (column >= 0 && row >= 0) {
                m_pState->mapColumn = column;
                m_pState->mapRow = row;
            }
            if (column >= 0 && row >= 0 &&
                m_pState->worldCells[row][column].type == 7)
                m_pState->worldCells[row][column].objectiveComplete = 1;
        }
        result = 0;
        m_pState->zoneIdx = first;
        m_pState->updateViewport();
        m_pState->redrawZone();
        if (m_pState->busy == 0) {
            result = (short)m_pState->activeZone->evaluateActions(
                4, 0, 0, 0, 0, 0, dc, m_pState, this);
            if (result & ACTION_RESULT_ZONE_CHANGE)
                firstTransition = 1;
        }
        enter = 1;
        if (m_pState->busy == 0)
            result |= (short)m_pState->activeZone->evaluateActions(
                5, 0, 0, 0, 0, 0, dc, m_pState, this);
        enter = 0;
        if (result & ACTION_RESULT_ACTOR_MOVED)
            m_pState->updateViewport();
        nStep = -1;
        m_pState->activeZone->entered = 1;
        if (m_pState->busy == 0)
            initializeEntityTiles();
        redrawSquare();
        if (row >= 0 && column >= 0)
            m_pState->worldCells[row][column].visited = 1;
        if (!firstTransition && (result & ACTION_RESULT_ZONE_CHANGE)) {
            dc->SelectPalette(oldPalette, FALSE);
            ::ReleaseDC(m_hWnd, dc->m_hDC);
            delete tile;
            return 0;
        }
    } else if (second == 10) {
        drawMapStatus(dc);
        // Suppressed entry leaves result uninitialized in the original.
        if (m_state144 == 0 && m_pState->busy == 0)
            result = (short)m_pState->activeZone->evaluateActions(
                5, 0, 0, 0, 0, 0, dc, m_pState, this);
        if (result & ACTION_RESULT_ACTOR_MOVED)
            m_pState->updateViewport();
        m_state144 = 0;
        m_pState->mode = GAME_MODE_ZONE_TRANSITION;
        m_pState->transition = 1;
        nStep = 0;
        if (result & ACTION_RESULT_TILES)
            redrawSquare();
    } else {
        short top = (10 - second) * TILE_PIXEL_SIZE;
        short left = top;
        short bottom = (second - 1) * TILE_PIXEL_SIZE;
        short right = bottom;
        m_pState->bitmap->blitTo(dc,
            m_pState->playRect.left + left,
            m_pState->playRect.top + top,
            right - left, bottom - top,
            m_pState->viewport.left + left,
            m_pState->viewport.top + top);
    }
    dc->SelectPalette(oldPalette, FALSE);
    ::ReleaseDC(m_hWnd, dc->m_hDC);
    delete tile;
    return 1;
}

void CDeskcppView::present(CDC *dc)
{
    CPalette *oldPalette = NULL;
    if (dc == NULL)
    {
        dc = GetDC();
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
    }

    int mode = m_pState->mode;
    COLORREF pixel = ::GetPixel(dc->m_hDC, 312, 284);
    COLORREF face = ::GetSysColor(COLOR_BTNFACE);
    if (pixel != CLR_INVALID && face != pixel)
        ::RedrawWindow(m_hWnd, NULL, NULL,
            RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
    if ((mode == GAME_MODE_DIALOG && mapOn != 0) || mode == GAME_MODE_SCREEN || mapOn != 0)
        m_pState->bitmap->blitTo(dc, 8, 7, 288, 288, 0, 0);
    else
        m_pState->bitmap->blitTo(dc, 8, 7, 288, 288,
            m_pState->viewport.left, m_pState->viewport.top);

    // Preserve the original palette-dependent DC cleanup.
    if (oldPalette != NULL)
    {
        dc->SelectPalette(oldPalette, FALSE);
        ReleaseDC(dc);
    }
}

void CDeskcppView::drawTile(short y, short x, int layer, Tile *tile)
{
    if (!m_pState->bitmap || !tile)
        return;

    short limit = m_pState->activeZone->width;
    if (x >= 0 && y >= 0 && x < limit && y < limit) {
#if _SPANISH
        short pixelX = x * TILE_PIXEL_SIZE;
        short pixelY = y * TILE_PIXEL_SIZE;
#else
        // English source-form hypothesis: convert the by-value coordinates
        // in place after clipping, without retaining separate pixel locals.
        x *= TILE_PIXEL_SIZE;
        y *= TILE_PIXEL_SIZE;
#endif

        if (tile->flags & TILE_FLAG_TRANSPARENT) {
            m_pState->bitmap->copyTransparent(
#if _SPANISH
                tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY, 0);
#else
                tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, x, y, 0);
#endif
            return;
        }

        m_pState->bitmap->copyPixels(
#if _SPANISH
            tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, pixelX, pixelY);
#else
            tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, x, y);
#endif
    }
}

// ---- DRAWCELL: Indy's DESKCVW opens this group with MMX.H and
// TILE.H (already included).
#include "MMX.H"
#include "TILE.H"

// Zone cell layers and tile drawing constants.
enum ZoneLayer { LAYER_FLOOR, LAYER_OBJECT, LAYER_ROOF, LAYER_COUNT };
enum { TILE_SIZE = TILE_PIXEL_SIZE, TILE_TRANSPARENT = TILE_FLAG_TRANSPARENT };

// Original primary314; native extent/placement differences remain measured debt, no padding.
void CDeskcppView::drawCell(short x, short y, short layer)
{
    GameBitmapSurface *bitmap = m_pState->bitmap;
    if (bitmap)
    {
        short *cell = m_pState->activeZone->tiles[y][x];
        short limit = m_pState->activeZone->width;
        if (x >= 0 && y >= 0 && limit > x && limit > y)
        {
            x *= TILE_SIZE;
            y *= TILE_SIZE;
            if (layer < 0)
            {
                for (int i = 0; i < LAYER_COUNT; i++)
                {
                    if (cell[i] >= 0)
                    {
                        Tile *tile = (Tile *)m_pState->resources.GetAt(cell[i]);
                        if (tile->flags & TILE_TRANSPARENT)
                            m_pState->bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, x, y, 0);
                        else
                            m_pState->bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, x, y);
                    }
                }
            }
            else
            {
                if (cell[layer] >= 0)
                {
                    Tile *tile = (Tile *)m_pState->resources.GetAt(cell[layer]);
                    if (tile->flags & TILE_TRANSPARENT)
                    {
                        bitmap->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, x, y, 0);
                        return;
                    }
                    bitmap->copyPixels(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, x, y);
                }
            }
        }
    }
}

BOOL __cdecl IsActionBlockingTile(short tileId)
{
    switch (tileId) {
    case 103:
    case 104:
    case 105:
    case 107:
    case 355:
    case 374:
    case 375:
    case 376:
    case 380:
    case 381:
    case 382:
    case 383:
    case 384:
    case 385:
    case 386:
    case 387:
    case 388:
    case 389:
    case 390:
    case 625:
    case 626:
    case 838:
    case 839:
    case 840:
    case 841:
    case 842:
    case 843:
    case 844:
    case 845:
    case 846:
    case 847:
    case 848:
    case 849:
    case 850:
    case 851:
    case 852:
    case 853:
    case 854:
    case 855:
    case 918:
    case 919:
    case 920:
    case 923:
    case 925:
    case 926:
    case 927:
    case 928:
    case 929:
    case 930:
    case 931:
    case 932:
    case 1021:
    case 1147:
    case 1148:
    case 1149:
    case 1150:
    case 1151:
    case 1152:
    case 1153:
    case 1154:
    case 1155:
    case 1156:
    case 1157:
    case 1158:
    case 1341:
    case 1856:
        return FALSE;
    default:
        return TRUE;
    }
}

// Character tile subtype flags.
enum { TILE_ENEMY = TILE_FLAG_CHARACTER_ENEMY, TILE_FRIENDLY = TILE_FLAG_CHARACTER_NPC };

void CDeskcppView::performActorAction(int mode)
{
#if _SPANISH
    // Source form (round pa-exact-1): Indy's C-style declaration block with
    // the statements in their original order; coordinate is declared after
    // the frame pointers (one move; the recorded search fixes it there).
    int actorX;
    int actorY;
#else
    // English source-form hypothesis (round paa-rc-1): a separate
    // rangeCoordinate for the later ranged sites; declaration order chosen
    // by the traced allocator model under calibrated operand-order rules.
    ActorAnimation *animation;
    int rangeCoordinate;
#endif
    int limit;
    int adjacentY;
#if _SPANISH
    ActorAnimation *animation;
    Tile *actorFrame;
    Tile *adjacentFrame;
    Tile *rangedFrame;
#endif
    int coordinate;
    int weaponTileId;
    short tile;
#if !_SPANISH
    int actorX;
    Tile *rangedFrame;
    Tile *adjacentFrame;
    int actorY;
    Tile *actorFrame;
#endif
    Tile *target;

    actorX = m_pState->actorX / TILE_PIXEL_SIZE;
    actorY = m_pState->actorY / TILE_PIXEL_SIZE;
    limit = m_pState->activeZone->width;
    adjacentY = actorY + atkDy;
    coordinate = actorX + atkDx;
    animation = m_pState->weapon;

    if (animation == NULL)
        return;
    m_bBusy = 1;
    weaponTileId = animation->slots[7];
    if (mode == 0 && (animation->slots[7] == TILE_ID_LIGHTSABER || animation->slots[7] == TILE_ID_STARTER_LIGHTSABER)) {
        playSound(animation->nEffect);
        drawWeaponCharge(NULL);
    } else if (mode == 0 && animation->runtimeWord > 0) {
        playSound(animation->nEffect);
        --animation->runtimeWord;
        drawWeaponCharge(NULL);
        m_pState->m_state11844 = 0;
        switch (weaponTileId) {
        case TILE_ID_FORCE: --m_pState->forceCharge; break;
        case TILE_ID_BLASTER: --m_pState->blasterCharge; break;
        case TILE_ID_BLASTER_RIFLE: --m_pState->blasterRifleCharge; break;
        case TILE_ID_ORANGE_KEY_CARD: --m_pState->legacyWeaponCharge1; break;
        case TILE_ID_LEGACY_WEAPON_CASE: --m_pState->legacyWeaponCharge2; break;
        }
    }

    actorFrame = (Tile *)animation->selectFrame(mode % 2 + 1,
        atkDx, atkDy, 1, &m_pState->resources);
    adjacentFrame = (Tile *)animation->selectFrame(mode % 2 + 1,
        atkDx, atkDy, 2, &m_pState->resources);
    rangedFrame = (Tile *)animation->selectFrame(mode % 2 + 1,
        atkDx, atkDy, 0, &m_pState->resources);
    if (aStep < 3)
        drawCell((short)actorX, (short)actorY, 0);
    if (atkDx != 0) {
        if (coordinate >= 0 && coordinate < limit)
            redrawCell((short)coordinate, (short)actorY);
    } else if (atkDy != 0) {
        if (adjacentY >= 0 && adjacentY < limit)
            redrawCell((short)actorX, (short)adjacentY);
    }
    if (mode < 3) {
        drawTile((short)actorY, (short)actorX, 1, actorFrame);
        drawCell((short)actorX, (short)actorY, 2);
        if (atkDx != 0 && adjacentFrame) {
            if (coordinate >= 0 && coordinate < limit) {
                drawTile((short)actorY, (short)coordinate, 1, adjacentFrame);
                drawCell((short)coordinate, (short)actorY, 2);
            }
        } else if (atkDy != 0 && adjacentFrame) {
            if (adjacentY >= 0 && adjacentY < limit) {
                drawTile((short)adjacentY, (short)actorX, 1, adjacentFrame);
                drawCell((short)actorX, (short)adjacentY, 2);
            }
        }
    }

    if (rangedFrame) {
        BOOL flagged;
        if (mode > 0) {
            if (atkDx != 0) {
                coordinate = actorX + atkDx * mode;
                if (coordinate >= 0 && coordinate < limit)
                    drawCell((short)coordinate, (short)actorY, -1);
            } else if (atkDy != 0) {
#if _SPANISH
                coordinate = actorY + atkDy * mode;
                if (coordinate >= 0 && coordinate < limit)
                    drawCell((short)actorX, (short)coordinate, -1);
#else
                // English source-form hypothesis (round paa-rc-1): the y-direction
                // and next-step ranged sites use their own coordinate local.
                rangeCoordinate = actorY + atkDy * mode;
                if (rangeCoordinate >= 0 && rangeCoordinate < limit)
                    drawCell((short)actorX, (short)rangeCoordinate, -1);
#endif
            }
        }
        if (mode >= 0 && mode < 3) {
            if (atkDx != 0) {
#if _SPANISH
                coordinate = actorX + atkDx * (mode + 1);
                if (coordinate >= 0 && coordinate < limit) {
#else
                rangeCoordinate = actorX + atkDx * (mode + 1);
                if (rangeCoordinate >= 0 && rangeCoordinate < limit) {
#endif
                    if (animation->slots[7] == TILE_ID_FORCE) {
                        tile = m_pState->activeZone->cell(
#if _SPANISH
                            coordinate - atkDx, actorY, 1);
#else
                            rangeCoordinate - atkDx, actorY, 1);
#endif
                        if (tile == -1) {
#if _SPANISH
                            drawCell((short)coordinate, (short)actorY, 0);
                            drawCell((short)coordinate, (short)actorY, 1);
                            drawTile((short)actorY, (short)coordinate, 1, rangedFrame);
                            drawCell((short)coordinate, (short)actorY, 2);
                            m_pState->actionX = coordinate;
#else
                            drawCell((short)rangeCoordinate, (short)actorY, 0);
                            drawCell((short)rangeCoordinate, (short)actorY, 1);
                            drawTile((short)actorY, (short)rangeCoordinate, 1, rangedFrame);
                            drawCell((short)rangeCoordinate, (short)actorY, 2);
                            m_pState->actionX = rangeCoordinate;
#endif
                            m_pState->actionY = actorY;
                        } else if (!(((target = (Tile *)m_pState->resourceAt(tile))->flags & TILE_ENEMY || target->flags & TILE_FRIENDLY))) {
#if _SPANISH
                            drawCell((short)coordinate, (short)actorY, 0);
                            drawCell((short)coordinate, (short)actorY, 1);
                            drawTile((short)actorY, (short)coordinate, 1, rangedFrame);
                            drawCell((short)coordinate, (short)actorY, 2);
                            m_pState->actionX = coordinate;
#else
                            drawCell((short)rangeCoordinate, (short)actorY, 0);
                            drawCell((short)rangeCoordinate, (short)actorY, 1);
                            drawTile((short)actorY, (short)rangeCoordinate, 1, rangedFrame);
                            drawCell((short)rangeCoordinate, (short)actorY, 2);
                            m_pState->actionX = rangeCoordinate;
#endif
                            m_pState->actionY = actorY;
                        } else {
                            aStep = 4;
                        }
                    } else {
                        flagged = FALSE;
#if _SPANISH
                        tile = m_pState->activeZone->cell(coordinate, actorY, 1);
#else
                        tile = m_pState->activeZone->cell(rangeCoordinate, actorY, 1);
#endif
                        if (tile != -1) {
                            if (((target = (Tile *)m_pState->resourceAt(tile))->flags & TILE_ENEMY || target->flags & TILE_FRIENDLY))
                                flagged = TRUE;
                            if (IsActionBlockingTile(tile) && !flagged) {
                                aStep = 4;
                            } else {
#if _SPANISH
                                drawCell((short)coordinate, (short)actorY, 0);
                                drawCell((short)coordinate, (short)actorY, 1);
                                drawTile((short)actorY, (short)coordinate, 1, rangedFrame);
                                drawCell((short)coordinate, (short)actorY, 2);
#else
                                drawCell((short)rangeCoordinate, (short)actorY, 0);
                                drawCell((short)rangeCoordinate, (short)actorY, 1);
                                drawTile((short)actorY, (short)rangeCoordinate, 1, rangedFrame);
                                drawCell((short)rangeCoordinate, (short)actorY, 2);
#endif
                            }
                        } else {
                            tile = m_pState->activeZone->cell(
#if _SPANISH
                                coordinate - atkDx, actorY, 1);
#else
                                rangeCoordinate - atkDx, actorY, 1);
#endif
                            if (tile != -1) {
                                if (!IsActionBlockingTile(tile)) {
#if _SPANISH
                                    drawCell((short)coordinate, (short)actorY, 0);
                                    drawCell((short)coordinate, (short)actorY, 1);
                                    drawTile((short)actorY, (short)coordinate, 1, rangedFrame);
                                    drawCell((short)coordinate, (short)actorY, 2);
#else
                                    drawCell((short)rangeCoordinate, (short)actorY, 0);
                                    drawCell((short)rangeCoordinate, (short)actorY, 1);
                                    drawTile((short)actorY, (short)rangeCoordinate, 1, rangedFrame);
                                    drawCell((short)rangeCoordinate, (short)actorY, 2);
#endif
                                } else {
                                    aStep = 4;
                                }
                            } else {
#if _SPANISH
                                drawCell((short)coordinate, (short)actorY, 0);
                                drawCell((short)coordinate, (short)actorY, 1);
                                drawTile((short)actorY, (short)coordinate, 1, rangedFrame);
                                drawCell((short)coordinate, (short)actorY, 2);
#else
                                drawCell((short)rangeCoordinate, (short)actorY, 0);
                                drawCell((short)rangeCoordinate, (short)actorY, 1);
                                drawTile((short)actorY, (short)rangeCoordinate, 1, rangedFrame);
                                drawCell((short)rangeCoordinate, (short)actorY, 2);
#endif
                            }
                        }
                    }
                }
            } else if (atkDy != 0) {
#if _SPANISH
                coordinate = actorY + atkDy * (mode + 1);
                if (coordinate >= 0 && coordinate < limit) {
#else
                rangeCoordinate = actorY + atkDy * (mode + 1);
                if (rangeCoordinate >= 0 && rangeCoordinate < limit) {
#endif
                    if (animation->slots[7] == TILE_ID_FORCE) {
                        tile = m_pState->activeZone->cell(
#if _SPANISH
                            actorX, coordinate - atkDy, 1);
#else
                            actorX, rangeCoordinate - atkDy, 1);
#endif
                        if (tile == -1) {
#if _SPANISH
                            drawCell((short)actorX, (short)coordinate, 0);
                            drawCell((short)actorX, (short)coordinate, 1);
                            drawTile((short)coordinate, (short)actorX, 1, rangedFrame);
                            drawCell((short)actorX, (short)coordinate, 2);
#else
                            drawCell((short)actorX, (short)rangeCoordinate, 0);
                            drawCell((short)actorX, (short)rangeCoordinate, 1);
                            drawTile((short)rangeCoordinate, (short)actorX, 1, rangedFrame);
                            drawCell((short)actorX, (short)rangeCoordinate, 2);
#endif
                            m_pState->actionX = actorX;
#if _SPANISH
                            m_pState->actionY = coordinate;
#else
                            m_pState->actionY = rangeCoordinate;
#endif
                        } else if (!(((target = (Tile *)m_pState->resourceAt(tile))->flags & TILE_ENEMY || target->flags & TILE_FRIENDLY))) {
#if _SPANISH
                            drawCell((short)actorX, (short)coordinate, 0);
                            drawCell((short)actorX, (short)coordinate, 1);
                            drawTile((short)coordinate, (short)actorX, 1, rangedFrame);
                            drawCell((short)actorX, (short)coordinate, 2);
#else
                            drawCell((short)actorX, (short)rangeCoordinate, 0);
                            drawCell((short)actorX, (short)rangeCoordinate, 1);
                            drawTile((short)rangeCoordinate, (short)actorX, 1, rangedFrame);
                            drawCell((short)actorX, (short)rangeCoordinate, 2);
#endif
                            m_pState->actionX = actorX;
#if _SPANISH
                            m_pState->actionY = coordinate;
#else
                            m_pState->actionY = rangeCoordinate;
#endif
                        } else {
                            aStep = 4;
                        }
                    } else {
                        flagged = FALSE;
#if _SPANISH
                        tile = m_pState->activeZone->cell(actorX, coordinate, 1);
#else
                        tile = m_pState->activeZone->cell(actorX, rangeCoordinate, 1);
#endif
                        if (tile != -1) {
                            if (((target = (Tile *)m_pState->resourceAt(tile))->flags & TILE_ENEMY || target->flags & TILE_FRIENDLY))
                                flagged = TRUE;
                            int blocked = IsActionBlockingTile(tile);
                            // The original Y branch skips flagged tiles entirely.
                            if (!flagged) {
                                if (!blocked) {
#if _SPANISH
                                    drawCell((short)actorX, (short)coordinate, 0);
                                    drawCell((short)actorX, (short)coordinate, 1);
                                    drawTile((short)coordinate, (short)actorX, 1, rangedFrame);
                                    drawCell((short)actorX, (short)coordinate, 2);
#else
                                    drawCell((short)actorX, (short)rangeCoordinate, 0);
                                    drawCell((short)actorX, (short)rangeCoordinate, 1);
                                    drawTile((short)rangeCoordinate, (short)actorX, 1, rangedFrame);
                                    drawCell((short)actorX, (short)rangeCoordinate, 2);
#endif
                                } else {
                                    aStep = 4;
                                }
                            }
                        } else {
                            tile = m_pState->activeZone->cell(
#if _SPANISH
                                actorX, coordinate - atkDy, 1);
#else
                                actorX, rangeCoordinate - atkDy, 1);
#endif
                            if (tile != -1 && IsActionBlockingTile(tile)) {
                                aStep = 4;
                            } else {
#if _SPANISH
                                drawCell((short)actorX, (short)coordinate, 0);
                                drawCell((short)actorX, (short)coordinate, 1);
                                drawTile((short)coordinate, (short)actorX, 1, rangedFrame);
                                drawCell((short)actorX, (short)coordinate, 2);
#else
                                drawCell((short)actorX, (short)rangeCoordinate, 0);
                                drawCell((short)actorX, (short)rangeCoordinate, 1);
                                drawTile((short)rangeCoordinate, (short)actorX, 1, rangedFrame);
                                drawCell((short)actorX, (short)rangeCoordinate, 2);
#endif
                            }
                        }
                    }
                }
            }
        }
    }
    CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
    CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
    present(dc);
    dc->SelectPalette(oldPalette, FALSE);
    ::ReleaseDC(m_hWnd, dc->m_hDC);
    attackTiles(actorX, actorY, atkDx, atkDy, mode);

    if (animation->runtimeWord <= 0 && animation->slots[7] != TILE_ID_LIGHTSABER &&
        animation->slots[7] != TILE_ID_STARTER_LIGHTSABER) {
        int count;
        int found;
        Tile *resource;
#if !_SPANISH
        int animationCount;
#endif
        int i;
        m_pState->weapon = NULL;
        drawWeapon(NULL);
        drawWeaponCharge(NULL);
        resource = (Tile *)m_pState->resourceAt(animation->slots[7]);
        removeInventoryItem(resource);
        count = m_pState->inventory.GetSize();
        found = FALSE;
        for (i = 0; i < count; i++) {
            InventoryEntry *entry = (InventoryEntry *)m_pState->inventory.GetAt(i);
            if (entry->tile == resource) {
                m_pState->weapon = animation;
                switch (weaponTileId) {
                case TILE_ID_FORCE:
                    if (m_pState->forceCharge > 0) {
                        animation->runtimeWord = m_pState->forceCharge;
                    } else {
                        m_pState->forceCharge = 15;
                        animation->runtimeWord = m_pState->forceCharge;
                    }
                    playSound(SOUND_ID_FORCE_READY);
                    break;
                case TILE_ID_BLASTER:
                    if (m_pState->blasterCharge > 0) {
                        animation->runtimeWord = m_pState->blasterCharge;
                    } else {
                        m_pState->blasterCharge = 30;
                        animation->runtimeWord = m_pState->blasterCharge;
                    }
                    playSound(SOUND_ID_WEAPON_READY);
                    break;
                case TILE_ID_BLASTER_RIFLE:
                    if (m_pState->blasterRifleCharge > 0) {
                        animation->runtimeWord = m_pState->blasterRifleCharge;
                    } else {
                        m_pState->blasterRifleCharge = 10;
                        animation->runtimeWord = m_pState->blasterRifleCharge;
                    }
                    playSound(SOUND_ID_WEAPON_READY);
                    break;
                case TILE_ID_ORANGE_KEY_CARD:
                    if (m_pState->legacyWeaponCharge1 > 0) {
                        animation->runtimeWord = m_pState->legacyWeaponCharge1;
                    } else {
                        m_pState->legacyWeaponCharge1 = 15;
                        animation->runtimeWord = m_pState->legacyWeaponCharge1;
                    }
                    break;
                case TILE_ID_LEGACY_WEAPON_CASE:
                    if (m_pState->legacyWeaponCharge2 > 0) {
                        animation->runtimeWord = m_pState->legacyWeaponCharge2;
                    } else {
                        m_pState->legacyWeaponCharge2 = 15;
                        animation->runtimeWord = m_pState->legacyWeaponCharge2;
                    }
                    break;
                }
                drawWeapon(NULL);
                drawWeaponCharge(NULL);
                found = TRUE;
                break;
            }
        }
        if (!found) {
#if _SPANISH
            count = m_pState->animations.GetSize();
            for (i = 0; i < count; i++) {
#else
            animationCount = m_pState->animations.GetSize();
            for (i = 0; i < animationCount; i++) {
#endif
                animation = (ActorAnimation *)m_pState->animations.GetAt(i);
                // Source form (round pa-exact-1): each fallback weapon has its
                // own copy of the equip steps; VC4.2 cross-jumps the identical
                // bodies, and the second copy's reload gives `animation` the
                // original register.
                if (animation->slots[7] == TILE_ID_LIGHTSABER && m_pState->winCount >= 5) {
                    animation->runtimeWord = 30;
                    m_pState->weapon = animation;
                    playSound(SOUND_ID_SABER_DRAW);
                    break;
                } else if (animation->slots[7] == TILE_ID_STARTER_LIGHTSABER && m_pState->winCount < 5) {
                    animation->runtimeWord = 30;
                    m_pState->weapon = animation;
                    playSound(SOUND_ID_SABER_DRAW);
                    break;
                }
            }
            drawWeapon(NULL);
            drawWeaponCharge(NULL);
        }
    }
    m_bBusy = 0;
}

// Entity tile initialization sub-file (Indy's DESKCVW marks INITENTS here,
// opening with BITMAP.H).
#include "BITMAP.H"

void CDeskcppView::initializeEntityTiles()
{
    Zone *zone = m_pState->activeZone;
    int count = zone->entities.GetSize();
    if (count < 1)
        return;
    for (int i = 0; i < count; ++i)
    {
        ZoneEntity *entity = (ZoneEntity *)zone->entities.GetAt(i);
        if (entity->id >= 0 && entity->active == 1)
        {
            ActorAnimation *animation = (ActorAnimation *)m_pState->animations.GetAt(entity->id);
            animation->selectBaseFrame(0, 0, &m_pState->resources);
            int tileId = animation->currentTileId;
            zone->setCell(entity->x, entity->y, 1, tileId);
            drawCell(entity->x, entity->y, -1);
        }
    }
}

// Entity lookup sub-file (Indy's DESKCVW marks ENTITYXY here with
// <afxcoll.h> and BMPDECL.H, both already included).
#include <afxcoll.h>
#include "BMPDECL.H"

// Return the animation-table index of the first entity occupying this cell.
short CDeskcppView::findEntityId(int x, int y)
{
    Zone *zone = m_pState->activeZone;
    int entityCount = zone->entities.GetSize();
    short animationId = -1;
    int entityIndex;

    for (entityIndex = 0; entityIndex < entityCount; ++entityIndex) {
        ZoneEntity *entity = (ZoneEntity *)zone->entities.GetAt(entityIndex);
        if (entity->x == x && entity->y == y) {
            animationId = entity->id;
            break;
        }
    }

    return animationId;
}

// Entity update sub-file (Indy's VENTITY.INL opens with BITMAP.H and
// <stdlib.h>, both already included).
#include "BITMAP.H"
#include <stdlib.h>

void CDeskcppView::updateEntities()
{
    // Declaration order (round ue-exact-1): a recorded model-guided search
    // over this C-style block's uninitialized declarations (AGENTS.md),
    // preferring Indy's relative order. VC4.2 numbers register candidates
    // by symbol index, so the order sets register tie-breaks.
    // resourceIndex keeps findTile's result, as Indy's ZENTITY hit
    // handler does (round ue-residx-1).
#if _SPANISH
    Tile *resource;
    int resourceIndex;
    Zone *zone = m_pState->activeZone;
    int actorX;
    int i;
    int dx;
    int detourResult;
    int actorY;
    int dy;
    short tileId;
    int count;
    // Source-form hypothesis (round ue-exact-1): Indy's aiStyle-5 phase
    // locals, still declared after Yoda dropped that movement table.
    int phaseDy;
    int phaseDx;
    int waypointX;
    int moved;
    int followActor;
#endif
    ActorAnimation *animation;
    ZoneEntity *entity;
#if _SPANISH
    int shotRoll;
#else
    int count;
    int phaseDx;
    short tileId;
    int actorY;
    int followActor;
#endif
    ActorAnimation *secondary;
#if !_SPANISH
    int i;
    int waypointX;
    int dx;
    int resourceIndex;
    int shotRoll;
    int moved;
#endif
    int launched;
#if !_SPANISH
    Zone *zone = m_pState->activeZone;
    int phaseDy;
    int dy;
#endif
    int waypointY;
#if !_SPANISH
    Tile *resource;
    int detourResult;
    int actorX;
#endif

    ++ticks;
    count = zone->entities.GetSize();
    if (count < 1)
        return;
    actorX = m_pState->actorX / TILE_PIXEL_SIZE;
    actorY = m_pState->actorY / TILE_PIXEL_SIZE;
    m_bBusy = 1;
    followActor = 0;

    i = 0;
    if (count > 0) do {
        entity = (ZoneEntity *)zone->entities.GetAt(i);
        if (entity->id < 0 || entity->active == 0) {
            if (entity->id < 0)
                continue;
            animation = (ActorAnimation *)
                m_pState->animations.GetAt(entity->id);
            if (animation->nEffect >= 0) {
                secondary = (ActorAnimation *)
                    m_pState->animations.GetAt(animation->nEffect);
                resource = secondary->selectFrame(
                    0, entity->shot_dx, entity->shot_dy, 0,
                    &m_pState->resources);
                resourceIndex = m_pState->findTile(resource);
                if (zone->cell(entity->secondaryX, entity->secondaryY, 1) ==
                        resourceIndex &&
                    (entity->secondaryX != actorX ||
                     entity->secondaryY != actorY || entity->active)) {
                    zone->setCell(entity->secondaryX, entity->secondaryY, 1, -1);
                    redrawCell(entity->secondaryX, entity->secondaryY);
                }
                entity->projectileStep = 0;
                entity->secondaryX = entity->x;
                entity->secondaryY = entity->y;
                entity->shot_dx = 0;
                entity->shot_dy = 0;
            }
            continue;
        }

        animation = (ActorAnimation *)
            m_pState->animations.GetAt(entity->id);
        secondary = (ActorAnimation *)(animation->nEffect >= 0 ?
            m_pState->animations.GetAt(animation->nEffect) : 0);
        if (!animation) {
            m_bBusy = 0;
            return;
        }
        moved = 0;
        launched = 0;
        if (secondary) {
            if (entity->projectileStep == 0 && entity->moveDelay <= 0) {
                if (abs(entity->x - actorX) >= 4 ||
                    abs(entity->y - actorY) >= 4 ||
                    entity->active == 0)
                    goto updateMovement;
                entity->secondaryX = entity->x;
                entity->secondaryY = entity->y;
                if (entity->x == actorX) {
                    if (entity->y > actorY)
                        entity->shot_dy = -1;
                    else if (entity->y < actorY)
                        entity->shot_dy = 1;
                    entity->shot_dx = 0;
                    if (animation->aiStyle == 4) {
                        shotRoll = rand() % 7;
                        if (shotRoll == 3)
                            launched = 1;
                        else {
                            entity->shot_dy = 0;
                            goto updateMovement;
                        }
                    } else if (rand() % 7 == 3)
                        launched = 1;
                    else {
                        entity->shot_dy = 0;
                        goto updateMovement;
                    }
                } else if (entity->y == actorY) {
                    if (entity->x > actorX)
                        entity->shot_dx = -1;
                    else if (entity->x < actorX)
                        entity->shot_dx = 1;
                    entity->shot_dy = 0;
                    if (animation->aiStyle == 4) {
                        if (rand() % 7 == 3)
                            launched = 1;
                        else {
                            entity->shot_dx = 0;
                            goto updateMovement;
                        }
                    } else if (rand() % 7 == 3)
                        launched = 1;
                    else {
                        entity->shot_dx = 0;
                        goto updateMovement;
                    }
                }
                resource = secondary->selectFrame(
                    0, entity->shot_dx, entity->shot_dy, 0,
                    &m_pState->resources);
            } else {
                resource = secondary->selectFrame(
                    0, entity->shot_dx, entity->shot_dy, 0,
                    &m_pState->resources);
                launched = 0;
            }
            ++entity->projectileStep;
            detourResult = zone->detour(entity->secondaryX, entity->secondaryY,
                    entity->shot_dx, entity->shot_dy,
                    &m_pState->resources, 0);
            if (detourResult != 1) {
                moved = 0;
                entity->shot_dx = 0;
                entity->shot_dy = 0;
            } else if (entity->secondaryX + entity->shot_dx == actorX &&
                       entity->secondaryY + entity->shot_dy == actorY) {
                entity->shot_dx = 0;
                entity->shot_dy = 0;
                adjustStatus(-animation->damage);
                moved = 0;
                playSound(SOUND_ID_PLAYER_HURT);
            } else {
                entity->secondaryX += entity->shot_dx;
                entity->secondaryY += entity->shot_dy;
                moved = 1;
                if (entity->projectileStep == 1 && launched)
                    playSound(secondary->nEffect);
            }
            if (moved && entity->projectileStep < 4) {
                zone->setCell(entity->secondaryX - entity->shot_dx,
                    entity->secondaryY - entity->shot_dy, 1, -1);
                redrawCell(entity->secondaryX - entity->shot_dx,
                    entity->secondaryY - entity->shot_dy);
                zone->setCell(entity->secondaryX, entity->secondaryY, 1,
                    m_pState->findTile(resource));
                redrawCell(entity->secondaryX, entity->secondaryY);
            } else {
                resourceIndex = m_pState->findTile(resource);
                if (zone->cell(entity->secondaryX - entity->shot_dx,
                        entity->secondaryY - entity->shot_dy, 1) ==
                        resourceIndex) {
                    zone->setCell(entity->secondaryX - entity->shot_dx,
                        entity->secondaryY - entity->shot_dy, 1, -1);
                    redrawCell(entity->secondaryX - entity->shot_dx,
                        entity->secondaryY - entity->shot_dy);
                }
                entity->projectileStep = 0;
                entity->secondaryX = entity->x;
                entity->secondaryY = entity->y;
                entity->shot_dx = 0;
                entity->shot_dy = 0;
            }
        }

updateMovement:
        if (entity->active == 0)
            continue;
        switch (animation->aiStyle) {
        case 1:
            if (entity->moveDelay) {
                dx = dy = 0;
                --entity->moveDelay;
                break;
            }
            if (!(rand() % 2)) {
                dx = dy = 0;
                break;
            }
            if (entity->retreat) {
                if (!(rand() % 2)) {
                    if (entity->x > actorX)
                        dx = 1;
                    else if (entity->x < actorX)
                        dx = -1;
                    else
                        dx = 0;
                    if (entity->y > actorY)
                        dy = 1;
                    else if (entity->y < actorY)
                        dy = -1;
                    else
                        dy = 0;
                } else {
                    dx = rand() % 3 - 1;
                    dy = rand() % 3 - 1;
                }
                ++entity->behaviorCount;
                if (entity->behaviorCount > 3) {
                    entity->retreat = 0;
                    entity->behaviorCount = 0;
                }
            } else {
                if (entity->x > actorX)
                    dx = -1;
                else if (entity->x < actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y > actorY)
                    dy = -1;
                else if (entity->y < actorY)
                    dy = 1;
                else
                    dy = 0;
            }
            switch (zone->detour(entity->x, entity->y, dx, dy,
                        &m_pState->resources, 0)) {
            case -1:
            case 0: dx = dy = 0; break;
            case 2: ++dx; break;
            case 3: --dx; break;
            case 4: ++dy; break;
            case 5: --dy; break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (animation->damage >= 0) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
                ++entity->behaviorCount;
                if (entity->behaviorCount > 1) {
                    entity->retreat = 1;
                    entity->behaviorCount = 0;
                }
            }
            if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                tileId = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (tileId >= 0 &&
                    !(((Tile *)m_pState->resourceAt(tileId))->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            if (!entity->retreat) {
                ++entity->behaviorCount;
                if (entity->behaviorCount >= 15) {
                    entity->retreat = 1;
                    entity->behaviorCount = 0;
                }
            }
            break;

        case 2:
            if (entity->moveDelay) {
                dx = dy = 0;
                --entity->moveDelay;
                break;
            }
            if (!(rand() % 2)) {
                dy = dx = 0;
                break;
            }
            if (abs(entity->x - actorX) < 2 &&
                abs(entity->y - actorY) < 2) {
                if (!(rand() % 2)) {
                    dx = rand() % 3 - 1;
                    dy = rand() % 3 - 1;
                } else {
                    followActor = 1;
                    if (entity->x > actorX)
                        dx = -1;
                    else if (entity->x < actorX)
                        dx = 1;
                    else
                        dx = 0;
                    if (entity->y > actorY)
                        dy = -1;
                    else if (entity->y < actorY)
                        dy = 1;
                    else
                        dy = 0;
                }
            } else {
                followActor = 0;
                switch (entity->wanderDirection) {
                case -1: dx = 0; dy = -1; break;
                case 0: dx = 0; dy = 1; break;
                case 1: dx = 1; dy = 0; break;
                case 2: dx = -1; dy = 0; break;
                }
            }
            {
                int result = zone->detour(entity->x, entity->y, dx, dy,
                    &m_pState->resources, 0);
                if (followActor) {
                    switch (result) {
                    case -1:
                    case 0: dx = dy = 0; break;
                    case 2: ++dx; break;
                    case 3: --dx; break;
                    case 4: ++dy; break;
                    case 5: --dy; break;
                    }
                } else {
                    switch (result) {
                    case -1:
                    case 0:
                        dx = dy = 0;
                        entity->moveDelay = (short)(rand() % 3);
                        entity->wanderDirection = (short)(rand() % 4 - 1);
                        break;
                    case 1:
                        break;
                    default:
                        dx = dy = 0;
                        entity->moveDelay = (short)(rand() % 3);
                        entity->wanderDirection = (short)(rand() % 4 - 1);
                        break;
                    }
                }
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (animation->damage >= 0) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                tileId = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (tileId >= 0 &&
                    !(((Tile *)m_pState->resourceAt(tileId))->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 3:
            if (entity->moveDelay) {
                dx = dy = 0;
                --entity->moveDelay;
                break;
            }
            if (!(rand() % 2)) {
                dy = dx = 0;
                break;
            }
            if (abs(entity->x - actorX) < 2 &&
                abs(entity->y - actorY) < 2 && rand() % 2) {
                if (entity->x > actorX)
                    dx = -1;
                else if (entity->x < actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y > actorY)
                    dy = -1;
                else if (entity->y < actorY)
                    dy = 1;
                else
                    dy = 0;
            } else {
                dx = rand() % 3 - 1;
                dy = rand() % 3 - 1;
            }
            switch (zone->detour(entity->x, entity->y, dx, dy,
                        &m_pState->resources, 0)) {
            case -1:
            case 0: dx = dy = 0; break;
            case 2: ++dx; break;
            case 3: --dx; break;
            case 4: ++dy; break;
            case 5: --dy; break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (!secondary && animation->damage >= 0) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                tileId = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (tileId >= 0 &&
                    !(((Tile *)m_pState->resourceAt(tileId))->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 4:
            if (entity->x > actorX)
                dx = -1;
            else if (entity->x < actorX)
                dx = 1;
            else
                dx = 0;
            if (entity->y > actorY)
                dy = -1;
            else if (entity->y < actorY)
                dy = 1;
            else
                dy = 0;
            moved = 0;
            break;

        case 6:
            if (entity->moveDelay) {
                dx = dy = 0;
                --entity->moveDelay;
                break;
            }
            if (ticks % 3) {
                dy = dx = 0;
                break;
            }
            if (!entity->aiPhase) {
                if (ticks % 10 == 0)
                    entity->aiPhase = 1;
                else
                    entity->aiPhase = 0;
            }
            if (entity->aiPhase) {
                if (entity->x > actorX)
                    dx = -1;
                else if (entity->x < actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y > actorY)
                    dy = -1;
                else if (entity->y < actorY)
                    dy = 1;
                else
                    dy = 0;
            } else {
                if (entity->x < actorX)
                    dx = -1;
                else if (entity->x > actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y < actorY)
                    dy = -1;
                else if (entity->y > actorY)
                    dy = 1;
                else
                    dy = 0;
            }
            if (abs(entity->x - actorX) < 6 &&
                abs(entity->y - actorY) < 6) {
                dx = rand() % 3 - 1;
                dy = rand() % 3 - 1;
            }
            switch (zone->detour(entity->x, entity->y, dx, dy,
                        &m_pState->resources, 0)) {
            case -1:
            case 0: dx = dy = 0; break;
            case 2: ++dx; break;
            case 3: --dx; break;
            case 4: ++dy; break;
            case 5: --dy; break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (!secondary && animation->damage >= 0) {
                    if (ticks % 3 == 0)
                        playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
                ++entity->aiPhase;
                if (entity->aiPhase > 4)
                    entity->aiPhase = 0;
            }
            if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                tileId = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (tileId >= 0 &&
                    !(((Tile *)m_pState->resourceAt(tileId))->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 7:
            if (entity->moveDelay) {
                dx = dy = 0;
                --entity->moveDelay;
                break;
            }
            if (!(rand() % 2)) {
                dy = dx = 0;
                break;
            }
            if (abs(entity->x - actorX) < 2 &&
                abs(entity->y - actorY) < 2) {
                followActor = 1;
                if (entity->x > actorX)
                    dx = -1;
                else if (entity->x < actorX)
                    dx = 1;
                else
                    dx = 0;
                if (entity->y > actorY)
                    dy = -1;
                else if (entity->y < actorY)
                    dy = 1;
                else
                    dy = 0;
            } else {
                followActor = 0;
                switch (entity->wanderDirection) {
                case -1: dx = 0; dy = -1; break;
                case 0: dx = 0; dy = 1; break;
                case 1: dx = 1; dy = 0; break;
                case 2: dx = -1; dy = 0; break;
                }
            }
            {
                int result = zone->detour(entity->x, entity->y, dx, dy,
                    &m_pState->resources, 0);
                if (followActor) {
                    switch (result) {
                    case -1:
                    case 0: dx = dy = 0; break;
                    case 2: ++dx; break;
                    case 3: --dx; break;
                    case 4: ++dy; break;
                    case 5: --dy; break;
                    }
                } else {
                    switch (result) {
                    case -1:
                    case 0:
                        dx = dy = 0;
                        entity->moveDelay = (short)(rand() % 8);
                        entity->wanderDirection = (short)(rand() % 4 - 1);
                        break;
                    case 1:
                        break;
                    default:
                        dx = dy = 0;
                        entity->moveDelay = (short)(rand() % 8);
                        entity->wanderDirection = (short)(rand() % 4 - 1);
                        break;
                    }
                }
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (animation->damage >= 0) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                tileId = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (tileId >= 0 &&
                    !(((Tile *)m_pState->resourceAt(tileId))->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 8:
            if (entity->moveDelay) {
                dx = dy = 0;
                --entity->moveDelay;
                break;
            }
            if (abs(entity->x - actorX) < 2 &&
                abs(entity->y - actorY) < 2) {
                followActor = 1;
                if (!(rand() % 2)) {
                    dx = rand() % 3 - 1;
                    dy = rand() % 3 - 1;
                } else {
                    if (entity->x > actorX)
                        dx = -1;
                    else if (entity->x < actorX)
                        dx = 1;
                    else
                        dx = 0;
                    if (entity->y > actorY)
                        dy = -1;
                    else if (entity->y < actorY)
                        dy = 1;
                    else
                        dy = 0;
                }
            } else if (rand() % 3 == 0) {
                dx = rand() % 3 - 1;
                dy = rand() % 3 - 1;
                followActor = 1;
            } else {
                followActor = 0;
                switch (entity->wanderDirection) {
                case -1: dx = 0; dy = -1; break;
                case 0: dx = 0; dy = 1; break;
                case 1: dx = 1; dy = 0; break;
                case 2: dx = -1; dy = 0; break;
                }
            }
            {
                int result = zone->detour(entity->x, entity->y, dx, dy,
                    &m_pState->resources, 0);
                if (followActor) {
                    switch (result) {
                    case -1:
                    case 0: dx = dy = 0; break;
                    case 2: ++dx; break;
                    case 3: --dx; break;
                    case 4: ++dy; break;
                    case 5: --dy; break;
                    }
                } else {
                    switch (result) {
                    case -1:
                    case 0:
                        dx = dy = 0;
                        entity->moveDelay = (short)(rand() % 10);
                        entity->wanderDirection = (short)(rand() % 4 - 1);
                        break;
                    case 1:
                        break;
                    default:
                        dx = dy = 0;
                        entity->moveDelay = (short)(rand() % 10);
                        entity->wanderDirection = (short)(rand() % 4 - 1);
                        break;
                    }
                }
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (!secondary && animation->damage >= 0 && !(rand() % 2)) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                tileId = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (tileId >= 0 &&
                    !(((Tile *)m_pState->resourceAt(tileId))->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 9:
            if (entity->moveDelay) {
                dx = dy = 0;
                --entity->moveDelay;
                break;
            }
            if (!(ticks % 2)) {
                dy = dx = 0;
                break;
            }
            switch (entity->wanderDirection) {
            case -1: dx = 0; dy = -1; break;
            case 0: dx = 0; dy = 1; break;
            case 1: dx = 1; dy = 0; break;
            case 2: dx = -1; dy = 0; break;
            }
            switch (zone->detour(entity->x, entity->y, dx, dy,
                        &m_pState->resources, 0)) {
            case -1:
            case 0:
                dx = dy = 0;
                entity->moveDelay = (short)(rand() % 3);
                entity->wanderDirection = (short)(rand() % 4 - 1);
                break;
            case 1:
                break;
            default:
                dx = dy = 0;
                entity->moveDelay = (short)(rand() % 3);
                entity->wanderDirection = (short)(rand() % 4 - 1);
                break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (!secondary && animation->damage >= 0) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                tileId = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (tileId >= 0 &&
                    !(((Tile *)m_pState->resourceAt(tileId))->flags &
                        TILE_FLAG_FLOOR_NO_NPC))
                    moved = 1;
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 10:
            {
                waypointX = entity->pairs[entity->sequenceIndex + 1].first;
                waypointY = entity->pairs[entity->sequenceIndex + 1].second;
                if (entity->moveDelay) {
                    dx = dy = 0;
                    --entity->moveDelay;
                    break;
                }
                if (!(ticks % 2)) {
                    dy = dx = 0;
                    break;
                }
                if (waypointX != entity->x) {
                    if (waypointX > entity->x)
                        dx = 1;
                    else
                        dx = -1;
                } else
                    dx = 0;
                if (waypointY != entity->y) {
                    if (waypointY > entity->y)
                        dy = 1;
                    else
                        dy = -1;
                } else
                    dy = 0;
                if (dx == 0 && dy == 0) {
                    ++entity->sequenceIndex;
                    if (entity->sequenceIndex > 2)
                        entity->sequenceIndex = -1;
                }
                if (entity->x + dx == actorX && entity->y + dy == actorY) {
                    dy = dx = 0;
                    if (animation->damage >= 0) {
                        playSound(SOUND_ID_PLAYER_HURT);
                        adjustStatus(-animation->damage);
                    }
                }
                if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                    dy = dx = 0;
                } else {
                    moved = 0;
                    tileId = zone->cell(
                        entity->x + dx, entity->y + dy, 0);
                    if (tileId >= 0 &&
                        !(((Tile *)m_pState->resourceAt(tileId))->flags &
                            TILE_FLAG_FLOOR_NO_NPC))
                        moved = 1;
                    if (moved) {
                        entity->x += dx;
                        entity->y += dy;
                    }
                }
            }
            break;

        case 11:
            if (abs(entity->x - actorX) < 6 &&
                abs(entity->y - actorY) < 6) {
                if (entity->x > actorX)
                    dx = 1;
                else if (entity->x < actorX)
                    dx = -1;
                else
                    dx = 0;
                if (entity->y > actorY)
                    dy = 1;
                else if (entity->y < actorY)
                    dy = -1;
                else
                    dy = 0;
            } else {
chooseRandomDirection:
                dx = rand() % 3 - 1;
                dy = rand() % 3 - 1;
            }
            switch (zone->detour(entity->x, entity->y, dx, dy,
                        &m_pState->resources, 0)) {
            case -1:
            case 0: dx = dy = 0; break;
            case 2: ++dx; break;
            case 3: --dx; break;
            case 4: ++dy; break;
            case 5: --dy; break;
            }
            if (entity->x + dx == actorX && entity->y + dy == actorY) {
                dy = dx = 0;
                if (animation->damage >= 0) {
                    playSound(SOUND_ID_PLAYER_HURT);
                    adjustStatus(-animation->damage);
                }
            }
            if (zone->cell(entity->x + dx, entity->y + dy, 1) != -1) {
                dy = dx = 0;
            } else {
                moved = 0;
                tileId = zone->cell(
                    entity->x + dx, entity->y + dy, 0);
                if (tileId >= 0) {
                    if (((Tile *)m_pState->resourceAt(tileId))->flags &
                            TILE_FLAG_FLOOR_NO_NPC)
                        goto chooseRandomDirection;
                    moved = 1;
                }
                if (moved) {
                    entity->x += dx;
                    entity->y += dy;
                }
            }
            break;

        case 12:
            dy = dx = 0;
            break;
        }

        if (animation) {
            if (animation->aiStyle == 3) {
                if (dx == 0 && dy == 0) {
                    if (entity->x < actorX)
                        dx = 1;
                    else if (entity->x > actorX)
                        dx = -1;
                    else
                        dx = 0;
                    if (entity->y < actorY)
                        dy = 1;
                    else if (entity->y > actorY)
                        dy = -1;
                    else
                        dy = 0;
                } else if (moved) {
                    zone->setCell(entity->x - dx, entity->y - dy, 1, -1);
                    redrawCell(entity->x - dx, entity->y - dy);
                }
                animation->selectBaseFrame(dx, dy, &m_pState->resources);
                // Source form (round ue-tail-1): each branch places the
                // entity's new frame itself; VC4.2 cross-jumps the two copies,
                // and the aiStyle 12 update below no longer reuses their
                // field addresses (the original reloads the entity there).
                zone->setCell(entity->x, entity->y, 1, animation->currentTileId);
            } else {
                if (dx == 0 && dy == 0) {
                    if (entity->x == actorX || entity->y == actorY) {
                        if (entity->x < actorX)
                            dx = 1;
                        else if (entity->x > actorX)
                            dx = -1;
                        else
                            dx = 0;
                        if (entity->y < actorY)
                            dy = 1;
                        else if (entity->y > actorY)
                            dy = -1;
                        else
                            dy = 0;
                        animation->selectBaseFrame(dx, dy, &m_pState->resources);
                    }
                } else if (moved) {
                    zone->setCell(entity->x - dx, entity->y - dy, 1, -1);
                    redrawCell(entity->x - dx, entity->y - dy);
                    animation->selectBaseFrame(dx, dy, &m_pState->resources);
                } else if (entity->initialFramePending || animation->aiStyle == 4) {
                    animation->selectBaseFrame(dx, dy, &m_pState->resources);
                    entity->initialFramePending = 0;
                }
                if (entity->initialFramePending) {
                    animation->selectBaseFrame(dx, dy, &m_pState->resources);
                    entity->initialFramePending = 0;
                }
                zone->setCell(entity->x, entity->y, 1, animation->currentTileId);
            }
            if (animation->aiStyle == 12) {
                animation->currentTileId = animation->slots[entity->sequenceIndex];
                zone->setCell(entity->x, entity->y, 1, animation->currentTileId);
                ++entity->sequenceIndex;
                if (entity->sequenceIndex > 5)
                    entity->sequenceIndex = 0;
            }
        }
        redrawCell(entity->x, entity->y);
    } while (++i < count);
    m_bBusy = 0;
}

// Timer-driven game modes (Indy's DESKCVW opens this group with
// <afxwin.h>, <stdio.h>, <string.h>, SCROLL.H and DESKVIEW.H, all
// already included).
#include <afxwin.h>
#include <stdio.h>
#include <string.h>
#include "SCROLL.H"
#include "DESKVIEW.H"

void CDeskcppView::OnTimer(UINT id)
{
    int i;
    int zone;
    int oldMode;
    int bonus;
    int x;
    int count;
    if (m_pState->difficulty != m_pState->scoreDifficulty)
        m_pState->scoreDifficulty =
            (m_pState->difficulty + m_pState->scoreDifficulty) / 2;
    if (id != IDT_GAME_UPDATE_ALT && id != m_nTimer)
        return;
    if (m_bBusy)
        return;
    if (steer && m_pState->mode == GAME_MODE_IDLE && !blink)
        m_pState->mode = GAME_MODE_WALKING;

    if (m_pState->endState) {
        if (m_pState->endState == 1) {
            m_pState->result = 1;
            m_pState->savedZone = m_pState->activeZone;
            m_pState->hideHero = 1;
            iDrag = -1;
            bDrag = 0;
            m_nDragY = -1;
            m_nDragX = -1;
            pDrag = NULL;
            m_bBusy = 1;
            ++m_pState->winCount;
            CWinApp *app = AfxGetApp();
            app->WriteProfileInt("OPTIONS", "Count", m_pState->winCount);
            zone = m_pState->findVictoryZoneIndex();
            m_pState->savedX = m_pState->actorX;
            m_pState->savedY = m_pState->actorY;
            m_pState->actorX = m_pState->actorY = 0;
            m_pState->mode = GAME_MODE_SCREEN;
            m_pState->transition = SCREEN_KIND_VICTORY;
            m_pState->endState = 0;
            playSound(MUSIC_ID_VICTORY);
            for (i = 0; i < 11; ++i)
                runSequence(zone, i);
            steer = 0;
            CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
            CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
            ::SetTextColor(m_pState->bitmap->dc, RGB(255, 255, 255));
            oldMode = ::SetBkMode(m_pState->bitmap->dc, TRANSPARENT);
            m_pState->score = 0;
            m_pState->calculateScore();
            if (m_pState->score < 1000) {
                bonus = rand() % 9;
                m_pState->score += bonus;
            }
            if (m_pState->score > 1000)
                m_pState->score = 1000;
            m_pState->lastScore = m_pState->score;
            if (m_pState->highScore < m_pState->lastScore)
                m_pState->highScore = m_pState->lastScore;
            app->WriteProfileInt("OPTIONS", "HScore", m_pState->highScore);
            app->WriteProfileInt("OPTIONS", "LScore", m_pState->lastScore);
            char text[6];
            sprintf(text, "%d", m_pState->score);
            HGDIOBJ oldFont = ::SelectObject(m_pState->bitmap->dc,
                ::CreateFont(-8, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, DEFAULT_PITCH, informationFontFace));
            ::TextOut(m_pState->bitmap->dc, 190, 235, text, strlen(text));
            ::SetBkMode(m_pState->bitmap->dc, oldMode);
            present(dc);
            drawMapStatus(dc);
            // The original restores the old font without deleting the new one.
            ::SelectObject(m_pState->bitmap->dc, oldFont);
            dc->SelectPalette(oldPalette, FALSE);
            ::ReleaseDC(m_hWnd, dc->m_hDC);
            m_pState->mode = GAME_MODE_SCREEN;
            m_pState->transition = SCREEN_KIND_VICTORY;
            steer = 0;
            inMov = 0;
            m_bBusy = 0;
            nStep = 0;
            return;
        } else if (m_pState->endState == -1) {
            CWinApp *app = AfxGetApp();
            app->GetProfileInt("OPTIONS", "LCount", m_pState->lossCount);
            ++m_pState->lossCount;
            app->WriteProfileInt("OPTIONS", "LCount", m_pState->lossCount);
            m_pState->result = -1;
            iDrag = -1;
            bDrag = 0;
            m_nDragY = -1;
            m_nDragX = -1;
            pDrag = NULL;
            m_pState->hideHero = 1;
            m_pState->savedZone = m_pState->activeZone;
            m_pState->activeZone = m_pState->findDefeatZone();
            m_pState->redrawZone();
            m_pState->savedX = m_pState->actorX;
            m_pState->savedY = m_pState->actorY;
            m_pState->actorX = m_pState->actorY = 0;
            m_pState->updateViewport();
            present(NULL);
            m_pState->mode = GAME_MODE_SCREEN;
            m_pState->transition = 3;
            m_pState->endState = 0;
            playSound(MUSIC_ID_DEFEAT);
            return;
        }
    }

    switch (m_pState->mode) {
    case GAME_MODE_SCRIPT:
        cyclePalette();
        break;
    case GAME_MODE_WALKING:
        cyclePalette();
        updateEntities();
        if (++walkF > 3)
            walkF = 0;
        if (keyDn && m_nMoveKey != -1) {
            switch (m_nMoveKey) {
            case VK_PRIOR:
                moveX = 1;
                moveY = -1;
                steer = 0;
                m_nMoveKey = -1;
                keyDn = 0;
                break;
            case VK_NEXT:
                moveX = 1;
                moveY = 1;
                steer = 0;
                m_nMoveKey = -1;
                keyDn = 0;
                break;
            case VK_END:
                moveX = -1;
                moveY = 1;
                steer = 0;
                m_nMoveKey = -1;
                keyDn = 0;
                break;
            case VK_HOME:
                moveX = -1;
                moveY = -1;
                steer = 0;
                keyDn = 0;
                m_nMoveKey = -1;
                break;
            case VK_LEFT:
                moveX = -1;
                m_nMoveKey = -1;
                steer = 0;
                keyDn = 0;
                moveY = 0;
                break;
            case VK_UP:
                moveX = 0;
                moveY = -1;
                m_nMoveKey = -1;
                keyDn = 0;
                steer = 0;
                break;
            case VK_RIGHT:
                moveX = 1;
                moveY = 0;
                steer = 0;
                m_nMoveKey = -1;
                keyDn = 0;
                break;
            case VK_DOWN:
                moveX = 0;
                m_nMoveKey = -1;
                keyDn = 0;
                steer = 0;
                moveY = 1;
                break;
            default:
                keyDn = 0;
                m_nMoveKey = -1;
                break;
            }
        }
        moveActor(moveX, moveY);
        if (!steer)
            ::ReleaseCapture();
        break;
    case GAME_MODE_IDLE:
        cyclePalette();
        updateEntities();
        refreshActorFrame();
        if (m_state760) {
            CString text("");
            showConversation(text, 0, 0, FALSE);
            m_state760 = 0;
        }
        processCellObjects();
        {
            x = m_pState->actorX / TILE_PIXEL_SIZE;
            int y = m_pState->actorY / TILE_PIXEL_SIZE;
            m_pState->activeZone->evaluateActions(1,
                x, y, 0, 0, 0, NULL, m_pState, this);
        }
        if (m_pState->activeZone->type == 6
                || m_pState->activeZone->type == 7
                || m_pState->activeZone->type == 11)
            tryExit();
        blink = 0;
        m_bSuppressSound3 = 0;
        break;
    case GAME_MODE_DRAGGING:
        cyclePalette();
        prepareDragImage(0);
        break;
    case GAME_MODE_DIALOG:
        steer = 0;
        break;
    case GAME_MODE_ZONE_TRANSITION:
        switch (m_pState->transition) {
        case 1:
            runSequence(nZone, nStep);
            if (++nStep > 10) {
                m_pState->mode = GAME_MODE_IDLE;
                m_bBusy = 0;
            }
            break;
        case 2:
            runSequence(nZone, nStep);
            if (++nStep > 10) {
                m_pState->mode = GAME_MODE_IDLE;
                m_bBusy = 0;
            }
            break;
        case 3:
            if (!nStep && m_pState->activeZone->trailingStateA >= 0)
                m_pState->zoneAtIndex(nZone)->trailingStateA =
                    m_pState->activeZone->trailingStateA;
            runSequence(nZone, nStep);
            if (++nStep > 10) {
                m_pState->mode = GAME_MODE_IDLE;
                m_bBusy = 0;
            }
            break;
        case 4:
            if (!nStep && m_pState->activeZone->trailingStateA >= 0)
                m_pState->zoneAtIndex(nZone)->trailingStateA =
                    m_pState->activeZone->trailingStateA;
            runSequence(nZone, nStep);
            if (++nStep > 10) {
                m_pState->mode = GAME_MODE_IDLE;
                m_bBusy = 0;
            }
            break;
        case 8:
            if (!nStep && m_pState->activeZone->trailingStateA >= 0)
                m_pState->zoneAtIndex(nZone)->trailingStateA =
                    m_pState->activeZone->trailingStateA;
            if (runSequence(nZone, nStep))
                ++nStep;
            if (nStep > 10) {
                m_pState->mode = GAME_MODE_IDLE;
                m_bBusy = 0;
            }
            break;
        }
        break;
    case GAME_MODE_SCREEN:
        switch (m_pState->transition) {
        case SCREEN_KIND_VICTORY:
            if (++nStep > 51)
                nStep = 51;
            break;
        case SCREEN_KIND_OVERVIEW:
            if (++nStep >= 3) {
                m_state148 = !m_state148;
                CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
                CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
                m_pState->drawOverview(dc, m_state148, mapGo);
                dc->SelectPalette(oldPalette, FALSE);
                ::ReleaseDC(m_hWnd, dc->m_hDC);
                nStep = 0;
            }
            break;
        }
        break;
    case GAME_MODE_ATTACKING:
        cyclePalette();
        updateEntities();
        performActorAction(aStep);
        if (++aStep > 3 && m_pState->mode != GAME_MODE_PICKUP)
            m_pState->mode = GAME_MODE_IDLE;
        break;
    case GAME_MODE_PICKUP:
        cyclePalette();
        ++nStep;
        m_pState->redrawActor();
        if (nStep >= 2) {
            nStep = 0;
            m_state148 = !m_state148;
            if (m_state148) {
                drawTile(itemY, itemX, 2,
                    (Tile *)m_pState->resources[pickupTileId]);
                present(NULL);
                return;
            } else {
                drawCell(itemX, itemY, -1);
                present(NULL);
                return;
            }
        }
        break;
    case GAME_MODE_WORLD_START:
        if (!nStep && g_bOpenWld == 1) {
            m_pState->loadSavedWorld();
            return;
        }
        if (!nStep) {
            if (!m_pState->busy)
                m_bSuppressSound3 = 1;
            bDrag = 0;
            iDrag = -1;
            m_nDragY = -1;
            m_nDragX = -1;
            pDrag = NULL;
            if (m_pState->busy) {
                drawWeapon(NULL);
                drawWeaponCharge(NULL);
            }
            ::SetScrollRange(m_pScrollBar->m_hWnd, SB_CTL, 0, 1, FALSE);
            ((CDeskScrollBar *)m_pScrollBar)->m_maximum = 0;
            ((CDeskScrollBar *)m_pScrollBar)->m_position = 0;
            ::SetScrollPos(m_pScrollBar->m_hWnd, SB_CTL, 0, TRUE);
            mapOn = 0;
            drawInformation(NULL);
            drawStatus(NULL);
            if (m_pState->busy) {
                count = m_pState->inventory.GetSize();
                if (count > 7) {
                    count -= 7;
                    ::SetScrollRange(m_pScrollBar->m_hWnd, SB_CTL, 0, count, TRUE);
                    ((CDeskScrollBar *)m_pScrollBar)->m_maximum = count;
                } else {
                    ::SetScrollRange(m_pScrollBar->m_hWnd, SB_CTL, 0, 1, TRUE);
                    ((CDeskScrollBar *)m_pScrollBar)->m_maximum = 0;
                }
            }
            m_pState->hideHero = 0;
            m_pState->actorGuard = 0;
        }
        if (!m_pState->busy && m_pState->scale != -1)
            runSequenceB(nZone, nStep);
        else
            runSequence(nZone, nStep);
        if (++nStep > 10) {
            m_pState->mode = GAME_MODE_IDLE;
            m_bBusy = 0;
            drawMapStatus(NULL);
            m_pState->busy = 0;
            if (m_pState->mciMode == 30 && !theme) {
                theme = 1;
                playMusic();
            }
        }
        break;
    case GAME_MODE_FATAL_ERROR:
    case GAME_MODE_FATAL_ERROR_ALT:
        {
            CString message;
            m_pState->OnCloseDocument();
            message.LoadString(IDS_MSG_UNRECOVERABLE_ERROR);
            ::FatalAppExit(0, message);
        }
        break;
    case GAME_MODE_PAUSED:
        m_bBusy = 1;
        if (!m_state312) {
            drawCheckerboard();
            m_state312 = 1;
        }
        m_bBusy = 0;
        break;
    }
}

// Probe native extent 244 versus original 222; compiler/layout debt, no padding.
// Original primary excludes its following switch table; keep genuine native compiler data whole.
void CDeskcppView::drawExplosionFrame()
{
    int frame = m_state344;
    int x = m_nExplosionX;
    int y = m_nExplosionY;
    Tile *tile;
    switch (frame)
    {
    case 0:
        tile = (Tile *)m_pState->resourceAt(TILE_ID_THERMAL_DETONATOR);
        drawTile(y, x, 0, tile);
        present(NULL);
        break;
    case 1:
        tile = (Tile *)m_pState->resourceAt(1073);
        drawTile(y, x, 0, tile);
        present(NULL);
        break;
    case 2:
        tile = (Tile *)m_pState->resourceAt(1074);
        drawTile(y, x, 0, tile);
        present(NULL);
        break;
    case 3:
        tile = (Tile *)m_pState->resourceAt(1075);
        drawTile(y, x, 0, tile);
        present(NULL);
        applyExplosionDamage(x, y);
        break;
    case 4:
        redrawCell(x, y);
        present(NULL);
        break;
    }
}

// ---- OBJAT: Indy's DESKCVW opens this group with WORLD.H (already
// included).
#include "WORLD.H"

// Source-form hypothesis (round te-objat-1): Indy's leftover helper
// (reference/indydesk/src/DESKVIEW.CPP:1658, between OnTimer and useExit),
// written with one body per object type like tryExit below. The body form
// was chosen by a recorded backend-label sweep among table-free forms: a
// switch jump table's relocations would still count toward LINK's .reloc
// size. Nothing in Yoda calls it, so /Gy and the linker's /opt:ref discard
// its COMDAT; it earns no credit. As in Indy, every entry overwrites the
// result, so only the last object's comparison survives.
int CDeskcppView::objectAt(int dx, int dy, int x, int y)
{
    int result = 0;
    int count;
    int i;
    ZoneHotspot *object;
    int type;

    count = m_pState->activeZone->objects.GetSize();
    if (count == 0)
        return 0;

    for (i = 0; i < count; ++i) {
        object = (ZoneHotspot *)m_pState->activeZone->objects[i];
        type = (int)object->type;
        if (type == ZOBJ_QUEST_ITEM)
            result = (object->x - x == dx && object->y - y == dy) ?
                object->enabled == 1 : 0;
        else if (type == ZOBJ_QUEST_WEAPON)
            result = (object->x - x == dx && object->y - y == dy) ?
                object->enabled == 1 : 0;
        else if (type == ZOBJ_MAP_ITEM)
            result = (object->x - x == dx && object->y - y == dy) ?
                object->enabled == 1 : 0;
        else if (type == ZOBJ_ITEM)
            result = (object->x - x == dx && object->y - y == dy) ?
                object->enabled == 1 : 0;
        else if (type == ZOBJ_WEAPON)
            result = (object->x - x == dx && object->y - y == dy) ?
                object->enabled == 1 : 0;
        else
            result = 0;
    }
    return result;
}

// ---- USEEXIT: Indy's DESKCVW opens this group with WORLD.H (already
// included).
#include "WORLD.H"

int CDeskcppView::useExit(ZoneHotspot *object)
{
    int column;
    int row;

    if (object->enabled == 0)
        return 0;
    m_bBusy = 1;
    if (object->type == ZOBJ_VEHICLE_TO) {
        int zoneIndex = object->param;
        if (m_pState->findZoneCell(zoneIndex, &column, &row)) {
            Zone *zone = m_pState->zoneAtIndex(zoneIndex);
            if (zone != NULL) {
                int count = zone->objects.GetSize();
                int x = 0;
                int y = 0;
                int found = 0;
                for (int i = 0; i < count; ++i) {
                    ZoneHotspot *entry = (ZoneHotspot *)zone->objects.GetAt(i);
                    if (entry->type == ZOBJ_VEHICLE_BACK) {
                        found = 1;
                        x = entry->x;
                        y = entry->y;
                        break;
                    }
                }
                if (!found)
                    goto notFound;
                if (zone->entered == 0)
                    m_pState->refreshObjectTiles(zoneIndex);
                m_pState->actorX = x * TILE_PIXEL_SIZE;
                m_pState->actorY = y * TILE_PIXEL_SIZE;
                m_pState->transition = 1;
                nZone = zoneIndex;
                nStep = 0;
                m_pState->mode = GAME_MODE_ZONE_TRANSITION;
                m_bBusy = 0;
                return 1;
            }
        } else {
            m_bBusy = 0;
            return 0;
        }
    } else if (object->type == ZOBJ_VEHICLE_BACK) {
        int zoneIndex = object->param;
        if (m_pState->findZoneCell(zoneIndex, &column, &row)) {
            Zone *zone = m_pState->zoneAtIndex(zoneIndex);
            if (zone != NULL) {
                int count = zone->objects.GetSize();
                int x = 0;
                int y = 0;
                int found = 0;
                for (int i = 0; i < count; ++i) {
                    ZoneHotspot *entry = (ZoneHotspot *)zone->objects.GetAt(i);
                    if (entry->type == ZOBJ_VEHICLE_TO) {
                        found = 1;
                        x = entry->x;
                        y = entry->y;
                        break;
                    }
                }
                if (!found)
                    goto notFound;
                m_pState->actorX = x * TILE_PIXEL_SIZE;
                m_pState->actorY = y * TILE_PIXEL_SIZE;
                m_pState->transition = 2;
                nZone = zoneIndex;
                nStep = 0;
                m_pState->mode = GAME_MODE_ZONE_TRANSITION;
                m_bBusy = 0;
                return 1;
            }
        } else {
            m_bBusy = 0;
            return 0;
        }
    }
notFound:
    m_bBusy = 0;
    return 0;
}

int CDeskcppView::beginZoneTransition(int unused, int zoneIndex)
{
    m_bBusy = 1;
    Zone *zone = m_pState->zoneAtIndex(zoneIndex);
    if (zone != NULL)
    {
        if (zone->entered == 0)
            m_pState->refreshObjectTiles(zoneIndex);
        m_pState->transition = 8;
        nZone = zoneIndex;
        nStep = 0;
        m_pState->mode = GAME_MODE_ZONE_TRANSITION;
        inMov = 0;
        m_bBusy = 0;
        return 1;
    }
    m_bBusy = 0;
    return 0;
}


// ---- Alternate exit group: no Indy counterpart (Yoda-only X-Wing logic).

int CDeskcppView::useAlternateExit(ZoneHotspot *object)
{
    if (object->enabled == 0)
        return 0;
    m_bBusy = 1;
    if (object->type == ZOBJ_XWING_TO_DAGOBAH) {
        int zoneIndex = object->param;
        Zone *zone = m_pState->zoneAtIndex(zoneIndex);
        if (zone != NULL) {
            int count = zone->objects.GetSize();
#if _SPANISH
            int i;
#endif
            int x = 0, y = 0, found = 0;
#if !_SPANISH
            // Source-order hypothesis: English's counter follows the defaults.
            int i;
#endif
            for (i = 0; i < count; ++i) {
                ZoneHotspot *entry = (ZoneHotspot *)zone->objects.GetAt(i);
                if (entry->type == ZOBJ_XWING_FROM_DAGOBAH) {
                    found = 1;
                    x = entry->x;
                    y = entry->y;
                    break;
                }
            }
            if (!found)
                goto notFound;
            if (zone->entered == 0)
                m_pState->refreshObjectTiles(zoneIndex);
            m_pState->actorX = x * TILE_PIXEL_SIZE;
            m_pState->actorY = y * TILE_PIXEL_SIZE;
            m_pState->transition = 1;
            nStep = 0;
            nZone = zoneIndex;
            m_pState->mode = GAME_MODE_ZONE_TRANSITION;
            m_pState->snapshotWorld();
            m_pState->resetWorldCells();
            m_pState->restoreCityCells();
            m_pState->state13240 = 1;
            m_bBusy = 0;
            return 1;
        }
    } else if (object->type == ZOBJ_XWING_FROM_DAGOBAH) {
#if !_SPANISH
        int i; // Source-order hypothesis: English declares the counter first.
#endif
        int zoneIndex = object->param;
        Zone *zone = m_pState->zoneAtIndex(zoneIndex);
        if (zone != NULL) {
            int count = zone->objects.GetSize();
            int x = 0, y = 0, found = 0;
            ZoneHotspot *entry;
#if _SPANISH
            for (int i = 0; i < count; ++i) {
#else
            for (i = 0; i < count; ++i) {
#endif
                entry = (ZoneHotspot *)zone->objects.GetAt(i);
                if (entry->type == ZOBJ_XWING_TO_DAGOBAH) {
                    found = 1;
                    x = entry->x;
                    y = entry->y;
                    break;
                }
            }
            if (!found)
                goto notFound;
            m_pState->actorX = x * TILE_PIXEL_SIZE;
            m_pState->actorY = y * TILE_PIXEL_SIZE;
            m_pState->transition = 2;
            nZone = zoneIndex;
            nStep = 0;
            m_pState->mode = GAME_MODE_ZONE_TRANSITION;
            m_pState->snapshotCityCells();
            m_pState->resetWorldCells();
            m_pState->restoreWorld();
            m_pState->state13240 = 0;
            m_bBusy = 0;
            return 1;
        }
    }
notFound:
    m_bBusy = 0;
    return 0;
}

// Probe native extent 519 versus original 518; compiler-context debt, no padding.
void CDeskcppView::usePortal(ZoneHotspot *hotspot)
{
    int x, y;

    if (hotspot->enabled == 0)
        return;
    m_bBusy = 1;
    if (hotspot->type == ZOBJ_DOOR_IN)
    {
        int zoneIndex = hotspot->param;
        if (zoneIndex < 0)
        {
            m_bBusy = 0;
            return;
        }
        Zone *zone = m_pState->zoneAtIndex(zoneIndex);
        if (zone == NULL)
        {
            m_bBusy = 0;
            return;
        }
        m_pState->activeZone->savedState[2] = hotspot->x;
        m_pState->activeZone->savedState[3] = hotspot->y;
        int returnIndex = m_pState->findZone(m_pState->activeZone);
        int count = zone->objects.GetSize();
        int found;
        x = 0;
        y = 0;
        found = 0;
        for (int i = 0; i < count; ++i)
        {
            ZoneHotspot *entry = (ZoneHotspot *)zone->objects[i];
            if (entry->type == ZOBJ_DOOR_OUT)
            {
                entry->param = returnIndex;
                x = entry->x;
                y = entry->y;
                found = 1;
                break;
            }
        }
        if (found)
        {
            if (zone->entered == 0)
                m_pState->refreshObjectTiles(zoneIndex);
            m_pState->actorX = x * TILE_PIXEL_SIZE;
            m_pState->actorY = y * TILE_PIXEL_SIZE;
            m_pState->transition = 3;
            nZone = zoneIndex;
            nStep = 0;
            m_pState->mode = GAME_MODE_ZONE_TRANSITION;
            m_bBusy = 0;
            return;
        }
    }
    else if (hotspot->type == ZOBJ_DOOR_OUT)
    {
        int zoneIndex = hotspot->param;
        if (zoneIndex < 0)
        {
            m_bBusy = 0;
            return;
        }
        Zone *zone = m_pState->zoneAtIndex(zoneIndex);
        if (zone == NULL)
        {
            m_bBusy = 0;
            return;
        }
        x = zone->savedState[2];
        y = zone->savedState[3];
        m_pState->actorX = x * TILE_PIXEL_SIZE;
        m_pState->actorY = y * TILE_PIXEL_SIZE;
        m_pState->transition = 4;
        nZone = zoneIndex;
        nStep = 0;
        m_pState->mode = GAME_MODE_ZONE_TRANSITION;
        m_bBusy = 0;
        return;
    }
    m_bBusy = 0;
}

void CDeskcppView::enableZoneHotspots()
{
#if !_SPANISH
    ULONG type;
    ZoneHotspot *object;
#endif
    int count = m_pState->activeZone->objects.GetSize();
    for (int i = 0; i < count; ++i)
    {
#if _SPANISH
        ZoneHotspot *object = (ZoneHotspot *)m_pState->activeZone->objects.GetAt(i);
        ULONG type = object->type;
#else
        object = (ZoneHotspot *)m_pState->activeZone->objects.GetAt(i);
        type = object->type;
#endif
        if (type == ZOBJ_VEHICLE_TO || type == ZOBJ_VEHICLE_BACK)
            object->enabled = 1;
    }
}

// The primary excludes compiler-owned switch tables and alignment.
int CDeskcppView::tryExit()
{
    int result = 0;
    int count;
    int x;
    int y;
    int i;
    ZoneHotspot *object;

    if (m_pState->mode == GAME_MODE_ZONE_TRANSITION || m_pState->mode == GAME_MODE_SCREEN)
        return 0;
    count = m_pState->activeZone->objects.GetSize();
    if (count == 0)
        return 0;
    m_bBusy = 1;
    x = m_pState->actorX / TILE_PIXEL_SIZE;
    y = m_pState->actorY / TILE_PIXEL_SIZE;
    for (i = 0; i < count; ++i) {
        object = (ZoneHotspot *)m_pState->activeZone->objects[i];
        if (object->enabled) {
            switch (object->type) {
            case ZOBJ_VEHICLE_TO:
                if (object->x == x && object->y == y)
                    result = useExit(object);
                break;
            case ZOBJ_VEHICLE_BACK:
                if (object->x == x && object->y == y)
                    result = useExit(object);
                break;
            case ZOBJ_XWING_FROM_DAGOBAH:
                if (object->x == x && object->y == y)
                    result = useAlternateExit(object);
                break;
            case ZOBJ_XWING_TO_DAGOBAH:
                if (object->x == x && object->y == y)
                    result = useAlternateExit(object);
                break;
            }
        }
    }
    m_bBusy = 0;
    return result;
}

// Original primary658 excludes trailing compiler-generated switch data.
void CDeskcppView::processCellObjects()
{
    ZoneHotspot *object;
    int count;
    int actorTileX;
    int actorTileY;
    int index;
    int tile;
    Tile *resource;

    if (m_pState->mode == GAME_MODE_ZONE_TRANSITION || m_pState->mode == GAME_MODE_SCREEN)
        return;
    count = m_pState->activeZone->objects.GetSize();
    if (count == 0)
        return;
    m_bBusy = 1;
    actorTileX = m_pState->actorX / TILE_PIXEL_SIZE;
    actorTileY = m_pState->actorY / TILE_PIXEL_SIZE;
    for (index = 0; index < count; ++index) {
        object = (ZoneHotspot *)m_pState->activeZone->objects[index];
        if (object->enabled == 0)
            continue;
        switch (object->type) {
        case ZOBJ_QUEST_ITEM:
        case ZOBJ_QUEST_WEAPON:
        case ZOBJ_ITEM:
        case ZOBJ_WEAPON:
            if (object->x == actorTileX && object->y == actorTileY) {
                tile = m_pState->activeZone->cell(object->x, object->y, 1);
                if (tile < 0) {
                    m_bBusy = 0;
                    return;
                }
                resource = (Tile *)m_pState->resources.GetAt(tile);
                if (!(resource->flags & TILE_FLAG_ITEM) && !(resource->flags & TILE_FLAG_WEAPON)) {
                    m_bBusy = 0;
                    return;
                }
                activateTile(resource);
                m_pState->activeZone->setCell(object->x, object->y, 1, -1);
                object->enabled = 0;
                drawCell(object->x, object->y, -1);
                present(NULL);
            } else {
                tile = m_pState->activeZone->cell(object->x, object->y, 1);
                if (tile < 0) {
                    m_pState->activeZone->setCell(
                        object->x, object->y, 1, object->param);
                    drawCell(object->x, object->y, -1);
                    present(NULL);
                }
            }
            break;
        case ZOBJ_QUEST_NPC:
            tile = m_pState->activeZone->cell(object->x, object->y, 1);
            if (tile >= 0)
                break;
            if (m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].interactionTileId < 0)
                break;
            m_pState->activeZone->setCell(object->x, object->y, 1,
                m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].interactionTileId);
            drawCell(object->x, object->y, -1);
            present(NULL);
            break;
        case ZOBJ_VEHICLE_BACK:
            tile = -1;
            break;
        case ZOBJ_MAP_ITEM:
            if (object->x == actorTileX && object->y == actorTileY) {
                tile = m_pState->activeZone->cell(object->x, object->y, 1);
                if (tile < 0)
                    break;
                resource = (Tile *)m_pState->resources.GetAt(tile);
                if (!(resource->flags & TILE_MASK_ITEM_OR_LOCATOR))
                    break;
                activateTile(resource);
                m_pState->activeZone->setCell(object->x, object->y, 1, -1);
                object->enabled = 0;
                drawCell(object->x, object->y, -1);
                present(NULL);
            } else {
                tile = m_pState->activeZone->cell(object->x, object->y, 1);
                if (tile < 0) {
                    m_pState->activeZone->setCell(
                        object->x, object->y, 1, object->param);
                    drawCell(object->x, object->y, -1);
                    present(NULL);
                }
            }
            break;
        case ZOBJ_DOOR_OUT:
            tile = -1;
            break;
        case ZOBJ_XWING_TO_DAGOBAH:
            tile = -1;
            break;
        }
    }
    m_bBusy = 0;
}

void CDeskcppView::drawInformation(CDC *dc)
{
#if !_SPANISH
    // Source-form hypothesis: snapshot TextOut's two coordinates in read order.
    int textX;
    int textY;
#endif
    BOOL ownDC = FALSE;
    CPalette *oldPalette;

    if (dc == NULL) {
        dc = CDC::FromHandle(::GetDC(m_hWnd));
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
        ownDC = TRUE;
    }

    HFONT font = ::CreateFont(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH, informationFontFace);
    CFont *oldFont = CFont::FromHandle(font);
    oldFont = dc->SelectObject(oldFont);
    int count = m_pState->inventory.GetSize();
    dc->SetBkMode(TRANSPARENT);
    int first = ((CDeskScrollBar *)m_pScrollBar)->m_position;
    if (first < 0)
        first = 0;
    RECT rect;
    for (int i = 0; i < 7; i++) {
        Tile *tile;
        InventoryEntry *item;
        if (first + i < count) {
            item = (InventoryEntry *)m_pState->inventory[i + first];
            tile = (Tile *)item->tile;
            pIcon->clear((unsigned char)m_pState->palette->GetNearestPaletteIndex(
                ::GetSysColor(COLOR_BTNFACE)));
            if (iDrag - i != first)
                pIcon->copyTransparent(tile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, 0, 0, 0);
        }
        CBrush brush(::GetSysColor(COLOR_BTNFACE));
        CBrush *oldBrush = dc->SelectObject(&brush);
        rect.top = m_pState->itemsBox.top + i * TILE_PIXEL_SIZE;
        rect.bottom = rect.top + TILE_PIXEL_SIZE;
        rect.left = m_pState->itemsBox.left;
        rect.right = rect.left + TILE_PIXEL_SIZE;
        if (count <= first + i)
            dc->PatBlt(rect.left, rect.top, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, PATCOPY);
        m_pState->drawBevel(dc, &rect, 1, 1);
        if (first + i < count)
            pIcon->blitTo(dc, rect.left + 1, rect.top + 1,
                TILE_PIXEL_SIZE - 2, TILE_PIXEL_SIZE - 2, 1, 1);
        rect.left += TILE_PIXEL_SIZE + 1;
        rect.right = m_pState->itemsBox.right;
        RECT text;
        ::CopyRect(&text, &rect);
        dc->PatBlt(text.left, text.top, text.right - text.left,
            text.bottom - text.top, PATCOPY);
        dc->SelectObject(oldBrush);
        m_pState->drawBevel(dc, &rect, 1, 1);
        if (first + i < count)
#if _SPANISH
            dc->TextOut(rect.left + 4, rect.top + 8, item->name);
#else
        {
            textY = rect.top + 8;
            textX = rect.left + 4;
            dc->TextOut(textX, textY, item->name);
        }
#endif
    }
    rect.top = m_pState->itemsBox.top;
    rect.left = m_pState->itemsBox.left;
    rect.right = rect.left + TILE_PIXEL_SIZE;
    rect.bottom = rect.top + TILE_PIXEL_SIZE;
    m_pState->drawBevel(dc, &rect, 1, 1);
    dc->SelectObject(oldFont);
    ::DeleteObject(font);
    if (ownDC) {
        dc->SelectPalette(oldPalette, FALSE);
        ReleaseDC(dc);
    }
}

void CDeskcppView::interactAt(int x, int y, int dx, int dy)
{
    // Source form (round ia-head-1, as in Indy's interactAt): the selected
    // tile is read once, and the column is read before the row. Round
    // ia-exact-1: C-style declaration block with the statements in Indy's
    // order; targetY declared after selectedTile (one move from Indy's
    // order; recorded sweep of all 120 orders) gives the original head
    // registers.
#if !_SPANISH
    // English source-form hypothesis (round ia-knob-1): the 2034/189 arm and
    // the cell arm cache the document pointer before each record lookup,
    // read the text records through CString pointers and name the arm-B
    // conversation coordinates (vertical first). Behaviour is unchanged;
    // C2 traces and class-2 counter bumps show the original English lowered
    // these extra temporaries (alternating arm-B and cell-arm registers).
    CDeskcppDoc *state;
    const CString *briefing;
    const CString *objective;
    const CString *request;
    int requestX;
    int requestY;
    int objectiveX;
    int objectiveY;
#endif
    int targetX;
    Tile *selectedTile;
    int targetY;
    int mapColumn;
    int mapRow;

    targetX = x + dx;
    targetY = y + dy;
    selectedTile = m_pState->selectedResource;
    mapColumn = m_pState->mapColumn;
    mapRow = m_pState->mapRow;

    if (selectedTile == m_pState->resources.GetAt(TILE_ID_YODA)) {
        if (m_pState->worldCells[mapRow][mapColumn].type == 16) {
            if (m_pState->worldCells[mapRow][mapColumn].objectiveComplete == 0) {
                int recordId;
                if (m_pState->worldCells[mapRow][mapColumn].questSource == 1)
                    recordId = m_pState->questIds.GetAt(m_pState->questIds.GetSize() - 1);
                else
                    recordId = m_pState->usedRecs.GetAt(m_pState->usedRecs.GetSize() - 1);
                CString text(((Puzzle *)m_pState->puzzles[recordId])->briefingText);

                m_pState->redrawActor();
                present(NULL);
                showConversation(text, targetX * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2, targetY * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2, FALSE);
                m_pState->worldCells[mapRow][mapColumn].objectiveComplete = 1;
                // Source form (round ia-arm-1): the record is looked up in each
                // arm, as arm C does; VC4.2 cross-jumps the shared tail.
                Puzzle *record;
                if (m_pState->worldCells[mapRow][mapColumn].questSource == 1)
                    record = (Puzzle *)m_pState->puzzles[m_pState->questIds.GetAt(0)];
                else
                    record = (Puzzle *)m_pState->puzzles[m_pState->usedRecs.GetAt(0)];
                short resourceId = record->id;
                Tile *tile = (Tile *)m_pState->resources.GetAt(resourceId);
                drawTile(targetY, targetX, 2, tile);
                present(NULL);
                itemX = targetX;
                itemY = targetY;
                pickupTileId = resourceId;
                pickupHotspot = 0;
                nStep = 0;
                m_state148 = 0;
                m_pState->mode = GAME_MODE_PICKUP;
                steer = 0;
                m_pState->worldCells[mapRow][mapColumn].rewardComplete = 1;
            } else {
                int recordId;
                if (m_pState->worldCells[mapRow][mapColumn].questSource == 1)
                    recordId = m_pState->questIds.GetAt(m_pState->questIds.GetSize() - 1);
                else
                    recordId = m_pState->usedRecs.GetAt(m_pState->usedRecs.GetSize() - 1);
                CString text(((Puzzle *)m_pState->puzzles[recordId])->objectiveText);
                m_pState->redrawActor();
                present(NULL);
                if (m_pState->result == 1)
                    text.LoadString(IDS_VICTORY_GREETING);
                showConversation(text, targetX * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2, targetY * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2, FALSE);
                if (m_state364 == 0) {
                    m_state360 = 1;
                    inMov = 1;
                } else {
                    m_state360 = 1;
                    inMov = 0;
                }
            }
        }
    } else if (selectedTile == m_pState->resources.GetAt(TILE_ID_YODA_MESSAGE) &&
               m_pState->finalPuzzleIndex == PUZZLE_INDEX_RESCUE_YODA) {
        if (m_pState->worldCells[mapRow][mapColumn].type == 16) {
            if (m_pState->worldCells[mapRow][mapColumn].objectiveComplete == 0) {
                int recordId;
#if _SPANISH
                if (m_pState->worldCells[mapRow][mapColumn].questSource == 1)
                    recordId = m_pState->questIds.GetAt(m_pState->questIds.GetSize() - 1);
#else
                state = m_pState;
                if (state->worldCells[mapRow][mapColumn].questSource == 1)
                    recordId = state->questIds.GetAt(state->questIds.GetSize() - 1);
#endif
                else
#if _SPANISH
                    recordId = m_pState->usedRecs.GetAt(m_pState->usedRecs.GetSize() - 1);
                CString text(((Puzzle *)m_pState->puzzles[recordId])->briefingText);
#else
                    recordId = state->usedRecs.GetAt(state->usedRecs.GetSize() - 1);
                briefing = &((Puzzle *)m_pState->puzzles[recordId])->briefingText;
                CString text(*briefing);
#endif
                m_pState->redrawActor();
                present(NULL);
#if _SPANISH
                showConversation(text, m_pState->actorX + TILE_PIXEL_SIZE / 2, m_pState->actorY + TILE_PIXEL_SIZE / 2, FALSE);
#else
                requestY = m_pState->actorY + TILE_PIXEL_SIZE / 2;
                requestX = m_pState->actorX + TILE_PIXEL_SIZE / 2;
                showConversation(text, requestX, requestY, FALSE);
#endif
                m_pState->worldCells[mapRow][mapColumn].objectiveComplete = 1;
                // Source form (round ia-arm-1): the record is looked up in each
                // arm, as arm C does; VC4.2 cross-jumps the shared tail.
                Puzzle *record;
                if (m_pState->worldCells[mapRow][mapColumn].questSource == 1)
                    record = (Puzzle *)m_pState->puzzles[m_pState->questIds.GetAt(0)];
                else
                    record = (Puzzle *)m_pState->puzzles[m_pState->usedRecs.GetAt(0)];
                short resourceId = record->id;
                drawTile(targetY, targetX, 2,
                    (Tile *)m_pState->resources.GetAt(resourceId));
                present(NULL);
                itemX = targetX;
                itemY = targetY;
                pickupTileId = resourceId;
                pickupHotspot = 0;
                nStep = 0;
                m_state148 = 0;
                m_pState->mode = GAME_MODE_PICKUP;
                steer = 0;
                m_pState->worldCells[mapRow][mapColumn].rewardComplete = 1;
            } else {
                int recordId;
#if _SPANISH
                if (m_pState->worldCells[mapRow][mapColumn].questSource == 1)
                    recordId = m_pState->questIds.GetAt(m_pState->questIds.GetSize() - 1);
#else
                state = m_pState;
                if (state->worldCells[mapRow][mapColumn].questSource == 1)
                    recordId = state->questIds.GetAt(state->questIds.GetSize() - 1);
#endif
                else
#if _SPANISH
                    recordId = m_pState->usedRecs.GetAt(m_pState->usedRecs.GetSize() - 1);
                CString text(((Puzzle *)m_pState->puzzles[recordId])->objectiveText);
#else
                    recordId = state->usedRecs.GetAt(state->usedRecs.GetSize() - 1);
                objective = &((Puzzle *)m_pState->puzzles[recordId])->objectiveText;
                CString text(*objective);
#endif
                m_pState->redrawActor();
                present(NULL);
                if (m_pState->result == 1)
                    text.LoadString(IDS_VICTORY_GREETING);
#if _SPANISH
                showConversation(text, m_pState->actorX + TILE_PIXEL_SIZE / 2, m_pState->actorY + TILE_PIXEL_SIZE / 2, FALSE);
#else
                objectiveY = m_pState->actorY + TILE_PIXEL_SIZE / 2;
                objectiveX = m_pState->actorX + TILE_PIXEL_SIZE / 2;
                showConversation(text, objectiveX, objectiveY, FALSE);
#endif
                if (m_state364 == 0) {
                    m_state360 = 1;
                    inMov = 1;
                } else {
                    m_state360 = 1;
                    inMov = 0;
                }
            }
        }
#if _SPANISH
    } else if (m_pState->worldCells[mapRow][mapColumn].questStep >= 0 &&
               // Source form (round ia-cse-1, as in Indy's interactAt): the
               // quest record id is tested ">= 0" (always true for a WORD);
               // its load stays as the common subexpression that the record
               // lookups below reuse (the original's spilled 16-bit temporary).
               m_pState->questIds.GetAt(m_pState->worldCells[mapRow][mapColumn].questStep) >= 0 &&
               m_pState->worldCells[mapRow][mapColumn].interactionTileId >= 0 &&
               m_pState->resources.GetAt(m_pState->worldCells[mapRow][mapColumn].interactionTileId)
#else
    } else {
    state = m_pState;
    if (state->worldCells[mapRow][mapColumn].questStep >= 0 &&
               state->questIds.GetAt(state->worldCells[mapRow][mapColumn].questStep) >= 0 &&
               state->worldCells[mapRow][mapColumn].interactionTileId >= 0 &&
               state->resources.GetAt(state->worldCells[mapRow][mapColumn].interactionTileId)
#endif
                   == selectedTile) {
        int screenX = targetX * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2;
        int screenY = targetY * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2;
        if (m_pState->worldCells[mapRow][mapColumn].objectiveComplete == 0) {
            // Source form (round ia-exact-1): each arm only picks the record
            // id; the record and the next record's text are read after the
            // join, and recordId is reused for the next record. The join
            // keeps the text append, redrawActor, present and
            // showConversation in one code-generation block, as the
            // original's renamed `lea ecx` shows. `index` is a leftover of
            // Indy's step-index form.
            int index;
            Puzzle *record;
            int recordId;
#if _SPANISH
            if (m_pState->worldCells[mapRow][mapColumn].questSource != 1)
                recordId = m_pState->usedRecs.GetAt(
                    m_pState->worldCells[mapRow][mapColumn].questStep);
#else
            state = m_pState;
            if (state->worldCells[mapRow][mapColumn].questSource == 1)
                record = (Puzzle *)state->puzzles[state->questIds.GetAt(
                    state->worldCells[mapRow][mapColumn].questStep)];
#endif
            else
#if _SPANISH
                recordId = m_pState->questIds.GetAt(
                    m_pState->worldCells[mapRow][mapColumn].questStep);
            record = (Puzzle *)m_pState->puzzles[recordId];
#else
                record = (Puzzle *)state->puzzles[state->usedRecs.GetAt(
                    state->worldCells[mapRow][mapColumn].questStep)];
#endif
            if (record != NULL) {
#if _SPANISH
                CString text(record->requestText);
#else
                request = &record->requestText;
                CString text(*request);
#endif
                text += " ";
#if _SPANISH
                if (m_pState->worldCells[mapRow][mapColumn].questSource != 1)
                    recordId = m_pState->usedRecs.GetAt(m_pState->worldCells[mapRow][mapColumn].questStep + 1);
#else
                state = m_pState;
                if (state->worldCells[mapRow][mapColumn].questSource != 1)
                    recordId = state->usedRecs.GetAt(state->worldCells[mapRow][mapColumn].questStep + 1);
#endif
                else
#if _SPANISH
                    recordId = m_pState->questIds.GetAt(m_pState->worldCells[mapRow][mapColumn].questStep + 1);
#else
                    recordId = state->questIds.GetData()[state->worldCells[mapRow][mapColumn].questStep + 1];
#endif
                text += ((Puzzle *)m_pState->puzzles.GetAt(recordId))->objectiveText;
                m_pState->redrawActor();
                present(NULL);
                showConversation(text, screenX, screenY, FALSE);
                if (m_state364 == 0) {
                    m_state360 = 1;
                    inMov = 1;
                } else {
                    m_state360 = 1;
                    inMov = 0;
                }
            }
        } else {
            Puzzle *record;
            if (m_pState->worldCells[mapRow][mapColumn].questSource == 1)
                record = (Puzzle *)m_pState->puzzles[m_pState->questIds.GetAt(
                    m_pState->worldCells[mapRow][mapColumn].questStep)];
            else
                record = (Puzzle *)m_pState->puzzles[m_pState->usedRecs.GetAt(
                    m_pState->worldCells[mapRow][mapColumn].questStep)];
            if (record != NULL) {
                CString text(record->completionText);
                m_pState->redrawActor();
                present(NULL);
                showConversation(text, screenX, screenY, FALSE);
                if (m_state364 == 0) {
                    m_state360 = 1;
                    inMov = 1;
                } else {
                    m_state360 = 1;
                    inMov = 0;
                }
            }
        }
    }
#if !_SPANISH
    }
#endif
    m_pState->activeUse = 0;
}

// Spanish primary1280 excludes following switch tables. English primary1337
// and its three owned tables/lookup data span1629; retain every native byte.

int CDeskcppView::classifyInteraction(int x, int y)
{
    if (m_pState->result == 1)
        return 9;
    if (m_pState->result == -1)
        return 10;
    if (m_state768)
    {
        m_state768 = 0;
        return 19;
    }
    if (m_state772)
    {
        m_state772 = 0;
        return 19;
    }
    if (m_state776)
    {
        m_state776 = 0;
        return 20;
    }
    if (m_state780)
    {
        m_state780 = 0;
        return 19;
    }
    if (m_pState->actorX / TILE_PIXEL_SIZE == x && m_pState->actorY / TILE_PIXEL_SIZE == y)
        return 14;
    int tile = m_pState->activeZone->cell(x, y, 1);
    if (tile < 0)
#if _SPANISH
    {
        int base = m_pState->activeZone->cell(x, y, 0);
        if (base == 536)
            return 16;
        return base == 537 ? 15 : -1;
    }
    DWORD flags = ((Tile *)m_pState->resources.GetAt(tile))->flags;
    if (flags & TILE_FLAG_DRAGGABLE)
#else
        return -1;
    if (((Tile *)m_pState->resources.GetAt(tile))->flags & TILE_FLAG_DRAGGABLE)
#endif
        return 7;
#if !_SPANISH
    int base = m_pState->activeZone->cell(x, y, 0);
    if (base == 536)
        return 16;
    if (base == 537)
        return 15;
    tile = m_pState->activeZone->cell(x, y, 1);
#endif
    if (tile <= 0 || tile == TILE_ID_YODA_MESSAGE)
        return -1;
#if !_SPANISH
    Tile *resource = (Tile *)m_pState->resources.GetAt(tile);
#endif
    switch (tile)
    {
    case TILE_ID_YODA:
        return 6;
    case TILE_ID_BLASTER: case TILE_ID_BLASTER_RIFLE: case TILE_ID_THERMAL_DETONATOR:
        return 18;
    case 788: case 1916: case 1917: case 1918:
        return 1;
    case 784: case 1418: case 1763: case 1764:
        return 12;
    case 952: case 953: case 954: case 955:
        return 8;
    case 797:
        return 17;
    case 1605: case 1606: case 1615: case 1616:
        return 11;
    case 1768: case 1774: case 1775: case 1776: case 1777:
        return 13;
    }
#if !_SPANISH
    DWORD flags = resource->flags;
#endif
    if (flags & TILE_FLAG_CHARACTER_ENEMY)
        return 0;
    if (flags & TILE_FLAG_CHARACTER_NPC)
        return 5;
    switch (tile)
    {
    case 16: case 258: case 633: case 635: case 636: case 1165: case 1765:
        return 2;
    }
    switch (tile)
    {
    case 70: case 71: case 72: case 73: case 74: case 75: case 76:
    case 145: case 149: case 152: case 153:
    case 220: case 221: case 223:
    case 231: case 232: case 233: case 350:
    case 582: case 584: case 586: case 588: case 702: case 709:
    case 755: case 756: case 759: case 760: case 804: case 806:
    case 983: case 984: case 1047: case 1048: case 1081:
    case 1112: case 1120: case 1259: case 1461: case 1462:
    case 1472: case 1473: case 1536: case 1539: case 1544:
        return 4;
    }
    return -1;
}

#define DROP_CELL (m_pState->worldCells[row][column])
void CDeskcppView::dropItem(int x, int y, Tile *item)
{
    // Source-form hypothesis (round dp-1): the completion-text coordinates go through locals.
    int textX;
    int textY;
    CDC *dc = GetDC();
    CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
    int column = m_pState->mapColumn;
    int sound;
    int row = m_pState->mapRow;
    int ay;
    int ax;
    int itemId;
    Puzzle *record;
    int tile;
    int done;
    int oldMode;
#if !_SPANISH
    int found; // English C-style counter for both disjoint scans (dropitem-model-1)
#endif
    m_pState->selectedResource = item;
    int cx = x / TILE_PIXEL_SIZE;
    int cy = y / TILE_PIXEL_SIZE;
    m_nExplosionX = cx;
    m_nExplosionY = cy;
    ax = m_pState->actorX / TILE_PIXEL_SIZE;
    ay = m_pState->actorY / TILE_PIXEL_SIZE;
    sound = SOUND_ID_NO_GO;
    m_pState->redrawActor();
    present(NULL);
    itemId = m_pState->findTile(item);

    if (itemId != TILE_ID_THERMAL_DETONATOR && itemId != TILE_ID_R2D2 &&
        (cx < ax - 1 || ax + 1 < cx || ay - 1 > cy || ay + 1 < cy))
    {
        playSound(SOUND_ID_NO_GO);
        dc->SelectPalette(oldPalette, FALSE);
        ReleaseDC(dc);
        return;
    }

    if (cx == ax && cy == ay && itemId != TILE_ID_THERMAL_DETONATOR && itemId != TILE_ID_R2D2)
    {
        if (item->flags & TILE_FLAG_WEAPON)
        {
            int count = m_pState->animations.GetSize();
#if _SPANISH
            int found = FALSE;
#else
            found = FALSE;
#endif
            for (int i = 0; i < count; i++)
            {
                ActorAnimation *animation =
                    (ActorAnimation *)m_pState->animations[i];
                if (animation != NULL)
                {
                    int resource = animation->slots[7];
                    if (resource >= 0 &&
                        m_pState->resources[resource] == pDrag)
                    {
                        if (m_pState->weapon == animation)
                            animation->runtimeWord = m_pState->weapon->runtimeWord;
                        else
                        {
                            switch (resource)
                            {
                            case TILE_ID_STARTER_LIGHTSABER:
                                if (m_pState->starterLightsaberCharge)
                                    animation->runtimeWord = m_pState->starterLightsaberCharge;
                                else
                                    animation->runtimeWord = 30;
                                playSound(SOUND_ID_SABER_DRAW);
                                break;
                            case TILE_ID_LIGHTSABER:
                                if (m_pState->lightsaberCharge)
                                    animation->runtimeWord = m_pState->lightsaberCharge;
                                else
                                    animation->runtimeWord = 30;
                                playSound(SOUND_ID_SABER_DRAW);
                                break;
                            case TILE_ID_FORCE:
                                if (m_pState->forceCharge > 0)
                                    animation->runtimeWord = m_pState->forceCharge;
                                else
                                {
                                    animation->runtimeWord = 15;
                                    m_pState->forceCharge = 15;
                                }
                                playSound(SOUND_ID_FORCE_READY);
                                break;
                            case TILE_ID_BLASTER:
                                animation->runtimeWord = m_pState->blasterCharge > 0
                                    ? m_pState->blasterCharge : (m_pState->blasterCharge = 30);
                                playSound(SOUND_ID_WEAPON_READY);
                                break;
                            case TILE_ID_BLASTER_RIFLE:
                                animation->runtimeWord = m_pState->blasterRifleCharge > 0
                                    ? m_pState->blasterRifleCharge : (m_pState->blasterRifleCharge = 10);
                                playSound(SOUND_ID_WEAPON_READY);
                                break;
                            case TILE_ID_ORANGE_KEY_CARD:
                                animation->runtimeWord = m_pState->legacyWeaponCharge1 > 0
                                    ? m_pState->legacyWeaponCharge1 : (m_pState->legacyWeaponCharge1 = 15);
                                break;
                            case TILE_ID_LEGACY_WEAPON_CASE:
                                animation->runtimeWord = m_pState->legacyWeaponCharge2 > 0
                                    ? m_pState->legacyWeaponCharge2 : (m_pState->legacyWeaponCharge2 = 15);
                                break;
                            }
                        }
                        m_pState->weapon = animation;
                        m_pState->weaponFrame = i + 8;
                        found++;
                        pDrag = NULL;
                        break;
                    }
                }
            }
            if (!found)
                m_pState->weapon = NULL;
            drawWeapon(NULL);
            drawWeaponCharge(NULL);
            drawInformation(NULL);
        }
        else if (item->flags & TILE_FLAG_ITEM_HEALING)
        {
            if (m_pState->band == 1 && m_pState->status == 1)
            {
                playSound(SOUND_ID_NO_GO);
                drawInformation(NULL);
            }
            else
            {
                int id = m_pState->findTile(item);
                int amount;
                switch (id)
                {
                case TILE_ID_REBEL_FIRST_AID_KIT:
                case TILE_ID_IMPERIAL_FIRST_AID_KIT:
                    amount = 100;
                    break;
                case TILE_ID_Q_RATIONS:
                    amount = 25;
                    break;
                case TILE_ID_BACTA_FLUID:
                case TILE_ID_CHAKROOT:
                case TILE_ID_ICE_MUSHROOM:
                case TILE_ID_MUSHROOM:
                case TILE_ID_SCRUBROOT:
                    amount = 50;
                    break;
                default:
                    amount = 0;
                    break;
                }
                adjustStatus(amount);
                removeInventoryItem(item);
                playSound(SOUND_ID_ITEM_USE);
            }
        }
        else if (item->flags & TILE_FLAG_ITEM_HARMFUL)
        {
            adjustStatus(-25);
            removeInventoryItem(item);
            playSound(SOUND_ID_PLAYER_HURT);
        }
        else
        {
            playSound(SOUND_ID_NO_GO);
            drawInformation(NULL);
        }
        dc->SelectPalette(oldPalette, FALSE);
        ReleaseDC(dc);
        return;
    }
    else
    {
        if (cx == ax && cy == ay && itemId == TILE_ID_THERMAL_DETONATOR)
        {
            playSound(SOUND_ID_NO_GO);
            dc->SelectPalette(oldPalette, FALSE);
            ReleaseDC(dc);
            return;
        }
        if (itemId == TILE_ID_THERMAL_DETONATOR && invDn == 0)
        {
            removeInventoryItem(item);
            playSound(SOUND_ID_LARGE_EXPLOSION);
            while (m_state344 < 5)
            {
                cyclePalette();
                drawExplosionFrame();
                m_state344++;
                clock_t now = clock();
                clock_t end = now + 100;
                while (now < end)
                    now = clock();
            }
            m_state344 = 0;
            dc->SelectPalette(oldPalette, FALSE);
            ReleaseDC(dc);
            return;
        }
        if (itemId == TILE_ID_R2D2 && invDn == 0)
        {
            CString text;
            switch (classifyInteraction(cx, cy))
            {
            case -1:
                switch (m_state748)
                {
                case 0: text.LoadString(IDS_SCANNER_HELP_WALKING); break;
                case 1: text.LoadString(IDS_SCANNER_HELP_FINDING_ITEMS); break;
                case 2: text.LoadString(IDS_SCANNER_HELP_USING_ITEMS); break;
                case 3: text.LoadString(IDS_SCANNER_HELP_JEDI_WEAPONS); break;
                case 4: text.LoadString(IDS_SCANNER_HELP_HEALTH); break;
                }
                m_state748++;
                if (m_state748 > 4)
                    m_state748 = 0;
                break;
            case 0: text.LoadString(IDS_SCANNER_ENEMY); break;
            case 1: text.LoadString(IDS_SCANNER_DARTH_VADER); break;
            case 2: text.LoadString(IDS_SCANNER_STORAGE_DEVICE); break;
            case 4: text.LoadString(IDS_SCANNER_DOOR); break;
            case 5: text.LoadString(IDS_SCANNER_CHARACTER); break;
            case 6: text.LoadString(IDS_SCANNER_YODA); break;
            case 7: text.LoadString(IDS_SCANNER_PUSHABLE_OBJECT); break;
            case 8: text.LoadString(IDS_SCANNER_X_WING); break;
            case 9: text.LoadString(IDS_SCANNER_VICTORY); break;
            case 10: text.LoadString(IDS_SCANNER_DEFEAT); break;
            case 11: text.LoadString(IDS_SCANNER_EWOK); break;
            case 12: text.LoadString(IDS_SCANNER_JAWA); break;
            case 13: text.LoadString(IDS_SCANNER_DROID); break;
            case 14: text.LoadString(IDS_SCANNER_LUKE); break;
            case 15: text.LoadString(IDS_SCANNER_TELEPORT_ACTIVE); break;
            case 16: text.LoadString(IDS_SCANNER_TELEPORT_INACTIVE); break;
            case 17: text.LoadString(IDS_SCANNER_MEDICAL_DROID); break;
            case 18: text.LoadString(IDS_SCANNER_WEAPON); break;
            // Original scanner refusals leak this selected DC; retain that bug.
            case 19:
                playSound(SOUND_ID_NO_GO);
                return;
            case 20:
                playSound(SOUND_ID_NO_GO);
                return;
            }
            m_pState->resourceAt(TILE_ID_R2D2);
            drawTile(cy, cx, 0, item);
            present(NULL);
            showConversation(text, cx * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2, cy * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2, FALSE);
            redrawCell(cx, cy);
            present(NULL);
            dc->SelectPalette(oldPalette, FALSE);
            ReleaseDC(dc);
            return;
        }
        if (itemId == TILE_ID_FORCE)
        {
            playSound(SOUND_ID_NO_GO);
            dc->SelectPalette(oldPalette, FALSE);
            ReleaseDC(dc);
            return;
        }
        if (DROP_CELL.questStep >= 0 && DROP_CELL.objectiveComplete == 0)
        {
            int id;
            WORD *ids; // unused leftover; VC4.2 still allocates its symbol
            if (DROP_CELL.questSource == 1)
                id = m_pState->questIds[DROP_CELL.questStep];
            else
                id = m_pState->usedRecs[DROP_CELL.questStep];
            // Entries are unsigned WORDs; retain the original ineffective check.
            if (id >= 0)
            {
                record = (Puzzle *)m_pState->puzzles[id];
                if (record != NULL &&
                    m_pState->resources[DROP_CELL.requiredTileId] == item)
                {
                    switch (record->type)
                    {
                    case PUZZLE_TYPE_USE:
                    {
                        tile = m_pState->activeZone->cell(cx, cy, 1);
                        ZoneHotspot *object =
                            m_pState->activeZone->findEnabledHotspot(cx, cy);
                        if (DROP_CELL.interactionTileId == tile && object != NULL &&
                            object->enabled == 1)
                        {
                            sound = SOUND_ID_ITEM_USE;
                            int resource = DROP_CELL.rewardTileId;
                            if (resource >= 0)
                            {
                                removeInventoryItem(item);
                                drawInformation(NULL);
                                DROP_CELL.objectiveComplete = 1;
                                CString text(record->completionText);
                                textX = cx * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2;
                                textY = cy * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2;
                                showConversation(text, textX, textY, FALSE);
                                itemX = cx;
                                itemY = cy;
                                pickupTileId = resource;
                                pickupHotspot = NULL;
                                nStep = 0;
                                m_state148 = 0;
                                DROP_CELL.rewardComplete = 1;
                                steer = 0;
                                m_pState->mode = GAME_MODE_PICKUP;
                            }
                        }
                        else
                            sound = SOUND_ID_NO_GO;
                        break;
                    }
                    case PUZZLE_TYPE_TRADE:
                    {
                        int count = m_pState->activeZone->objects.GetSize();
#if _SPANISH
                        int found = 0;
#else
                        found = 0;
#endif
                        int i = 0;
                        for (; i < count && !found; i++)
                        {
                            ZoneHotspot *object =
                                (ZoneHotspot *)m_pState->activeZone->objects[i];
                            if (object->x == cx && object->y == cy &&
                                object->enabled != 0 && object->type == ZOBJ_ITEM_LOCK)
                            {
                                DROP_CELL.objectiveComplete = 1;
                                found++;
                            }
                        }
                        if (found)
                        {
                            sound = SOUND_ID_ITEM_USE;
                            if (!(item->flags & TILE_FLAG_ITEM_KEY))
                            {
                                removeInventoryItem(item);
                                drawInformation(NULL);
                            }
                            int resource = DROP_CELL.rewardTileId;
                            done = 0;
                            if (resource >= 0)
                            {
                                for (i = 0; i < count && !done; i++)
                                {
                                    ZoneHotspot *target =
                                        (ZoneHotspot *)m_pState->activeZone->objects[i];
                                    if (target->x == cx && target->y == cy &&
                                        target->enabled != 0 && target->type == ZOBJ_QUEST_ITEM &&
                                        target->param == resource)
                                    {
                                        DROP_CELL.rewardComplete = 1;
                                        itemX = cx;
                                        itemY = cy;
                                        pickupTileId = resource;
                                        pickupHotspot = NULL;
                                        nStep = 0;
                                        m_state148 = 0;
                                        steer = 0;
                                        m_pState->mode = GAME_MODE_PICKUP;
                                    }
                                }
                            }
                        }
                        else
                            sound = SOUND_ID_NO_GO;
                        break;
                    }
                    }
                }
            }
        }
        else if (DROP_CELL.requiredTileId >= 0 &&
                 m_pState->resources[DROP_CELL.requiredTileId] == item)
        {
            ZoneHotspot *object = m_pState->activeZone->findEnabledHotspot(cx, cy);
            if (object != NULL && object->enabled == 1 && object->type == ZOBJ_ITEM_LOCK)
            {
                sound = SOUND_ID_ITEM_USE;
                DROP_CELL.objectiveComplete = 1;
                if (!(item->flags & TILE_FLAG_ITEM_KEY))
                {
                    removeInventoryItem(item);
                    drawInformation(NULL);
                }
            }
        }
        oldMode = m_pState->mode;
        m_pState->mode = GAME_MODE_SCRIPT;
        int result = m_pState->activeZone->evaluateActions(
            3, cx, cy, 0, 0, 0, dc, m_pState, this);
        ULONG type = m_pState->activeZone->type;
        if (type == 6 || type == 7 || type == 11)
            tryExit();
        if (oldMode == GAME_MODE_DRAGGING)
        {
            if (m_pState->mode != GAME_MODE_PICKUP && m_pState->mode != GAME_MODE_ZONE_TRANSITION)
                m_pState->mode = GAME_MODE_IDLE;
        }
        else if (m_pState->mode != GAME_MODE_ZONE_TRANSITION && m_pState->mode != GAME_MODE_PICKUP)
            m_pState->mode = oldMode;
        if (!(result & ACTION_RESULT_SOUND_HANDLED))
            playSound(sound);
    }
    dc->SelectPalette(oldPalette, FALSE);
    ReleaseDC(dc);
}
#undef DROP_CELL

void CDeskcppView::animateTransition()
{
    CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
    if (mciMk == 0) {
        CWinApp *app = AfxGetApp();
        if (app->GetProfileInt("OPTIONS", "MIDILoad", -1) == (UINT)-1)
            app->WriteProfileInt("OPTIONS", "MIDILoad", 1);
        mciMk = 1;
    }
    CPalette *previousPalette = dc->SelectPalette(m_pState->palette, FALSE);
    int savedHero = m_pState->hideHero;
    m_pState->hideHero = 1;
    int actions = m_pState->activeZone->evaluateActions(
        4, -1, -1, -1, -1, -1, NULL, m_pState, this);
    if (m_pState->activeZone->entered == 0)
        initializeEntityTiles();
    if (actions & ACTION_RESULT_TILES)
        redrawSquare();

    int extent = TILE_PIXEL_SIZE / 2;
    int previousExtent = 0;
    for (; extent <= VIEWPORT_SIZE; extent += TILE_PIXEL_SIZE / 2, previousExtent += TILE_PIXEL_SIZE / 2) {
        if (m_pState->scrollX > 0) {
            dc->BitBlt(m_pState->playRect.left, m_pState->playRect.top,
                VIEWPORT_SIZE - extent, VIEWPORT_SIZE, dc,
                m_pState->playRect.left + TILE_PIXEL_SIZE / 2,
                m_pState->playRect.top, SRCCOPY);
            m_pState->bitmap->blitTo(dc,
                m_pState->playRect.left - extent + VIEWPORT_SIZE,
                m_pState->playRect.top,
                extent, VIEWPORT_SIZE, 0, m_pState->viewport.top);
        } else if (m_pState->scrollX < 0) {
            dc->BitBlt(m_pState->playRect.left + previousExtent + TILE_PIXEL_SIZE / 2,
                m_pState->playRect.top, VIEWPORT_SIZE - TILE_PIXEL_SIZE / 2 - previousExtent, VIEWPORT_SIZE, dc,
                m_pState->playRect.left + previousExtent,
                m_pState->playRect.top, SRCCOPY);
            m_pState->bitmap->blitTo(dc,
                m_pState->playRect.left, m_pState->playRect.top,
                previousExtent + TILE_PIXEL_SIZE / 2, VIEWPORT_SIZE, ZONE_BITMAP_SIZE - TILE_PIXEL_SIZE / 2 - 1 - previousExtent,
                m_pState->viewport.top);
        } else if (m_pState->scrollDY < 0) {
            dc->BitBlt(m_pState->playRect.left,
                m_pState->playRect.top + previousExtent + TILE_PIXEL_SIZE / 2,
                VIEWPORT_SIZE, VIEWPORT_SIZE - TILE_PIXEL_SIZE / 2 - previousExtent, dc, m_pState->playRect.left,
                m_pState->playRect.top + previousExtent, SRCCOPY);
            m_pState->bitmap->blitTo(dc,
                m_pState->playRect.left, m_pState->playRect.top,
                VIEWPORT_SIZE, previousExtent + TILE_PIXEL_SIZE / 2, m_pState->viewport.left,
                ZONE_BITMAP_SIZE - TILE_PIXEL_SIZE / 2 - 1 - previousExtent);
        } else if (m_pState->scrollDY > 0) {
            dc->BitBlt(m_pState->playRect.left, m_pState->playRect.top,
                VIEWPORT_SIZE, VIEWPORT_SIZE - extent, dc, m_pState->playRect.left,
                m_pState->playRect.top + TILE_PIXEL_SIZE / 2, SRCCOPY);
            m_pState->bitmap->blitTo(dc,
                m_pState->playRect.left,
                m_pState->playRect.top - extent + VIEWPORT_SIZE,
                VIEWPORT_SIZE, extent, m_pState->viewport.left, 0);
        }
        clock_t now = clock();
        clock_t deadline = now + 50;
        while (deadline > now)
            now = clock();
    }
    m_pState->hideHero = savedHero;
    m_pState->activeZone->entered = 1;
    redrawSquare();
    m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].visited = 1;
    drawMapStatus(dc);
    dc->SelectPalette(previousPalette, FALSE);
    ::ReleaseDC(m_hWnd, dc->m_hDC);
    m_pState->mode = GAME_MODE_IDLE;
}

// Prior dllimport control emitted 542 versus original 527; remeasure after SDK correction.
// Corrected SDK emits a complete 527-byte section; size equality is not byte identity.
void CDeskcppView::initializeAudio()
{
    int i;
    char path[100];
    char filename[100];

    if (m_hWaveMix)
        return;

    m_hWaveMix = WaveMixInit();
    if (!m_hWaveMix)
    {
        m_pState->soundEnabled = 0;
        m_pState->musicEnabled = 0;
        return;
    }

    for (i = 0; i < WAVE_PRELOAD_COUNT; ++i)
    {
        if (m_pState->audio[i].GetLength() > 0)
        {
            strcpy(path, "sfx\\");
            strcpy(filename, (LPCSTR)m_pState->audio[i]);
            strcat(path, filename);
            LoadedWaves[i] = WaveMixOpenWave(m_hWaveMix, path, NULL, 1);
        }
    }

    if (WaveMixOpenChannel(m_hWaveMix, 8, 1) != 0)
    {
        for (i = 0; i < WAVE_SLOT_COUNT; ++i)
        {
            if (LoadedWaves[i])
                WaveMixFreeWave(m_hWaveMix, LoadedWaves[i]);
        }
        WaveMixCloseSession(m_hWaveMix);
        m_hWaveMix = NULL;
        m_pState->soundEnabled = 0;
        m_pState->musicEnabled = 0;
    }
    else if (WaveMixActivate(m_hWaveMix, TRUE) != 0)
    {
        m_pState->soundEnabled = 0;
        WaveMixCloseChannel(m_hWaveMix, 8, 1);
        for (i = 0; i < WAVE_SLOT_COUNT; ++i)
        {
            if (LoadedWaves[i])
                WaveMixFreeWave(m_hWaveMix, LoadedWaves[i]);
        }
        WaveMixCloseSession(m_hWaveMix);
        m_hWaveMix = NULL;
        m_pState->soundEnabled = 0;
        m_pState->musicEnabled = 0;
    }

    if (m_hWaveMix)
    {
        g_hWavePumpEvent = ::CreateEvent(NULL, TRUE, FALSE, NULL);
        m_pWaveThread = AfxBeginThread(WavePumpThread, NULL, 0, 0, 0, NULL);
    }
    else
        m_pWaveThread = NULL;
}

#include "ZONETYPE.H"
#define LB_CELL (m_pState->worldCells[row][column])
void CDeskcppView::OnLButtonDown(UINT flags, CPoint point)
{
    int i;
    Zone *zone;
    int count;
    int column;
    int row;
    invDn = 0;
    if (inMov != 0)
        return;
    if (flags & MK_SHIFT)
        shift = 1;
    else
        shift = 0;
    switch (m_pState->mode)
    {
    case GAME_MODE_WALKING:
        m_pState->mode = GAME_MODE_IDLE;
        break;
    case GAME_MODE_IDLE:
    {
        RECT area;
        RECT inventory;
        area.left = m_pState->playRect.left - 12;
        area.right = m_pState->playRect.right + 12;
        area.top = m_pState->playRect.top - 12;
        area.bottom = m_pState->playRect.bottom + 12;
        inventory = m_pState->scrollRc;
        if (::PtInRect(&m_pState->scrollRc, point))
            break;
        if (::PtInRect(&m_pState->itemsBox, point))
        {
            invDn = 1;
            break;
        }
        if (!::PtInRect(&area, point))
            break;
        if (inMov != 0)
            break;
        int y = m_pState->viewport.top - m_pState->playRect.top + point.y;
        int x = m_pState->viewport.left - m_pState->playRect.left + point.x;
        // The original scales these viewport-adjusted pixels again.
        m_pState->clickX = x * TILE_PIXEL_SIZE;
        m_pState->clickY = y * TILE_PIXEL_SIZE;
        SetCapture();
        steer = 1;
        walkF++;
        m_pState->mode = GAME_MODE_WALKING;
        break;
    }
    case GAME_MODE_DRAGGING:
        if (::PtInRect(&m_pState->itemsBox, point))
            invDn = 1;
        break;
    case GAME_MODE_SCREEN:
        switch (m_pState->transition)
        {
        case SCREEN_KIND_VICTORY:
            if (nStep <= 50)
                break;
            // Source-form hypothesis (round lbd-3): the zone index is kept
            // in the function's int local before the test (temp numbering).
            row = m_pState->findZone(m_pState->savedZone);
            if (row == ZONE_ID_NO_VICTORY_RESUME)
                break;
            m_pState->activeZone = m_pState->savedZone;
            m_pState->actorX = m_pState->savedX;
            m_pState->actorY = m_pState->savedY;
            m_pState->redrawZone();
            m_pState->updateViewport();
            m_pState->hideHero = 0;
            m_pState->redrawActor();
            m_pState->mode = GAME_MODE_IDLE;
            present(NULL);
            drawMapStatus(NULL);
            break;
        case SCREEN_KIND_OVERVIEW:
        {
            column = (point.x + 12) / MAP_CELL_SIZE - 1;
            row = (point.y + 12) / MAP_CELL_SIZE - 1;
            int x = column * MAP_CELL_SIZE + 18;
            int y;
            if (row == 0)
                y = row * MAP_CELL_SIZE;
            else
                y = (row + 1) * MAP_CELL_SIZE;
            if (column >= 0 && row >= 0 &&
                column <= WORLD_GRID_LAST && row <= WORLD_GRID_LAST)
            {
                if (LB_CELL.visited == 0)
                {
                    playSound(SOUND_ID_MAP_CLOSE);
                    m_pState->activeZone = pZone;
                    mapOn = 0;
                    steer = 0;
                    m_pState->redrawZone();
                    m_pState->updateViewport();
                    m_pState->hideHero = 0;
                    m_pState->mode = GAME_MODE_IDLE;
                    present(NULL);
                    m_pState->redrawActor();
                    return;
                }
                switch (LB_CELL.type)
                {
                default:
                    playSound(SOUND_ID_MAP_CLOSE);
                    m_pState->activeZone = pZone;
                    mapOn = 0;
                    m_pState->redrawZone();
                    m_pState->hideHero = 0;
                    m_pState->updateViewport();
                    m_pState->mode = GAME_MODE_IDLE;
                    present(NULL);
                    steer = 0;
                    mapGo = 0;
                    return;
                case ZONE_TYPE_EMPTY:
                    if (mapGo == 1 &&
                        ((InventoryEntry *)m_pState->inventory[0])->tile ==
                            m_pState->resources[TILE_ID_LOCATOR])
                    {
                        zone = (Zone *)m_pState->zones[LB_CELL.zoneId];
                        count = zone->objects.GetSize();
                        if (count > 0)
                        {
                            for (i = 0; i < count; i++)
                            {
                                ZoneHotspot *object = (ZoneHotspot *)zone->objects[i];
                                if (object->type == ZOBJ_MAP_TRAVEL && object->enabled == 1)
                                {
                                    playSound(SOUND_ID_ITEM_USE);
                                    m_pState->actorX = object->x * TILE_PIXEL_SIZE;
                                    m_pState->actorY = object->y * TILE_PIXEL_SIZE;
                                    m_pState->activeZone = zone;
                                    m_pState->mode = GAME_MODE_IDLE;
                                    mapOn = 0;
                                    m_pState->hideHero = 0;
                                    m_pState->redrawZone();
                                    m_pState->updateViewport();
                                    present(NULL);
                                    m_pState->mapColumn = column;
                                    m_pState->mapRow = row;
                                    drawMapStatus(NULL);
                                    mapGo = 0;
                                    steer = 0;
                                    return;
                                }
                            }
                        }
                    }
                    playSound(SOUND_ID_MAP_CLOSE);
                    m_pState->activeZone = pZone;
                    mapOn = 0;
                    m_pState->redrawZone();
                    m_pState->hideHero = 0;
                    m_pState->updateViewport();
                    m_pState->mode = GAME_MODE_IDLE;
                    present(NULL);
                    steer = 0;
                    mapGo = 0;
                    return;
                case ZONE_TYPE_BLOCKADE_NORTH:
                case ZONE_TYPE_BLOCKADE_SOUTH:
                case ZONE_TYPE_BLOCKADE_EAST:
                case ZONE_TYPE_BLOCKADE_WEST:
                case ZONE_TYPE_GATEWAY_START:
                case ZONE_TYPE_GATEWAY_END:
                {
                    CString text;
                    if (LB_CELL.objectiveComplete == 1)
                        text.LoadString(IDS_HINT_OPEN);
                    else
                    {
                        short id = LB_CELL.requiredTileId;
                        if (id >= 0)
                        {
                            Tile *tile = (Tile *)m_pState->resources[id];
                            text.LoadString(IDS_HINT_REQUIRES);
                            CString name;
                            if (tile->flags & TILE_FLAG_ITEM_TOOL)
                                name.LoadString(IDS_HINT_REQUIRED_TOOL);
                            else if (tile->flags & TILE_FLAG_ITEM_PART)
                                name.LoadString(IDS_HINT_REQUIRED_PART);
                            else if (tile->flags & TILE_FLAG_ITEM_VALUABLE)
                                name.LoadString(IDS_HINT_REQUIRED_VALUABLE);
                            else if (tile->flags & TILE_FLAG_ITEM_KEY)
                            {
// Inherited Indy hint exceptions, not identities of the shipped Yoda tiles.
                                if (id == TILE_ID_LEGACY_HINT_BAMBOO_POLE ||
                                    id == TILE_ID_LEGACY_HINT_PLANK ||
                                    id == TILE_ID_LEGACY_HINT_TREE_BRANCH ||
                                    id == TILE_ID_LEGACY_HINT_PADDLE)
                                    name.LoadString(IDS_HINT_REQUIRED_TOOL);
                                else
                                    name.LoadString(IDS_HINT_REQUIRED_KEY);
                            }
                            text += name;
                        }
                    }
                    showConversation(text, x, y, TRUE);
                }
                    steer = 0;
                    return;
                case ZONE_TYPE_GOAL:
                {
                    CString text;
                    if (LB_CELL.rewardComplete == 1)
                        text.LoadString(IDS_VICTORY_STATUS);
                    else
                        text.LoadString(IDS_HINT_UNKNOWN);
                    showConversation(text, x, y, TRUE);
                }
                    steer = 0;
                    return;
                case ZONE_TYPE_TOWN:
                {
                    CString text;
                    text.LoadString(IDS_TOWN_NAME);
                    showConversation(text, x, y, TRUE);
                }
                    steer = 0;
                    return;
                case ZONE_TYPE_TRADE:
                {
                    CString text;
                    if (LB_CELL.objectiveComplete == 1 && LB_CELL.rewardComplete == 1)
                        text.LoadString(IDS_HINT_SOLVED);
                    else
                    {
                        short id = LB_CELL.requiredTileId;
                        if (id >= 0)
                        {
                            Tile *tile = (Tile *)m_pState->resources[id];
                            text.LoadString(IDS_HINT_REQUIRES);
                            CString name;
                            if (tile->flags & TILE_FLAG_ITEM_TOOL)
                                name.LoadString(IDS_HINT_REQUIRED_TOOL);
                            else if (tile->flags & TILE_FLAG_ITEM_PART)
                                name.LoadString(IDS_HINT_REQUIRED_PART);
                            else if (tile->flags & TILE_FLAG_ITEM_VALUABLE)
                                name.LoadString(IDS_HINT_REQUIRED_VALUABLE);
                            else if (tile->flags & TILE_FLAG_ITEM_KEY)
                            {
                                if (id == TILE_ID_LEGACY_HINT_BAMBOO_POLE ||
                                    id == TILE_ID_LEGACY_HINT_PLANK ||
                                    id == TILE_ID_LEGACY_HINT_TREE_BRANCH ||
                                    id == TILE_ID_LEGACY_HINT_PADDLE)
                                    name.LoadString(IDS_HINT_REQUIRED_TOOL);
                                else
                                    name.LoadString(IDS_HINT_REQUIRED_KEY);
                            }
                            text += name;
                        }
                    }
                    showConversation(text, x, y, TRUE);
                }
                    steer = 0;
                    return;
                case ZONE_TYPE_USE:
                    if (LB_CELL.requiredTileId >= 0)
                    {
                        Tile *tile = (Tile *)m_pState->resources[LB_CELL.requiredTileId];
                        CString text;
                        if (LB_CELL.objectiveComplete == 1)
                            text.LoadString(IDS_HINT_SOLVED);
                        else
                        {
                            text.LoadString(IDS_HINT_REQUIRES);
                            text += tile->name;
                            text += "...";
                        }
                        showConversation(text, x, y, TRUE);
                    }
                    steer = 0;
                    return;
                case ZONE_TYPE_FIND:
                {
                    CString text;
                    if (LB_CELL.rewardComplete == 1)
                        text.LoadString(IDS_HINT_SOLVED);
                    else
                    {
                        short id = LB_CELL.rewardTileId;
                        if (id >= 0)
                        {
                            Tile *tile = (Tile *)m_pState->resources[id];
                            text.LoadString(IDS_HINT_FIND);
                            CString name;
                            if (tile->flags & TILE_FLAG_ITEM_LOCATOR)
                                name.LoadString(IDS_HINT_REWARD_MAP);
                            else if (tile->flags & TILE_FLAG_WEAPON)
                                name.LoadString(IDS_HINT_REWARD_WEAPON);
                            else if (tile->flags & TILE_FLAG_ITEM)
                                name.LoadString(IDS_HINT_REWARD_ITEM);
                            text += name;
                        }
                    }
                    showConversation(text, x, y, TRUE);
                }
                    steer = 0;
                    return;
                }
            }
            else
            {
                playSound(SOUND_ID_MAP_CLOSE);
                m_pState->activeZone = pZone;
                mapOn = 0;
                m_pState->redrawZone();
                m_pState->updateViewport();
                m_pState->hideHero = 0;
                m_pState->mode = GAME_MODE_IDLE;
                present(NULL);
                steer = 0;
                mapGo = 0;
                return;
            }
        }
        }
        break;
    case GAME_MODE_PICKUP:
    {
        int y = (m_pState->viewport.top - m_pState->playRect.top + point.y) / TILE_PIXEL_SIZE;
        int x = (m_pState->viewport.left - m_pState->playRect.left + point.x) / TILE_PIXEL_SIZE;
        if (x == itemX && itemY == y)
        {
            objDn = 1;
            return;
        }
        objDn = 0;
        break;
    }
    }
}

void CDeskcppView::OnLButtonUp(UINT flags, CPoint point)
{
    BOOL found;
    int i;
    int count;
    m_state740 = 0;
    if (m_state360 != 0)
    {
        m_state360 = 0;
        inMov = 0;
    }
    steer = 0;
    ::ReleaseCapture();
    if (flags & MK_SHIFT)
        shift = 1;
    else
        shift = 0;
    switch (m_pState->mode)
    {
    case GAME_MODE_IDLE:
    {
        RECT area;
        RECT inventory;
        area.left = m_pState->playRect.left - 12;
        area.right = m_pState->playRect.right + 12;
        area.top = m_pState->playRect.top - 12;
        area.bottom = m_pState->playRect.bottom + 12;
        inventory = m_pState->scrollRc;
        // Source-form hypothesis (round lbu-3): the first two hit tests keep
        // their results in the function's BOOL `found` (temp numbering).
        found = ::PtInRect(&m_pState->scrollRc, point);
        if (found)
            return;
        found = ::PtInRect(&m_pState->itemsBox, point);
        if (found)
        {
            if (invDn == 0)
                break;
            int index = point.y - m_pState->itemsBox.top;
            int position = ((CDeskScrollBar *)m_pScrollBar)->m_position;
            if (position < 0)
                position = 0;
            index /= TILE_PIXEL_SIZE;
            index += position;
            if (!(m_pState->inventory.GetSize() > index))
                break;
            if (m_bBusy != 0)
                break;
            Tile *tile = (Tile *)((InventoryEntry *)m_pState->inventory[index])->tile;
            if (tile->flags == TILE_FLAGS_LOCATOR_ITEM)
            {
                if (bDrag == 1)
                {
                    bDrag = 0;
                    prepareDragImage(1);
                }
                playSound(SOUND_ID_LOCATOR);
                mapGo = 0;
                CDC *dc = GetDC();
                CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
                pZone = m_pState->activeZone;
                mapOn = 1;
                m_pState->drawOverview(dc, m_state148, mapGo);
                dc->SelectPalette(oldPalette, FALSE);
                ReleaseDC(dc);
                m_pState->mode = GAME_MODE_SCREEN;
                m_pState->transition = SCREEN_KIND_OVERVIEW;
                m_state368 = m_pState->actorX;
                m_state372 = m_pState->actorY;
                blink = 1;
                steer = 0;
                m_strViewText = "";
                return;
            }
            ::SetCursor(NULL);
            bDrag = 1;
            pDrag = tile;
            iDrag = index;
            unsigned char *pixels = pIcon->dibPixels();
            memcpy(pixels, tile->pixels, sizeof(tile->pixels));
            if (m_pState->resources[TILE_ID_THERMAL_DETONATOR] == pDrag)
                playSound(SOUND_ID_GRENADE);
            if (m_pState->resources[TILE_ID_R2D2] == pDrag)
            {
                if (rand() % 2 == 0)
                    playSound(SOUND_ID_R2D2_1);
                else
                    playSound(SOUND_ID_R2D2_2);
            }
            m_pState->mode = GAME_MODE_DRAGGING;
            drawInformation(NULL);
            steer = 0;
            break;
        }
        if (::PtInRect(&area, point))
        {
            if (inMov == 0)
                m_pState->mode = GAME_MODE_IDLE;
            steer = 0;
            break;
        }
        if (bDrag == 1)
        {
            bDrag = 0;
            prepareDragImage(1);
            m_nDragX = m_nDragY = -1;
            m_pState->mode = GAME_MODE_IDLE;
            iDrag = -1;
        }
        break;
    }
    case GAME_MODE_WALKING:
        if (inMov == 0)
            m_pState->mode = GAME_MODE_IDLE;
        steer = 0;
        break;
    case GAME_MODE_DRAGGING:
        if (bDrag == 1)
        {
            int x = m_pState->viewport.left - m_pState->playRect.left + point.x;
            int y = m_pState->viewport.top - m_pState->playRect.top + point.y;
            bDrag = 0;
            prepareDragImage(1);
            iDrag = -1;
            m_nDragX = m_nDragY = -1;
            m_pState->mode = GAME_MODE_IDLE;
            if (::PtInRect(&m_pState->weaponRect, point))
            {
                if (pDrag->flags & TILE_FLAG_WEAPON)
                {
                    count = m_pState->animations.GetSize();
                    found = FALSE;
                    for (i = 0; i < count; i++)
                    {
                        ActorAnimation *animation =
                            (ActorAnimation *)m_pState->animations[i];
                        if (animation != NULL)
                        {
                            int resource = animation->slots[7];
                            if (resource >= 0 && pDrag == m_pState->resources[resource])
                            {
                                if (m_pState->weapon == animation)
                                    animation->runtimeWord = m_pState->weapon->runtimeWord;
                                else
                                {
                                    switch (resource)
                                    {
                                    case TILE_ID_STARTER_LIGHTSABER:
                                        if (m_pState->starterLightsaberCharge)
                                            animation->runtimeWord = m_pState->starterLightsaberCharge;
                                        else
                                            animation->runtimeWord = 30;
                                        playSound(SOUND_ID_SABER_DRAW);
                                        break;
                                    case TILE_ID_LIGHTSABER:
                                        if (m_pState->lightsaberCharge)
                                            animation->runtimeWord = m_pState->lightsaberCharge;
                                        else
                                            animation->runtimeWord = 30;
                                        playSound(SOUND_ID_SABER_DRAW);
                                        break;
                                    case TILE_ID_FORCE:
                                    {
                                        short &charge = m_pState->forceCharge;
                                        short value = charge;
                                        if (value <= 0) {
                                            charge = 15;
                                            value = m_pState->forceCharge;
                                        }
                                        animation->runtimeWord = value;
                                        playSound(SOUND_ID_FORCE_READY);
                                        break;
                                    }
                                    case TILE_ID_BLASTER:
                                    {
#if _SPANISH
                                        short &charge = m_pState->blasterCharge;
                                        short value = charge;
                                        if (value <= 0) {
                                            charge = 30;
                                            value = m_pState->blasterCharge;
                                        }
                                        animation->runtimeWord = value;
#else
                                        animation->runtimeWord = m_pState->blasterCharge > 0
                                            ? m_pState->blasterCharge : (m_pState->blasterCharge = 30);
#endif
                                        playSound(SOUND_ID_WEAPON_READY);
                                        break;
                                    }
                                    case TILE_ID_BLASTER_RIFLE:
                                    {
#if _SPANISH
                                        short &charge = m_pState->blasterRifleCharge;
                                        short value = charge;
                                        if (value <= 0) {
                                            charge = 10;
                                            value = m_pState->blasterRifleCharge;
                                        }
                                        animation->runtimeWord = value;
#else
                                        animation->runtimeWord = m_pState->blasterRifleCharge > 0
                                            ? m_pState->blasterRifleCharge : (m_pState->blasterRifleCharge = 10);
#endif
                                        playSound(SOUND_ID_WEAPON_READY);
                                        break;
                                    }
                                    case TILE_ID_ORANGE_KEY_CARD:
                                    {
#if _SPANISH
                                        short &charge = m_pState->legacyWeaponCharge1;
                                        short value = charge;
                                        if (value <= 0) {
                                            charge = 15;
                                            value = m_pState->legacyWeaponCharge1;
                                        }
                                        animation->runtimeWord = value;
#else
                                        animation->runtimeWord = m_pState->legacyWeaponCharge1 > 0
                                            ? m_pState->legacyWeaponCharge1 : (m_pState->legacyWeaponCharge1 = 15);
#endif
                                        break;
                                    }
                                    case TILE_ID_LEGACY_WEAPON_CASE:
                                    {
#if _SPANISH
                                        short &charge = m_pState->legacyWeaponCharge2;
                                        short value = charge;
                                        if (value <= 0) {
                                            charge = 15;
                                            value = m_pState->legacyWeaponCharge2;
                                        }
                                        animation->runtimeWord = value;
#else
                                        animation->runtimeWord = m_pState->legacyWeaponCharge2 > 0
                                            ? m_pState->legacyWeaponCharge2 : (m_pState->legacyWeaponCharge2 = 15);
#endif
                                        break;
                                    }
                                    }
                                }
                                if (resource == TILE_ID_THERMAL_DETONATOR)
                                {
                                    playSound(SOUND_ID_NO_GO);
                                    pDrag = NULL;
                                    steer = 0;
                                    drawInformation(NULL);
                                    return;
                                }
                                m_pState->weapon = animation;
                                m_pState->weaponFrame = i + 8;
                                found++;
                                pDrag = NULL;
                                steer = 0;
                                drawInformation(NULL);
                                break;
                            }
                        }
                    }
                    if (!found)
                    {
                        playSound(SOUND_ID_NO_GO);
                        pDrag = NULL;
                        steer = 0;
                        drawInformation(NULL);
                        m_pState->weapon = NULL;
                    }
                    drawWeapon(NULL);
                    drawWeaponCharge(NULL);
                    return;
                }
                playSound(SOUND_ID_NO_GO);
                pDrag = NULL;
                steer = 0;
                drawInformation(NULL);
                m_state768 = 0;
                return;
            }
            if (::PtInRect(&m_pState->statusRc, point))
            {
                if (pDrag->flags & TILE_FLAG_ITEM_HEALING)
                {
                    if (m_pState->status == 1 && m_pState->band == 1)
                    {
                        playSound(SOUND_ID_NO_GO);
                        steer = 0;
                        pDrag = NULL;
                        drawInformation(NULL);
                        return;
                    }
                    int amount;
                    switch (m_pState->findTile(pDrag))
                    {
                    case TILE_ID_REBEL_FIRST_AID_KIT:
                    case TILE_ID_IMPERIAL_FIRST_AID_KIT:
                        amount = 100;
                        break;
                    case TILE_ID_Q_RATIONS: amount = 25; break;
                    case TILE_ID_BACTA_FLUID:
                    case TILE_ID_CHAKROOT:
                    case TILE_ID_ICE_MUSHROOM:
                    case TILE_ID_MUSHROOM:
                    case TILE_ID_SCRUBROOT:
                        amount = 50; break;
                    default: amount = 0; break;
                    }
                    adjustStatus(amount);
                    playSound(SOUND_ID_ITEM_USE);
                    removeInventoryItem(pDrag);
                    steer = 0;
                    pDrag = NULL;
                    drawInformation(NULL);
                    return;
                }
                if (pDrag->flags & TILE_FLAG_ITEM_HARMFUL)
                {
                    // Unlike dropItem's actor use, the status-panel path applies -50.
                    adjustStatus(-50);
                    playSound(SOUND_ID_PLAYER_HURT);
                    removeInventoryItem(pDrag);
                    steer = 0;
                    return;
                }
                if (m_pState->findTile(pDrag) == TILE_ID_R2D2)
                    m_state772 = 1;
                else
                    m_state772 = 0;
            }
            else if (::PtInRect(&m_pState->mapBoxRc, point))
            {
                if (m_pState->findTile(pDrag) == TILE_ID_R2D2)
                    m_state776 = 1;
                else
                    m_state776 = 0;
            }
            else if (!::PtInRect(&m_pState->playRect, point))
                m_state780 = 1;
            else
            {
                redrawCell(m_pState->actorX / TILE_PIXEL_SIZE, m_pState->actorY / TILE_PIXEL_SIZE);
                present(NULL);
                steer = 0;
                m_state780 = 0;
            }
            dropItem(x, y, pDrag);
            pDrag = NULL;
            drawInformation(NULL);
            steer = 0;
        }
        break;
    case GAME_MODE_PICKUP:
        if (objDn != 0 && m_bBusy == 0)
        {
            objDn = 0;
            int x = (m_pState->viewport.left - m_pState->playRect.left + point.x) / TILE_PIXEL_SIZE;
            int y = (m_pState->viewport.top - m_pState->playRect.top + point.y) / TILE_PIXEL_SIZE;
            if (x == itemX && itemY == y && pickupTileId >= 0)
            {
                activateTile((Tile *)m_pState->resources[pickupTileId]);
                if (m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].rewardTileId >= 0 &&
                    m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].rewardTileId ==
                        pickupTileId)
                    m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].rewardComplete = 1;
                if (pickupHotspot != NULL)
                {
                    pickupHotspot->enabled = 0;
                    m_pState->activeZone->setCell(itemX, itemY, 1, -1);
                }
                drawCell(x, y, -1);
                present(NULL);
                m_pState->mode = GAME_MODE_IDLE;
                steer = 0;
            }
        }
        break;
    }
    Default();
}
#undef LB_CELL

// Native extent 1246 equals the original; byte identity is measured separately.
void CDeskcppView::prepareDragImage(int restoreOnly)
{
    ::SetCursor(NULL);
    CDC *dc = GetDC();
    if (dc == NULL)
        return;
    CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);

    CBitmap *bitmap;
    int bitsPixel;
    CDC memDC;
    // Preserve the original incomplete cleanup on these failure paths.
    if (!memDC.CreateCompatibleDC(NULL))
        return;

    TRY {
        bitmap = new CBitmap;
    } CATCH_ALL(e) {
        AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
        AfxAbort();
    } END_CATCH_ALL

    if (!bitmap->Attach(::CreateBitmap(TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, 1,
            bitsPixel = memDC.GetDeviceCaps(BITSPIXEL), NULL)))
        return;
#ifdef _DEBUG
    if (bitsPixel != 1 && bitsPixel != 4 && bitsPixel != 8 &&
        bitsPixel != 16 && bitsPixel != 24 && bitsPixel != 32)
        TRACE1("prepareDragImage: unusual display depth %d\n", bitsPixel);
#endif
    CBitmap *oldBitmap = memDC.SelectObject(bitmap);

    if (m_nDragX >= 0 && m_nDragY >= 0 &&
        m_nDragX < 0x1FD && m_nDragY < 0x13A)
    {
        char *back = pBack;
        int bytesPerPixel = bitsPixel / BITS_PER_BYTE;
        bitmap->SetBitmapBits(bytesPerPixel * TILE_PIXEL_COUNT_LONG, back);
        ::BitBlt(dc->m_hDC, m_nDragX, m_nDragY, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE,
            memDC.m_hDC, 0, 0, SRCCOPY);
    }
    m_nDragX = m_mouse.x - TILE_PIXEL_SIZE / 2;
    m_nDragY = m_mouse.y - TILE_PIXEL_SIZE / 2;

    if (restoreOnly == 0 && pDrag != NULL)
    {
        int left = m_mouse.x - TILE_PIXEL_SIZE / 2;
        if (left < 0)
            left = 0;
        int top = m_mouse.y - TILE_PIXEL_SIZE / 2;
        if (top < 0)
            top = 0;
        if (m_nDragX >= 0 && m_nDragY >= 0 &&
            m_nDragX < 0x1FD && m_nDragY < 0x13A)
        {
            if (bitsPixel <= 8)
            {
                GameBitmapSurface **icon = &pIcon;
                (*icon)->setColors(0, DIB_COLOR_COUNT, m_pState->colors);
                ::BitBlt(memDC.m_hDC, 0, 0, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, dc->m_hDC, left, top, SRCCOPY);
                unsigned char *pixels = (*icon)->dibPixels();
                int bytesPerPixel = bitsPixel / BITS_PER_BYTE;
                int size = bytesPerPixel * TILE_PIXEL_COUNT;
                bitmap->GetBitmapBits(size, pixels);
                memcpy(pBack, (*icon)->dibPixels(), size);
                (*icon)->copyTransparent(pDrag->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, 0, 0, 0);
                bitmap->SetBitmapBits(bytesPerPixel * TILE_PIXEL_COUNT_LONG, (*icon)->dibPixels());
            }
            else if (pScrn != NULL)
            {
                ::BitBlt(memDC.m_hDC, 0, 0, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, dc->m_hDC, left, top, SRCCOPY);
                ::GetBitmapBits((HBITMAP)bitmap->m_hObject, bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT_LONG, pScrn);
                int size = bitsPixel / BITS_PER_BYTE * TILE_PIXEL_COUNT;
                memcpy(pBack, pScrn, size);
                int index = 0;
                for (int y = 0; y < TILE_PIXEL_SIZE; ++y)
                {
                    for (int x = 0; x < TILE_PIXEL_SIZE; ++x)
                    {
                        BYTE color = pDrag->pixels[index++];
                        if (color != 0)
                        {
                            PALETTEENTRY entry;
                            m_pState->palette->GetPaletteEntries(color, 1, &entry);
                            memDC.SetPixel(x, y, RGB(entry.peRed, entry.peGreen, entry.peBlue));
                        }
                    }
                }
            }
            ::BitBlt(dc->m_hDC, left, top, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, memDC.m_hDC, 0, 0, SRCCOPY);
        }
    }
    memDC.SelectObject(oldBitmap);
    dc->SelectPalette(oldPalette, FALSE);
    ReleaseDC(dc);
    delete bitmap;
}

BOOL CDeskcppView::OnSetCursor(CWnd *window, UINT hitTest, UINT message)
{
    RECT bounds;
    if (curOn == 0) {
        Default();
        return TRUE;
    }
    if ((hitTest == HTNOWHERE || hitTest == (UINT)HTERROR) && bDrag != 0)
        return FALSE;

    if (m_pState->actorGuard != 0 || mapOn != 0 ||
        m_pState->mode == GAME_MODE_DIALOG || m_pState->mode == GAME_MODE_SCREEN) {
        ::SetCursor(m_hCursors[CURSOR_ARROW]);
        return TRUE;
    }
    if (m_pState->mode == GAME_MODE_PICKUP) {
        ::SetCursor(m_hCursors[CURSOR_PICKUP]);
        return TRUE;
    }
    if (m_pState->mode == GAME_MODE_ZONE_TRANSITION) {
        ::SetCursor(NULL);
        return TRUE;
    }
    if (hitTest != HTCLIENT && steer == 0) {
        if (bDrag == 1) {
            bDrag = 0;
            prepareDragImage(0);
            prepareDragImage(1);
            iDrag = -1;
            drawInformation(NULL);
            ::SetCursor(m_hCursors[CURSOR_ARROW]);
            if (m_pState->mode == GAME_MODE_DRAGGING) {
                m_pState->mode = GAME_MODE_IDLE;
                return TRUE;
            }
        }
        goto done;
    }
    if (bDrag == 1) {
        if ((m_mouse.x > 474 && m_mouse.y < 240) ||
            m_mouse.y <= 14 || m_mouse.x <= 14 ||
            m_mouse.y >= 292 || m_mouse.x >= 506) {
            bDrag = 0;
            prepareDragImage(0);
            prepareDragImage(1);
            iDrag = -1;
            drawInformation(NULL);
            ::SetCursor(m_hCursors[CURSOR_ARROW]);
            if (m_pState->mode == GAME_MODE_DRAGGING)
                m_pState->mode = GAME_MODE_IDLE;
            return TRUE;
        } else {
            prepareDragImage(0);
            ::SetCursor(NULL);
        }
        return TRUE;
    }
    if (kbCtl == 1) {
        ::SetCursor(NULL);
        return TRUE;
    }
    bounds.left = m_pState->playRect.left - 12;
    bounds.right = m_pState->playRect.right + 12;
    bounds.top = m_pState->playRect.top - 12;
    bounds.bottom = m_pState->playRect.bottom + 12;
    if (::PtInRect(&bounds, m_mouse) || steer != 0) {
        if (moveX == -1 && moveY == -1)
            ::SetCursor(m_hCursors[CURSOR_MOVE_NORTHWEST]);
        else if (moveX == -1 && moveY == 0)
            ::SetCursor(m_hCursors[CURSOR_MOVE_WEST]);
        else if (moveX == -1 && moveY == 1)
            ::SetCursor(m_hCursors[CURSOR_MOVE_SOUTHWEST]);
        else if (moveX == 0 && moveY == -1)
            ::SetCursor(m_hCursors[CURSOR_MOVE_NORTH]);
        else if (moveX == 0 && moveY == 1)
            ::SetCursor(m_hCursors[CURSOR_MOVE_SOUTH]);
        else if (moveX == 1 && moveY == -1)
            ::SetCursor(m_hCursors[CURSOR_MOVE_NORTHEAST]);
        else if (moveX == 1 && moveY == 1)
            ::SetCursor(m_hCursors[CURSOR_MOVE_SOUTHEAST]);
        else if (moveX == 1 && moveY == 0)
            ::SetCursor(m_hCursors[CURSOR_MOVE_EAST]);
        else
            ::SetCursor(m_hCursors[CURSOR_MOVE_NEUTRAL]);
        if (m_pState->actorAnim != NULL) {
            if (m_pState->mode == GAME_MODE_WALKING) {
                m_pState->heroFrame = (Tile *)m_pState->actorAnim
                    ->selectDirectionFrame(moveX, moveY,
                        &m_pState->resources, walkF);
                return TRUE;
            } else {
                m_pState->heroFrame = (Tile *)m_pState->actorAnim
                    ->selectBaseFrame(moveX, moveY, &m_pState->resources);
            }
        }
    } else {
        if (bDrag == 1)
            prepareDragImage(1);
        ::SetCursor(m_hCursors[CURSOR_ARROW]);
        return TRUE;
    }
done:
    return TRUE;
}

void CDeskcppView::OnMouseMove(UINT flags, CPoint point)
{
    RECT inner;
    RECT actor;
    RECT outer;
    int x;
    int margin;
    int edgeCount;
    int y;
    RECT viewport;
    RECT region;

    m_mouse = point;
    keyDn = 0;
    m_nMoveKey = -1;
    if (kbCtl == 1 && m_pState->mode == GAME_MODE_WALKING)
        m_pState->mode = GAME_MODE_IDLE;
    kbCtl = 0;

    if (!::PtInRect(&m_pState->playRect, m_mouse) &&
        steer == 0)
    {
        steer = 0;
        Default();
        return;
    }

    if (flags & MK_LBUTTON)
        steer = 1;
    else
        steer = 0;

    if (flags & MK_SHIFT)
        shift = 1;
    else
        shift = 0;

    x = m_mouse.x;
    y = m_mouse.y;
    viewport = m_pState->viewport;
    region = m_pState->playRect;
    moveX = moveY = 0;
    margin = 16;
    edgeCount = 0;

    if (x < region.left + margin)
    {
        ++edgeCount;
        moveX = -1;
    }
    else if (x > region.right - margin)
    {
        ++edgeCount;
        moveX = 1;
    }

    if (y < region.top + margin)
    {
        ++edgeCount;
        moveY = -1;
    }
    else if (y > region.bottom - margin)
    {
        ++edgeCount;
        moveY = 1;
    }

    if (!edgeCount)
    {
        actor.left = m_pState->actorX - viewport.left + region.left;
        actor.top = m_pState->actorY - viewport.top + region.top;
        actor.right = actor.left + TILE_PIXEL_SIZE;
        actor.bottom = actor.top + TILE_PIXEL_SIZE;

        inner.left = actor.left + 4;
        inner.right = actor.right - 4;
        inner.top = actor.top + 4;
        inner.bottom = actor.bottom - 4;

        outer.left = actor.left - 8;
        outer.right = actor.right + 8;
        outer.top = actor.top - 8;
        outer.bottom = actor.bottom + 8;

        if (::PtInRect(&outer, m_mouse))
        {
            if (!::PtInRect(&inner, m_mouse))
            {
                if (::PtInRect(&actor, m_mouse))
                {
                    if (x < inner.left && y < inner.top)
                    {
                        moveX = -1;
                        moveY = -1;
                    }
                    else if (x < inner.left && y > inner.bottom)
                    {
                        moveX = -1;
                        moveY = 1;
                    }
                    else if (x > inner.right && y < inner.top)
                    {
                        moveX = 1;
                        moveY = -1;
                    }
                    else if (x > inner.right && y > inner.bottom)
                    {
                        moveX = 1;
                        moveY = 1;
                    }
                    else if (x < inner.left)
                        moveX = -1;
                    else if (x > inner.right)
                        moveX = 1;
                    else if (y < inner.top)
                        moveY = -1;
                    else if (y > inner.bottom)
                        moveY = 1;
                }
                else
                {
                    if (x < actor.left && y < actor.top)
                    {
                        moveY = -1;
                        moveX = -1;
                    }
                    else if (x < actor.left && y > actor.bottom)
                    {
                        moveX = -1;
                        moveY = 1;
                    }
                    else if (x > actor.right && y < actor.top)
                    {
                        moveX = 1;
                        moveY = -1;
                    }
                    else if (x > actor.right && y > actor.bottom)
                    {
                        moveY = 1;
                        moveX = 1;
                    }
                    else if (x < actor.left)
                        moveX = -1;
                    else if (x > actor.right)
                        moveX = 1;
                    else if (y < actor.top)
                        moveY = -1;
                    else if (y > actor.bottom)
                        moveY = 1;
                }
            }
        }
        else
        {
            if (x < outer.left && y < outer.top)
            {
                moveX = -1;
                moveY = -1;
            }
            else if (x < outer.left && y > outer.bottom)
            {
                moveX = -1;
                moveY = 1;
            }
            else if (x > outer.right && y < outer.top)
            {
                moveX = 1;
                moveY = -1;
            }
            else if (x > outer.right && y > outer.bottom)
            {
                moveX = 1;
                moveY = 1;
            }
            else if (x < outer.left)
                moveX = -1;
            else if (x > outer.right)
                moveX = 1;
            else if (y < outer.top)
                moveY = -1;
            else if (y > outer.bottom)
                moveY = 1;
        }
    }
}

BOOL CDeskcppView::OnEraseBkgnd(CDC *dc)
{
    CBrush brush(::GetSysColor(COLOR_BTNFACE));
    CBrush *oldBrush = dc->SelectObject(&brush);
    CRect rect;

    dc->GetClipBox(&rect);
    dc->PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATCOPY);
    dc->SelectObject(oldBrush);
    return TRUE;
}

// Yoda's original music member is empty, unlike Indy's MCI implementation.
void CDeskcppView::playMusic()
{
}

void CDeskcppView::flushSound()
{
    if (m_hWaveMix)
        WaveMixFlushChannel(m_hWaveMix, 0, 1);
}

void CDeskcppView::OnRButtonDown(UINT flags, CPoint point)
{
    switch (m_pState->mode)
    {
    case GAME_MODE_IDLE:
        if (m_pState->weapon == NULL)
            return;

        if (moveX != 0 && moveY != 0)
        {
            if ((moveX < 0 && moveY < 0) ||
                (moveX == 1 && moveY < 0))
            {
                atkDx = 0;
                atkDy = -1;
            }
            else if (moveX < 0 && moveY == 1)
            {
                atkDx = -1;
                atkDy = 0;
            }
            else if (moveX == 1 && moveY == 1)
            {
                atkDx = 1;
                atkDy = 0;
            }
        }
        else
        {
            atkDx = moveX;
            atkDy = moveY;
        }

        if (atkDx != 0)
        {
            if (atkDx < 0)
            {
                if (m_pState->actorX < TILE_PIXEL_SIZE)
                    return;
            }
            else if (atkDx > 0)
            {
                if ((m_pState->activeZone->width - 2) * TILE_PIXEL_SIZE < m_pState->actorX)
                    return;
            }
            aStep = 0;
            aMark = 1;
            m_pState->mode = GAME_MODE_ATTACKING;
            break;
        }
        else
        {
            if (atkDy == 0)
                return;
            if (atkDy < 0)
            {
                if (m_pState->actorY < TILE_PIXEL_SIZE)
                    return;
            }
            else if (atkDy > 0)
            {
                if ((m_pState->activeZone->height - 2) * TILE_PIXEL_SIZE < m_pState->actorY)
                    return;
            }
            aStep = 0;
            aMark = 1;
            m_pState->mode = GAME_MODE_ATTACKING;
            break;
        }

    case GAME_MODE_SCREEN:
        if (m_pState->transition != 4)
            return;
        m_pState->activeZone = pZone;
        mapOn = 0;
        m_pState->redrawZone();
        m_pState->hideHero = 0;
        m_pState->updateViewport();
        m_pState->mode = GAME_MODE_IDLE;
        present(NULL);
        steer = 0;
        mapGo = 0;
        break;
    }
}

void CDeskcppView::redrawActorCell()
{
    // The original multiplies pixel coordinates again instead of dividing.
    int x = m_pState->actorX * TILE_PIXEL_SIZE;
    int y = m_pState->actorY * TILE_PIXEL_SIZE;

    redrawCell(x, y);
}

// Primary4636 excludes compiler tables/alignment; native extent/placement
// differences remain measured source-first defects, not additional credit.
#define MOVE_FRAME() \
    m_pState->heroFrame = (Tile *)m_pState->actorAnim->selectDirectionFrame( \
        moveX, moveY, &m_pState->resources, walkF)
void CDeskcppView::moveActor(int dx, int dy)
{
    int actorX, actorY, x, y, stepX = dx, pushMode;
    int actions, classification, objectHandled;
    int tileId, nextTile;
    short animationId;
    Tile *tile;
    ZoneHotspot *object;
    ZoneHotspot *cellObject;
    ActorAnimation *animation;
    InventoryEntry *item;
    CDC *dc;
    CPalette *oldPalette;
    int stepY = dy;

    if (inMov || m_state740)
        return;
    inMov = 1;
    m_bBusy = 1;
    if (m_pState->mode == GAME_MODE_ZONE_TRANSITION || m_pState->mode == GAME_MODE_SCRIPT) {
        m_bBusy = 0;
        inMov = 0;
        return;
    }
    if (exits == 1) {
        enableZoneHotspots();
        exits = 0;
    }
    actorX = m_pState->actorX / TILE_PIXEL_SIZE;
    actorY = m_pState->actorY / TILE_PIXEL_SIZE;

retry:
    x = actorX + stepX;
    y = actorY + stepY;
    pushMode = 0;
    if (m_pState->ignoreCollisions)
        goto noClip;
    if (shift) {
        if (dx && dy)
            pushMode = 0;
        else
            pushMode = 1;
    }
    processCellObjects();
    if (!stepX && !stepY) {
        refreshActorFrame();
        m_bBusy = 0;
        inMov = 0;
        return;
    }
    if (!m_pState->hideHero)
        redrawCell(actorX, actorY);
    // Source-form hypothesis (round ma-1): the target row is recomputed as
    // in Indy's VMOVE cell() call (a CSE copy of y; same code).
    tileId = m_pState->activeZone->cell(x, actorY + stepY, 1);
    if (tileId == -1)
        goto emptyCell;
    tile = (Tile *)m_pState->resourceAt(tileId);
    if (!tile)
        goto end;
    m_pState->redrawActor();
    actions = m_pState->activeZone->evaluateActions(
        2, actorX, actorY, stepX, stepY, 0, NULL, m_pState, this);
    if (m_pState->activeZone->type == 6
            || m_pState->activeZone->type == 7
            || m_pState->activeZone->type == 11) {
        if (tryExit() == 1)
            goto end;
    }
    if (!(actions & ACTION_RESULT_BUMP_HANDLED_MASK)) {
        if (tile->flags & TILE_FLAG_CHARACTER) {
            if (tile->flags & TILE_FLAG_CHARACTER_ENEMY) {
                animationId = findEntityId(actorX + stepX, stepY + actorY);
                if (animationId < 0)
                    goto end;
                animation = (ActorAnimation *)m_pState->animations.GetAt(animationId);
                if (!animation || animation->damage < 0)
                    goto end;
                playSound(SOUND_ID_PLAYER_HURT);
                adjustStatus(-animation->damage);
            } else {
                m_pState->activeUse = 1;
                m_pState->selectedResource = tile;
                interactAt(actorX, actorY, stepX, stepY);
            }
            goto end;
        }
        if (pushMode && (tile->flags & TILE_FLAG_DRAGGABLE)) {
            int nextX = x + dx;
            int nextY = y + dy;
            int nextTile = m_pState->activeZone->cell(nextX, nextY, 1);
            if (nextTile >= 0)
                goto end;
            int floorTile = m_pState->activeZone->cell(nextX, nextY, 0);
            if (floorTile < 0)
                goto end;
            m_pState->activeZone->setCell(x, y, 1, -1);
            redrawCell(x, y);
            redrawCell(actorX, actorY);
            m_pState->activeZone->setCell(nextX, nextY, 1, tileId);
            redrawCell(nextX, nextY);
            playSound(SOUND_ID_PUSH);
            processCellObjects();
            ZoneHotspot *pushedObject = m_pState->activeZone->findEnabledHotspot(x, y);
            if (!pushedObject || pushedObject->type == ZOBJ_ITEM_LOCK) {
                m_pState->actorX = x * TILE_PIXEL_SIZE;
                m_pState->actorY = y * TILE_PIXEL_SIZE;
            }
            MOVE_FRAME();
            m_pState->redrawActor();
            m_pState->updateViewport();
            present(NULL);
            goto end;
        }
        if (pushMode)
            goto end;
        objectHandled = 0;
        object = m_pState->activeZone->findEnabledHotspot(x, y);
        if (object && !(tile->flags & TILE_FLAG_OBJECT)) {
            switch (object->type) {
            case ZOBJ_QUEST_ITEM:
            case ZOBJ_QUEST_WEAPON:
            case ZOBJ_MAP_ITEM:
            case ZOBJ_ITEM:
            case ZOBJ_WEAPON:
            case ZOBJ_BONUS_ITEM:
                MOVE_FRAME();
                m_pState->redrawActor();
                if (object->param >= 0) {
                    itemX = x;
                    itemY = y;
                    m_pState->activeZone->setCell(x, y, 1, -1);
                    redrawCell(x, y);
                    objectHandled = 1;
                    pickupTileId = object->param;
                    pickupHotspot = object;
                    nStep = 0;
                    m_state148 = 0;
                    m_pState->mode = GAME_MODE_PICKUP;
                    steer = 0;
                }
                present(NULL);
                break;
            }
        }
        if (objectHandled || (actions & ACTION_RESULT_ACTOR_MOVED))
            goto end;
        switch (m_pState->activeZone->detour(
                actorX, actorY, stepX, stepY, &m_pState->resources, 0)) {
        case 0:
            refreshActorFrame();
            goto end;
        case 1:
            m_pState->actorX = x * TILE_PIXEL_SIZE;
            m_pState->actorY = y * TILE_PIXEL_SIZE;
            MOVE_FRAME();
            goto drawAndPresent;
        case 2:
            ++stepX;
            goto retry;
        case 3:
            --stepX;
            goto retry;
        case 4:
            ++stepY;
            goto retry;
        case 5:
            --stepY;
            goto retry;
        default:
            refreshActorFrame();
            goto end;
        }
    }
    if ((actions & ACTION_RESULT_SPEECH) && !(actions & ACTION_RESULT_MODE_CHANGE_MASK)) {
        m_pState->mode = GAME_MODE_IDLE;
        steer = 0;
        // The original returns here without clearing the busy flag.
        if (m_state364 == 0) {
            m_state360 = 1;
            inMov = 1;
            return;
        }
        m_state360 = 1;
        inMov = 0;
        return;
    }
    if (m_pState->mode == GAME_MODE_WALKING)
        m_pState->mode = GAME_MODE_IDLE;
    m_pState->redrawActor();
    present(NULL);
    goto end;

noClip:
    if (m_pState->activeZone->classify(x, y) == 0) {
        if (!m_pState->hideHero)
            redrawCell(actorX, actorY);
        m_pState->actorX = x * TILE_PIXEL_SIZE;
        m_pState->actorY = y * TILE_PIXEL_SIZE;
        m_pState->updateViewport();
        // Source-form hypothesis (round ma-1): Indy's VMOVE writes this tail
        // out; the compiler cross-jumps it into the shared one (same code).
        m_pState->redrawActor();
        present(NULL);
        goto end;
    }
    if (!m_pState->hideHero)
        redrawCell(actorX, actorY);
    refreshActorFrame();
    goto end;

emptyCell:
    classification = m_pState->activeZone->classify(x, y);
    if (classification > 0) {
        switch (classification) {
        case 1:
            playSound(SOUND_ID_NO_GO);
            goto drawAndPresent;
        case 2: {
            int nextX = m_pState->mapColumn;
            int nextY = m_pState->mapRow - 1;
            int zoneIndex = m_pState->mapZoneAt(nextX, nextY);
            if (zoneIndex >= 0) {
                Zone *nextZone = m_pState->zoneAtIndex(zoneIndex);
                int edgeTile = nextZone->cell(x, nextZone->height - 1, 1);
                if (edgeTile == -1) {
                    nStep = 0;
                    m_pState->activeZone = nextZone;
                    m_pState->redrawZone();
                    MOVE_FRAME();
                    m_pState->redrawActor();
                    m_pState->actorX = x * TILE_PIXEL_SIZE;
                    m_pState->actorY = (nextZone->height - 1) * TILE_PIXEL_SIZE;
                    m_pState->updateViewport();
                    m_pState->scrollX = 0;
                    m_pState->scrollDY = -1;
                    m_pState->mode = GAME_MODE_ZONE_TRANSITION;
                    m_pState->transition = 5;
                    m_pState->mapColumn = nextX;
                    m_pState->mapRow = nextY;
                    if (!kbCtl) {
                        m_pState->unusedMoveStateA = m_pState->unusedMoveStateB = 0;
                        moveX = moveY = m_pState->unusedMoveStateA;
                    }
                    animateTransition();
                } else {
                    playSound(SOUND_ID_NO_GO);
                }
            } else {
                playSound(SOUND_ID_NO_GO);
            }
            goto end;
        }
        case 3: {
            int nextX = m_pState->mapColumn;
            int nextY = m_pState->mapRow + 1;
            int zoneIndex = m_pState->mapZoneAt(nextX, nextY);
            if (zoneIndex >= 0) {
                Zone *nextZone = m_pState->zoneAtIndex(zoneIndex);
                int edgeTile = nextZone->cell(x, 0, 1);
                if (edgeTile == -1) {
                    nStep = 0;
                    m_pState->activeZone = nextZone;
                    m_pState->redrawZone();
                    MOVE_FRAME();
                    m_pState->redrawActor();
                    m_pState->actorX = x * TILE_PIXEL_SIZE;
                    m_pState->actorY = 0;
                    m_pState->updateViewport();
                    m_pState->scrollX = 0;
                    m_pState->scrollDY = 1;
                    m_pState->mode = GAME_MODE_ZONE_TRANSITION;
                    m_pState->transition = 5;
                    m_pState->mapColumn = nextX;
                    m_pState->mapRow = nextY;
                    if (!kbCtl) {
                        m_pState->unusedMoveStateA = m_pState->unusedMoveStateB = 0;
                        moveX = moveY = m_pState->unusedMoveStateA;
                    }
                    animateTransition();
                } else {
                    playSound(SOUND_ID_NO_GO);
                }
            } else {
                playSound(SOUND_ID_NO_GO);
            }
            goto end;
        }
        case 4: {
            int nextX = m_pState->mapColumn - 1;
            int nextY = m_pState->mapRow;
            int zoneIndex = m_pState->mapZoneAt(nextX, nextY);
            if (zoneIndex >= 0) {
                Zone *nextZone = m_pState->zoneAtIndex(zoneIndex);
                int edgeTile = nextZone->cell(nextZone->width - 1, y, 1);
                if (edgeTile == -1) {
                    nStep = 0;
                    m_pState->activeZone = nextZone;
                    m_pState->redrawZone();
                    MOVE_FRAME();
                    m_pState->redrawActor();
                    m_pState->actorX = (nextZone->width - 1) * TILE_PIXEL_SIZE;
                    m_pState->actorY = y * TILE_PIXEL_SIZE;
                    m_pState->updateViewport();
                    m_pState->scrollX = -1;
                    m_pState->scrollDY = 0;
                    m_pState->mode = GAME_MODE_ZONE_TRANSITION;
                    m_pState->transition = 5;
                    m_pState->mapColumn = nextX;
                    m_pState->mapRow = nextY;
                    if (!kbCtl) {
                        m_pState->unusedMoveStateA = m_pState->unusedMoveStateB = 0;
                        moveX = moveY = m_pState->unusedMoveStateA;
                    }
                    animateTransition();
                    m_pState->scrollX = 0;
                } else {
                    playSound(SOUND_ID_NO_GO);
                }
            } else {
                playSound(SOUND_ID_NO_GO);
            }
            goto end;
        }
        case 5: {
            int nextX = m_pState->mapColumn + 1;
            int nextY = m_pState->mapRow;
            int zoneIndex = m_pState->mapZoneAt(nextX, nextY);
            if (zoneIndex >= 0) {
                Zone *nextZone = m_pState->zoneAtIndex(zoneIndex);
                int edgeTile = nextZone->cell(0, y, 1);
                if (edgeTile == -1) {
                    nStep = 0;
                    m_pState->activeZone = nextZone;
                    m_pState->redrawZone();
                    MOVE_FRAME();
                    m_pState->redrawActor();
                    m_pState->actorX = 0;
                    m_pState->actorY = y * TILE_PIXEL_SIZE;
                    m_pState->updateViewport();
                    m_pState->scrollX = 1;
                    m_pState->scrollDY = 0;
                    m_pState->mode = GAME_MODE_ZONE_TRANSITION;
                    m_pState->transition = 5;
                    m_pState->mapColumn = nextX;
                    m_pState->mapRow = nextY;
                    if (!kbCtl) {
                        m_pState->unusedMoveStateA = m_pState->unusedMoveStateB = 0;
                        moveX = moveY = m_pState->unusedMoveStateA;
                    }
                    animateTransition();
                } else {
                    playSound(SOUND_ID_NO_GO);
                }
            } else {
                playSound(SOUND_ID_NO_GO);
            }
            goto end;
        }
        default:
            goto end;
        }
    }

    cellObject = m_pState->activeZone->findEnabledHotspot(x, y);
    if (!cellObject || cellObject->type == ZOBJ_ITEM_LOCK)
        goto ordinaryMovement;
    switch (cellObject->type) {
    case ZOBJ_QUEST_ITEM:
    case ZOBJ_QUEST_WEAPON:
    case ZOBJ_MAP_ITEM:
    case ZOBJ_ITEM:
    case ZOBJ_WEAPON:
    case ZOBJ_BONUS_ITEM:
        MOVE_FRAME();
        m_pState->redrawActor();
        present(NULL);
        if (cellObject->param >= 0) {
            itemX = x;
            itemY = y;
            pickupTileId = cellObject->param;
            pickupHotspot = cellObject;
            nStep = 0;
            m_state148 = 0;
            m_pState->mode = GAME_MODE_PICKUP;
            steer = 0;
        }
        goto end;
    case ZOBJ_VEHICLE_TO:
    case ZOBJ_VEHICLE_BACK:
        m_pState->actorX = x * TILE_PIXEL_SIZE;
        m_pState->actorY = y * TILE_PIXEL_SIZE;
        MOVE_FRAME();
        m_pState->redrawActor();
        m_pState->updateViewport();
        present(NULL);
        useExit(cellObject);
        goto end;
    case ZOBJ_DOOR_IN:
    case ZOBJ_DOOR_OUT:
        m_pState->actorX = x * TILE_PIXEL_SIZE;
        m_pState->actorY = y * TILE_PIXEL_SIZE;
        MOVE_FRAME();
        m_pState->redrawActor();
        m_pState->updateViewport();
        present(NULL);
        usePortal(cellObject);
        goto end;
    case ZOBJ_ITEM_LOCK:
        m_pState->actorX = x * TILE_PIXEL_SIZE;
        m_pState->actorY = y * TILE_PIXEL_SIZE;
        MOVE_FRAME();
        m_pState->redrawActor();
        m_pState->updateViewport();
        goto presentOnly;
    case ZOBJ_MAP_TRAVEL:
        m_pState->actorX = x * TILE_PIXEL_SIZE;
        m_pState->actorY = y * TILE_PIXEL_SIZE;
        MOVE_FRAME();
        m_pState->updateViewport();
        m_pState->redrawActor();
        present(NULL);
        if (m_pState->inventory.GetSize() > 0) {
            item = (InventoryEntry *)m_pState->inventory.GetAt(0);
            if (!item || item->tile == m_pState->resources.GetAt(TILE_ID_LOCATOR)) {
                mapGo = 1;
                playSound(SOUND_ID_TRANSPORT);
                dc = CDC::FromHandle(::GetDC(m_hWnd));
                oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
                pZone = m_pState->activeZone;
                mapOn = 1;
                m_pState->drawOverview(dc, m_state148, mapGo);
                dc->SelectPalette(oldPalette, FALSE);
                ::ReleaseDC(m_hWnd, dc->m_hDC);
                steer = 0;
                m_pState->mode = GAME_MODE_SCREEN;
                m_pState->transition = SCREEN_KIND_OVERVIEW;
            }
        }
        goto end;
    case ZOBJ_XWING_FROM_DAGOBAH:
    case ZOBJ_XWING_TO_DAGOBAH:
        m_pState->actorX = x * TILE_PIXEL_SIZE;
        m_pState->actorY = y * TILE_PIXEL_SIZE;
        MOVE_FRAME();
        m_pState->redrawActor();
        m_pState->updateViewport();
        goto presentOnly;
    default:
        goto end;
    }

ordinaryMovement:
    m_pState->actorX = x * TILE_PIXEL_SIZE;
    m_pState->actorY = y * TILE_PIXEL_SIZE;
    MOVE_FRAME();
    m_pState->redrawActor();
    m_pState->updateViewport();
    if (pushMode) {
        int pullX = -dx;
        int pullY = -dy;
        int nextY = actorY + pullY;
        int nextX = pullX + actorX;
        nextTile = m_pState->activeZone->cell(nextX, nextY, 1);
        tileId = m_pState->activeZone->cell(actorX, actorY, 1);
        if (nextTile >= 0 && tileId < 0
                && (((Tile *)m_pState->resourceAt(nextTile))->flags & TILE_FLAG_DRAGGABLE)) {
            m_pState->activeZone->setCell(nextX, nextY, 1, -1);
            m_pState->activeZone->setCell(actorX, actorY, 1, nextTile);
            playSound(SOUND_ID_PUSH);
            redrawCell(pullX + actorX, actorY + pullY);
            redrawCell(actorX, actorY);
        }
    }
    goto presentOnly;

drawAndPresent:
    m_pState->redrawActor();
presentOnly:
    present(NULL);
end:
    m_pState->unusedMoveStateA = m_pState->unusedMoveStateB = 0;
    if (!kbCtl)
        moveX = moveY = 0;
    if (!kbCtl) {
        if (shift)
            OnMouseMove(MK_LBUTTON | MK_SHIFT, m_mouse);
        else
            OnMouseMove(MK_LBUTTON, m_mouse);
    }
    OnSetCursor(this, HTCLIENT, 0);
    m_bBusy = 0;
    inMov = 0;
}
#undef MOVE_FRAME

void CDeskcppView::refreshActorFrame()
{
    CDeskcppDoc *state = m_pState;
    m_bBusy = 1;
    state->heroFrame = (Tile *)state->actorAnim->selectBaseFrame(
        moveX, moveY, &state->resources);
    m_pState->redrawActor();
    present(NULL);
    m_bBusy = 0;
}

void CDeskcppView::OnKeyDown(UINT keyCode, UINT repeatCount, UINT flags)
{
    int movementKey = 0;
    int keyState = GetAsyncKeyState(VK_SHIFT);
    if (keyState & KEY_STATE_DOWN_MASK)
        shift = 1;
    else
        shift = 0;
    switch (keyCode)
    {
    case VK_SPACE:
    case VK_INSERT:
        if (m_pState->mode == GAME_MODE_IDLE)
        {
            if (m_pState->weapon == NULL)
                break;
            if (moveX != 0 && moveY != 0)
            {
                if ((moveX < 0 && moveY < 0) ||
                    (moveX == 1 && moveY < 0))
                {
                    atkDx = 0;
                    atkDy = -1;
                }
                else if (moveX < 0 && moveY == 1)
                {
                    atkDx = -1;
                    atkDy = 0;
                }
                else if (moveX == 1 && moveY == 1)
                {
                    atkDx = 1;
                    atkDy = 0;
                }
            }
            else
            {
                atkDx = moveX;
                atkDy = moveY;
            }
            if (atkDx != 0)
            {
                if (atkDx < 0)
                {
                    if (m_pState->actorX < TILE_PIXEL_SIZE)
                        break;
                }
                else if (atkDx > 0)
                {
                    if ((m_pState->activeZone->width - 2) * TILE_PIXEL_SIZE < m_pState->actorX)
                        break;
                }
                aStep = 0;
                aMark = 1;
                m_pState->mode = GAME_MODE_ATTACKING;
            }
            else if (atkDy != 0)
            {
                if (atkDy < 0)
                {
                    if (m_pState->actorY < TILE_PIXEL_SIZE)
                        break;
                }
                else if (atkDy > 0)
                {
                    if ((m_pState->activeZone->height - 2) * TILE_PIXEL_SIZE < m_pState->actorY)
                        break;
                }
                aStep = 0;
                aMark = 1;
                m_pState->mode = GAME_MODE_ATTACKING;
            }
        }
        else if (m_pState->mode == GAME_MODE_PICKUP)
        {
            if (pickupTileId >= 0 && m_bBusy == 0)
            {
                activateTile((Tile *)m_pState->resources[pickupTileId]);
                if (m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].rewardTileId >= 0 &&
                    m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].rewardTileId ==
                        pickupTileId)
                    m_pState->worldCells[m_pState->mapRow][m_pState->mapColumn].rewardComplete = 1;
                if (pickupHotspot != NULL)
                {
                    pickupHotspot->enabled = 0;
                    m_pState->activeZone->setCell(itemX, itemY, 1, -1);
                }
                drawCell(itemX, itemY, -1);
                present(NULL);
                m_pState->mode = GAME_MODE_IDLE;
                steer = 0;
            }
        }
        break;
    case VK_PRIOR: case VK_NEXT: case VK_END: case VK_HOME:
    case VK_LEFT: case VK_UP: case VK_RIGHT: case VK_DOWN:
        m_nMoveKey = keyCode;
        kbCtl = 1;
        movementKey = 1;
        break;
    case 'L':
        if (m_bLKeyLatched != FALSE)
            break;
        m_bLKeyLatched = TRUE;
        if (m_pState->mode == GAME_MODE_SCREEN && m_pState->transition == SCREEN_KIND_OVERVIEW)
        {
            playSound(SOUND_ID_MAP_CLOSE);
            m_pState->activeZone = pZone;
            mapOn = 0;
            m_pState->hideHero = 0;
            m_pState->mode = GAME_MODE_IDLE;
            m_pState->redrawZone();
            m_pState->updateViewport();
            present(NULL);
            mapGo = 0;
        }
        else if (m_pState->mode == GAME_MODE_IDLE && m_bBusy == 0 &&
                 m_pState->inventory.GetSize() >= 1 &&
                 ((InventoryEntry *)m_pState->inventory[0])->tile ==
                    m_pState->resources[TILE_ID_LOCATOR])
        {
            CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
            CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
            mapGo = 0;
            pZone = m_pState->activeZone;
            mapOn = 1;
            playSound(SOUND_ID_LOCATOR);
            m_pState->drawOverview(dc, m_state148, mapGo);
            dc->SelectPalette(oldPalette, FALSE);
            ::ReleaseDC(m_hWnd, dc->m_hDC);
            m_pState->mode = GAME_MODE_SCREEN;
            m_pState->transition = SCREEN_KIND_OVERVIEW;
            steer = 0;
        }
        break;
    case VK_F8:
        keyState = GetAsyncKeyState(VK_CONTROL);
        if ((keyState & KEY_STATE_DOWN_MASK) == 0)
            break;
        else
        {
            CStatusDlg dlg(NULL);
            char valueText[20];
            sprintf(valueText, "%d", m_pState->findZone(m_pState->activeZone));
            dlg.m_Zone = valueText;
            sprintf(valueText, "%d", m_pState->actorX / TILE_PIXEL_SIZE);
            dlg.m_X = valueText;
            sprintf(valueText, "%d", m_pState->actorY / TILE_PIXEL_SIZE);
            dlg.m_Y = valueText;
            sprintf(valueText, "%d", m_pState->recordIndex);
            dlg.m_GoalPuzzle = valueText;
            dlg.DoModal();
            keySt = 0;
        }
        break;
    default:
        Default();
        break;
    }
    if (movementKey)
    {
        if (m_pState->mode == GAME_MODE_IDLE)
            m_pState->mode = GAME_MODE_WALKING;
        keyDn = 1;
        if (kbCtl == 0)
        {
            if (shift)
                OnMouseMove(MK_SHIFT, m_mouse);
            else
                OnMouseMove(0, m_mouse);
        }
        OnSetCursor(this, HTCLIENT, 0);
    }
}

// Size/layout exception: the original552-byte primary includes compiler EH support.
void CDeskcppView::checkCheatCodes()
{
    CString text("goyoda");
    if (text == m_strViewText)
    {
        int x = m_pState->mapColumn * 28 + 18;
        int y = m_pState->mapRow * 28 + 18;
        text = "Invincible!";
        showConversation(text, x, y, TRUE);
        m_state384 = 1;
        m_strViewText = "";
        return;
    }
    text = "gojedi";
    if (text == m_strViewText)
    {
        activateTile(m_pState->resourceAt(TILE_ID_FORCE));
        activateTile(m_pState->resourceAt(TILE_ID_BLASTER));
        activateTile(m_pState->resourceAt(TILE_ID_BLASTER_RIFLE));
        activateTile(m_pState->resourceAt(TILE_ID_THERMAL_DETONATOR));
        activateTile(m_pState->resourceAt(TILE_ID_THERMAL_DETONATOR));
        activateTile(m_pState->resourceAt(TILE_ID_THERMAL_DETONATOR));
        activateTile(m_pState->resourceAt(TILE_ID_THERMAL_DETONATOR));
        activateTile(m_pState->resourceAt(TILE_ID_THERMAL_DETONATOR));
        int x = m_pState->mapColumn * 28 + 18;
        int y = m_pState->mapRow * 28 + 18;
        text = "Super Jedi!";
        showConversation(text, x, y, TRUE);
        m_strViewText = "";
    }
}

void CDeskcppView::OnKeyUp(UINT key, UINT repeat, UINT flags)
{
    m_bLKeyLatched = FALSE;

    int keyState = ::GetAsyncKeyState(VK_SHIFT);
    if (keyState & KEY_STATE_DOWN_MASK)
        shift = 1;
    else
        shift = 0;

    kbCtl = 0;
    keySt = 0;
    keyDn = 0;
    m_nMoveKey = -1;

    if (m_pState->mode == GAME_MODE_WALKING)
    {
        m_pState->mode = GAME_MODE_IDLE;
        steer = 0;
    }

    Default();
}

void CDeskcppView::OnDestroy()
{
    ::KillTimer(m_hWnd, IDT_GAME_UPDATE);
    delete m_pScrollBar;
    m_pScrollBar = NULL;
    CView::OnDestroy();
}

void CDeskcppView::cyclePalette()
{
    PALETTEENTRY savedEntry;
    RGBQUAD savedColor;
    CDC *dc;
    CPalette *previousPalette;
    int colorIndex;

    if (m_pState->cycleEnabled == 0)
        return;

    if ((palCt++ & 1) == 0)
    {
        savedEntry = m_pState->palEntries[237];
        savedColor = m_pState->colors[237];
        for (colorIndex = 8; colorIndex > 0; --colorIndex)
        {
            m_pState->palEntries[229 + colorIndex] =
                m_pState->palEntries[228 + colorIndex];
            m_pState->colors[229 + colorIndex] =
                m_pState->colors[228 + colorIndex];
        }
        m_pState->colors[229] = savedColor;
        m_pState->palEntries[229] = savedEntry;

        savedEntry = m_pState->palEntries[245];
        m_pState->palEntries[245] = m_pState->palEntries[244];
        m_pState->palEntries[244] = savedEntry;
        savedColor = m_pState->colors[245];
        m_pState->colors[245] = m_pState->colors[244];
        m_pState->colors[244] = savedColor;

        savedEntry = m_pState->palEntries[223];
        savedColor = m_pState->colors[223];
        for (colorIndex = 8; colorIndex > 0; --colorIndex)
        {
            m_pState->palEntries[215 + colorIndex] =
                m_pState->palEntries[214 + colorIndex];
            m_pState->colors[215 + colorIndex] =
                m_pState->colors[214 + colorIndex];
        }
        m_pState->colors[215] = savedColor;
        m_pState->palEntries[215] = savedEntry;

        savedEntry = m_pState->palEntries[199];
        m_pState->palEntries[199] = m_pState->palEntries[198];
        m_pState->palEntries[198] = savedEntry;
        savedColor = m_pState->colors[199];
        m_pState->colors[199] = m_pState->colors[198];
        m_pState->colors[198] = savedColor;

        savedEntry = m_pState->palEntries[201];
        m_pState->palEntries[201] = m_pState->palEntries[200];
        m_pState->palEntries[200] = savedEntry;
        savedColor = m_pState->colors[201];
        m_pState->colors[201] = m_pState->colors[200];
        m_pState->colors[200] = savedColor;
    }

    savedEntry = m_pState->palEntries[203];
    m_pState->palEntries[203] = m_pState->palEntries[202];
    m_pState->palEntries[202] = savedEntry;
    savedColor = m_pState->colors[203];
    m_pState->colors[203] = m_pState->colors[202];
    m_pState->colors[202] = savedColor;

    savedEntry = m_pState->palEntries[205];
    m_pState->palEntries[205] = m_pState->palEntries[204];
    m_pState->palEntries[204] = savedEntry;
    savedColor = m_pState->colors[205];
    m_pState->colors[205] = m_pState->colors[204];
    m_pState->colors[204] = savedColor;

    savedEntry = m_pState->palEntries[207];
    m_pState->palEntries[207] = m_pState->palEntries[206];
    m_pState->palEntries[206] = savedEntry;
    savedColor = m_pState->colors[207];
    m_pState->colors[207] = m_pState->colors[206];
    m_pState->colors[206] = savedColor;

    savedEntry = m_pState->palEntries[228];
    savedColor = m_pState->colors[228];
    for (colorIndex = 4; colorIndex > 0; --colorIndex)
    {
        m_pState->palEntries[224 + colorIndex] =
            m_pState->palEntries[223 + colorIndex];
        m_pState->colors[224 + colorIndex] =
            m_pState->colors[223 + colorIndex];
    }
    m_pState->colors[224] = savedColor;
    m_pState->palEntries[224] = savedEntry;

    savedEntry = m_pState->palEntries[243];
    savedColor = m_pState->colors[243];
    for (colorIndex = 5; colorIndex > 0; --colorIndex)
    {
        m_pState->palEntries[238 + colorIndex] =
            m_pState->palEntries[237 + colorIndex];
        m_pState->colors[238 + colorIndex] =
            m_pState->colors[237 + colorIndex];
    }
    m_pState->colors[238] = savedColor;
    m_pState->palEntries[238] = savedEntry;

    // The original rotates six entries10..15 but uploads only five.
    savedEntry = m_pState->palEntries[15];
    savedColor = m_pState->colors[15];
    for (colorIndex = 5; colorIndex > 0; --colorIndex)
    {
        m_pState->palEntries[10 + colorIndex] =
            m_pState->palEntries[9 + colorIndex];
        m_pState->colors[10 + colorIndex] =
            m_pState->colors[9 + colorIndex];
    }
    m_pState->colors[10] = savedColor;
    m_pState->palEntries[10] = savedEntry;

    m_pState->bitmap->setColors(10, 5, &m_pState->colors[10]);
    m_pState->bitmap->setColors(160, 86, &m_pState->colors[160]);
    dc = GetDC();
    previousPalette = dc->SelectPalette(m_pState->palette, FALSE);
    PALETTEENTRY *entries = &m_pState->palEntries[10];
    m_pState->palette->AnimatePalette(10, 5, entries);
#if _SPANISH
    m_pState->palette->AnimatePalette(160, 86, &m_pState->palEntries[160]);
#else
    // English source-form hypothesis: reuse the borrowed range pointer.
    entries = &m_pState->palEntries[160];
    m_pState->palette->AnimatePalette(160, 86, entries);
#endif
    dc->RealizePalette();
    dc->SelectPalette(previousPalette, FALSE);
    ReleaseDC(dc);
}

void CDeskcppView::OnVScroll(UINT code, UINT position, CScrollBar *scrollBar)
{
    if (m_pScrollBar != NULL)
        ((CDeskScrollBar *)m_pScrollBar)->relayVScroll(code, position, scrollBar);
    else
        CView::OnVScroll(code, position, scrollBar);
}

void CDeskcppView::confirmQuit()
{
    if (m_pState->mode == GAME_MODE_DRAGGING)
    {
        bDrag = 0;
        prepareDragImage(1);
        iDrag = -1;
        m_nDragY = -1;
        m_nDragX = -1;
        m_pState->mode = GAME_MODE_IDLE;
        drawInformation(NULL);
    }
    if (AfxMessageBox(IDS_MSG_CONFIRM_QUIT, MB_YESNO, 0) == IDYES)
    {
        if (m_bConversationDone == FALSE)
        {
            m_bConversationDone = TRUE;
            m_pState->mode = GAME_MODE_IDLE;
        }
        if (m_pState->musicEnabled)
        {
            CWinApp *app = AfxGetApp();
            app->WriteProfileInt("OPTIONS", "MIDILoad", 1);
        }
        if (m_pWaveThread != NULL)
            m_pWaveThread->ResumeThread();
        g_bWavePumpShutdown = TRUE;
        ::SetEvent(g_hWavePumpEvent);
        m_pState->OnCloseDocument();
        ::PostQuitMessage(0);
    }
}

void CDeskcppView::OnAppExit()
{
    confirmQuit();
}

// Caller165, alignment11, destructor73; the last8 destructor bytes follow primary241.
void CDeskcppView::OnOptionsDifficulty()
{
    CDifficultyDlg difficultyDlg(this);

    m_bBusy = TRUE;
    int savedMode = m_pState->mode;
    m_pState->mode = GAME_MODE_SUSPENDED;
    difficultyDlg.m_nDifficulty = m_pState->difficulty;
    if (difficultyDlg.DoModal() == IDOK)
        m_pState->difficulty = difficultyDlg.m_nDifficulty;
    m_pState->mode = savedMode;
    m_bBusy = FALSE;
}

void CDeskcppView::OnOptionsPause()
{
    if (m_pState->mode != GAME_MODE_PAUSED)
    {
        sMode = m_pState->mode;
        m_pState->mode = GAME_MODE_PAUSED;
        m_pState->pausedSec += (LONG)difftime(m_pState->startSec, time(NULL));
    }
    else
    {
        m_pState->mode = sMode;
        sMode = GAME_MODE_IDLE;
        m_state312 = 0;
        m_pState->redrawZone();
        m_pState->updateViewport();
        present(NULL);
        m_pState->startSec = time(NULL);
    }
}

// Native extent is 97 with switch data, not the primary 71; exact-size credit remains blocked.
void CDeskcppView::OnUpdateOptionsPause(CCmdUI *ui)
{
    switch (m_pState->mode)
    {
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_SCREEN:
    case GAME_MODE_PICKUP:
        ui->Enable(FALSE);
        break;
    default:
        ui->Enable(TRUE);
        break;
    }

    ui->SetCheck(m_pState->mode == GAME_MODE_SUSPENDED);
}

// Caller249, alignment7, destructor73; the last8 destructor bytes follow primary321.
void CDeskcppView::OnOptionsSpeed()
{
    CSpeedDlg speedDlg(this);

    speedDlg.m_nSpeed = 186 - m_nGameSpeed;
    if (speedDlg.m_nSpeed < 1)
        speedDlg.m_nSpeed = 1;
    if (speedDlg.m_nSpeed > 90)
        speedDlg.m_nSpeed = 90;
    if (speedDlg.DoModal() == IDOK)
    {
        m_nGameSpeed = 186 - speedDlg.m_nSpeed;
        if (m_nGameSpeed > 185)
            m_nGameSpeed = 185;
        if (m_nGameSpeed < 96)
            m_nGameSpeed = 96;
        m_pState->gameSpeed = m_nGameSpeed;
        ::KillTimer(m_hWnd, IDT_GAME_UPDATE);
        m_nTimer = SetTimer(IDT_GAME_UPDATE, m_nGameSpeed, NULL);
    }
}

// Both primaries are 72 bytes; their complete native extents also include switch data.
void CDeskcppView::OnUpdateOptionsSpeed(CCmdUI *ui)
{
    switch (m_pState->mode)
    {
    default:
        if (m_bBusy == 0)
            ui->Enable(TRUE);
        else
            ui->Enable(FALSE);
        break;
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_ATTACKING:
    case GAME_MODE_WORLD_START:
        ui->Enable(FALSE);
        break;
    }
}

// Caller127, alignment1, destructor73; the last8 destructor bytes follow primary193.
void CDeskcppView::OnOptionsWorldSize()
{
    CWorldSizeDlg worldSizeDlg(this);

    worldSizeDlg.m_nWorldSize = m_pState->worldSize;
    if (worldSizeDlg.DoModal() == IDOK)
        m_pState->worldSize = worldSizeDlg.m_nWorldSize;
}

void CDeskcppView::OnUpdateOptionsWorldSize(CCmdUI *ui)
{
    switch (m_pState->mode)
    {
    default:
        if (m_bBusy == 0)
            ui->Enable(TRUE);
        else
            ui->Enable(FALSE);
        break;
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_ATTACKING:
    case GAME_MODE_WORLD_START:
        ui->Enable(FALSE);
        break;
    }
}

// Uninventoried original40fb30 callback; no target/body/byte/exact credit.
// Size/layout exception: its103-byte original contribution includes switch data.
void CDeskcppView::OnUpdateOptionsDifficulty(CCmdUI *ui)
{
    switch (m_pState->mode)
    {
    default:
        if (m_bBusy == 0)
            ui->Enable(TRUE);
        else
            ui->Enable(FALSE);
        break;
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_ATTACKING:
    case GAME_MODE_WORLD_START:
        ui->Enable(FALSE);
        break;
    }
}

// Caller296, alignment8 and destructor164 are separate contributions within primary468.
void CDeskcppView::OnOptionsStatistics()
{
    CStatisticsDlg statisticsDlg(this, m_pState);
    CString text;

    text.Format("%d", m_pState->highScore);
    statisticsDlg.m_strHighScore = text;
    text.Format("%d", m_pState->lastScore);
    statisticsDlg.m_strLastScore = text;
    text.Format("%d", m_pState->winCount);
    statisticsDlg.m_strWins = text;
    text.Format("%d", m_pState->lossCount);
    statisticsDlg.m_strLosses = text;
    statisticsDlg.DoModal();
}

// Original primary is 72 bytes; retain the complete native switch contribution, including data.
void CDeskcppView::OnUpdateOptionsStatistics(CCmdUI *ui)
{
    switch (m_pState->mode)
    {
    default:
        if (m_bBusy == 0)
            ui->Enable(TRUE);
        else
            ui->Enable(FALSE);
        break;
    case GAME_MODE_SCRIPT:
    case GAME_MODE_DRAGGING:
    case GAME_MODE_DIALOG:
    case GAME_MODE_ZONE_TRANSITION:
    case GAME_MODE_ATTACKING:
    case GAME_MODE_WORLD_START:
        ui->Enable(FALSE);
        break;
    }
}

class CGotoZoneDlg : public CDialog
{
public:
    CGotoZoneDlg(CWnd* pParent = NULL);
    enum { IDD = 147 };
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CGotoZoneDlg, CDialog)
END_MESSAGE_MAP()

#if _SPANISH
BEGIN_MESSAGE_MAP(CStatisticsDlg, CDialog)
END_MESSAGE_MAP()
#endif

CStatisticsDlg::CStatisticsDlg(CWnd *parent, CDeskcppDoc *document)
    : CDialog(CStatisticsDlg::IDD, parent)
{
    m_pDocument = document;
    m_strLosses = "";
    m_strWins = "";
    m_strHighScore = "";
    m_strLastScore = "";
}

void CStatisticsDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, 152, m_strLosses);
    DDX_Text(pDX, 151, m_strWins);
    DDX_Text(pDX, 149, m_strHighScore);
    DDX_Text(pDX, 150, m_strLastScore);
}

#if !_SPANISH
BEGIN_MESSAGE_MAP(CStatisticsDlg, CDialog)
END_MESSAGE_MAP()
#endif

BOOL CStatisticsDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    CenterWindow(NULL);
    return TRUE;
}

// Layout checks.
