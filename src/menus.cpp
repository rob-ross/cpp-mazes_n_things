//  menu.cpp
//
//  Created by Rob Ross on 11/20/26.
//
//  Copyright (c) 2026.  All rights reserved.

/*
The Unicode code points for the standard Mac keyboard modifier symbols are:
• ⌘ (Command / Clover): U+2318
• ⌥ (Option / Alt): U+2325
• ⇧ (Shift): U+21E7
• ⇪ (Caps Lock): U+21EA
• ⌃ (Control): U+2303
• ⎋ (Escape): U+238B
• ⌫ (Delete / Backspace): U+232B
• ⌦ (Forward Delete): U+2326
• ↩ (Return): U+21A9
• ⌕ (Enter): U+2315
• ⇥ (Tab Right): U+21E5
• ⇤ (Tab Left): U+21E4

The equivalent Windows modifier keys do not always have standard, dedicated symbolic representations like Mac keys,
but they are frequently represented by specific Unicode symbols in technical documentation and UI design:
• ⊞ (Windows Logo Key): U+229E (Squared Plus, commonly used to represent the Windows key) or ❖ (Square Diamond): U+2756
• ⎇ (Alt Key): U+2387 (Alternative Key Symbol)
• ⇧ (Shift): U+21E7 (Upwards White Arrow — identical to Mac)
• ⌃ (Control / Ctrl): U+2303 (Up Arrowhead — identical to Mac)
• ⇪ (Caps Lock): U+21EA (Upwards White Arrow From Bar — identical to Mac)
• ⎋ (Escape / Esc): U+238B (Broken Circle with Northwest Arrow — identical to Mac)
• ⌫ (Backspace): U+232B (Leftwards Erasure Symbol — identical to Mac)
• ⌦ (Delete): U+2326 (Erase to the Right — identical to Mac)
• ↵ (Enter): U+21B5 (Downwards Arrow with Corner Leftwards) or ⌕ (Numeric Pad Enter): U+2315
• ⇥ (Tab): U+21E5 (Rightwards White Arrow to Bar — identical to Mac)
• ▤ (Menu / Application Key): U+25A4 (Square with Horizontal Fill)

Unlike macOS, which natively relies heavily on these symbols in the operating system menus,
Windows environments traditionally write out the full names textually (e.g., Ctrl + Shift + Esc)
rather than using symbols.

*/

#include "menus.h"

#include "ncurses_compat.h"
#include <panel.h>
#include <cstdlib>
#include <cwchar>
#include <cassert>
#include <string.h> // for strdup

#include "action.h"
#include "ncutils.h"
#include "colors.h"
#include "keys.h"

