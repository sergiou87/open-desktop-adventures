// Shared body; releases retain different native definition boundaries.
// The ownDC tail preserves the original DC reload and release sequence.
void CDeskcppView::drawCheckerboard()
{
#if !_SPANISH
    // English: 1 unused local (round dcb-assoc-1 sweep).
    int symbolPhaseLocal00;
#endif
#if _SPANISH
    // Unused stand-ins for unknown original locals (symbol-phase, zero-credit).
    int symbolPhaseLocal0;
#endif
#if !_SPANISH
    // Source-form hypothesis: C-style opening declarations, original init points.
    // pixels first: with the retained declaration context its record key
    // groups pixels + column before the strength-reduced row offset.
    unsigned char *pixels;
    int row;
    int column;
#endif
    BOOL ownDC = TRUE;
    CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
    if (dc == NULL)
        return;
    CPalette *oldPalette = dc->SelectPalette(m_pState->palette, FALSE);
#if _SPANISH
    unsigned char *pixels = m_pState->bitmap->dibPixels();
    for (int row = 0; row < 576; ++row)
#else
    pixels = m_pState->bitmap->dibPixels();
    for (row = 0; row < 576; ++row)
#endif
    {
#if _SPANISH
        for (int column = 0; column < 576; ++column)
#else
        for (column = 0; column < 576; ++column)
#endif
        {
            if ((row * column) % 2 == 0)
                pixels[row * 576 + column] = 0;
        }
    }
    m_pState->bitmap->blitTo(dc, 8, 7, 288, 288,
        m_pState->viewport.left, m_pState->viewport.top);
    if (ownDC)
    {
        dc->SelectPalette(oldPalette, FALSE);
        ::ReleaseDC(m_hWnd, dc->m_hDC);
    }
#if _SPANISH
    int symbolPhaseLocal1, symbolPhaseLocal2;
#endif
}
