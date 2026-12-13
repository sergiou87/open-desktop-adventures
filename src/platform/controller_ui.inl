// Game-aware controller layer shared by both engines. Include it after the game's DESKDOC.H and
// DESKVIEW.H (inside the game's namespace, if any). It never changes game state directly: every
// action is the original mouse input a desktop player would produce (MfxPadPointer), and its
// cursors are drawn on a copy of each presented frame (MfxSetPresentOverlay).
//
//   playing    LB/RB select an inventory row (scrolling the original scrollbar), X uses it
//   dragging   directions move a cursor over the playfield tiles and, past the right edge, the
//              weapon and health slots; A/X drop there, B cancels the drag
//   overview   directions move a cursor over the world map; A/X select the sector, B closes
//
// Everything else falls through to the plain bindings (pad_bindings.h). Include <mfxpad.h>,
// <mfxplat.h>, <mfxruntime.h>, <microfx.h>, <vector> and game_layout.h first; define
// ODA_CONTROLLER_INDY for Indy.

namespace controller_ui
{
enum class Target { tile, weapon, status };

struct State {
    int selection = -1;
    bool dragging = false; // controller/keyboard targeting owns the current drag
    Target target = Target::tile;
    int column = 0, row = 0;
    bool overview = false;
    int mapColumn = 0, mapRow = 0;
} state;

inline CDeskcppView *active_view()
{
    CWinApp *app = AfxGetApp();
    auto *frame = app ? static_cast<CFrameWnd *>(app->m_pMainWnd) : nullptr;
    return frame ? static_cast<CDeskcppView *>(frame->GetActiveView()) : nullptr;
}

inline int dialog_context()
{
#ifdef ODA_CONTROLLER_INDY
    return 0; // Indy speech already enters CDialog's modal context.
#else
    auto *view = active_view();
    return view && view->GetDocument() && view->GetDocument()->mode == GAME_MODE_DIALOG &&
           view->m_bBusy && view->m_pSpeechDlg;
#endif
}

inline int document_map_column(CDeskcppDoc *document)
{
#ifdef ODA_CONTROLLER_INDY
    return document->column;
#else
    return document->mapColumn;
#endif
}

inline int document_map_row(CDeskcppDoc *document)
{
#ifdef ODA_CONTROLLER_INDY
    return document->row;
#else
    return document->mapRow;
#endif
}

inline bool in_overview(CDeskcppDoc *document)
{
    return document->mode == GAME_MODE_SCREEN && document->transition == SCREEN_KIND_OVERVIEW;
}

inline bool in_drag(CDeskcppView *view)
{
    return view->GetDocument()->mode == GAME_MODE_DRAGGING && view->bDrag == 1;
}

inline int scroll_position(CDeskcppView *view)
{
    int position = view->m_pScrollBar ? view->m_pScrollBar->m_position : 0;
    return position < 0 ? 0 : position;
}

// The originals' WM_SETCURSOR reads the position stored by the previous WM_MOUSEMOVE (a real
// mouse sends a stream of them), so each jump is delivered twice to settle cursor and drag icon.
inline void point(int x, int y)
{
    MfxPadPointer(MFXPLAT_EV_MOUSEMOVE, x, y);
    MfxPadPointer(MFXPLAT_EV_MOUSEMOVE, x, y);
}

inline void click(int x, int y)
{
    point(x, y);
    MfxPadPointer(MFXPLAT_EV_LDOWN, x, y);
    MfxPadPointer(MFXPLAT_EV_LUP, x, y);
}

inline void right_click(int x, int y)
{
    point(x, y);
    MfxPadPointer(MFXPLAT_EV_RDOWN, x, y);
    MfxPadPointer(MFXPLAT_EV_RUP, x, y);
}

// Right-stick cardinal attack: right-click inside the corresponding 16px playfield edge band,
// where OnMouseMove always resolves a pure N/S/W/E direction regardless of actor position.
inline int attack_direction(CDeskcppDoc *document, int button)
{
    const RECT &play = document->playRect;
    const int midX = (play.left + play.right) / 2;
    const int midY = (play.top + play.bottom) / 2;
    switch (button) {
    case MFXPAD_RS_UP: right_click(midX, play.top + 4); return 1;
    case MFXPAD_RS_DOWN: right_click(midX, play.bottom - 4); return 1;
    case MFXPAD_RS_LEFT: right_click(play.left + 4, midY); return 1;
    case MFXPAD_RS_RIGHT: right_click(play.right - 4, midY); return 1;
    default: return 0;
    }
}

inline POINT center(const RECT &rect)
{
    return {(rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2};
}

inline RECT target_rect(CDeskcppDoc *document)
{
    switch (state.target) {
    case Target::weapon: return document->weaponRect;
    case Target::status: return document->statusRc;
    default: break;
    }
    const RECT &play = document->playRect;
    const int x0 = state.column * TILE_PIXEL_SIZE;
    const int y0 = state.row * TILE_PIXEL_SIZE;
    return {oda::layout::logical_to_play_x(play, x0),
            oda::layout::logical_to_play_y(play, y0),
            oda::layout::logical_to_play_x(play, x0 + TILE_PIXEL_SIZE),
            oda::layout::logical_to_play_y(play, y0 + TILE_PIXEL_SIZE)};
}

inline RECT map_cell_rect(CDeskcppDoc *document)
{
    const RECT &play = document->playRect;
    const int x0 = MAP_MARGIN + state.mapColumn * MAP_CELL_SIZE;
    const int y0 = MAP_MARGIN + state.mapRow * MAP_CELL_SIZE;
    return {oda::layout::logical_to_play_x(play, x0),
            oda::layout::logical_to_play_y(play, y0),
            oda::layout::logical_to_play_x(play, x0 + MAP_CELL_SIZE),
            oda::layout::logical_to_play_y(play, y0 + MAP_CELL_SIZE)};
}

inline void point_at_target(CDeskcppDoc *document)
{
    const POINT target = center(target_rect(document));
    point(target.x, target.y);
}

inline void begin_target(CDeskcppDoc *document)
{
    state.dragging = true;
    state.target = Target::tile;
    state.column = (document->actorX - document->viewport.left) / TILE_PIXEL_SIZE;
    state.row = (document->actorY - document->viewport.top) / TILE_PIXEL_SIZE;
}

inline bool select_item(CDeskcppView *view, int step)
{
    CDeskcppDoc *document = view->GetDocument();
    const int count = document->inventory.GetSize();
    if (count <= 0) {
        state.selection = -1;
        return true;
    }
    int selection = state.selection < 0 ? 0 : state.selection + step;
    if (selection < 0) selection = 0;
    if (selection >= count) selection = count - 1;
    state.selection = selection;
    // Keep the row visible through the original scrollbar's own line notifications.
    if (view->m_pScrollBar) {
        for (int guard = 0; guard < count && selection < scroll_position(view); ++guard)
            view->SendMessage(WM_VSCROLL, SB_LINEUP, (LPARAM)view->m_pScrollBar->m_hWnd);
        for (int guard = 0;
             guard < count && selection >= scroll_position(view) + INVENTORY_VISIBLE_ITEMS; ++guard)
            view->SendMessage(WM_VSCROLL, SB_LINEDOWN, (LPARAM)view->m_pScrollBar->m_hWnd);
    }
    return true;
}

inline bool use_item(CDeskcppView *view)
{
    CDeskcppDoc *document = view->GetDocument();
    const int count = document->inventory.GetSize();
    if (state.selection < 0 || state.selection >= count) return false;
    const int visible = state.selection - scroll_position(view);
    if (visible < 0 || visible >= INVENTORY_VISIBLE_ITEMS) return false;
    const RECT &items = document->itemsBox;
    click(items.left + TILE_PIXEL_SIZE / 2,
          items.top + visible * TILE_PIXEL_SIZE + TILE_PIXEL_SIZE / 2);
    // If the original lifted the item, its drag icon starts over the hero.
    begin_target(document);
    point_at_target(document);
    return true;
}

inline void move_target(CDeskcppDoc *document, int button)
{
    const int last = VIEWPORT_SIZE / TILE_PIXEL_SIZE - 1;
    switch (button) {
    case MFXPAD_LEFT:
        if (state.target == Target::status)
            state.target = Target::weapon;
        else if (state.target == Target::weapon)
            state.target = Target::tile;
        else if (state.column > 0)
            --state.column;
        break;
    case MFXPAD_RIGHT:
        if (state.target == Target::weapon)
            state.target = Target::status;
        else if (state.target == Target::tile && state.column < last)
            ++state.column;
        else if (state.target == Target::tile)
            state.target = Target::weapon;
        break;
    case MFXPAD_UP:
        if (state.target == Target::tile && state.row > 0) --state.row;
        break;
    case MFXPAD_DOWN:
        if (state.target == Target::tile && state.row < last) ++state.row;
        break;
    }
    point_at_target(document);
}

inline int handle(int button, int down, int)
{
    if (!down) return 1;
    CDeskcppView *view = active_view();
    if (!view || !view->GetDocument()) return 0;
    CDeskcppDoc *document = view->GetDocument();
    const bool direction = button >= MFXPAD_UP && button <= MFXPAD_RIGHT;

#ifndef ODA_CONTROLLER_INDY
    if (dialog_context()) {
        // Yoda's keyboard loop calls OnUp/OnDown even for speech without scroll buttons.
        // Controller navigation must not reach those handlers unless scrolling is offered.
        if (button == MFXPAD_UP) return !view->m_button2.IsWindowVisible();
        if (button == MFXPAD_DOWN) return !view->m_button3.IsWindowVisible();
        return 0;
    }
#endif

    if (in_overview(document)) {
        if (!state.overview) {
            state.overview = true;
            state.mapColumn = document_map_column(document);
            state.mapRow = document_map_row(document);
        }
        if (direction) {
            const int dx = button == MFXPAD_LEFT ? -1 : button == MFXPAD_RIGHT ? 1 : 0;
            const int dy = button == MFXPAD_UP ? -1 : button == MFXPAD_DOWN ? 1 : 0;
            state.mapColumn += dx;
            state.mapRow += dy;
            if (state.mapColumn < 0) state.mapColumn = 0;
            if (state.mapColumn > WORLD_GRID_LAST) state.mapColumn = WORLD_GRID_LAST;
            if (state.mapRow < 0) state.mapRow = 0;
            if (state.mapRow > WORLD_GRID_LAST) state.mapRow = WORLD_GRID_LAST;
            const POINT cell = center(map_cell_rect(document));
            point(cell.x, cell.y);
            return 1;
        }
        if (button == MFXPAD_A || button == MFXPAD_X) {
            const POINT cell = center(map_cell_rect(document));
            click(cell.x, cell.y);
            return 1;
        }
        if (button == MFXPAD_B) {
            // Outside the sector grid: the original closes the overview.
            click(document->playRect.left + 1, document->playRect.top + 1);
            return 1;
        }
        return 0;
    }
    state.overview = false;

    if (in_drag(view)) {
        if (!state.dragging) begin_target(document); // take over an item picked up with the mouse
        if (direction) {
            move_target(document, button);
            return 1;
        }
        if (button == MFXPAD_A || button == MFXPAD_X) {
            const POINT target = center(target_rect(document));
            click(target.x, target.y);
            state.dragging = false;
            return 1;
        }
        if (button == MFXPAD_B) {
            // The original abandons a drag when the pointer reaches the inventory's right edge.
            point(document->itemsBox.right + 1, document->itemsBox.top + 1);
            state.dragging = false;
            return 1;
        }
        return 0;
    }
    state.dragging = false;

    if (button >= MFXPAD_RS_UP && button <= MFXPAD_RS_RIGHT) {
        if (document->mode == GAME_MODE_IDLE ||
            (document->mode == GAME_MODE_WALKING && view->kbCtl == 1))
            return attack_direction(document, button);
        return 0;
    }
    if (document->mode != GAME_MODE_IDLE) return 0;
    if (button == MFXPAD_LB) return select_item(view, -1);
    if (button == MFXPAD_RB) return select_item(view, 1);
    if (button == MFXPAD_X) return use_item(view);
    return 0;
}

inline BYTE nearest(const MFXDIB *frame, int red, int green, int blue)
{
    int best = 0, distance = 1 << 30;
    for (int i = 0; i < 256; ++i) {
        const int dr = frame->pPal[i].rgbRed - red, dg = frame->pPal[i].rgbGreen - green,
                  db = frame->pPal[i].rgbBlue - blue;
        const int d = dr * dr + dg * dg + db * db;
        if (d < distance) {
            distance = d;
            best = i;
        }
    }
    return (BYTE)best;
}

// A two-tone frame (light outside, dark inside) stays visible over any artwork.
inline void outline(MFXDIB *frame, RECT rect, int yOffset)
{
    const BYTE light = nearest(frame, 255, 255, 0), dark = nearest(frame, 0, 0, 0);
    const int pitch = MfxDIBPitch(frame);
    auto plot = [&](int x, int y, BYTE color) {
        y += yOffset;
        if (x >= 0 && y >= 0 && x < frame->nWidth && y < frame->nHeight)
            frame->pBits[y * pitch + x] = color;
    };
    for (int ring = 0; ring < 2; ++ring) {
        const BYTE color = ring ? dark : light;
        const int left = rect.left - 2 + ring, top = rect.top - 2 + ring;
        const int right = rect.right + 1 - ring, bottom = rect.bottom + 1 - ring;
        for (int x = left; x <= right; ++x) {
            plot(x, top, color);
            plot(x, bottom, color);
        }
        for (int y = top; y <= bottom; ++y) {
            plot(left, y, color);
            plot(right, y, color);
        }
    }
}

// Console UI: what the controller does right now, in the margin under the playfield and HUD.
inline void draw_hints(CDeskcppView *view, CDeskcppDoc *document, MFXDIB *frame, int yOffset)
{
    if (!oda::console_ui() || MfxPadDialogContext()) return;
    const bool es = MfxIsSpanish();
    std::vector<MFXHINT> hints;
    if (in_overview(document)) {
        hints = {{"+", es ? "Sector" : "Sector"},
                 {"A", es ? "Elegir" : "Select"},
                 {"B", es ? "Cerrar" : "Close"}};
    } else if (in_drag(view)) {
        hints = {{"+", es ? "Destino" : "Target"},
                 {"A", es ? "Soltar" : "Drop"},
                 {"B", es ? "Cancelar" : "Cancel"}};
    } else {
#ifdef ODA_CONTROLLER_INDY
        const char *map = es ? "Mapa" : "Map";
#else
        const char *map = es ? "Localizador" : "Locator";
#endif
        hints = {{"+", es ? "Andar" : "Walk", "Arrows"},
                 {"A", es ? "Atacar" : "Attack", "Space"},
                 {"B", es ? "Empujar" : "Push", "Shift"},
                 {"LB RB", es ? "Objeto" : "Item", "Q E"},
                 {"X", es ? "Usar" : "Use", "I"},
#ifdef ODA_CONTROLLER_INDY
                 {"Y", map, "M"},
#else
                 {"Y", map, "L"},
#endif
                 {"Start", es ? "Men\xFA" : "Menu", "Esc"}};
    }
    const RECT &play = document->playRect;
    const RECT &scroll = document->scrollRc;
#ifdef __PSP__
    const int top = play.bottom + ODA_UI_PLAY_BEVEL + 2;
    const int height = 18;
#else
    const int top = play.bottom + ODA_UI_PLAY_BEVEL + 3;
    const int height = 20;
#endif
    MfxDrawHintStrip(frame, yOffset, play.left - ODA_UI_PLAY_BEVEL, top,
                     scroll.right + ODA_UI_PANEL_BEVEL, top + height, hints.data(),
                     (int)hints.size());
}

inline void draw(MFXDIB *frame, int yOffset)
{
    CDeskcppView *view = active_view();
    CDeskcppDoc *document = view ? view->GetDocument() : nullptr;
    if (!document) return;
    // Dialogs and the pause menu own input and draw over the playfield: no game cursors then.
    if (MfxPadDialogContext()) return;
#ifdef __PSP__
    static int s_lastSel = -99, s_lastScroll = -99, s_lastMode = -99;
    const int curScroll = scroll_position(view);
    const int curMode = (in_overview(document) ? 1 : 0) | (state.overview ? 2 : 0) |
                        (in_drag(view) ? 4 : 0) | (state.dragging ? 8 : 0);
    if (state.selection != s_lastSel || curScroll != s_lastScroll || curMode != s_lastMode) {
        s_lastSel = state.selection;
        s_lastScroll = curScroll;
        s_lastMode = curMode;
        MfxPspMarkUiDirty();
    }
#endif
    draw_hints(view, document, frame, yOffset);
    if (in_overview(document)) {
        if (state.overview) {
#ifdef __PSP__
            MfxPspSetOverlayInPlayfield(1);
#endif
            outline(frame, map_cell_rect(document), yOffset);
        }
        return;
    }
    if (in_drag(view) && state.dragging) {
#ifdef __PSP__
        MfxPspSetOverlayInPlayfield(1);
#endif
        outline(frame, target_rect(document), yOffset);
        return;
    }
    const int count = document->inventory.GetSize();
    if (state.selection >= count) state.selection = count - 1;
    const int visible = state.selection - scroll_position(view);
    if (state.selection >= 0 && visible >= 0 && visible < INVENTORY_VISIBLE_ITEMS) {
        RECT row = document->itemsBox;
        row.top += visible * TILE_PIXEL_SIZE;
        row.bottom = row.top + TILE_PIXEL_SIZE;
        outline(frame, row, yOffset);
    }
}

inline void install()
{
    state = {};
#ifdef __PSP__
    MfxPspEnablePlayLayer(oda::layout::current().play, ODA_UI_PLAY_SIZE, ODA_UI_PLAY_SIZE);
#endif
    MfxPadSetHandler(handle, dialog_context);
    MfxSetPresentOverlay(draw);
}
} // namespace controller_ui
