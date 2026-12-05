#pragma once

#include <windows.h>

#include "game_ui_mode.h"

#define ODA_UI_MENU_HEIGHT 19
#define ODA_UI_OUTER_BEVEL 3
#define ODA_UI_PLAY_BEVEL 3
#define ODA_UI_PANEL_BEVEL 2
#define ODA_UI_CELL_BEVEL 1
#define ODA_UI_PLAY_LEFT 12
#define ODA_UI_PLAY_TOP 12
#define ODA_UI_PLAY_SIZE 288
#define ODA_UI_PLAY_RIGHT (ODA_UI_PLAY_LEFT + ODA_UI_PLAY_SIZE)
#define ODA_UI_PLAY_BOTTOM (ODA_UI_PLAY_TOP + ODA_UI_PLAY_SIZE)
#define ODA_UI_PLAY_INVENTORY_GAP 7
#define ODA_UI_INVENTORY_LEFT (ODA_UI_PLAY_RIGHT + ODA_UI_PLAY_INVENTORY_GAP)
#define ODA_UI_INVENTORY_TOP (ODA_UI_PLAY_TOP - ODA_UI_CELL_BEVEL)
#define ODA_UI_INVENTORY_WIDTH 182
#ifdef __PSP__
#define ODA_UI_INVENTORY_ROWS 6
#define ODA_UI_PLAY_DISPLAY_SIZE 240
#else
#define ODA_UI_INVENTORY_ROWS 7
#define ODA_UI_PLAY_DISPLAY_SIZE ODA_UI_PLAY_SIZE
#endif
#define ODA_UI_INVENTORY_ROW_HEIGHT 32
#define ODA_UI_INVENTORY_RIGHT (ODA_UI_INVENTORY_LEFT + ODA_UI_INVENTORY_WIDTH)
#define ODA_UI_INVENTORY_BOTTOM                                                                    \
    (ODA_UI_INVENTORY_TOP + ODA_UI_INVENTORY_ROWS * ODA_UI_INVENTORY_ROW_HEIGHT)
#define ODA_UI_INVENTORY_SCROLL_GAP 7
#define ODA_UI_SCROLLBAR_WIDTH 16
#define ODA_UI_SCROLLBAR_LEFT (ODA_UI_INVENTORY_RIGHT + ODA_UI_INVENTORY_SCROLL_GAP)
#define ODA_UI_SCROLLBAR_RIGHT (ODA_UI_SCROLLBAR_LEFT + ODA_UI_SCROLLBAR_WIDTH)
#define ODA_UI_CLIENT_RIGHT_MARGIN 13
#define ODA_UI_CLIENT_BOTTOM_MARGIN 14
#define ODA_UI_CLIENT_WIDTH (ODA_UI_SCROLLBAR_RIGHT + ODA_UI_CLIENT_RIGHT_MARGIN)
#define ODA_UI_CLIENT_HEIGHT (ODA_UI_PLAY_BOTTOM + ODA_UI_CLIENT_BOTTOM_MARGIN)
#define ODA_UI_ITEM_TEXT_LEFT 4
#define ODA_UI_ITEM_TEXT_TOP 8
#define ODA_UI_ICON_SIZE 32
#define ODA_UI_STATUS_SIZE 33
#define ODA_UI_LOCATOR_SIZE 40
#define ODA_UI_LOCATOR_ERASE_MARGIN 4
#define ODA_UI_LOCATOR_CENTER_X 11
#define ODA_UI_LOCATOR_WEST_X (-3)
#define ODA_UI_LOCATOR_EAST_X 26
#define ODA_UI_LOCATOR_MIDDLE_Y 14
#define ODA_UI_LOCATOR_SOUTH_Y 29

