// Origin: fn_00410040, fn_00410050, fn_00410060, fn_00410070, fn_004100c0, fn_00410170, fn_00410620, fn_00410840, fn_004109c0, fn_00410bc0, fn_00410dd0, fn_00411250, fn_00411c70, fn_00412090, fn_004120b0, fn_00412230, fn_00412420, fn_00412520, fn_00412540, fn_00412740
#include <afxwin.h>
#include <afxext.h>
#include <afxcmn.h>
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
#include "RESOURCE.H"
#include "CONVERSE.H"

#define IDC_MOVE_WEST       0x6A
#define IDC_MOVE_EAST       0x6B
#define IDC_MOVE_NORTHWEST  0x71
#define IDC_MOVE_SOUTHWEST  0x73
#define IDC_MOVE_NORTH      0x6C
#define IDC_MOVE_NORTHEAST  0x72
#define IDC_MOVE_SOUTHEAST  0x74
#define IDC_MOVE_SOUTH      0x6D
#define IDC_MOVE_NEUTRAL    0x76
#define IDC_PICKUP          0xC2

#define MAP_NEIGHBOR_UP      0x01
#define MAP_NEIGHBOR_DOWN    0x02
#define MAP_NEIGHBOR_RIGHT   0x04
#define MAP_NEIGHBOR_LEFT    0x08

#define IDI_MAP_DOWN_ABSENT              196U
#define IDI_MAP_DOWN_PRESENT             197U
#define IDI_MAP_LEFT_ABSENT              198U
#define IDI_MAP_LEFT_PRESENT             199U
#define IDI_MAP_RIGHT_ABSENT             200U
#define IDI_MAP_RIGHT_PRESENT            201U
#define IDI_MAP_UP_ABSENT                202U
#define IDI_MAP_UP_PRESENT               203U

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// Stands in for the unknown original header/file-scope declaration count;
// recorded whole-TU sweep (7 since DESKVIEW.H declares the inline
// GetDocument, swept 0..255). Never referenced, emits no code or storage.
// Round te-objat-1 left two; the real document history declarations use both.

// Shared quarter-turn offsets; original index25 access remains out of bounds.
static int quarterOffsets[25] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 11, 11,
    12, 12, 13, 13, 14, 14, 15, 15, 15, 16, 16 };

void CDeskcppView::OnCommand5001()
{
    m_bConversationDone = TRUE;
}

void CDeskcppView::OnCommand5003()
{
}

void CDeskcppView::OnCommand5002()
{
}

HBRUSH CDeskcppView::OnCtlColor(CDC *dc, CWnd *wnd, UINT kind)
{
    HBRUSH brush = (HBRUSH)::GetStockObject(WHITE_BRUSH);
    if (kind == CTLCOLOR_EDIT)
    {
        dc->SetBkColor(RGB(255, 255, 255));
        return brush;
    }
    return CView::OnCtlColor(dc, wnd, kind);
}

// Size/layout exception: original104-byte primary excludes its switch support.
void CDeskcppView::OnChar(UINT key, UINT repeat, UINT flags)
{
    if (m_pState->mode == GAME_MODE_SCREEN && m_pState->transition == SCREEN_KIND_OVERVIEW)
    {
        switch (key)
        {
        case 'a': m_strViewText += 'a'; break;
        case 'd': m_strViewText += 'd'; break;
        case 'e': m_strViewText += 'e'; break;
        case 'g': m_strViewText += 'g'; break;
        case 'i': m_strViewText += 'i'; break;
        case 'j': m_strViewText += 'j'; break;
        case 'o': m_strViewText += 'o'; break;
        case 'y': m_strViewText += 'y'; break;
        }
    }
    checkCheatCodes();
    Default();
}

