// Origin: none (shared declarations)
#ifndef DESKVIEW_H
#define DESKVIEW_H
#include <afxwin.h>
#include <afxext.h>
#include "SCROLL.H"
#include "DESKDOC.H"
#include "ZENTITY.H"
#include "BITMAP.H"

#define ID_WINDOW_HIDEME 0x8001
#define ID_OPTIONS_PAUSE 0x8002
#define ID_OPTIONS_DIFFICULTY 0x8005
#define ID_OPTIONS_SPEED 0x800c
#define ID_OPTIONS_WORLDSIZE 0x800d

// Cursor-handle array slots, not the IDC_* resource identifiers.
#define CURSOR_MOVE_WEST       0
#define CURSOR_MOVE_EAST       1
#define CURSOR_ARROW           2
#define CURSOR_MOVE_NORTHWEST  3
#define CURSOR_MOVE_SOUTHWEST  4
#define CURSOR_MOVE_NORTH      5
#define CURSOR_MOVE_NORTHEAST  6
#define CURSOR_MOVE_SOUTHEAST  7
#define CURSOR_MOVE_SOUTH      8
#define CURSOR_MOVE_NEUTRAL    9
#define CURSOR_PICKUP         10
#define CURSOR_COUNT          11

class ConversationController;
class Tile;

// Observed automatic lifetimes occupy the complete784-byte object.
// Marked gaps remain unaccessed, uninitialized and zero-credit field scaffolding.
class CDeskcppView : public CView
{
protected:
    CDeskcppView();
    DECLARE_DYNCREATE(CDeskcppView)

public:
    CDeskcppDoc *GetDocument();
    CDeskScrollBar *m_pScrollBar;
    CDeskcppDoc *m_pState;
    ConversationController *m_pSpeechDlg;
    int m_bBusy;
    int theme, curOn;
    // Unrecovered trivial view state [88,92); zero semantic/data credit.
    unsigned char unrecovered_0058[4];
    int m_nInitialUpdateCount, mciMk, sMode;
    UINT m_nTimer;
    int steer;
    int invDn, objDn;
    int keyDn, kbCtl;
    int enter;
    int m_nMoveKey;
    BOOL m_bLKeyLatched;
    int blink; // Original paint selects zero source origin when1.
    int m_state144, m_state148;
    CPoint m_mouse;
    int palCt;
    int exits;
    char *pBack;             // Saved display-format pixels behind the drag image.
    char *pScrn;             // Display-format screen-capture scratch buffer.
    short ticks;
    int m_nGameSpeed;
    int unused;
    int inMov;
    int mapGo;
    HANDLE m_hWaveMix;
    HCURSOR m_hCursors[CURSOR_COUNT];
    int aMark, atkDx, atkDy, aStep;
    int itemX, itemY, pickupTileId;
    ZoneHotspot *pickupHotspot; // Observed pickup pointer; script also clears it.
    int nZone, nStep;
    int shift, keySt;
    int walkF;
    int moveX, moveY;
    int mapOn;
    Zone *pZone;
    int m_state312;
    GameBitmapSurface *pIcon;
    Tile *pDrag;
    short iDrag;
    // Unrecovered trivial view alignment [326,328); zero data credit.
    unsigned char unrecovered_0146[2];
    int bDrag;
    int m_nDragX, m_nDragY;
    int unusedInit;
    int m_state344;
    int m_nExplosionX, m_nExplosionY;
    // Unrecovered trivial view state [356,360); zero semantic/data credit.
    unsigned char unrecovered_0164[4];
    int m_state360, m_state364;
    int m_state368, m_state372; // Original overview-entry actor position.
    int m_state376;
    CString m_strViewText;
    int m_state384;
    CBitmapButton m_button1, m_button2, m_button3;
    CEdit m_edit;
    int m_state724, m_state728;
    BOOL m_bConversationDone;
    int m_state736, m_state740, m_state744, m_state748;
    int m_bSuppressSound3;
    int m_state756;
    int m_state760;
    CWinThread *m_pWaveThread;
    int m_state768, m_state772, m_state776, m_state780;