namespace mazes_n_things {
constexpr char LINE_SEP_CHAR = '-';




// -----------------------------------------------------------------
//   Helper Functions
// -----------------------------------------------------------------


BorderedWindow create_menu_window(std::vector<MenuItemModel> &item_data, Coordinate origin) {
    int item_count = static_cast<int>(item_data.size());

    // determine the minimum size needed for the inner menu sub window
    WINDOW *offscreen = newpad(1, 100);
    int max_name_width{};
    int max_desc_width{};

    // We render to an offscreen window to let ncurses tell us how wide the window needs to be for the
    // menu item text. This is to support wide character rendering, which is not always 1:1 per char/cell
    for (auto &item: item_data) {
        werase(offscreen);
        wmove(offscreen, 0, 0);
        wprintw(offscreen, "%s", item.name.c_str());
        int curx = getcurx(offscreen);
        if (curx > max_name_width) {
            max_name_width = curx;
        }
        wmove(offscreen, 0, 0);
        wprintw(offscreen, "%s", item.desc.c_str());
        curx = getcurx(offscreen);
        if (curx > max_desc_width) {
            max_desc_width = curx;
        }

        item.is_separator = (item.name[0] == LINE_SEP_CHAR);
        if (item.is_separator) {
            item.is_disabled = true;
        }
    }
    delwin(offscreen);
    max_name_width = max_name_width >= 10 ? max_name_width : 10;
    int window_width = max_name_width + 1 + max_desc_width;

    // The container window, used for padding/border drawing
    WindowPtr main_win{newwin(item_count + 2, window_width + 2, origin.y, origin.x), DEL_WIN};
    WINDOW *main_win_ptr = main_win.get();


    // The actual menu items
    WindowPtr sub_win{derwin(main_win_ptr, item_count, window_width, 1, 1), DEL_WIN};
    WINDOW *sub_win_ptr = sub_win.get();

    keypad(main_win_ptr, true); // Allow the menu window to capture arrow keys natively
    keypad(sub_win_ptr, true);

    wbkgd(main_win_ptr, COLOR_PAIR(CPI_MENU_BODY));
    wbkgd(sub_win_ptr, COLOR_PAIR(CPI_MENU_BODY));

    // todo allow user to specify if boxes are draw around menu items as a setting.
#if (0)
    wattron(main_win_ptr, COLOR_PAIR(CPI_MENU_BODY_DISABLED));
    box(main_win_ptr, 0, 0);
    wattroff(main_win_ptr, COLOR_PAIR(CPI_MENU_BODY_DISABLED));
#endif


    return BorderedWindow{main_win, sub_win};
}

static bool popup_contains_pos(const MenuPopup &popup, const Coordinate pos) {
    return window_bounds(popup.border_win().get()).contains(pos);
}


// Returns the index of the menu title for the given pos, or -1 if no menu title at that pos.
static int menu_index_for_pos(Coordinate pos, MenuBarModel &mb, WINDOW *win) {
    const int menu_count = static_cast<int>(mb.titles.size());
    wmouse_trafo(win, &pos.y, &pos.x, false); // adjustment for the menubar border
    if (pos.x > mb.titles[menu_count - 1].range.end + 1) {
        return -1; // click in menubar but not on any menu title
    }
    for (int i = 0; i < menu_count; ++i) {
        ClosedRange r = mb.titles[i].range;
        // we grow the hit area by one col on each side to make it easier to select a menu title.
        // this works because we add 2 blank cols before each title.
        r.start -= 1;
        r.end += 1;
        if (in_range(pos.x, r)) {
            // click in a menu title
            return i;
        }
    }
    return -1;
}


static void blink_selected_menu_item(const WidgetContext &context, MenuPopupWidget &menu) {
    MenuModel &model = menu.model;
    if (model.selected_item == -1) {
        // no selection, so nothing to blink
        return;
    }
    static constexpr int sleep_ms = 75;
    short fore, back;
    pair_content(CPI_MENU_BODY, &fore, &back);
    short menu_body_fore_color_index = fore;
    short menu_body_back_color_index = back;

    pair_content(CPI_MENU_BODY_HIGHLIGHT, &fore, &back);
    short menu_body_highlight_fore_color_index = fore;
    short menu_body_highlight_back_color_index = back;

    // If we change COLOR_PAIR(CPI_MENU_BAR_HIGHLIGHT), it should affect all cells using this CP.
    init_pair(CPI_MENU_BODY_HIGHLIGHT, menu_body_fore_color_index, menu_body_back_color_index);
    for (int i = 0; i < 3; ++i) {
        MenuView::draw(context, model);
        update_panels();
        doupdate();
        napms(sleep_ms); // sleep for sleep_ms

        init_pair(CPI_MENU_BODY_HIGHLIGHT, menu_body_highlight_fore_color_index, menu_body_highlight_back_color_index);
        MenuView::draw(context, model);
        update_panels();
        doupdate();
        napms(sleep_ms); // sleep for sleep_ms
        init_pair(CPI_MENU_BODY_HIGHLIGHT, menu_body_fore_color_index, menu_body_back_color_index);
    }

    // restore original highlight color
    init_pair(CPI_MENU_BODY_HIGHLIGHT, menu_body_highlight_fore_color_index, menu_body_highlight_back_color_index);
}


struct DropdownState {
    int menu_index;
    int menu_id;
    MenuPopup popup;

    static DropdownState state_for_menu(int menu_index, int menu_id) {

        if (! MenuPopupManager::getInstance().contains_id(menu_id)) {
            log_printlnf("state_for_menu: no popup menu found for menu_index:%d, menu_id:%d", menu_index, menu_id);
            assert(false);
        }
        return {
            .menu_index = menu_index,
            .menu_id = menu_id,
            .popup = MenuPopupManager::getInstance().popup_for_id(menu_id)
        };
    }

    static DropdownState state_for_menu(int menu_index, MenuBarModel &mb, MenuPopupManager &pm) {
        int menu_count = static_cast<int>(mb.menus.size());
        if (menu_index < 0 && menu_index >= menu_count) {
            log_printlnf("state_for_menu: index:%d is out of bounds (0 <= i < %d", menu_index, menu_count);
            assert(false);
        }
        int menu_id = mb.menus[menu_index].id;
        if (!pm.contains_id(menu_id)) {
            log_printlnf("state_for_menu: no popup menu found for menu_index:%d, menu_id:%d", menu_index, menu_id);
            assert(false);
        }

        MenuPopup popup = pm.popup_for_id(menu_id);
        return {.menu_index = menu_index, .menu_id = menu_id, .popup = popup};
    }