// Original primary1159 excludes a near26-byte compiler/EH continuation.
// Whole native extent/placement and supplied SDK support remain separate debt.
void CDeskcppView::OnInitialUpdate()
{
    if (m_nInitialUpdateCount == 0)
    {
        CWinApp *pApp = AfxGetApp();
        m_hCursors[CURSOR_MOVE_WEST] = pApp->LoadCursor(IDC_MOVE_WEST);
        m_hCursors[CURSOR_MOVE_EAST] = pApp->LoadCursor(IDC_MOVE_EAST);
        m_hCursors[CURSOR_ARROW] = pApp->LoadStandardCursor(IDC_ARROW);
        m_hCursors[CURSOR_MOVE_NORTHWEST] = pApp->LoadCursor(IDC_MOVE_NORTHWEST);
        m_hCursors[CURSOR_MOVE_SOUTHWEST] = pApp->LoadCursor(IDC_MOVE_SOUTHWEST);
        m_hCursors[CURSOR_MOVE_NORTH] = pApp->LoadCursor(IDC_MOVE_NORTH);
        m_hCursors[CURSOR_MOVE_NORTHEAST] = pApp->LoadCursor(IDC_MOVE_NORTHEAST);
        m_hCursors[CURSOR_MOVE_SOUTHEAST] = pApp->LoadCursor(IDC_MOVE_SOUTHEAST);
        m_hCursors[CURSOR_MOVE_SOUTH] = pApp->LoadCursor(IDC_MOVE_SOUTH);
        m_hCursors[CURSOR_MOVE_NEUTRAL] = pApp->LoadCursor(IDC_MOVE_NEUTRAL);
        m_hCursors[CURSOR_PICKUP] = pApp->LoadCursor(IDC_PICKUP);
        unused = 1;
        moveX = moveY = 0;
        shift = 0;
        mapOn = 0;
        exits = 0;
        aMark = 0;
        pDrag = NULL;
        bDrag = 0;
        m_nDragX = m_nDragY = -1;
        unusedInit = 0;
        m_state148 = 0;
        m_pState = (CDeskcppDoc *)m_pDocument;
        m_nGameSpeed = m_pState->gameSpeed;
        TRY
        {
            m_pScrollBar = new CDeskScrollBar(this, m_pState->scrollRc);
        }
        CATCH_ALL(e)
        {
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
        m_nTimer = SetTimer(IDT_GAME_UPDATE, m_nGameSpeed, NULL);
        inMov = 0;
        TRY
        {
            pIcon = new GameBitmapSurface(TILE_PIXEL_SIZE, TILE_PIXEL_SIZE);
        }
        CATCH_ALL(e)
        {
            AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
            AfxAbort();
        }
        END_CATCH_ALL
        if (pIcon != NULL)
            pIcon->setColors(0, DIB_COLOR_COUNT, m_pState->colors);
        walkF = 0;
        steer = 0;
        keyDn = 0;
        m_nInitialUpdateCount++;
        m_state144 = 0;

        CRect buttonRect;
        buttonRect.top = 0;
        buttonRect.left = 0;
        buttonRect.right = 0;
        buttonRect.bottom = 0;
        m_button1.Create("", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            buttonRect, this, IDC_CONVERSATION_CLOSE);
        m_button2.Create("", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            buttonRect, this, IDC_CONVERSATION_UP);
        m_button3.Create("", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            buttonRect, this, IDC_CONVERSATION_DOWN);
        m_button1.LoadBitmaps("CLOSEU", "CLOSED", "CLOSEF", "CLOSEX");
        m_button2.LoadBitmaps("DNAU", "DNAD", "DNAF", "DNAX");
        m_button3.LoadBitmaps("UPAU", "UPAD", "UPAF", "UPAX");
        m_button1.ShowWindow(SW_HIDE);
        m_button2.ShowWindow(SW_HIDE);
        m_button3.ShowWindow(SW_HIDE);

        CRect editRect;
        editRect.top = 0;
        editRect.left = 0;
        editRect.right = 130;
        editRect.bottom = 13;
#if _SPANISH
        m_edit.Create(WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_NOHIDESEL,
#else
        m_edit.Create(WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_NOHIDESEL | ES_OEMCONVERT,
#endif
            editRect, this, IDC_CONVERSATION_TEXT);
        CFont *font = CFont::FromHandle(::CreateFont(-8, 0, 0, 0, FW_NORMAL,
            FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH, "MS Sans Serif"));
        m_edit.SetFont(font);
        m_edit.ShowWindow(SW_HIDE);
    }
}

// Display assigned map neighbors; a supplied DC retains its caller's palette.
// Probe native extent 533 versus original 543; visible compiler/layout debt, no padding.
void CDeskcppView::drawMapStatus(CDC *dc)
{
    // Symbol-phase locals (user-approved, zero-credit): stand in for unknown
    // original locals; never referenced, emit no code.
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2, symbolPhaseLocal3,
        symbolPhaseLocal4, symbolPhaseLocal5, symbolPhaseLocal6;
    CDC *drawingDC = dc;
    CPalette *previousPalette;
    BOOL ownDC = FALSE;
    HICON icon;

    if (m_pState == NULL)
        m_pState = (CDeskcppDoc *)GetDocument();

    if (drawingDC == NULL) {
        drawingDC = GetDC();
        previousPalette = drawingDC->SelectPalette(m_pState->palette, FALSE);
        ownDC = TRUE;
    }

    CRect iconRect = m_pState->mapBoxRc;
    iconRect.left -= 4;
    iconRect.bottom += 4;

    unsigned char neighborFlags = m_pState->neighborMask();
    CWinApp *app = AfxGetApp();
    CBrush brush(::GetSysColor(COLOR_BTNFACE));
    drawingDC->FillRect(iconRect, &brush);

    if (neighborFlags & MAP_NEIGHBOR_UP)
        icon = app->LoadIcon(IDI_MAP_UP_PRESENT);
    else
        icon = app->LoadIcon(IDI_MAP_UP_ABSENT);
    drawingDC->DrawIcon(m_pState->mapBoxRc.left + 11,
        m_pState->mapBoxRc.top, icon);

    if (neighborFlags & MAP_NEIGHBOR_LEFT)
        icon = app->LoadIcon(IDI_MAP_LEFT_PRESENT);
    else
        icon = app->LoadIcon(IDI_MAP_LEFT_ABSENT);
    drawingDC->DrawIcon(m_pState->mapBoxRc.left - 3,
        m_pState->mapBoxRc.top + 14, icon);

    if (neighborFlags & MAP_NEIGHBOR_DOWN)
        icon = app->LoadIcon(IDI_MAP_DOWN_PRESENT);
    else
        icon = app->LoadIcon(IDI_MAP_DOWN_ABSENT);
    drawingDC->DrawIcon(m_pState->mapBoxRc.left + 11,
        m_pState->mapBoxRc.top + 29, icon);

    if (neighborFlags & MAP_NEIGHBOR_RIGHT)
        icon = app->LoadIcon(IDI_MAP_RIGHT_PRESENT);
    else
        icon = app->LoadIcon(IDI_MAP_RIGHT_ABSENT);
    drawingDC->DrawIcon(m_pState->mapBoxRc.left + 26,
        m_pState->mapBoxRc.top + 14, icon);

    if (ownDC) {
        drawingDC->SelectPalette(previousPalette, FALSE);
        ReleaseDC(drawingDC);
    }
}

BOOL CDeskcppView::showConversation(const CString& text, int x, int y,
    BOOL fixedPosition)
{
    m_state360 = 1;
    m_bBusy = TRUE;
    ConversationController controller(this);
    m_pSpeechDlg = &controller;
    controller.m_text = text;
    controller.m_nAnchorX = x;
    controller.m_nAnchorY = y;
    controller.m_hWaveMix = m_hWaveMix;
    controller.m_bFixedPosition = fixedPosition;
    int savedMode = m_pState->mode;
    ::ReleaseCapture();
    m_pState->mode = GAME_MODE_DIALOG;
    BOOL result = controller.RunModal();
    if (!result) {
        // Original failure leaves the borrowed View72 pointer dangling.
        m_pState->mode = GAME_MODE_IDLE;
        m_bBusy = FALSE;
        return FALSE;
    }
    m_pSpeechDlg = NULL;
    steer = 0;
    shift = 0;
    keyDn = 0;
    m_nMoveKey = -1;
    kbCtl = 1;
    m_pState->mode = savedMode;
    m_bBusy = FALSE;
    if (result)
        return TRUE;
    return FALSE;
}

// Conversation controller layout used by the caller-owned instance above.
class CMainFrame;

// Original caller primary includes the controller's nested destructor/EH.
// Its cleanup destroys only CString184; the copied wave session is borrowed.
ConversationController::~ConversationController()
{
}

void CDeskcppView::drawStatusBorder(CDC *dc)
{
    BOOL ownDC = FALSE;
    CPalette *oldPalette;
    CPen *oldPen;
    CBrush *oldBrush;

    if (dc == NULL) {
        dc = CDC::FromHandle(::GetDC(m_hWnd));
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(
            m_pState->palette, FALSE);
        ownDC = TRUE;
    }

    CPen shadowPen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNSHADOW));
    CPen highlightPen(PS_SOLID, 1, ::GetSysColor(COLOR_BTNHIGHLIGHT));
    CBrush shadowBrush(::GetSysColor(COLOR_BTNSHADOW));
    CBrush highlightBrush(::GetSysColor(COLOR_BTNHIGHLIGHT));
    RECT borderRect;

    borderRect.left = m_pState->statusRc.left - 2;
    borderRect.right = m_pState->statusRc.right + 2;
    borderRect.top = m_pState->statusRc.top - 2;
    borderRect.bottom = m_pState->statusRc.bottom + 2;

    CPoint bottomLeft(borderRect.left, borderRect.bottom);
    CPoint topRight(borderRect.right, borderRect.top);

    oldPen = dc->SelectObject(&highlightPen);
    oldBrush = dc->SelectObject(&highlightBrush);
    dc->Chord(&borderRect, bottomLeft, topRight);

    dc->SelectObject(&shadowPen);
    dc->SelectObject(&shadowBrush);
    dc->Chord(&borderRect, topRight, bottomLeft);

    dc->SelectObject(oldPen);
    dc->SelectObject(oldBrush);

    if (ownDC) {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(m_hWnd, dc->m_hDC);
    }
}

