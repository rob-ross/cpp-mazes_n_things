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
#include "ncutils.h"
#include "colors.h"

namespace mazes_n_things {


// using namespace mazes_n_things;
constexpr char LINE_SEP_CHAR = '-';
constexpr char LINE_SEP_STR[2] = {LINE_SEP_CHAR, '\0'};


// -----------------------------------------------------------------
//   Menu
// -----------------------------------------------------------------



void MenuView::draw( const WidgetContext& context, const MenuModel& model) {
    // we assume context.win is the subwindow to draw into. we can always get the parent border window from this if needed
    WINDOW *win = context.win;
    // for now, we just draw the titles.
    werase(win);
    wmove(win, 0,0);
    constexpr chtype line_ch = L'─';
    Bounds win_bounds = window_bounds(win);
    int selected_index = model.selected_item;
    int item_count = static_cast<int>(model.items.size());

    for (int i = 0; i < item_count; ++i) {
        // determine colors
        unsigned color_pair{};
        if ( model.items[i].is_separator || model.items[i].is_disabled ) {
            color_pair = CP_MENU_BODY_DISABLED;
        } else if ( i == selected_index ) {
            color_pair = CP_MENU_BODY_HIGHLIGHT;
        }
        if (color_pair) wattron(win, color_pair);
        wmove(win, i, 0);
        if ( model.items[i].is_separator ) {
            whline(win, 0, win_bounds.size.width);
        } else {
            // name is left-aligned, and we pad with spaces to the end of the window so highlighted selection
            // spans the entire window.
            wprintw(win, "%-*s", win_bounds.size.width, model.items[i].name.c_str());

            // print mnemonic right-justified.
            wchar_t buf[32]{};
            size_t ret = std::mbstowcs(buf, model.items[i].desc.c_str(), 31);
            int right_pos = win_bounds.size.width - 1;
            int num_wchars = static_cast<int>( std::wcslen(buf) );
            // print mnemonic chars from right to left
            for (int x = num_wchars; x > 0; x-- ) {
                wmove(win, i, right_pos - (num_wchars - x) );
                wprintw(win, "%lc", buf[x-1]);
            }
        }
        if (color_pair) wattroff(win, color_pair);
    }

    if (is_subwin(win)) {
        // handles case were parent window is a border window
        WINDOW * parent_win = wgetparent(win);
        if (parent_win) {
            touchwin(parent_win);
            wnoutrefresh( parent_win );
        }
    } else {
        wnoutrefresh(win);
    }
}

// return the index of the next enabled item that follows
// the model[start_index] item.
int next_enabled_menu_item(MenuModel& model, int start_index) {
    const int count = static_cast<int>(model.items.size());
    start_index = start_index < 0 ? - 1 : start_index;
    int i = start_index + 1;
    while ( i < count ) {
        if ( ! model.items[i].is_disabled) {
           return i;
        }
        i++;
    }
    // no enabled item after start_index
    return -1;
}

// return the index of the previous enabled item that precedes
// the model[start_index] item.
int prev_enabled_menu_item(MenuModel& model, int start_index) {
    const int count = static_cast<int>(model.items.size());
    start_index = (start_index < 0 || start_index >= count) ?  count : start_index;
    int i = start_index - 1;
    while ( i >= 0 ) {
        if ( ! model.items[i].is_disabled) {
            return i;
        }
        i--;
    }
    // no enabled item before start_index
    return -1;
}

// handle arrow up and down to select next item.
void MenuController::handle_key( const WidgetContext& context, MenuModel& model,  MenuView& view, int key) {

    switch (key) {

        case KEY_DOWN:
        case KEY_UP:    {
            int result;
            if (key == KEY_DOWN) {
                result = next_enabled_menu_item(model, model.selected_item );
            } else {
                result = prev_enabled_menu_item(model, model.selected_item );
            }
            if (result != -1 ) {
                // new selected item. update model and draw it
                model.selected_item = result;
                view.draw(context, model);
            }
            break;
        }
    }
}

bool MenuController::handle_mouse_event( const WidgetContext& context, MenuModel& model,  MenuView& view, const MEVENT &event ) {
    log_printlnf("MenuController::handle_mouse_event");
    return false;
}

// -----------------------------------------------------------------
//   Menu bar
// -----------------------------------------------------------------



void MenuBarView::draw( const WidgetContext& context, const MenuBarModel& model) {
    WINDOW * menubar_win = context.win;
    werase(menubar_win);
    for (const auto& title : model.titles) {
        wmove(menubar_win, 0, title.range.start);
        // use CP_MENU_BODY_HIGHLIGHT for the selected item, if any
        // use CP_MENU_BODY_DISABLED for non-selectable items
        wprintw(menubar_win, "%s", title.text.c_str());
    }
    wnoutrefresh(context.win);
    if (is_subwin(context.win)) {
        WINDOW * parent = wgetparent(context.win);
        touchwin(parent);
    }

}

/*void resize_menubar(MenuBarModel *mb) {
    int new_rows, new_cols;
    getmaxyx(stdscr, new_rows, new_cols);
    wresize(mb->win, 1, new_cols);
    draw_menubar(mb);
    touchwin(mb->win);
}*/

void draw_menu_separators(MENU *menu) {
    WINDOW *sub = menu_sub(menu);
    int rows, cols;
    scale_menu(menu, &rows, &cols);

    wattron(sub, CP_MENU_BODY_DISABLED);
    int num_items = item_count(menu);
    ITEM ** items = menu_items(menu);
    for (int i = 0; i < num_items; ++i ) {
        if (item_name(items[i])[0] == LINE_SEP_CHAR) {
            wmove(sub, i, 0);
            for (int j = 0; j < cols; ++j) {
                wprintw(sub, "─");
            }
        }
    }

    wattroff(sub, CPI_MENU_BODY_DISABLED);
    touchwin(menu_win(menu));
}

WINDOW * create_menu_window( std::vector<MenuItemModel> &item_data, Coordinate origin) {
    int item_count = static_cast<int>(item_data.size());

    int subwin_rows, subwin_cols;
    // determine the minimum size needed for the inner menu sub window
    WINDOW * offscreen = newpad(1, 100);
    int max_name_width{};
    int max_desc_width{};

    for (auto& item : item_data) {
        werase(offscreen);
        wmove(offscreen, 0, 0 );
        wprintw(offscreen, "%s", item.name.c_str());
        int curx = getcurx(offscreen);
        if ( curx > max_name_width ) {
            max_name_width = curx;
        }
        wmove(offscreen, 0, 0 );
        wprintw(offscreen, "%s", item.desc.c_str());
        curx = getcurx(offscreen);
        if ( curx > max_desc_width ) {
            max_desc_width = curx;
        }

        item.is_separator = (item.name[0] == LINE_SEP_CHAR);
        if (item.is_separator) {
            item.is_disabled = true;
        }

    }
    delwin(offscreen);
    max_name_width = max_name_width >= 10 ? max_name_width  : 10;
    int window_width = max_name_width + 1 + max_desc_width;

    WINDOW * main_win = newwin( item_count + 2, window_width + 2, origin.y, origin.x);
    WINDOW * sub_win  = derwin(main_win, item_count, window_width, 1, 1);

    keypad(main_win, true);  // Allow the menu window to capture arrow keys natively
    keypad(sub_win, true);

    wbkgd(main_win, CP_MENU_BODY);
    wbkgd(sub_win, CP_MENU_BODY);

    // todo allow user to specify if boxes are draw around menu items as a setting.
#if (0)
    wattron(main_win, CP_MENU_BODY_DISABLED);
    box(main_win, 0, 0);
    wattroff(main_win, CP_MENU_BODY_DISABLED);
#endif


    return sub_win;
}

MENU * create_menu(const std::vector<MenuItemModel> &item_data, Coordinate origin) {

    // we add 1 to the size of item_data for the nullptr to terminate the items array new_menu() argument.
    const size_t items_count = item_data.size() + 1;
    ITEM **items = static_cast<ITEM **>(std::calloc(items_count, sizeof(ITEM*)));

    for (size_t i = 0; i < item_data.size(); ++i) {
        const char * name;
        if ( item_data[i].name[0] == LINE_SEP_CHAR ) {
            name = LINE_SEP_STR; // we share this one instance for all line separator items. We replace it below
        } else {
            name = strdup( item_data[i].name.c_str() );
        }
        const char *desc = nullptr;
        if (item_data[i].desc[0] != '\0') {
            desc = strdup(item_data[i].desc.c_str());
        }
        items[i] = new_item( name, desc );
        if ( item_data[i].name[0] == LINE_SEP_CHAR ) {
            item_opts_off(items[i], O_SELECTABLE);
        }
    }
    items[items_count - 1] = nullptr; // item list terminator

    MENU *menu = new_menu(items);

    // set_menu_fore doesn't set the foreground. It sets the attributes for a selected item
    set_menu_fore(menu, CP_MENU_BODY_HIGHLIGHT );
    // set_menu_back doesn't set the background. It sets the attributes for a selectable but not-selected item
    set_menu_back(menu, CP_MENU_BODY );
    // set_menu_grey sets the attributes for a non-selectable item
    set_menu_grey(menu, CP_MENU_BODY_DISABLED );
    // set_menu_mark sets the character drawn before an item when it is selected
    set_menu_mark(menu, "");

    int subwin_rows, subwin_cols;
    // determine the minimum size needed for the inner menu sub window
    scale_menu(menu, &subwin_rows, &subwin_cols);

    WINDOW* menuwin = newwin(subwin_rows + 2, subwin_cols + 2, origin.y, origin.x);
    keypad(menuwin, true);  // Allow the menu window to capture arrow keys natively

    wbkgd(menuwin, CP_MENU_BODY);

    wattron(menuwin, CP_MENU_BODY_DISABLED);
    // todo allow user to specify boxes draw around menu items as a setting.
    // box(menuwin, 0, 0);
    wattroff(menuwin, CP_MENU_BODY_DISABLED);
    WINDOW *menu_sub = derwin(menuwin, subwin_rows, subwin_cols, 1, 1);
    wbkgd(menu_sub, CP_MENU_BODY);

    set_menu_win(menu, menuwin); // The container window
    set_menu_sub(menu, menu_sub); // The actual text viewport

    return menu;
}

bool popup_contains_pos(const MenuPopup& popup, const Coordinate pos) {
    return window_bounds( popup.window()).contains(pos);
}


// Returns the index of the menu title for the given pos, or -1 if no menu title at that pos.
static int menu_index_for_pos(Coordinate pos, MenuBarModel& mb) {
    const int menu_count = static_cast<int>(mb.titles.size());
    if (pos.x > mb.titles[ menu_count - 1].range.end + 1) {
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


// draw the menu bar title with index `index` using the menu bar's CP_MENU_BAR_HIGHLIGHT color pair.
static void highlight_menubar_title( const WidgetContext& context, MenuBarModel& mb, int index) {
    const int menu_count = static_cast<int>(mb.titles.size());
    WINDOW * win = context.win;
    MenuBarView::draw(context, mb); // first draw menubar with no highlighting
    if (index >=0 && index < menu_count) {
        wattron(win, CP_MENU_BAR_HIGHLIGHT);
        mvwprintw(
            win,
            0,
            mb.titles[index].range.start - 1,
            " %s ", mb.titles[index].text.c_str() );
        wattroff( win, CP_MENU_BAR_HIGHLIGHT);
    }
    wnoutrefresh( win );
}

void navigate_menu(MENU *menu, int request) {
    int max_items = item_count(menu);

    if (max_items <= 0) return;

    while (true) {
        // 2. Perform the movement step
        menu_driver(menu, request);

        // 3. Check if the newly landed item is selectable
        ITEM *cur = current_item(menu);

        if (item_opts(cur) & O_SELECTABLE) {
            break; // Success! It's active, stop looping.
        }
        if (item_index(cur) <= 0 || item_index(cur) >= max_items -1 ) {
            // we've navigated up or down to the start or end of the list and it's not selectable, so we break
            break;
        }
    }
}

void display_dropdown(PANEL *target_panel, MENU *target_menu) {
    post_menu(target_menu);
    // Bring the panel to the top and draw it
    show_panel(target_panel);
    top_panel(target_panel);
    // Ensure separator rules overwrite default item text before display
    draw_menu_separators(target_menu);

    update_panels();
    doupdate();
}


// todo move to MenuPopup?
void blink_selected_menu_item(MENU * target_menu) {
    static constexpr int sleep_ms = 75;
    chtype saved_fore = menu_fore(target_menu);
    set_menu_fore(target_menu, CP_MENU_BODY);
    for (int i = 0; i < 3; ++i) {
        draw_menu_separators(target_menu);
        update_panels();
        doupdate();
        napms(sleep_ms); // sleep for sleep_ms
        set_menu_fore(target_menu, saved_fore);

        draw_menu_separators(target_menu);
        update_panels();
        doupdate();
        napms(sleep_ms);  // sleep for sleep_ms
        set_menu_fore(target_menu, CP_MENU_BODY);
    }
    // restore
    set_menu_fore(target_menu, saved_fore);
}

struct dropdown_state {
    int menu_index;
    int menu_id;
    // target_menu and menu_win are obtainable via a MenuPopup
    // MENU * target_menu;
    // WINDOW * menu_window;
    MenuPopup popup;

    static dropdown_state state_for_menu(int index, MenuBarModel &mb, MenuPopupManager &pm) {
        int menu_count = static_cast<int>(mb.menus.size());
        if (index < 0 && index >= menu_count) {
            log_printlnf("state_for_menu: index:%d is out of bounds (0 <= i < %d", index, menu_count);
            assert(false);
        }
        int menu_id = mb.menus[index].id;
        if ( !pm.contains_id(menu_id)) {
            log_printlnf("state_for_menu: no popup menu found for menu_index:%d, menu_id:%d", index, menu_id);
            assert(false);
        }

        MenuPopup popup = pm.popup_for_id(menu_id);
        return { .menu_index = index, .menu_id = menu_id, .popup = popup };
    }

    // [[nodiscard]] MENU * target_menu() const {
    //     return popup.menu();
    // }

    [[nodiscard]] WINDOW * menu_window() const {
        return popup.window();
    }

};

void activate_menubar_menu_dropdown( const WidgetContext &menubar_context,
            const int menu_index, MenuBarModel &mb, MenuPopupManager &pm) {

    dropdown_state state = dropdown_state::state_for_menu(menu_index, mb, pm);

    // create a panel for displaying the menu on top of existing Layouts
    PANEL *target_panel = new_panel( state.menu_window() );
    // display_dropdown(target_panel, state.target_menu() );
    state.popup.show(target_panel, menubar_context.bounds.position);

    int menu_ch;
    bool in_menu = true;
    int menu_count = static_cast<int>(mb.menus.size());

    while(in_menu) {
        menu_ch = wgetch( state.menu_window() );
        if ( menu_ch < MAX_ASCII && menu_ch == CTRL('q')) {
            unget_wch(menu_ch); // pass the event to be handled up the call chain
            in_menu = false;
            continue;
        }

        switch(menu_ch) {

            case KEY_RESIZE: {
                in_menu = false;
            }
            break;


            case KEY_UP:
            case KEY_DOWN: {
                Bounds win_bounds = window_bounds(state.popup.subwindow());
                WidgetContext menu_context{. bounds = win_bounds, .win = state.popup.subwindow()};
                state.popup.handle_key(menu_context, menu_ch);
                // navigate_menu(state.target_menu(), REQ_DOWN_ITEM);
                // draw_menu_separators(state.target_menu());
                break;
            }


            case '\n': {
                // Enter key
                int curr_item_index = state.popup.model.selected_item;
                if (curr_item_index != -1 ) {
                    Bounds win_bounds = window_bounds(state.popup.subwindow());
                    WidgetContext menu_context{. bounds = win_bounds, .win = state.popup.subwindow()};
                    // (Optional) Store selection details or trigger a callback here
                    log_printlnf("menu item #%d selected: %s",
                        curr_item_index, state.popup.model.items[curr_item_index].name.c_str() );
                    state.popup.view.blink_selected_menu_item(menu_context, state.popup.model);

                    // blink_selected_menu_item(state.target_menu());
                }
                in_menu = false;
            }
            break;

            case KEY_ESC: {
                in_menu = false;
            }
                break;

            case KEY_LEFT:
            case KEY_RIGHT: {
                // display next/previous menu, loop around at the ends
                hide_panel(target_panel);
                update_panels();
                doupdate();
                int step = menu_ch == KEY_LEFT ? -1 : 1;
                int new_menu_index = ( state.menu_index + menu_count + step ) % menu_count;

                state = dropdown_state::state_for_menu(new_menu_index, mb, pm);
                replace_panel( target_panel, state.menu_window() );

                highlight_menubar_title(menubar_context, mb, state.menu_index );
                // display_dropdown(target_panel, state.target_menu() );
                state.popup.show(target_panel, menubar_context.bounds.position);

                break;
            }

            case KEY_MOUSE: {
                MEVENT event;
                if (getmouse(&event) == OK) {
                    if (event.bstate & ( BUTTON1_PRESSED | BUTTON1_CLICKED)) {
                        const Coordinate pos{.x = event.x, .y = event.y};
                        Bounds menubar_bounds = window_bounds(menubar_context.win);
                        if ( !menubar_bounds.contains(pos) &&  !popup_contains_pos(state.popup, pos ) ) {
                             // if click not in menu bar and not in current menu we can dismiss the menu popup.
                            in_menu = false;
                            // todo we may want to put this handled click back on the
                            // input buffer for upstream processing, e.g., user has the
                            // menubar displaying a menu, then clicks a text input box in
                            // another part of the Layout. We want to cancel the dropdown,
                            // but maybe give the input box a chance to process the click?
                            break;
                        }

                        if ( popup_contains_pos(state.popup, pos) ) {
                            // if the click is on a selectable item, make it the current item and dismiss the menu

                            // get the y pos of the click in the subwindow. That will be the item index.
                            // if selectable, select that item and dismiss the menu popup
                            Coordinate win_pos = { pos.x, pos.y};
                            if (wmouse_trafo( state.popup.subwindow(), &win_pos.y, &win_pos.x, false )) {
                                log_printf("KEY_MOUSE: item pos.y = %d, name=%s\n",
                                    win_pos.y, state.popup.model.items[win_pos.y].name.c_str());

                                if ( !state.popup.model.items[win_pos.y].is_disabled ) {
                                    Bounds win_bounds = window_bounds(state.popup.subwindow());
                                    WidgetContext menu_context{. bounds = win_bounds, .win = state.popup.subwindow()};
                                    state.popup.model.selected_item = win_pos.y;
                                    state.popup.view.blink_selected_menu_item(menu_context, state.popup.model);
                                    in_menu = false;
                                    break;
                                }
                                // ITEM ** items = menu_items( state.popup.menu() );
                                // ITEM * item = items[win_pos.y];
                                // log_printf("KEY_MOUSE: item pos.y = %d, name=%s\n",win_pos.y, item_name(item));
                                // if (item_opts(item) & O_SELECTABLE ) {
                                //     set_current_item( state.popup.menu(), item);
                                //     blink_selected_menu_item( state.target_menu());
                                //     in_menu = false;
                                //     break;
                                // }
                            }

                        } else {
                            // click in menu bar.
                            int clicked_menu_index = menu_index_for_pos(pos, mb);
                            if ( clicked_menu_index == -1 ) {
                                // in menu bar but not on any menu title
                                log_printlnf("clicked_menu_index == -1");
                                in_menu = false;
                                break; // no menu was clicked on
                            }
                            if  ( state.menu_index !=  clicked_menu_index) {
                                // only draw a new popup if it's not the current popup
                                // click on a menu title
                                log_printlnf("menubar click : menu_index == %d", clicked_menu_index);

                                // switch to a different popup menu
                                hide_panel(target_panel);
                                update_panels();
                                doupdate();

                                state = dropdown_state::state_for_menu(clicked_menu_index, mb, pm);
                                highlight_menubar_title(menubar_context, mb, clicked_menu_index);

                                // replaces the panel's window with a new one
                                replace_panel( target_panel, state.menu_window() );

                                // display_dropdown(target_panel, state.target_menu());
                                state.popup.show(target_panel, menubar_context.bounds.position);
                                break;
                            }
                        }
                    }
                }
                break;
            } //  case KEY_MOUSE


            // todo - if mouse is moved in the menubar dismiss the current popup and display the next menu?
            // I'm leaning towards no. Extra complications for not much benefit.

        } // switch(menu_ch) {

        // 5. CRITICAL: Redraw the panel z-stack to render the new highlight
        update_panels();
        doupdate();
    } // while(in_menu) {

    // 6. Tear down the modal view and restore the background perfectly
    hide_panel(target_panel);
    highlight_menubar_title(menubar_context, mb, -1); // remove any highlighted title
    update_panels();
    doupdate();

    del_panel(target_panel);
}



// enters a read loop to process interaction with the menu bar and menus.
// Returns when a menu is dismissed
// and returns the selected item, if any.
bool process_menubar_click( const WidgetContext& context, MenuBarModel& mb, const MEVENT &event, MenuPopupManager& pm) {
    log_printlnf("You clicked in the menu bar at r:%d c:%d", event.y, event.x);
    bool handled = false;
    int menu_index = menu_index_for_pos({ .x = event.x, .y = event.y}, mb);
    MenuBarView::draw(context, mb); // first draw menubar with no highlighting
    wnoutrefresh( context.win );
    if (menu_index != -1) {
        // click in a menu bar title
        log_printlnf("You clicked on the %s menu title at r:%d c:%d, menu_index=%d.",
            mb.titles[menu_index].text.c_str(), event.y, event.x, menu_index);
        const int menu_id =  mb.menus[menu_index].id;
        log_printlnf("menu_id=%d", menu_id);

        if (pm.contains_id(menu_id)) {
            const MenuPopup & popup = pm.popup_for_id(menu_id);
            highlight_menubar_title(context, mb, menu_index);
            activate_menubar_menu_dropdown( context, menu_index, mb, pm);
        }

        handled = true;
    }
    // todo return the result of the menu click, an action object, lambda, etc.
    return handled;
}

} // namespace mazes_n_things