    [[nodiscard]] WindowPtr menu_window() const {
        return popup.border_win();
    }
};



//// ------------------------------------------------------------
////
////    Menu
////
//// ------------------------------------------------------------

// return the index of the next enabled item that follows
// the model[start_index] item.
static int next_enabled_menu_item(MenuModel &model, int start_index) {
    const int count = static_cast<int>(model.items.size());
    start_index = start_index < 0 ? -1 : start_index;
    int i = start_index + 1;
    while (i < count) {
        if (!model.items[i].is_disabled) {
            return i;
        }
        i++;
    }
    // no enabled item after start_index
    return -1;
}

// return the index of the previous enabled item that precedes
// the model[start_index] item.
static int prev_enabled_menu_item(MenuModel &model, int start_index) {
    const int count = static_cast<int>(model.items.size());
    start_index = (start_index < 0 || start_index >= count) ? count : start_index;
    int i = start_index - 1;
    while (i >= 0) {
        if (!model.items[i].is_disabled) {
            return i;
        }
        i--;
    }
    // no enabled item before start_index
    return -1;
}

// -----------------------------------------------------------------
//   View
// -----------------------------------------------------------------

void MenuView::draw(const WidgetContext &context, const MenuModel &model) {
    // we assume context.win is the subwindow to draw into. we can always get the parent border window from this if needed
    WindowPtr win = context.win;
    WINDOW *win_ptr = context.win.get();
    // for now, we just draw the titles.
    werase(win_ptr);
    wmove(win_ptr, 0, 0);
    constexpr chtype line_ch = L'─';
    Bounds win_bounds = window_bounds(win_ptr);
    int selected_index = model.selected_item;
    int item_count = static_cast<int>(model.items.size());

    for (int i = 0; i < item_count; ++i) {
        // determine colors
        unsigned color_pair{};
        if (model.items[i].is_separator || model.items[i].is_disabled) {
            color_pair = COLOR_PAIR(CPI_MENU_BODY_DISABLED);
        } else if (i == selected_index) {
            color_pair = COLOR_PAIR(CPI_MENU_BODY_HIGHLIGHT);
        }
        if (color_pair)
            wattron(win_ptr, color_pair);
        wmove(win_ptr, i, 0);
        if (model.items[i].is_separator) {
            whline(win_ptr, 0, win_bounds.size.width);
        } else {
            // name is left-aligned, and we pad with spaces to the end of the window so highlighted selection
            // spans the entire window.
            wprintw(win_ptr, "%-*s", win_bounds.size.width, model.items[i].name.c_str());

            // print mnemonic right-justified.
            wchar_t buf[32]{};
            size_t ret = std::mbstowcs(buf, model.items[i].desc.c_str(), 31);
            int right_pos = win_bounds.size.width - 1;
            int num_wchars = static_cast<int>(std::wcslen(buf));
            // print mnemonic chars from right to left
            for (int x = num_wchars; x > 0; x--) {
                wmove(win_ptr, i, right_pos - (num_wchars - x));
                wprintw(win_ptr, "%lc", buf[x - 1]);
            }
        }
        if (color_pair)
            wattroff(win_ptr, color_pair);
    }

    if (  false && is_subwin(win_ptr)) {
        // handles case were parent window is a border window
        WINDOW *parent_win = wgetparent(win_ptr);
        if (parent_win) {
            touchwin(parent_win);
            wnoutrefresh(parent_win);
        }
    } else {
        wnoutrefresh(win_ptr);
    }
}


// -----------------------------------------------------------------
//   Controller
// -----------------------------------------------------------------


// handle arrow up and down to select next item.
bool MenuController::handle_key(const WidgetContext &context, MenuModel &model, MenuView &view,
                                const EventInfo &key_event) {
    // todo we need to expand this to support choosing an item by its shortcut keys
    // and accepting printable characters to jump to a menu item that starts with those letters, etc.
    int key = key_event.kind == EventInfo::CHARACTER ? key_event.character : key_event.key_code;

    switch (key) {
        case KEY_DOWN:
        case KEY_UP: {
            int result;
            if (key == KEY_DOWN) {
                result = next_enabled_menu_item(model, model.selected_item);
            } else {
                result = prev_enabled_menu_item(model, model.selected_item);
            }
            if (result != -1) {
                // new selected item. update model and draw it
                model.selected_item = result;
                MenuView::draw(context, model);
            }
            break;
        }
        default:
            return false;
    }
    return true;
}

bool MenuController::handle_mouse_event(const WidgetContext &context, MenuModel &model, MenuView &view,
                                        const MEVENT &event) {
    log_printlnf("MenuController::handle_mouse_event");
    // todo the menu should handle up/down arrow, ESC, and enter. This controller is invoked when the
    // popup is displayed as a context-sensitive popup menu and not when displayed from the MenuBar

    return false;
}


void MenuController::focusEnter(const WidgetContext &context, MenuModel &model, MenuView &view) {
}

void MenuController::focusExit(const WidgetContext &context, MenuModel &model, MenuView &view) {
}


//// ------------------------------------------------------------
////
////    Menu Bar  BAR BAR BAR BAR BAR
////
//// ------------------------------------------------------------

// enters a read loop to process interaction with the menu bar and menus.
// Returns when a menu is dismissed
// and returns the selected item, if any.
static MenuResult process_menubar_click(
    const WidgetContext &menubar_context,
    MenuBarModel &model,
    const MEVENT &event) {

    // saves cursor state, hides it, and restores it when this guard goes out of scope
    ScopedCursorHide hidden_cursor;

    log_printlnf("You clicked in the menu bar at r:%d c:%d", event.y, event.x);
    MenuResult result{std::nullopt};
    bool handled = false;
    int menu_index = menu_index_for_pos({.x = event.x, .y = event.y}, model, menubar_context.win.get());
    MenuBarView::draw(menubar_context, model); // first draw menubar with no highlighting
    wnoutrefresh(menubar_context.win.get());
    if (menu_index != -1) {
        // click in a menu bar title
        log_printlnf("You clicked on the %s menu title at r:%d c:%d, menu_index=%d.",
                     model.titles[menu_index].text.c_str(), event.y, event.x, menu_index);
        const int menu_id = model.menus[menu_index].id;
        log_printlnf("menu_id=%d", menu_id);
        auto& popup_manager =  MenuPopupManager::getInstance();
        if (popup_manager.contains_id(menu_id)) {
            model.highlighted_menu_index = menu_index;

            result = popup_manager.activate_menubar_popup( menubar_context, model, menu_id, menu_index,{0,0});
        }

        handled = true;
    }
    // todo return the result of the menu click, an action object, lambda, etc.
    return result;
}

// -----------------------------------------------------------------
//   View
// -----------------------------------------------------------------


void MenuBarView::draw(const WidgetContext &context, const MenuBarModel &model) {
    WindowPtr menubar = context.win;
    WINDOW *menubar_win_ptr = context.win.get();
    werase(menubar_win_ptr);

    for (const auto &title: model.titles) {
        wmove(menubar_win_ptr, 0, title.range.start);
        wprintw(menubar_win_ptr, "%s", title.text.c_str());
    }
    if (model.highlighted_menu_index.has_value()) {
        const size_t index = model.highlighted_menu_index.value();
        const size_t menu_count = model.titles.size();
        WindowPtr win = context.win;
        WINDOW *win_ptr = win.get();
        if (index < menu_count) {
            wattron(win_ptr, COLOR_PAIR(CPI_MENU_BAR_HIGHLIGHT));
            mvwprintw(
                win_ptr,
                0,
                model.titles[index].range.start - 1,
                " %s ", model.titles[index].text.c_str());
            wattroff(win_ptr, COLOR_PAIR(CPI_MENU_BAR_HIGHLIGHT));
        }
    }

    wnoutrefresh(menubar_win_ptr);
}


// -----------------------------------------------------------------
//   Controller
// -----------------------------------------------------------------


bool MenuBarController::handle_key(const WidgetContext &menubar_context, MenuBarModel &model, MenuBarView &view,
                                   const EventInfo &key_event) {
    int key = key_event.kind == EventInfo::CHARACTER ? key_event.character : key_event.key_code;

    switch (key) {
        case KEY_ESC: {
            ScopedCursorHide hidden_cursor;
            int menu_index = 0; // we just display the first menu when the menubar gets activated by the keyboard
            model.highlighted_menu_index = 0;
            int menu_id = model.menus[menu_index].id;


            pending_result_ = MenuPopupManager::getInstance().activate_menubar_popup( menubar_context, model, menu_id, menu_index,{0,0});


            // clear  selected title
            model.highlighted_menu_index.reset();
            MenuBarView::draw(menubar_context, model);
            log_printlnf("KEY_ESC handled in MenuBarController::handle_key");
            break;
        }
        default:
            return false;
    }
    return true;
}


bool MenuBarController::handle_mouse_event(
                            const WidgetContext &context,
                            MenuBarModel &model,
                            MenuBarView &view,
                            const MEVENT &event) {

    bool handled{false};
    // for now, we just handle clicks in the menubar.
    if (context.bounds.contains({.x = event.x, .y = event.y})) {
        if (event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)) {
            pending_result_ = process_menubar_click(context, model, event );
            handled = true;
        }
    }
    return handled;
}