// Keep each game's original lower-panel arrangement, relative to the inventory's lower-left.
#define ODA_UI_INDY_LOCATOR_DX 18
#define ODA_UI_INDY_WEAPON_DX 77
#define ODA_UI_INDY_STATUS_DX 136
#define ODA_UI_YODA_LOCATOR_DX 14
#define ODA_UI_YODA_WEAPON_DX 93
#define ODA_UI_YODA_CHARGE_DX 77
#define ODA_UI_YODA_CHARGE_WIDTH 9
#define ODA_UI_YODA_STATUS_DX 150
#ifdef __PSP__
#define ODA_UI_INDY_LOCATOR_DY 8
#define ODA_UI_INDY_WEAPON_DY 13
#define ODA_UI_YODA_LOCATOR_DY 6
#define ODA_UI_YODA_WEAPON_DY 11
#else
#define ODA_UI_INDY_LOCATOR_DY 15
#define ODA_UI_INDY_WEAPON_DY 21
#define ODA_UI_YODA_LOCATOR_DY 11
#define ODA_UI_YODA_WEAPON_DY 17
#endif
#define ODA_UI_YODA_STATUS_DY (ODA_UI_YODA_WEAPON_DY - 1)

#define ODA_UI_INDY_LOCATOR_LEFT (ODA_UI_INVENTORY_LEFT + ODA_UI_INDY_LOCATOR_DX)
#define ODA_UI_INDY_LOCATOR_TOP (ODA_UI_INVENTORY_BOTTOM + ODA_UI_INDY_LOCATOR_DY)
#define ODA_UI_INDY_WEAPON_LEFT (ODA_UI_INVENTORY_LEFT + ODA_UI_INDY_WEAPON_DX)
#define ODA_UI_INDY_WEAPON_TOP (ODA_UI_INVENTORY_BOTTOM + ODA_UI_INDY_WEAPON_DY)
#define ODA_UI_INDY_STATUS_LEFT (ODA_UI_INVENTORY_LEFT + ODA_UI_INDY_STATUS_DX)
#define ODA_UI_INDY_STATUS_TOP ODA_UI_INDY_WEAPON_TOP
#define ODA_UI_YODA_LOCATOR_LEFT (ODA_UI_INVENTORY_LEFT + ODA_UI_YODA_LOCATOR_DX)
#define ODA_UI_YODA_LOCATOR_TOP (ODA_UI_INVENTORY_BOTTOM + ODA_UI_YODA_LOCATOR_DY)
#define ODA_UI_YODA_WEAPON_LEFT (ODA_UI_INVENTORY_LEFT + ODA_UI_YODA_WEAPON_DX)
#define ODA_UI_YODA_WEAPON_TOP (ODA_UI_INVENTORY_BOTTOM + ODA_UI_YODA_WEAPON_DY)
#define ODA_UI_YODA_CHARGE_LEFT (ODA_UI_INVENTORY_LEFT + ODA_UI_YODA_CHARGE_DX)
#define ODA_UI_YODA_STATUS_LEFT (ODA_UI_INVENTORY_LEFT + ODA_UI_YODA_STATUS_DX)
#define ODA_UI_YODA_STATUS_TOP (ODA_UI_INVENTORY_BOTTOM + ODA_UI_YODA_STATUS_DY)