    virtual ~CDeskcppView();
    virtual void OnDraw(CDC *dc);
    virtual void OnInitialUpdate();

protected:
    virtual void OnActivateView(BOOL active, CView *activate, CView *deactivate);
    virtual void OnUpdate(CView *sender, LPARAM hint, CObject *object);

public:
    virtual BOOL PreCreateWindow(CREATESTRUCT &cs);
    void redrawCell(short x, short y);
    void redrawRectangle(int left, int top, int right, int bottom);
    void redrawSquare();
    int runSequence(short first, short second);
    int runSequenceB(short first, short second);
    void drawTile(short y, short x, int layer, Tile *tile);
    void drawCell(short x, short y, short layer);
    short findEntityId(int x, int y);
    void enableZoneHotspots();
    int beginZoneTransition(int unused, int zoneIndex);
    void playMusic();
    void flushSound();
    void playSound(int soundId);
    void initializeAudio();
    void prepareDragImage(int restoreOnly);
    void dropItem(int x, int y, Tile *item);
    void present(CDC *dc);
    void initializeEntityTiles();
    void updateEntities();
    int objectAt(int dx, int dy, int x, int y);
    int useExit(ZoneHotspot *object);
    int useAlternateExit(ZoneHotspot *object);
    int tryExit();
    void processCellObjects();
    void performActorAction(int mode);
    void attackTiles(int column, int row, int dx, int dy, int phase);
    void usePortal(ZoneHotspot *hotspot);
    int classifyInteraction(int x, int y);
    void interactAt(int x, int y, int dx, int dy);
    void animateTransition();
    void redrawActorCell();
    void refreshActorFrame();
    void moveActor(int dx, int dy);
    void cyclePalette();
    void confirmQuit();
    void drawWeapon(CDC *dc);
    void drawWeaponCharge(CDC *dc);
    void drawCheckerboard();
    void drawMapStatus(CDC *dc);
    void drawStatusBorder(CDC *dc);
    void drawStatus(CDC *dc);
    BOOL showConversation(const CString& text, int x, int y,
        BOOL fixedPosition);
    void adjustStatus(int amount);
    void activateTile(Tile *tile);
    void removeInventoryItem(Tile *tileResource);
    void drawInformation(CDC *dc);
    void drawExplosionFrame();
    void applyExplosionDamage(int x, int y);

protected:
    void OnUpdateOptionsStatistics(CCmdUI *ui);
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    afx_msg void OnDestroy();
    afx_msg void OnKeyUp(UINT key, UINT repeat, UINT flags);
    afx_msg void OnUpdateOptionsPause(CCmdUI *ui);
    afx_msg void OnUpdateOptionsSpeed(CCmdUI *ui);
    afx_msg void OnUpdateOptionsWorldSize(CCmdUI *ui);
    afx_msg void OnCommand5001();
    afx_msg void OnCommand5003();
    afx_msg void OnCommand5002();
    afx_msg HBRUSH OnCtlColor(CDC *dc, CWnd *wnd, UINT kind);
    afx_msg void OnWindowHideme();
    afx_msg void OnOptionsDifficulty();
    afx_msg void OnOptionsSpeed();
    afx_msg void OnOptionsWorldSize();
    afx_msg void OnOptionsStatistics();
    afx_msg void OnLButtonDown(UINT, CPoint);
    afx_msg void OnLButtonUp(UINT, CPoint);
    afx_msg BOOL OnSetCursor(CWnd*, UINT, UINT);
    afx_msg void OnMouseMove(UINT, CPoint);
    afx_msg void OnRButtonDown(UINT, CPoint);
    void checkCheatCodes();
    afx_msg void OnKeyDown(UINT, UINT, UINT);
    afx_msg void OnTimer(UINT);
    afx_msg void OnVScroll(UINT, UINT, CScrollBar*);
    afx_msg void OnAppExit();
    afx_msg void OnOptionsPause();
    afx_msg void OnChar(UINT, UINT, UINT);
    afx_msg void OnUpdateOptionsDifficulty(CCmdUI *ui);
    DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG  // AppWizard release accessor (Indy DESKVIEW.H keeps the same)
inline CDeskcppDoc *CDeskcppView::GetDocument()
   { return (CDeskcppDoc *)m_pDocument; }
#endif

#define SOUND_ID_ITEM_USE        0
#define SOUND_ID_PUSH            1
#define SOUND_ID_ITEM_PICKUP     3
#define SOUND_ID_PLAYER_HURT     4
#define SOUND_ID_ENTITY_HIT      5
#define SOUND_ID_NO_GO           6
#define SOUND_ID_LARGE_EXPLOSION  11
#define SOUND_ID_SABER_DRAW      31
#define SOUND_ID_WEAPON_READY    32
#define SOUND_ID_GRENADE         33
#define SOUND_ID_LOCATOR         34
#define SOUND_ID_MAP_CLOSE       35
#define SOUND_ID_VADER           37
#define SOUND_ID_R2D2_1          42
#define SOUND_ID_R2D2_2          43
#define SOUND_ID_TRANSPORT       49
#define SOUND_ID_FORCE_READY     52

// These waves follow the music option rather than the sound-effects option.
#define MUSIC_ID_CANTINA         55
#define MUSIC_ID_FLOURISH        58
#define MUSIC_ID_IMPERIAL_THEME  59
#define MUSIC_ID_MYSTERY         60
#define MUSIC_ID_OPENING         61
#define MUSIC_ID_DEFEAT          62
#define MUSIC_ID_VICTORY         63

#include "GAMESIZE.H"

#endif
