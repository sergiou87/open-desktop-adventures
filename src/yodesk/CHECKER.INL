// Shared body; releases retain different native definition boundaries.
// The ownDC tail preserves the original DC reload and release sequence.
namespace oda::yoda
{
void CDeskcppView::drawCheckerboard()
{
    // Source-form hypothesis: C-style opening declarations, original init points.
    // pixels first: with the retained declaration context its record key
    // groups pixels + column before the strength-reduced row offset.
    unsigned char *pixels;
    int row;
    int column;
    BOOL ownDC = TRUE;
    CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
    if (dc == NULL) return;
    CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
    pixels = m_pState->bitmap->dibPixels();
    for (row = 0; row < 576; ++row)
    {
        for (column = 0; column < 576; ++column)
        {
            if ((row * column) % 2 == 0) pixels[row * 576 + column] = 0;
        }
    }
    m_pState->bitmap->blitTo(dc, m_pState->playRect.left, m_pState->playRect.top, ODA_UI_PLAY_SIZE,
                             ODA_UI_PLAY_SIZE, m_pState->viewport.left, m_pState->viewport.top);
    if (ownDC) {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(m_hWnd, dc->m_hDC);
    }
}
} // namespace oda::yoda