// Console (--ui console): a 16:9 canvas, integer-scaled to 720p/1080p/4K. The playfield is
// vertically centered with equal outer margins; a wider inventory and the scrollbar form the
// right-hand HUD, and each game's lower controls are centered beneath the inventory.
// On PSP (480x272), render the UI/HUD/text 1:1 at native 480x272 with a 240x240 playfield
// viewport (hardware-scaled from 288x288) so every line of text is pixel-sharp.
#ifdef __PSP__
#define ODA_UI_CONSOLE_CLIENT_WIDTH 480
#define ODA_UI_CONSOLE_CLIENT_HEIGHT 272
#define ODA_UI_CONSOLE_PLAY_LEFT 6
#define ODA_UI_CONSOLE_PLAY_TOP 6
#define ODA_UI_CONSOLE_INVENTORY_WIDTH 192
#define ODA_UI_CONSOLE_SCROLLBAR_RIGHT (ODA_UI_CONSOLE_CLIENT_WIDTH - 10)
#else
#define ODA_UI_CONSOLE_CLIENT_WIDTH 640
#define ODA_UI_CONSOLE_CLIENT_HEIGHT 360
#define ODA_UI_CONSOLE_MARGIN ((ODA_UI_CONSOLE_CLIENT_HEIGHT - ODA_UI_PLAY_SIZE) / 2)
#define ODA_UI_CONSOLE_PLAY_LEFT ODA_UI_CONSOLE_MARGIN
#define ODA_UI_CONSOLE_PLAY_TOP ODA_UI_CONSOLE_MARGIN
#define ODA_UI_CONSOLE_INVENTORY_WIDTH 224
#define ODA_UI_CONSOLE_SCROLLBAR_RIGHT (ODA_UI_CONSOLE_CLIENT_WIDTH - ODA_UI_CONSOLE_MARGIN)
#endif
#define ODA_UI_CONSOLE_SCROLLBAR_LEFT (ODA_UI_CONSOLE_SCROLLBAR_RIGHT - ODA_UI_SCROLLBAR_WIDTH)
#define ODA_UI_CONSOLE_INVENTORY_RIGHT (ODA_UI_CONSOLE_SCROLLBAR_LEFT - ODA_UI_INVENTORY_SCROLL_GAP)
#define ODA_UI_CONSOLE_INVENTORY_LEFT                                                              \
    (ODA_UI_CONSOLE_INVENTORY_RIGHT - ODA_UI_CONSOLE_INVENTORY_WIDTH)
#define ODA_UI_CONSOLE_INVENTORY_TOP (ODA_UI_CONSOLE_PLAY_TOP - ODA_UI_CELL_BEVEL)
#define ODA_UI_CONSOLE_LOWER_LEFT                                                                  \
    (ODA_UI_CONSOLE_INVENTORY_LEFT + (ODA_UI_CONSOLE_INVENTORY_WIDTH - ODA_UI_INVENTORY_WIDTH) / 2)

// Original Yoda speech controls include its old playfield origin in their offsets.
#define ODA_UI_YODA_ORIGINAL_PLAY_LEFT 8
#define ODA_UI_YODA_ORIGINAL_PLAY_TOP 7
#define ODA_UI_YODA_SPEECH_INSET_X 7
#define ODA_UI_YODA_SPEECH_INSET_Y 5
#define ODA_UI_DRAG_PANEL_BOTTOM_MARGIN 5
#define ODA_UI_YODA_DRAG_PANEL_BOTTOM_MARGIN 10
#define ODA_UI_YODA_DRAG_PLAY_LEFT_INSET 6
#define ODA_UI_YODA_DRAG_PLAY_TOP_INSET 7
#define ODA_UI_YODA_DRAG_PLAY_BOTTOM_INSET 3
#define ODA_UI_YODA_DRAG_RIGHT_INSET 6

// Portable manual and Controls viewer, shared by both games and UI modes.
#define ODA_UI_HELP_MARGIN_X 10
#define ODA_UI_HELP_MARGIN_Y 8
#define ODA_UI_HELP_PADDING 8
#define ODA_UI_HELP_CAPTION_HEIGHT 20
#define ODA_UI_HELP_BODY_TOP (ODA_UI_OUTER_BEVEL + ODA_UI_HELP_CAPTION_HEIGHT + 4)
#define ODA_UI_HELP_FOOTER_HEIGHT 26
#define ODA_UI_HELP_INDEX_WIDTH 145
#define ODA_UI_HELP_TOPIC_ROW_HEIGHT 16
#define ODA_UI_HELP_LINE_HEIGHT 15
#define ODA_UI_HELP_TEXT_INSET 5
#define ODA_UI_HELP_SCROLL_STEP 30
#define ODA_UI_HELP_CONTENT_BORDER 2
#define ODA_UI_HELP_SCROLLBAR_WIDTH 8
#define ODA_UI_HELP_SCROLLBAR_GAP 3
#define ODA_UI_HELP_SCROLLBAR_MIN_THUMB 12