void CDeskcppView::adjustStatus(int amount)
{
    int status = m_pState->status;
    int band = m_pState->band;
    if (m_state384)
        return;

    if (amount < 0) {
        int scaledAmount = amount / (100 / m_pState->difficulty);
        if (scaledAmount > -1)
            scaledAmount = -1;
        if (scaledAmount <= -300) {
            band += 3;
            status += scaledAmount / -3 - 1;
            if (band > 3) {
                band = 3;
                status = 100;
            }
        } else if (scaledAmount <= -200) {
            band += 2;
            status += scaledAmount / -3 - 1;
            if (band > 3) {
                band = 3;
                status = 100;
            }
        } else if (scaledAmount <= -100) {
            ++band;
            status += scaledAmount / -3 - 1;
            if (band > 3) {
                band = 3;
                status = 100;
            }
        } else {
            status -= scaledAmount;
            if (status > 100) {
                status -= 100;
                ++band;
                if (band > 3) {
                    band = 3;
                    status = 100;
                }
            }
        }
    } else {
        if (amount < 1)
            amount = 1;
        if (amount >= 300) {
            status = 1;
            band = 1;
        } else if (amount >= 200) {
            band -= 2;
            status += amount / -3 + 1;
            if (band < 1) {
                band = 1;
                status = 1;
            }
        } else if (amount >= 100) {
            --band;
            if (band < 1) {
                band = 1;
                status = 1;
            }
        } else {
            status -= amount;
            if (status < 1) {
                status += 100;
                --band;
                if (band < 1) {
                    band = 1;
                    status = 1;
                }
            }
        }
    }
    m_pState->status = status;
    m_pState->band = band;
    drawStatus(NULL);

    if (status > 99 && band >= 3) {
        Tile *rescueTile = (Tile *)m_pState->resources[1432];
        BOOL held = FALSE;
        int itemCount = m_pState->inventory.GetSize();
        for (int itemIndex = 0; itemIndex < itemCount; itemIndex++) {
            InventoryEntry *item =
                (InventoryEntry *)m_pState->inventory[itemIndex];
            if (item->tile == rescueTile) {
                held = TRUE;
                break;
            }
        }
        if (held) {
            m_pState->status = 1;
            m_pState->band = 1;
            playSound(MUSIC_ID_FLOURISH);
            removeInventoryItem(rescueTile);
        } else if (m_pState->result != 1) {
            m_pState->endState = -1;
        }
    }
}

void CDeskcppView::drawStatus(CDC *dc)
{
    BOOL ownDC = FALSE;
    CPalette *oldPalette;
    CPen *oldPen;
    CBrush *oldBrush;

    if (dc == NULL) {
        dc = CDC::FromHandle(::GetDC(m_hWnd));
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(
            m_pState->palette, FALSE);
        ownDC = TRUE;
    }

    CPen backgroundPen;
    CBrush backgroundBrush;
    CPen fillPen;
    CBrush fillBrush;

    CPoint startPoint(m_pState->statusRc.left + 16,
                     m_pState->statusRc.top - 1);

    if (m_pState->band == 1) {
        backgroundPen.CreatePen(PS_SOLID, 1, RGB(255, 255, 0));
        fillPen.CreatePen(PS_SOLID, 1, RGB(0, 255, 0));
        backgroundBrush.CreateSolidBrush(RGB(255, 255, 0));
        fillBrush.CreateSolidBrush(RGB(0, 255, 0));
    } else if (m_pState->band == 2) {
        backgroundPen.CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
        fillPen.CreatePen(PS_SOLID, 1, RGB(255, 255, 0));
        backgroundBrush.CreateSolidBrush(RGB(255, 0, 0));
        fillBrush.CreateSolidBrush(RGB(255, 255, 0));
    } else if (m_pState->band == 3) {
        backgroundPen.CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
        fillPen.CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
        backgroundBrush.CreateSolidBrush(RGB(0, 0, 0));
        fillBrush.CreateSolidBrush(RGB(255, 0, 0));
    }

    int status = m_pState->status;
    int centerX = m_pState->statusRc.left + 16;
    int centerY = m_pState->statusRc.top + 16;
    RECT statusRect;
    statusRect.top = m_pState->statusRc.top;
    statusRect.left = m_pState->statusRc.left;
    statusRect.right = m_pState->statusRc.right;
    statusRect.bottom = m_pState->statusRc.bottom;

    // Original zero-status path does not restore or release an acquired DC.
    if (status == 0)
        return;

    CPoint endPoint;
    if (status == 100) {
        endPoint.x = startPoint.x;
        endPoint.y = startPoint.y;
    } else if (status > 0 && status < 25) {
        endPoint.x = centerX + quarterOffsets[status];
        endPoint.y = centerY - quarterOffsets[25 - status];
    } else if (status >= 25 && status < 50) {
        endPoint.x = centerX + quarterOffsets[50 - status];
        endPoint.y = centerY + quarterOffsets[status - 25];
    } else if (status >= 50 && status < 75) {
        endPoint.x = centerX - quarterOffsets[status - 50];
        endPoint.y = centerY + quarterOffsets[75 - status];
    } else if (status >= 75 && status < 100) {
        endPoint.x = centerX - quarterOffsets[100 - status];
        endPoint.y = centerY - quarterOffsets[status - 75];
    }

    oldPen = dc->SelectObject(&backgroundPen);
    oldBrush = dc->SelectObject(&backgroundBrush);
    dc->Pie(&statusRect, startPoint, startPoint);
    if (status != 100) {
        dc->SelectObject(&fillPen);
        dc->SelectObject(&fillBrush);
        dc->Pie(&statusRect, startPoint, endPoint);
    }
    dc->SelectObject(oldPen);
    dc->SelectObject(oldBrush);

    if (ownDC) {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(m_hWnd, dc->m_hDC);
    }
}