void MenuBarController::focusEnter(const WidgetContext &context, MenuBarModel &model, MenuBarView &view) {
    // reset initially selected title to the first
    model.highlighted_menu_index = 0;
}


void MenuBarController::focusExit(const WidgetContext &context, MenuBarModel &model, MenuBarView &view) {
    // clear  selected title
    model.highlighted_menu_index.reset();
}


MenuResult MenuBarController::take_result() {
    MenuResult result = pending_result_;
    pending_result_ = std::nullopt;
    return result;
}



//// ------------------------------------------------------------
////
////    MenuPopup
////
//// ------------------------------------------------------------


void MenuPopup::show( PANEL* target_panel, Coord pos) {
    MenuView::draw( make_context(), model);
    // WINDOW* win = panel_window( target_panel);
    // Bounds saved = window_bounds(win);
    // mvwin(win, pos.y, pos.y); // so we draw the window at the requested position
    // Bring the panel to the top and draw it
    show_panel(target_panel);
    top_panel(target_panel);
    update_panels();
    doupdate();
    // restore original window pos
    // mvwin(win, saved.position.y, saved.position.x);
}


[[nodiscard]] Coord MenuPopup::origin() const {
    return origin_;
}

[[nodiscard]] WindowPtr MenuPopup::border_win() const {
    return bordered_window_.border;
}