#define ODA_UI_SETUP_PADDING 14
#define ODA_UI_SETUP_INTRO_TOP 33
#define ODA_UI_SETUP_FIRST_ROW 72
#define ODA_UI_SETUP_ROW_HEIGHT 86
#define ODA_UI_SETUP_CARD_HEIGHT 78
#define ODA_UI_SETUP_CARD_INSET 10
#define ODA_UI_SETUP_BUTTON_WIDTH 104
#define ODA_UI_SETUP_BUTTON_HEIGHT 23
#define ODA_UI_SETUP_FOOTER_HEIGHT 34

// Native 1:1 480x272 setup screen geometry on PSP (avoids 0.75x downscale blur of small text).
#define ODA_UI_PSP_SETUP_WIDTH 480
#define ODA_UI_PSP_SETUP_HEIGHT 272
#define ODA_UI_PSP_SETUP_PADDING 10
#define ODA_UI_PSP_SETUP_INTRO_TOP 29
#define ODA_UI_PSP_SETUP_FIRST_ROW 63
#define ODA_UI_PSP_SETUP_ROW_HEIGHT 76
#define ODA_UI_PSP_SETUP_CARD_HEIGHT 68
#define ODA_UI_PSP_SETUP_FOOTER_HEIGHT 30

namespace oda::layout
{
struct Layout {
    int client_width, client_height;
    bool menu;
    RECT client, play, inventory, scrollbar;
    RECT indy_weapon, indy_status, indy_locator;
    RECT yoda_weapon, yoda_charge, yoda_status, yoda_locator;
};

constexpr RECT box(int left, int top, int width, int height)
{
    return {left, top, left + width, top + height};
}

// lower_left is where each game's lower-panel offsets start (the desktop inventory's left).
constexpr Layout make(int width, int height, bool menu, int play_left, int play_top,
                      int inventory_left, int inventory_width, int scrollbar_left, int lower_left)
{
    const int inventory_top = play_top - ODA_UI_CELL_BEVEL;
    const int inventory_height = ODA_UI_INVENTORY_ROWS * ODA_UI_INVENTORY_ROW_HEIGHT;
    const int lower_top = inventory_top + inventory_height;
    return {width,
            height,
            menu,
            {0, 0, width, height},
            box(play_left, play_top, ODA_UI_PLAY_DISPLAY_SIZE, ODA_UI_PLAY_DISPLAY_SIZE),
            box(inventory_left, inventory_top, inventory_width, inventory_height),
            box(scrollbar_left, inventory_top, ODA_UI_SCROLLBAR_WIDTH, inventory_height),
            box(lower_left + ODA_UI_INDY_WEAPON_DX, lower_top + ODA_UI_INDY_WEAPON_DY,
                ODA_UI_ICON_SIZE, ODA_UI_ICON_SIZE),
            box(lower_left + ODA_UI_INDY_STATUS_DX, lower_top + ODA_UI_INDY_WEAPON_DY,
                ODA_UI_STATUS_SIZE, ODA_UI_STATUS_SIZE),
            box(lower_left + ODA_UI_INDY_LOCATOR_DX, lower_top + ODA_UI_INDY_LOCATOR_DY,
                ODA_UI_LOCATOR_SIZE, ODA_UI_LOCATOR_SIZE),
            box(lower_left + ODA_UI_YODA_WEAPON_DX, lower_top + ODA_UI_YODA_WEAPON_DY,
                ODA_UI_ICON_SIZE, ODA_UI_ICON_SIZE),
            box(lower_left + ODA_UI_YODA_CHARGE_DX, lower_top + ODA_UI_YODA_WEAPON_DY,
                ODA_UI_YODA_CHARGE_WIDTH, ODA_UI_ICON_SIZE),
            box(lower_left + ODA_UI_YODA_STATUS_DX, lower_top + ODA_UI_YODA_STATUS_DY,
                ODA_UI_STATUS_SIZE, ODA_UI_STATUS_SIZE),
            box(lower_left + ODA_UI_YODA_LOCATOR_DX, lower_top + ODA_UI_YODA_LOCATOR_DY,
                ODA_UI_LOCATOR_SIZE, ODA_UI_LOCATOR_SIZE)};
}

inline constexpr Layout desktop_layout = make(
    ODA_UI_CLIENT_WIDTH, ODA_UI_CLIENT_HEIGHT, true, ODA_UI_PLAY_LEFT, ODA_UI_PLAY_TOP,
    ODA_UI_INVENTORY_LEFT, ODA_UI_INVENTORY_WIDTH, ODA_UI_SCROLLBAR_LEFT, ODA_UI_INVENTORY_LEFT);
inline constexpr Layout console_layout =
    make(ODA_UI_CONSOLE_CLIENT_WIDTH, ODA_UI_CONSOLE_CLIENT_HEIGHT, false, ODA_UI_CONSOLE_PLAY_LEFT,
         ODA_UI_CONSOLE_PLAY_TOP, ODA_UI_CONSOLE_INVENTORY_LEFT, ODA_UI_CONSOLE_INVENTORY_WIDTH,
         ODA_UI_CONSOLE_SCROLLBAR_LEFT, ODA_UI_CONSOLE_LOWER_LEFT);

inline const Layout &for_mode(UiMode mode)
{
    return mode == UiMode::console ? console_layout : desktop_layout;
}
inline const Layout &current() { return for_mode(ui_mode()); }

// Original window-relative formulas assume the desktop playfield; these shift them to the
// active layout and are zero on desktop.
inline int play_shift_x() { return current().play.left - ODA_UI_PLAY_LEFT; }
inline int play_shift_y() { return current().play.top - ODA_UI_PLAY_TOP; }
// Extra client size compared with desktop, for original whole-window bounds.
inline int extra_width() { return current().client_width - ODA_UI_CLIENT_WIDTH; }
inline int extra_height() { return current().client_height - ODA_UI_CLIENT_HEIGHT; }
// Extra client space below the playfield compared with desktop.
inline int play_bottom_shift()
{
    return (current().client_height - current().play.bottom) -
           (ODA_UI_CLIENT_HEIGHT - ODA_UI_PLAY_BOTTOM);
}

// Map between display playfield coordinates (e.g. 240x240 on PSP) and logical 288x288 coordinates.
inline int play_to_logical_x(const RECT &play, int x)
{
    const int w = play.right - play.left;
    return w == ODA_UI_PLAY_SIZE ? (x - play.left) : ((x - play.left) * ODA_UI_PLAY_SIZE) / w;
}
inline int play_to_logical_y(const RECT &play, int y)
{
    const int h = play.bottom - play.top;
    return h == ODA_UI_PLAY_SIZE ? (y - play.top) : ((y - play.top) * ODA_UI_PLAY_SIZE) / h;
}
inline int logical_to_play_x(const RECT &play, int lx)
{
    const int w = play.right - play.left;
    return play.left + (w == ODA_UI_PLAY_SIZE ? lx : (lx * w) / ODA_UI_PLAY_SIZE);
}
inline int logical_to_play_y(const RECT &play, int ly)
{
    const int h = play.bottom - play.top;
    return play.top + (h == ODA_UI_PLAY_SIZE ? ly : (ly * h) / ODA_UI_PLAY_SIZE);
}

inline constexpr int client_width = ODA_UI_CLIENT_WIDTH;
inline constexpr int client_height = ODA_UI_CLIENT_HEIGHT;
inline constexpr RECT client = desktop_layout.client;
inline constexpr RECT play = desktop_layout.play;
inline constexpr RECT inventory = desktop_layout.inventory;
inline constexpr RECT scrollbar = desktop_layout.scrollbar;
inline constexpr RECT indy_weapon = desktop_layout.indy_weapon;
inline constexpr RECT indy_status = desktop_layout.indy_status;
inline constexpr RECT indy_locator = desktop_layout.indy_locator;
inline constexpr RECT yoda_weapon = desktop_layout.yoda_weapon;
inline constexpr RECT yoda_charge = desktop_layout.yoda_charge;
inline constexpr RECT yoda_status = desktop_layout.yoda_status;
inline constexpr RECT yoda_locator = desktop_layout.yoda_locator;
} // namespace oda::layout
