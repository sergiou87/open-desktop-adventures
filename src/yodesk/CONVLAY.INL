// Shared body; releases retain different native definition boundaries.
namespace oda::yoda
{
void ConversationController::LayoutControls()
{
    int halfWidth = m_nWidth / 2;
    int rightEdge;
    int x, y;
    if (m_pView->m_pState->activeZone->width <= SCREEN_GRID_SIZE || m_bFixedPosition) {
        x = m_nAnchorX - halfWidth;
        if (x < 16) {
            x = 6;
            if (m_nAnchorX < 32)
                m_nTailX = 16;
            else
                m_nTailX = m_nAnchorX;
        } else {
            rightEdge = m_nAnchorX + halfWidth;
            if (rightEdge > 284) {
                x = 284 - m_nWidth;
                if (m_nAnchorX > 256)
                    m_nTailX = 268;
                else
                    m_nTailX = m_nAnchorX;
            } else
                m_nTailX = m_nAnchorX;
        }
    } else {
        if (m_nAnchorX - m_pView->m_pState->viewport.left - halfWidth < 16) {
            x = m_pView->m_pState->viewport.left + 6;
            if (m_nAnchorX < 32)
                m_nTailX = 16;
            else
                m_nTailX = m_nAnchorX;
        } else if (!m_bFixedPosition) {
            if (m_pView->m_pState->viewport.right - m_nAnchorX - halfWidth < 6) {
                x = m_pView->m_pState->viewport.right - m_nWidth - 6;
                if (m_nAnchorX > 544)
                    m_nTailX = 560;
                else
                    m_nTailX = m_nAnchorX;
            } else {
                x = m_nAnchorX - halfWidth;
                m_nTailX = m_nAnchorX;
            }
        } else {
            rightEdge = halfWidth + m_nAnchorX;
            if (rightEdge > 284) {
                x = 284 - m_nWidth;
                if (m_nAnchorX > 256)
                    m_nTailX = 268;
                else
                    m_nTailX = m_nAnchorX;
            } else {
                m_nTailX = m_nAnchorX;
                x = m_nAnchorX - halfWidth;
            }
        }
    }
    if (!m_bFixedPosition) {
        if (m_nAnchorY - m_pView->m_pState->viewport.top >= m_nHeight + 30) {
            m_nSide = 1;
            y = m_nAnchorY - m_nHeight - 30;
        } else {
            y = m_nAnchorY + 30;
            m_nSide = 2;
        }
    } else if (m_nHeight + 30 <= m_nAnchorY) {
        m_nSide = 1;
        y = m_nAnchorY - m_nHeight - 30;
    } else {
        y = m_nAnchorY;
        if (y == 0) y += 34;
        m_nSide = 2;
    }
    drawBubble(x, y, 0);
}
} // namespace oda::yoda
