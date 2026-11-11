// Origin: none (shared declarations)
#ifndef CONVERSE_H
#define CONVERSE_H

// Plain controller; original spelling remains inferred. The real View
// caller's automatic storage and observed fields occupy200 bytes.
// The real caller constructs it automatically; CString owns its text,
// while the copied wave-session handle remains borrowed.
namespace oda::yoda
{
class ConversationController
{
    ConversationController(CDeskcppView *view);
    ~ConversationController();
    friend class CDeskcppView;

  public:
    // Low scalar semantics/names remain inferred from initialization and Indy.
    int m_nLegacy;
    BOOL m_bActive;
    int m_nInactive;
    BOOL m_bPainted;
    int m_nAnchorX, m_nAnchorY, m_nTailX, m_nSide;
    int m_nLines, m_nTopLine, m_nLineHeight;
    // Unrecovered storage [44,48); zero lifetime/data credit.
    unsigned char unrecovered_002C[4];
    int m_nCharWidth;
    // Unrecovered storage [52,60); zero lifetime/data credit.
    unsigned char unrecovered_0034[8];
    int m_nEditWidth, m_nTextHeight, m_nHeight, m_nWidth;
    // Unrecovered storage [76,84); zero lifetime/data credit.
    unsigned char unrecovered_004C[8];
    BOOL m_bFixedPosition;
    BOOL m_bAtEnd;
    CRect m_bubble, m_okBounds, m_upBounds, m_downBounds, m_textBounds;
    int m_nLineCount, m_nBottomLine;
    CWnd *m_pParent;
    CString m_text;
    BOOL m_bScrollable;
    CDeskcppView *m_pView;
    HANDLE m_hWaveMix;

  public:
    BOOL RunModal();
    void LayoutControls();
    void drawBubble(int x, int y, int unused);
    void OnDown();
    void OnUp();
    void OnTimer(UINT timerId);
};

} // namespace oda::yoda
#endif