[[nodiscard]] Bounds MenuPopup::border_bounds() const {
    return window_bounds(border_win().get());
}

[[nodiscard]] WindowPtr MenuPopup::content_win() const {
    return bordered_window_.content;
}

[[nodiscard]] Bounds MenuPopup::content_bounds() const {
    return window_bounds(content_win().get());
}

[[nodiscard]] WidgetContext MenuPopup::make_context() const {
    return { .bounds = content_bounds(), .win = content_win(), .is_focused = false, .state = getState()};
}





//// ------------------------------------------------------------
////
////    MenuPopupManager
////
//// ------------------------------------------------------------



void MenuPopupManager::add_popup(int id, MenuPopup popup) {
    popup_menus.emplace(id, popup);
}

MenuPopup MenuPopupManager::popup_for_id(int menu_id) {
    return popup_menus.at(menu_id);
}

[[nodiscard]] bool MenuPopupManager::contains_id(const int menu_id) const {
    return popup_menus.contains(menu_id);
}

MenuResult MenuPopupManager::activate_menubar_popup(
    const WidgetContext &menubar_context,
    MenuBarModel& model,
    int menu_id,
    int menu_index,
    Coordinate pos) {

    if ( !contains_id(menu_id) ) {
        return std::nullopt;
    }

    MenuResult selected_result{std::nullopt};
    MenuBarView::draw(menubar_context, model); // draws with selected menu title highlighted

    MenuPopup popup = popup_for_id(menu_id);

    // create a panel for displaying the menu on top of existing Layouts
    PANEL *target_panel = new_panel(popup.border_win().get());
    popup.show( target_panel, menubar_context.bounds.position); // shows initial popup menu

    DropdownState state = DropdownState{menu_index, menu_id, popup};

    // enter the menubar modal event loop, blocks until user selects item or dismisses menu
    selected_result = modal_menubar_event_loop(menubar_context, model, state, target_panel);

    // -----------------------------------------------------------------
    //   cleanup
    // -----------------------------------------------------------------

    // 6. Tear down the modal view and restore the background perfectly
    hide_panel(target_panel);
    model.highlighted_menu_index.reset();
    MenuBarView::draw(menubar_context, model);

    update_panels();
    doupdate();

    del_panel(target_panel);

    return selected_result;
}