#include "ZACTION.H"
#include "MMX.H"

// Symbol-phase stand-in (user-approved, zero-credit; see AGENTS.md).
// 13 unused extern declarations stand in for unknown original declarations.
// English moves these and the following stand-in into attackTiles' opening
// local declaration: 0/27/0 rather than Spanish's 13/13/1, fixed total27.
// Never referenced; emit no code or storage. Count minimized in cleanup-minimum.
#if _SPANISH
extern int symbolPhaseAttackTiles002, symbolPhaseAttackTiles003, symbolPhaseAttackTiles004, symbolPhaseAttackTiles005,
    symbolPhaseAttackTiles006, symbolPhaseAttackTiles007, symbolPhaseAttackTiles008, symbolPhaseAttackTiles009,
    symbolPhaseAttackTiles010, symbolPhaseAttackTiles011, symbolPhaseAttackTiles012;
#endif

// RESOURCE.H replaces one former file-scope stand-in in each release.

#if !_SPANISH
extern int symbolPhaseMs3restoreCityCells030, symbolPhaseMs3restoreCityCells031, symbolPhaseMs3restoreCityCells032, symbolPhaseMs3restoreCityCells033,
    symbolPhaseMs3restoreCityCells034, symbolPhaseMs3restoreCityCells035, symbolPhaseMs3restoreCityCells036, symbolPhaseMs3restoreCityCells037,
    symbolPhaseMs3restoreCityCells038, symbolPhaseMs3restoreCityCells039, symbolPhaseMs3restoreCityCells040, symbolPhaseMs3restoreCityCells041,
    symbolPhaseMs3restoreCityCells042, symbolPhaseMs3restoreCityCells043, symbolPhaseMs3restoreCityCells044, symbolPhaseMs3restoreCityCells045,
    symbolPhaseMs3restoreCityCells046, symbolPhaseMs3restoreCityCells047, symbolPhaseMs3restoreCityCells048, symbolPhaseMs3restoreCityCells049,
    symbolPhaseMs3restoreCityCells050, symbolPhaseMs3restoreCityCells051, symbolPhaseMs3restoreCityCells052, symbolPhaseMs3restoreCityCells053,
    symbolPhaseMs3restoreCityCells054, symbolPhaseMs3restoreCityCells055, symbolPhaseMs3restoreCityCells056, symbolPhaseMs3restoreCityCells057,
    symbolPhaseMs3restoreCityCells058;

#endif
#if _SPANISH
extern int symbolPhaseStart002, symbolPhaseStart003, symbolPhaseStart004, symbolPhaseStart005,
    symbolPhaseStart006, symbolPhaseStart007, symbolPhaseStart008, symbolPhaseStart009,
    symbolPhaseStart010, symbolPhaseStart011, symbolPhaseStart012, symbolPhaseStart013,
    symbolPhaseStart014, symbolPhaseStart015, symbolPhaseStart016, symbolPhaseStart017,
    symbolPhaseStart018, symbolPhaseStart019, symbolPhaseStart020, symbolPhaseStart021,
    symbolPhaseStart022, symbolPhaseStart023, symbolPhaseStart024, symbolPhaseStart025,
    symbolPhaseStart026, symbolPhaseStart027, symbolPhaseStart028, symbolPhaseStart029,
    symbolPhaseStart030, symbolPhaseStart031;