static Coord adjust_popup_pos(const MenuPopup &popup, Coord pos) {
    // adjust pos to ensure the entire popup is visible
    Bounds bounds = popup.border_bounds();
    const int pheight = bounds.size.height;
    const int pwidth  = bounds.size.width;
    int top{}, left{};
    int scr_height, scr_width;
    getmaxyx(stdscr, scr_height, scr_width);
    if ( pheight < scr_height){
        if (pos.y + pheight <= scr_height) {
            top = pos.y;
        } else {
            top = scr_height - pheight;
        }
    }

    if (pwidth < scr_width) {
        if (pos.x + pwidth <= scr_width) {
            left = pos.x;
        } else {
            left = scr_width - pwidth;
        }
    }

    return Coord(left, top);
}

MenuResult MenuPopupManager::activate_popup(int menu_id, Coord pos) {
    if ( !contains_id(menu_id) ) {
        log_printlnf("MenuPopupManager::activate_popup: no menu found for menu_id=%d", menu_id);
        return std::nullopt;
    }

    MenuResult selected_result{std::nullopt};

    MenuPopup popup = popup_for_id(menu_id);
    WINDOW * b_win  = popup.border_win().get();
    WINDOW * c_win  = popup.content_win().get();

    Bounds saved = window_bounds( b_win );

    Coord adj_pos = adjust_popup_pos(popup, pos);

    int ret1 = mvwin( b_win, adj_pos.y, adj_pos.x); // so we draw the window at the requested position
    int ret2 = mvwin( c_win, adj_pos.y+1, adj_pos.x+1);

    // create a panel for displaying the menu on top of existing Layouts
    PANEL *target_panel = new_panel( b_win );
    popup.show( target_panel, adj_pos); // shows initial popup menu


    // DropdownState state = DropdownState{-1, menu_id, popup};

    // enter the menubar modal event loop, blocks until user selects item or dismisses menu
    // selected_result = modal_popup_event_loop( model, target_panel);

    bool in_menu = true;

    while (in_menu) {

        EventInfo event = EventInfo::nextEvent(b_win);
        if ( event.isErr() ) {
            continue;
        }
        log_printlnf("MEL: %s", event.repr().c_str());

        if (event.isCtrlChar() and event.character == CTRL('q')) {
            unget_wch(event.character); // pass the event to be handled up the call chain
            in_menu = false;
            continue;
        }


        if (event.isCtrlChar() or event.isKeyCode() ) {
            int menu_ch = event.kind == EventInfo::CHARACTER ? event.character : event.key_code;
            switch (menu_ch) {
                case KEY_RESIZE: {
                    in_menu = false;
                    ungetch(menu_ch);
                    break;
                }

                case KEY_UP:
                case KEY_DOWN: {
                    // Bounds win_bounds = window_bounds(state.popup.content_win().get());
                    // WidgetContext menu_context{. bounds = win_bounds, .win = state.popup.content_win()};
                    popup.handle_key(popup.make_context(), event);
                    break;
                }


                case '\n': {
                    // Enter key
                    int curr_item_index = popup.model.selected_item;
                    if (curr_item_index != -1) {
                        // (Optional) Store selection details or trigger a callback here
                        log_printlnf("menu item #%d selected: %s",
                                     curr_item_index, popup.model.items[curr_item_index].name.c_str());
                        blink_selected_menu_item(popup.make_context(), popup);
                        selected_result = {
                            .menu_id = popup.model.id,
                            .item_index = curr_item_index,
                            .action_id = popup.model.items[curr_item_index].action_id,
                            .item_name = popup.model.items[curr_item_index].name
                        };
                    }
                    in_menu = false;
                    break;
                }

                case KEY_ESC: {
                    in_menu = false;
                    break;
                }

                default: {
                    log_printlnf("modal_menubar_event_loop: unhandled event: %s", event.repr().c_str());
                    break;
                }


            } // switch(menu_ch) {
        } else if ( event.isMouse() ) {
            MEVENT mevent = event.m_event;

            if (mevent.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)) {
                const Coordinate point{.x = mevent.x, .y = mevent.y};
                Bounds bounds = window_bounds(b_win);
                if ( !popup_contains_pos( popup, point)) {
                    // if click not in current menu we can dismiss the menu popup.
                    in_menu = false;
                    // todo we may want to put this handled click back on the
                    // input buffer for upstream processing, e.g., user has the
                    // menubar displaying a menu, then clicks a text input box in
                    // another part of the Layout. We want to cancel the dropdown,
                    // but maybe give the input box a chance to process the click?
                    break;
                }

                if (popup_contains_pos( popup, point)) {
                    // if the click is on a selectable item, make it the current item and dismiss the menu

                    // get the y pos of the click in the subwindow. That will be the item index.
                    // if selectable, select that item and dismiss the menu popup
                    Coordinate win_pos = {point.x, point.y};
                    if (wmouse_trafo( popup.content_win().get(), &win_pos.y, &win_pos.x, false)) {
                        log_printf("KEY_MOUSE: item pos.y = %d, name=%s\n",
                                   win_pos.y,  popup.model.items[win_pos.y].name.c_str());

                        log_printlnf("menu item #%d selected: %s",
                                     win_pos.y, popup.model.items[win_pos.y].name.c_str());

                        if (! popup.model.items[win_pos.y].is_disabled) {
                            MenuItemModel mim =  popup.model.items[win_pos.y];
                            popup.model.selected_item = win_pos.y;
                            blink_selected_menu_item( popup.make_context(),  popup);
                            selected_result = {
                                .menu_id =  popup.model.id,
                                .item_index = win_pos.y,
                                .action_id = mim.action_id,
                                .item_name = mim.name
                            };

                            in_menu = false;
                            break;
                        }
                    }
                } else {
                    // click in menu bar.
                    in_menu = false;
                    break;
                }
            }
        } else if ( event.isCharacter() ) {
            // in the future we can use this to jump to the first menu item that starts with that character
        } else {
            // unknown
            log_printlnf("MenuPopupManager::modal_menubar_event_loop : unknown event kind: %s",
                    event.repr().c_str());
        }


    // 5. CRITICAL: Redraw the panel z-stack to render the new highlight
    update_panels();
    doupdate();
    } // while(in_menu) {


    // -----------------------------------------------------------------
    //   cleanup
    // -----------------------------------------------------------------
    hide_panel(target_panel);
    update_panels();
    doupdate();

    del_panel(target_panel);

    // restore original window pos
    mvwin( b_win, saved.position.y, saved.position.x );
    mvwin( c_win, saved.position.y+1, saved.position.x+1 );
    return selected_result;
}