#endif
void CDeskcppView::attackTiles(int column, int row, int dx, int dy, int phase)
{
    // Symbol-phase stand-in (zero-credit; see AGENTS.md): unused locals for
    // unknown original local declarations; never referenced, emit no code.
#if _SPANISH
    int symbolPhaseLocal0, symbolPhaseLocal1, symbolPhaseLocal2, symbolPhaseLocal3,
        symbolPhaseLocal4, symbolPhaseLocal5, symbolPhaseLocal6, symbolPhaseLocal7,
        symbolPhaseLocal8, symbolPhaseLocal9, symbolPhaseLocal10, symbolPhaseLocal11,
        symbolPhaseLocal12
        ;
#else
    // English Ms2: 5 unused locals (recorded multi-target sweep).
int symbolPhaseLocal00, symbolPhaseLocal01, symbolPhaseLocal02, symbolPhaseLocal03, symbolPhaseLocal04;
#endif
    BOOL hasAnimation = FALSE;
    BOOL isEffectWeapon = FALSE;
    Tile *savedResource;
    ActorAnimation *weapon;
    int damage, attackKind, weaponTileId;
    short targetTile, nearTile, secondTile, thirdTile;
    CPalette *oldPalette;
    BOOL isSweepWeapon = FALSE;
    CDC *dc;

    dc = CDC::FromHandle(::GetDC(m_hWnd));
    oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
    savedResource = m_pState->selectedResource;
    weapon = m_pState->weapon;
    m_pState->selectedResource =
        (Tile *)m_pState->resources.GetAt(weapon->slots[7]);
    damage = weapon->damage;
    if (m_pState->difficulty < 50)
        damage = (10 - m_pState->difficulty / 5) * damage;
    if (damage < 1)
        damage = 1;

    weaponTileId = weapon->slots[7];
    if (weaponTileId == TILE_ID_FORCE)
        isEffectWeapon = TRUE;
    if (weaponTileId == TILE_ID_LIGHTSABER || weaponTileId == TILE_ID_STARTER_LIGHTSABER)
        isSweepWeapon = TRUE;
    if (weapon->selectFrame(1, -1, 0, 0,
            &m_pState->resources) != NULL)
        hasAnimation = TRUE;
    // Unsupported weapons leave attackKind uninitialized in the original.
    if (isEffectWeapon)
        attackKind = 1;
    else if (isSweepWeapon)
        attackKind = 2;
    else if (hasAnimation)
        attackKind = 3;

    targetTile = m_pState->activeZone->cell(column + dx, row + dy, 1);
    switch (phase) {
    case 1:
        switch (attackKind) {
        case 1:
            targetTile = m_pState->activeZone->cell(column + dx, row + dy, 1);
            if (targetTile >= 0 &&
                (((Tile *)m_pState->resourceAt(targetTile))->flags & TILE_FLAG_CHARACTER_ENEMY))
                m_pState->activeZone->affectEntity(column + dx, row + dy,
                    &m_pState->animations, (int)damage, m_pState, this);
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + dx, row + dy,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        case 2: {
            int offsetX, offsetY;
            offsetY = offsetX = 0;
            if (dx != 0 && dy == 0) {
                targetTile = m_pState->activeZone->cell(column + dx, row - 1, 1);
                offsetX = dx;
                offsetY = -1;
            } else if (dy != 0 && dx == 0) {
                targetTile = m_pState->activeZone->cell(column - 1, row + dy, 1);
                offsetX = -1;
                offsetY = dy;
            }
            if (targetTile >= 0 &&
                (((Tile *)m_pState->resourceAt(targetTile))->flags & TILE_FLAG_CHARACTER_ENEMY) &&
                m_pState->activeZone->damageEntity(column + offsetX, row + offsetY,
                    &m_pState->animations, damage, m_pState, this)) {
                m_pState->activeZone->setCell(column + offsetX, row + offsetY, 1, -1);
                redrawCell((short)(column + offsetX), (short)(row + offsetY));
            }
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + offsetX, row + offsetY,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        }
        case 3:
            targetTile = m_pState->activeZone->cell(column + dx, row + dy, 1);
            if (targetTile >= 0 &&
                (((Tile *)m_pState->resourceAt(targetTile))->flags & TILE_FLAG_CHARACTER_ENEMY) &&
                m_pState->activeZone->damageEntity(column + dx, row + dy,
                    &m_pState->animations, damage, m_pState, this)) {
                m_pState->activeZone->setCell(column + dx, row + dy, 1, -1);
                redrawCell((short)(column + dx), (short)(row + dy));
            }
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + dx, row + dy,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        }
        break;
    case 2:
        switch (attackKind) {
        case 1:
            nearTile = m_pState->activeZone->cell(column + dx, row + dy, 1);
            targetTile = m_pState->activeZone->cell(column + dx * 2, row + dy * 2, 1);
            if (targetTile >= 0 &&
                (((Tile *)m_pState->resourceAt(targetTile))->flags & TILE_FLAG_CHARACTER_ENEMY))
                m_pState->activeZone->affectEntity(column + dx * 2, row + dy * 2,
                    &m_pState->animations, (int)damage, m_pState, this);
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + dx * 2, row + dy * 2,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        case 2: {
            int offsetX, offsetY;
            offsetY = offsetX = 0;
            if (dx != 0 && dy == 0) {
                targetTile = m_pState->activeZone->cell(column + dx, row, 1);
                offsetX = dx;
                offsetY = 0;
            } else if (dy != 0 && dx == 0) {
                targetTile = m_pState->activeZone->cell(column, row + dy, 1);
                offsetX = 0;
                offsetY = dy;
            }
            if (targetTile >= 0 &&
                (((Tile *)m_pState->resourceAt(targetTile))->flags & TILE_FLAG_CHARACTER_ENEMY) &&
                m_pState->activeZone->damageEntity(column + offsetX, row + offsetY,
                    &m_pState->animations, damage, m_pState, this)) {
                m_pState->activeZone->setCell(column + offsetX, row + offsetY, 1, -1);
                redrawCell((short)(column + offsetX), (short)(row + offsetY));
            }
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + offsetX, row + offsetY,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        }
        case 3:
            // The original keeps this read but does not test the near tile.
            nearTile = m_pState->activeZone->cell(column + dx, row + dy, 1);
            secondTile = m_pState->activeZone->cell(column + dx * 2, row + dy * 2, 1);
            if (secondTile >= 0 &&
                (((Tile *)m_pState->resourceAt(secondTile))->flags & TILE_FLAG_CHARACTER_ENEMY) &&
                m_pState->activeZone->damageEntity(column + dx * 2, row + dy * 2,
                    &m_pState->animations, damage, m_pState, this)) {
                m_pState->activeZone->setCell(column + dx * 2, row + dy * 2, 1, -1);
                redrawCell((short)(column + dx * 2), (short)(row + dy * 2));
            }
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + dx * 2, row + dy * 2,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        }
        break;
    case 3:
        switch (attackKind) {
        case 1:
            nearTile = m_pState->activeZone->cell(column + dx, row + dy, 1);
            secondTile = m_pState->activeZone->cell(column + dx * 2, row + dy * 2, 1);
            targetTile = m_pState->activeZone->cell(column + dx * 3, row + dy * 3, 1);
            if (targetTile >= 0 &&
                (((Tile *)m_pState->resourceAt(targetTile))->flags & TILE_FLAG_CHARACTER_ENEMY))
                m_pState->activeZone->affectEntity(column + dx * 3, row + dy * 3,
                    &m_pState->animations, (int)damage, m_pState, this);
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + dx * 3, row + dy * 3,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        case 2: {
            int offsetX, offsetY;
            offsetY = offsetX = 0;
            if (dx != 0 && dy == 0) {
                targetTile = m_pState->activeZone->cell(column + dx, row + 1, 1);
                offsetX = dx;
                offsetY = 1;
            } else if (dy != 0 && dx == 0) {
                targetTile = m_pState->activeZone->cell(column + 1, row + dy, 1);
                offsetX = 1;
                offsetY = dy;
            }
            if (targetTile >= 0 &&
                (((Tile *)m_pState->resourceAt(targetTile))->flags & TILE_FLAG_CHARACTER_ENEMY) &&
                m_pState->activeZone->damageEntity(column + offsetX, row + offsetY,
                    &m_pState->animations, damage, m_pState, this)) {
                m_pState->activeZone->setCell(column + offsetX, row + offsetY, 1, -1);
                redrawCell((short)(column + offsetX), (short)(row + offsetY));
            }
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + offsetX, row + offsetY,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        }
        case 3:
            nearTile = m_pState->activeZone->cell(column + dx, row + dy, 1);
            secondTile = m_pState->activeZone->cell(column + dx * 2, row + dy * 2, 1);
            thirdTile = m_pState->activeZone->cell(column + dx * 3, row + dy * 3, 1);
            if (thirdTile >= 0 &&
                (((Tile *)m_pState->resourceAt(thirdTile))->flags & TILE_FLAG_CHARACTER_ENEMY) &&
                m_pState->activeZone->damageEntity(column + dx * 3, row + dy * 3,
                    &m_pState->animations, damage, m_pState, this)) {
                m_pState->activeZone->setCell(column + dx * 3, row + dy * 3, 1, -1);
                redrawCell((short)(column + dx * 3), (short)(row + dy * 3));
            }
            m_state756 = 1;
            m_pState->activeZone->evaluateActions(3, column + dx * 3, row + dy * 3,
                0, 0, 0, dc, m_pState, this);
            m_state756 = 0;
            break;
        }
        break;
    }
    m_pState->selectedResource = savedResource;
    dc->SelectPalette(oldPalette, FALSE);
    ::ReleaseDC(m_hWnd, dc->m_hDC);
}

// Native extent 1042 equals the original primary.
// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English Ms2: 8 (round aed-wrap-1 sweep; formerly 21, the other 13 less
// the genuine `resource` local now precede OnWindowHideme). Never
// referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs2applyExplosionDamage001, symbolPhaseMs2applyExplosionDamage002, symbolPhaseMs2applyExplosionDamage003, symbolPhaseMs2applyExplosionDamage004,
    symbolPhaseMs2applyExplosionDamage005, symbolPhaseMs2applyExplosionDamage006, symbolPhaseMs2applyExplosionDamage007;
#endif

// Source-form hypothesis (round aed-wrap-1): the Tile lookup result is kept
// in a named local. Its nine webs wrap VC4.1's class-1 numbering so the
// English allocator picks x=edi/y=esi; in Spanish it replaces the former
// one-extern stand-in for a lost declaration, leaving VC4.2 output unchanged.
// Typed removal moves this existing context slot past attackTiles.
#if _SPANISH
extern int symbolPhaseAttackTiles001;
#endif

#if !_SPANISH
extern int symbolPhaseRandomPacked160;

#endif
void CDeskcppView::applyExplosionDamage(int x, int y)
{
    int tile;
    Tile *resource;
    tile = m_pState->activeZone->cell(x - 1, y - 1, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x - 1, y - 1, &m_pState->animations, 6, m_pState, this))
    {
        m_pState->activeZone->setCell(x - 1, y - 1, 1, -1);
        redrawCell(x - 1, y - 1);
    }
    tile = m_pState->activeZone->cell(x, y - 1, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x, y - 1, &m_pState->animations, 8, m_pState, this))
    {
        m_pState->activeZone->setCell(x, y - 1, 1, -1);
        redrawCell(x, y - 1);
    }
    tile = m_pState->activeZone->cell(x + 1, y - 1, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x + 1, y - 1, &m_pState->animations, 6, m_pState, this))
    {
        m_pState->activeZone->setCell(x + 1, y - 1, 1, -1);
        redrawCell(x + 1, y - 1);
    }
    tile = m_pState->activeZone->cell(x - 1, y, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x - 1, y, &m_pState->animations, 8, m_pState, this))
    {
        m_pState->activeZone->setCell(x - 1, y, 1, -1);
        redrawCell(x - 1, y);
    }
    tile = m_pState->activeZone->cell(x, y, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x, y, &m_pState->animations, 10, m_pState, this))
    {
        m_pState->activeZone->setCell(x, y, 1, -1);
        redrawCell(x, y);
    }
    tile = m_pState->activeZone->cell(x + 1, y, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x + 1, y, &m_pState->animations, 8, m_pState, this))
    {
        m_pState->activeZone->setCell(x + 1, y, 1, -1);
        redrawCell(x + 1, y);
    }
    tile = m_pState->activeZone->cell(x - 1, y + 1, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x - 1, y + 1, &m_pState->animations, 6, m_pState, this))
    {
        m_pState->activeZone->setCell(x - 1, y + 1, 1, -1);
        redrawCell(x - 1, y + 1);
    }
    tile = m_pState->activeZone->cell(x, y + 1, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x, y + 1, &m_pState->animations, 8, m_pState, this))
    {
        m_pState->activeZone->setCell(x, y + 1, 1, -1);
        redrawCell(x, y + 1);
    }
    tile = m_pState->activeZone->cell(x + 1, y + 1, 1);
    if (tile >= 0 &&
        ((resource = (Tile *)m_pState->resourceAt(tile))->flags & TILE_FLAG_CHARACTER_ENEMY) != 0 &&
        m_pState->activeZone->damageEntity(x + 1, y + 1, &m_pState->animations, 6, m_pState, this))
    {
        m_pState->activeZone->setCell(x + 1, y + 1, 1, -1);
        redrawCell(x + 1, y + 1);
    }
}

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English: 12 (round aed-wrap-1) keep later functions at their measured
// phase after applyExplosionDamage's Ms2 block moved to 8. Never
// referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseOnWindowHideme000, symbolPhaseOnWindowHideme001, symbolPhaseOnWindowHideme002, symbolPhaseOnWindowHideme003,
    symbolPhaseOnWindowHideme004, symbolPhaseOnWindowHideme005, symbolPhaseOnWindowHideme006, symbolPhaseOnWindowHideme007,
    symbolPhaseOnWindowHideme008, symbolPhaseOnWindowHideme009, symbolPhaseOnWindowHideme010, symbolPhaseOnWindowHideme011;
#endif