MenuResult MenuPopupManager::modal_menubar_event_loop(
    const WidgetContext &menubar_context,
    MenuBarModel& model,
    DropdownState state,
    PANEL *target_panel) {

    MenuResult selected_result{std::nullopt};

    bool in_menu = true;
    int menu_count = static_cast<int>(model.menus.size());

    while (in_menu) {
        wint_t ch;
        int ret = wget_wch(state.menu_window().get(), &ch);
        EventInfo event{ret, ch};

        if (event.isCtrlChar() and event.character == CTRL('q')) {
            unget_wch(ch); // pass the event to be handled up the call chain
            in_menu = false;
            continue;
        }


        if (event.isCtrlChar() or event.isKeyCode() ) {
            int menu_ch = event.kind == EventInfo::CHARACTER ? event.character : event.key_code;
            switch (menu_ch) {
                case KEY_RESIZE: {
                    in_menu = false;
                    ungetch(menu_ch);
                    break;
                }

                case KEY_UP:
                case KEY_DOWN: {
                    // Bounds win_bounds = window_bounds(state.popup.content_win().get());
                    // WidgetContext menu_context{. bounds = win_bounds, .win = state.popup.content_win()};
                    state.popup.handle_key(state.popup.make_context(), event);
                    break;
                }


                case '\n': {
                    // Enter key
                    int curr_item_index = state.popup.model.selected_item;
                    if (curr_item_index != -1) {
                        // Bounds win_bounds = window_bounds(state.popup.content_win().get());
                        // WidgetContext menu_context{. bounds = win_bounds, .win = state.popup.content_win()};
                        // (Optional) Store selection details or trigger a callback here
                        log_printlnf("menu item #%d selected: %s",
                                     curr_item_index, state.popup.model.items[curr_item_index].name.c_str());
                        blink_selected_menu_item(state.popup.make_context(), state.popup);
                        selected_result = {
                            .menu_id = state.popup.model.id,
                            .item_index = curr_item_index,
                            .action_id = state.popup.model.items[curr_item_index].action_id,
                            .item_name = state.popup.model.items[curr_item_index].name
                        };
                    }
                    in_menu = false;
                }
                break;

                case KEY_ESC: {
                    in_menu = false;
                    break;
                }


                case KEY_LEFT:
                case KEY_RIGHT: {
                    // display next/previous menu, loop around at the ends
                    hide_panel(target_panel);
                    update_panels();
                    doupdate();
                    int step = menu_ch == KEY_LEFT ? -1 : 1;
                    int new_menu_index = (state.menu_index + menu_count + step) % menu_count;
                    model.highlighted_menu_index = new_menu_index;
                    int menu_id = model.menus[new_menu_index].id;
                    state = DropdownState::state_for_menu(new_menu_index, menu_id);
                    replace_panel(target_panel, state.menu_window().get());

                    // highlight_menubar_title(menubar_context, model, state.menu_index );
                    MenuBarView::draw(menubar_context, model);

                    state.popup.show( target_panel, menubar_context.bounds.position);

                    break;
                }
                default: {
                    log_printlnf("modal_menubar_event_loop: unhandled event: %s", event.repr().c_str());
                    break;
                }


            } // switch(menu_ch) {
        } else if ( event.isMouse() ) {
            MEVENT mevent = event.m_event;

            if (mevent.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)) {
                const Coordinate pos{.x = mevent.x, .y = mevent.y};
                Bounds menubar_bounds = window_bounds(menubar_context.win.get());
                if (!menubar_bounds.contains(pos) && !popup_contains_pos(state.popup, pos)) {
                    // if click not in menu bar and not in current menu we can dismiss the menu popup.
                    in_menu = false;
                    // todo we may want to put this handled click back on the
                    // input buffer for upstream processing, e.g., user has the
                    // menubar displaying a menu, then clicks a text input box in
                    // another part of the Layout. We want to cancel the dropdown,
                    // but maybe give the input box a chance to process the click?
                    break;
                }

                if (popup_contains_pos(state.popup, pos)) {
                    // if the click is on a selectable item, make it the current item and dismiss the menu

                    // get the y pos of the click in the subwindow. That will be the item index.
                    // if selectable, select that item and dismiss the menu popup
                    Coordinate win_pos = {pos.x, pos.y};
                    if (wmouse_trafo(state.popup.content_win().get(), &win_pos.y, &win_pos.x, false)) {
                        log_printf("KEY_MOUSE: item pos.y = %d, name=%s\n",
                                   win_pos.y, state.popup.model.items[win_pos.y].name.c_str());

                        if (!state.popup.model.items[win_pos.y].is_disabled) {
                            MenuItemModel mim = state.popup.model.items[win_pos.y];
                            // Bounds win_bounds = window_bounds(state.popup.content_win().get());
                            // WidgetContext menu_context{. bounds = win_bounds, .win = state.popup.content_win()};
                            state.popup.model.selected_item = win_pos.y;
                            blink_selected_menu_item(state.popup.make_context(), state.popup);
                            selected_result = {
                                .menu_id = state.popup.model.id,
                                .item_index = win_pos.y,
                                .action_id = mim.action_id,
                                .item_name = mim.name
                            };

                            in_menu = false;
                            break;
                        }
                    }
                } else {
                    // click in menu bar.
                    int clicked_menu_index = menu_index_for_pos(pos, model, menubar_context.win.get());
                    if (clicked_menu_index == -1) {
                        // in menu bar but not on any menu title
                        log_printlnf("clicked_menu_index == -1");
                        in_menu = false;
                        break; // no menu was clicked on
                    }
                    if (state.menu_index != clicked_menu_index) {
                        // only draw a new popup if it's not the current popup
                        // click on a menu title
                        log_printlnf("menubar click : menu_index == %d", clicked_menu_index);

                        // switch to a different popup menu
                        hide_panel(target_panel);
                        update_panels();
                        doupdate();

                        state = DropdownState::state_for_menu(clicked_menu_index, model, *this);
                        // highlight_menubar_title(menubar_context, model, clicked_menu_index);
                        model.highlighted_menu_index = clicked_menu_index;
                        MenuBarView::draw(menubar_context, model);

                        // replaces the panel's window with a new one
                        replace_panel(target_panel, state.menu_window().get());

                        state.popup.show( target_panel, menubar_context.bounds.position);
                    }
                }
            }
        } else if ( event.isCharacter() ) {
            // in the future we can use this to jump to the first menu item that starts with that character
        } else {
            // unknown
            log_printlnf("MenuPopupManager::modal_menubar_event_loop : unknown event kind: %s",
                    event.repr().c_str());
        }


        // 5. CRITICAL: Redraw the panel z-stack to render the new highlight
        update_panels();
        doupdate();
    } // while(in_menu) {

    return selected_result;
}

} // namespace mazes_n_things