// Keep the existing English slot after the explosion-damage body.
#if !_SPANISH
extern int symbolPhaseMs2applyExplosionDamage000;
#endif

void CDeskcppView::OnWindowHideme()
{
    CFrameWnd *frame = GetParentFrame();
    ::PostMessage(frame->m_hWnd, WM_SYSCOMMAND, SC_MINIMIZE, 0L);
}

void CDeskcppView::drawWeapon(CDC *dc)
{
    BOOL ownDC = FALSE;
    CPalette *oldPalette;
    COLORREF color;
    CPalette *palette;

    if (dc == NULL)
    {
        dc = CDC::FromHandle(::GetDC(m_hWnd));
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
        ownDC = TRUE;
    }

    RECT slotRect;
    slotRect.left = m_pState->weaponRect.left - 2;
    slotRect.right = m_pState->weaponRect.right + 2;
    slotRect.top = m_pState->weaponRect.top - 2;
    slotRect.bottom = m_pState->weaponRect.bottom + 2;
    m_pState->drawBevel(dc, &slotRect, 0, 2);
    if (m_pState->weapon != NULL)
    {
        int tileId = m_pState->weapon->slots[7];
        Tile *weaponTile = (Tile *)m_pState->resources.GetAt(tileId);
        color = ::GetSysColor(COLOR_BTNFACE);
        palette = m_pState->palette;
        pIcon->clear((unsigned char)::GetNearestPaletteIndex(
            (HPALETTE)palette->m_hObject, color));
        pIcon->copyTransparent(weaponTile->pixels, TILE_PIXEL_SIZE, TILE_PIXEL_SIZE, 0, 0, 0);
        pIcon->blitTo(dc, slotRect.left + 3, slotRect.top + 3,
            TILE_PIXEL_SIZE - 2, TILE_PIXEL_SIZE - 2, 1, 1);
    }
    else
    {
        color = ::GetSysColor(COLOR_BTNFACE);
        palette = m_pState->palette;
        pIcon->clear((unsigned char)::GetNearestPaletteIndex(
            (HPALETTE)palette->m_hObject, color));
        pIcon->blitTo(dc, slotRect.left + 3, slotRect.top + 3,
            TILE_PIXEL_SIZE - 2, TILE_PIXEL_SIZE - 2, 1, 1);
    }
    m_pState->drawBevel(dc, &m_pState->weaponRect, 1, 1);
    if (ownDC)
    {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(m_hWnd, dc->m_hDC);
    }
}

// Historical extent probe: native466/original484; current reviewed extent484, no padding.
// Symbol-phase stand-in (user-approved, zero-credit; see AGENTS.md).
// 11 unused extern declarations stand in for unknown original declarations.
// Never referenced; emit no code or storage. Count minimized in cleanup-minimum.
extern int symbolPhaseCharge000, symbolPhaseCharge001, symbolPhaseCharge002, symbolPhaseCharge003,
    symbolPhaseCharge004, symbolPhaseCharge005, symbolPhaseCharge006, symbolPhaseCharge007,
    symbolPhaseCharge008, symbolPhaseCharge009, symbolPhaseCharge010;

// The shared include consumes one existing slot; the rest split around its body.
#if _SPANISH
extern int symbolPhaseDrawCheckerboard000, symbolPhaseDrawCheckerboard001, symbolPhaseDrawCheckerboard002, symbolPhaseDrawCheckerboard003,
    symbolPhaseDrawCheckerboard004, symbolPhaseDrawCheckerboard005, symbolPhaseDrawCheckerboard006, symbolPhaseDrawCheckerboard007;
#include "CHECKER.INL"
extern int symbolPhaseDrawCheckerboard009, symbolPhaseDrawCheckerboard010;
#endif

void CDeskcppView::drawWeaponCharge(CDC *dc)
{
    BOOL ownDC = FALSE;
    CPalette *oldPalette;
    int multiplier, charge;

    if (dc == NULL)
    {
        dc = CDC::FromHandle(::GetDC(m_hWnd));
        if (dc == NULL)
            return;
        oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
        ownDC = TRUE;
    }

    // The original leaves these locals unset when no weapon is selected.
    if (m_pState->weapon != NULL)
    {
        charge = m_pState->weapon->runtimeWord;
        int tileId = m_pState->weapon->slots[7];
        switch (tileId)
        {
        case TILE_ID_STARTER_LIGHTSABER:
        case TILE_ID_LIGHTSABER:
            multiplier = 1;
            break;
        case TILE_ID_FORCE:
            multiplier = 2;
            break;
        case TILE_ID_BLASTER:
            multiplier = 1;
            break;
        case TILE_ID_BLASTER_RIFLE:
            multiplier = 3;
            break;
        default:
            multiplier = 0;
        }
    }

    RECT slotRect;
    slotRect.left = m_pState->chargeBounds.left - 2;
    slotRect.right = m_pState->chargeBounds.right + 2;
    slotRect.top = m_pState->chargeBounds.top - 2;
    slotRect.bottom = m_pState->chargeBounds.bottom + 2;
    m_pState->drawBevel(dc, &slotRect, 0, 2);
    if (m_pState->weapon != NULL)
    {
        pIcon->clear(145);
        pIcon->blitTo(dc, slotRect.left + 3, slotRect.top + 3, 7, 30, 1, 1);
        pIcon->clear(0);
        pIcon->blitTo(dc, slotRect.left + 3, slotRect.top + 3,
            7, 30 - multiplier * charge, 1, 1);
    }
    else
    {
        COLORREF color = ::GetSysColor(COLOR_BTNFACE);
        CPalette *palette = m_pState->palette;
        pIcon->clear((unsigned char)::GetNearestPaletteIndex(
            (HPALETTE)palette->m_hObject, color));
        pIcon->blitTo(dc, slotRect.left + 3, slotRect.top + 3, 7, 30, 1, 1);
    }
    m_pState->drawBevel(dc, &m_pState->chargeBounds, 1, 1);
    if (ownDC)
    {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(m_hWnd, dc->m_hDC);
    }
}

// The shared include consumes one existing English checkerboard slot.
#if !_SPANISH
extern int symbolPhaseMs2drawCheckerboard000, symbolPhaseMs2drawCheckerboard001, symbolPhaseMs2drawCheckerboard002, symbolPhaseMs2drawCheckerboard003,
    symbolPhaseMs2drawCheckerboard004, symbolPhaseMs2drawCheckerboard005, symbolPhaseMs2drawCheckerboard006, symbolPhaseMs2drawCheckerboard007,
    symbolPhaseMs2drawCheckerboard008, symbolPhaseMs2drawCheckerboard009, symbolPhaseMs2drawCheckerboard010, symbolPhaseMs2drawCheckerboard011,
    symbolPhaseMs2drawCheckerboard012, symbolPhaseMs2drawCheckerboard013, symbolPhaseMs2drawCheckerboard014, symbolPhaseMs2drawCheckerboard015,
    symbolPhaseMs2drawCheckerboard016, symbolPhaseMs2drawCheckerboard017, symbolPhaseMs2drawCheckerboard018, symbolPhaseMs2drawCheckerboard019,
    symbolPhaseMs2drawCheckerboard020, symbolPhaseMs2drawCheckerboard021, symbolPhaseMs2drawCheckerboard022, symbolPhaseMs2drawCheckerboard023,
    symbolPhaseMs2drawCheckerboard024;
#include "CHECKER.INL"
#endif

// Symbol-phase reservation (user-approved, zero-credit; see AGENTS.md).
// English Ms2: 19 (round dcb-assoc-1: +17 after drawCheckerboard's +15
// moves the TU total by 32, keeping every other function's phase). Never
// referenced, emits no code or storage.
#if !_SPANISH
extern int symbolPhaseMs2PreCreateWindow000, symbolPhaseMs2PreCreateWindow001, symbolPhaseMs2PreCreateWindow002, symbolPhaseMs2PreCreateWindow003,
    symbolPhaseMs2PreCreateWindow004, symbolPhaseMs2PreCreateWindow005, symbolPhaseMs2PreCreateWindow006, symbolPhaseMs2PreCreateWindow007,
    symbolPhaseMs2PreCreateWindow008, symbolPhaseMs2PreCreateWindow009, symbolPhaseMs2PreCreateWindow010, symbolPhaseMs2PreCreateWindow011,
    symbolPhaseMs2PreCreateWindow012, symbolPhaseMs2PreCreateWindow013, symbolPhaseMs2PreCreateWindow014, symbolPhaseMs2PreCreateWindow015,
    symbolPhaseMs2PreCreateWindow016, symbolPhaseMs2PreCreateWindow017, symbolPhaseMs2PreCreateWindow018;
#endif

BOOL CDeskcppView::PreCreateWindow(CREATESTRUCT &cs)
{
    cs.style &= ~WS_BORDER;
    BOOL result = CView::PreCreateWindow(cs);
    cs.style |= WS_BORDER;
    return result;
}

// The506-byte original primary includes its compiler-generated EH support.
// Native size/placement remains provisional, never manufactured with padding.
void CDeskcppView::activateTile(Tile *tile)
{
    // Retain the original borrowed local for VC4 register-allocation identity.
    Tile *inventoryTile = tile;
    if (inventoryTile == NULL)
        return;

    int itemCount = m_pState->inventory.GetSize();
    {
        BOOL alreadyHeld = FALSE;
        for (int itemIndex = 0; itemIndex < itemCount; itemIndex++) {
            if (((InventoryEntry *)m_pState->inventory[itemIndex])->tile ==
                tile) {
                alreadyHeld = TRUE;
                break;
            }
        }
        if (alreadyHeld && (inventoryTile->flags & TILE_FLAG_ITEM_LOCATOR))
            return;
    }

    InventoryEntry *item;
    TRY
    {
        item = new InventoryEntry(inventoryTile, "");
    }
    CATCH_ALL(e)
    {
        AfxMessageBox(IDS_MSG_UNRECOVERABLE_ERROR);
        AfxAbort();
    }
    END_CATCH_ALL

    playSound(SOUND_ID_ITEM_PICKUP);
    item->name = inventoryTile->name;
    if (inventoryTile->flags == TILE_FLAGS_LOCATOR_ITEM)
        m_pState->inventory.InsertAt(0, item);
    else if (m_pState->inventory.GetSize() > 1)
        m_pState->inventory.InsertAt(2, item);
    else
        m_pState->inventory.Add(item);

    itemCount = m_pState->inventory.GetSize();
    if (itemCount > 7) {
        CDeskScrollBar *&scrollBar = m_pScrollBar;
        ::SetScrollRange(scrollBar->m_hWnd, SB_CTL, 0, itemCount - 7, TRUE);
        ((CDeskScrollBar *)scrollBar)->m_maximum = itemCount - 7;
    } else {
        ::SetScrollRange(m_pScrollBar->m_hWnd, SB_CTL, 0, 1, TRUE);
        ((CDeskScrollBar *)m_pScrollBar)->m_maximum = 0;
    }
    OnUpdate(NULL, 1L, NULL);
}

void CDeskcppView::removeInventoryItem(Tile *tileResource)
{
    CDeskcppDoc *state;
    int itemIndex;
    int itemCount;
    InventoryEntry *item;
    int remainingCount;
    int maximum;
    if (m_pState->resources[TILE_ID_STARTER_LIGHTSABER] == tileResource) {
        m_pState->weapon = NULL;
        drawWeaponCharge(NULL);
        drawWeapon(NULL);
    }

    state = m_pState;
    itemCount = state->inventory.GetSize();
    for (itemIndex = 0; itemIndex < itemCount; itemIndex++) {
        item = (InventoryEntry *)state->inventory[itemIndex];
        if (item->tile == tileResource) {
            m_pState->inventory.RemoveAt(itemIndex, 1);
            delete item;
            break;
        }
    }
    drawInformation(NULL);

    remainingCount = m_pState->inventory.GetSize();
    if (remainingCount > 7) {
        maximum = remainingCount - 7;
        ::SetScrollRange(m_pScrollBar->m_hWnd, SB_CTL, 0, maximum, TRUE);
        ((CDeskScrollBar *)m_pScrollBar)->m_maximum = maximum;
    } else {
        ::SetScrollRange(m_pScrollBar->m_hWnd, SB_CTL, 0, 1, TRUE);
        ((CDeskScrollBar *)m_pScrollBar)->m_maximum = 0;
    }
}

// Layout checks.
