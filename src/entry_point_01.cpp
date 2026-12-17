//  entry_point_01.cpp
//
//  Created by Rob Ross on 11/19/26.
//
//  Copyright (c) 2026.  All rights reserved.

#include <cassert>

#include "ncurses_compat.h"
#include <panel.h>

#include <iostream>
#include <clocale>

#include "ncutils.h"
#include "colors.h"
#include "keys.h"
#include "menus.h"
#include "widget.h"
#include "action.h"

namespace mazes_n_things {
struct TextRange;
}

namespace entry_point_1 {
using namespace mazes_n_things;


enum class ColorState { NONE, STARTED, CAN_CHANGE };

struct GlobalState {
    ColorState color_state{ColorState::NONE};
    MenuPopupManager popup_manager;
};

constexpr int MENUBAR_HEIGHT = 1; // no border
// constexpr int MENUBAR_CONTENT_HEIGHT = 1;
constexpr int STATUS_REGION_HEIGHT = 3; // height is 2 but we need 1 row for border


void init_app_colors() {
    // menu colors r,g,b in range [0,1000]
    // note that the color id cannot be > 255 when calling init_color()
    init_color( COLOR_DARKER_GREY, 150, 150, 150 );
    init_color( COLOR_DARK_GREY,  250, 250, 250 );
    init_color( COLOR_GREY, 500, 500, 500 );
    init_color( COLOR_LIGHT_GREY, 750, 750, 750 );
    init_color( COLOR_LIGHTER_GREY, 900, 900, 900 );

    // main window COLOR_PAIR
    init_pair(CPI_MAIN_WIN, COLOR_BLACK, COLOR_MAGENTA);

    // menu COLOR_PAIRs
    init_pair(CPI_MENU_BAR, COLOR_WHITE, COLOR_DARK_GREY);
    init_pair(CPI_MENU_BAR_HIGHLIGHT, COLOR_LIGHTER_GREY, COLOR_GREY);

    init_pair(CPI_MENU_BODY, COLOR_WHITE, COLOR_DARKER_GREY);
    init_pair(CPI_MENU_BODY_HIGHLIGHT, COLOR_LIGHTER_GREY, COLOR_GREY);
    init_pair(CPI_MENU_BODY_DISABLED, COLOR_GREY , COLOR_DARKER_GREY);

    // border outline
    init_pair(CPI_REGION_BORDER, COLOR_WHITE, COLOR_DARK_GREY);
}




// attempt to initialize ncursor's color system
bool try_start_color(GlobalState * gstate) {
    if (!has_colors() || start_color() != OK) {
        return false;
    }
    if ( !can_change_color()) {
        gstate->color_state = ColorState::STARTED;
        return true;
    }
    gstate->color_state = ColorState::CAN_CHANGE;
    return true;
}

void test_colors() {
    start_color();
    // captures terminal default colors at startup as "-1". Then assigns these to COLOR_PAIR(0) as fore=-1,back=-1
    // then anywhere you use this color pair, you use those default terminal colors. In Mac Terminal, it supports
    // alpha transparency, so if you have the opacity set below 100% in your terminal settings, when you use these
    // default colors, say as the bgkgrnd in a window, you get transparent windows!
    // Doesn't work in Ghosttty though.
    // assume_default_colors(-1,-1);

    log_printf("COLORS=%d, COLOR_PAIRS=%d, \n", COLORS, COLOR_PAIRS);
    // Terminal (xterm-256): COLORS=256, COLOR_PAIRS=65536
    // Ghosttty (xterm-256): COLORS=256, COLOR_PAIRS=32767
    // Note that calling either init_color or init_extended_color share the color id.
    // They map to the same color index. They just use different precision (short vs int) to
    // define that color id.
    //
    //
    // get colors for COLOR_PAIR(0), and the default foreground/background
    log_printf("%s\n", ColorContent::content(0).toString().c_str());
    short fore, back;
    pair_content(0, &fore, &back);
    log_printf("pair_content(0): fore:%d, back:%d \n", fore, back);

    log_default_colors(0,255);
    // test_init_colors({.start = 255, .end = 300 });
    // interesting: starting at 128, it succeeds until 256 then init_extended_color() fails!
    // hypothesis: if you start initing colors below 256, you can't init above 256.
    // test_init_extended_colors({.start = 128, .end = 385 });
    // if this is the case, the line below will succeed twice (254, 255) then fail from 256-260
    // test_init_extended_colors({.start = 254, .end = 260 });
    // YES they hypothesis holds. This is indeed what happens. What if we only ever use
    // color ids > 255?
    // test_init_extended_colors({.start = 256, .end = 260 });
    // fails at 256
    // CONCLUSION : you can only use color ids from 0 to the value of COLORS - 1, regardless of
    // whether you call init_color() or init_extended_color().

    // now we test the max r,g,b values that can be supplied to this function
    // test_init_extended_colors({.start = 0, .end = 256 });
    // init_extended_colors() still only takes rgb values between 0 and 1000.
    // log_color_pairs( {.start = 0, .end = 3} );
}



MenuBarModel create_menubar_model() {
    // create MenuBarModel
    // todo print the menus and let ncurses tell us the ending positions of the text.
    std::vector<TextRange> titles{
        {.text = "App",  .range = { .start =  2, .end =  4 } },
         {.text = "File", .range = { .start =  8, .end = 11 } },
        {.text = "Edit", .range = { .start = 15, .end = 18 } },
        {.text = "View", .range = { .start = 22, .end = 25 } },
        {.text = "Help", .range = { .start = 29, .end = 32 } }
    };
    MenuBarModel mbm{ .titles = titles };
    mbm.menus.reserve(titles.size());

    int menu_id{};

    // Menubar titles will be populated from the actual top-level menus defined to be in the menubar
    // I envision supplying them via a JSON document, perhaps? For now, we are hard-coding their
    // items here. Also, to determine the start/end x coordinate of each menu title in the menubar, we
    // should determine those dynamically by first laying out the text, i.e., printing the text.
    // then we can query the position after we've drawn it. This lets ncurses determine the exact
    // text placement, as some characters may need more than once cell to display.
    std::vector<MenuItemModel> app_menu_item_data;
    app_menu_item_data.reserve(5);
    app_menu_item_data.emplace_back( "About MenuApp", "" );
    app_menu_item_data.emplace_back(  "-", "" );
    app_menu_item_data.emplace_back(  "Settings...", "⌘," );
    app_menu_item_data.emplace_back(   "-", "");
    app_menu_item_data.emplace_back(  "Quit MenuApp", "⌃Q", CTRL('q') , ACTION_ID_QUIT);
    mbm.menus.emplace_back( menu_id++,mbm.titles[0].text, app_menu_item_data );

    std::vector<MenuItemModel> file_menu_item_data;
    file_menu_item_data.reserve(4);
    file_menu_item_data.emplace_back( "New", "⌃N", CTRL('n') );
    file_menu_item_data.emplace_back( "Open...", "⌃O", CTRL('o') );
    file_menu_item_data.emplace_back( "Open Recent", ">" );
    file_menu_item_data.emplace_back( "Save", "⌃S", CTRL('s') );
    mbm.menus.emplace_back( menu_id++,mbm.titles[1].text, file_menu_item_data );

    std::vector<MenuItemModel> edit_menu_item_data;
    edit_menu_item_data.reserve(5);
    edit_menu_item_data.emplace_back( "Undo", "⌃Z", CTRL('z') );
    edit_menu_item_data.emplace_back( "Redo", "" );
    edit_menu_item_data.emplace_back( "-", "" );
    edit_menu_item_data.emplace_back( "Search in selection","⌃⌥E" );
    edit_menu_item_data.emplace_back( "Dummy item", "⌃⇧⌥⌘⎋" );
    mbm.menus.emplace_back( menu_id++,mbm.titles[2].text, edit_menu_item_data );

    std::vector<MenuItemModel> view_menu_item_data;
    view_menu_item_data.reserve(3);
    view_menu_item_data.emplace_back( "Tool Windows", ">" );
    view_menu_item_data.emplace_back( "Appearance", ">" );
    view_menu_item_data.emplace_back( "-", "" );
    mbm.menus.emplace_back( menu_id++,mbm.titles[3].text, view_menu_item_data );

    std::vector<MenuItemModel> help_menu_item_data;
    help_menu_item_data.reserve(2);
    help_menu_item_data.emplace_back( "You're on  your own,", "pal" );
    help_menu_item_data.emplace_back( "-", "" );
    mbm.menus.emplace_back( menu_id++,mbm.titles[4].text, help_menu_item_data );

    return mbm;
}

std::shared_ptr<Layout> create_layout(GlobalState& gstate) {
    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    WindowPtr root_window{ newwin(rows, cols, 0, 0), DEL_WIN};
    WINDOW * const root_win_ptr = root_window.get();

    keypad(root_win_ptr, true);
    // WindowPtr menubar_win_border{derwin(root_win_ptr, 3, cols, 0, 0), DEL_WIN};
    // experimenting with no border for menubar
    WindowPtr menubar_win_border{nullptr, DEL_WIN};


    // WindowPtr menubar_win_content{derwin(menubar_win_border.get(), 1, cols - 2, 1, 1), DEL_WIN };
    WindowPtr menubar_win_content{derwin(root_win_ptr, 1, cols, 0, 0), DEL_WIN };

    WINDOW * menubar_win_content_ptr{menubar_win_content.get()};

    keypad(menubar_win_content_ptr, true);
    keypad(menubar_win_border.get(), true);

    wbkgd(menubar_win_content_ptr, COLOR_PAIR(CPI_MENU_BAR));
    wbkgd(menubar_win_border.get(), COLOR_PAIR(CPI_REGION_BORDER)); // set background for the menubar window


    MenuBarModel mbm = create_menubar_model();
    MenuBarView  mbv{ };
    MenuBarController mbc{gstate.popup_manager};

    const int menu_bar_beg_y = getbegy(menubar_win_content_ptr);

    // create a ncurses WINDOW* for each MenuModel in the menubar
    for (size_t i{}; i < mbm.menus.size(); i++ ) {
        // display origin of menubar popup menus is one col to the left of the menu title and one row down
        Coordinate menu_origin{ .x= mbm.titles[i].range.start - 1, .y = menu_bar_beg_y + 1 };
        // MENU * menu = create_menu( mbm.menus[i].items, menu_origin );
        // WINDOW * menu_window = create_menu_window(mbm.menus[i].items, menu_origin);
        BorderedWindow bwin = create_menu_window(mbm.menus[i].items, menu_origin);
        MenuView mv{};
        MenuController mc{};
        // register the new menu with the MenuPopupManager
        gstate.popup_manager.add_popup( mbm.menus[i].id, { mbm.menus[i], mv, mc, bwin,  menu_origin} );
    }

    std::shared_ptr<MenuBarWidget> mb_widget = std::make_shared<MenuBarWidget>( mbm, mbv, mbc, WT_MENUBAR );


    auto layout = std::make_shared<Layout>();
    layout->root_window = root_window;
    // Wrap it! This registers it with the panel layout engine
    PANEL *main_panel = new_panel( root_win_ptr );

    set_panel_userptr(main_panel, "entry_point_01_layout_panel");

    layout->regions.emplace_back(
         BorderedWindow{menubar_win_border, menubar_win_content },
        mb_widget,
        layout,
        "menubar"
    );
    assert(layout->regions.front().content_win() != nullptr && "content_win() returns nullptr");
    layout->regions.front().setFocusable(false);

    // add a center region
    int centerw_height = rows - MENUBAR_HEIGHT - STATUS_REGION_HEIGHT;
    int centerw_y = MENUBAR_HEIGHT;

    WindowPtr center_win_border{derwin(root_win_ptr, centerw_height, cols, centerw_y, 0), DEL_WIN };
    WindowPtr center_win{derwin(center_win_border.get(), centerw_height - 2, cols - 2,  1, 1), DEL_WIN };


    WINDOW * center_win_ptr{center_win.get()};

    keypad(center_win_ptr, true);
    keypad(center_win_border.get(), true);
    wbkgd(center_win_ptr,COLOR_PAIR(CPI_MAIN_WIN) + '.');
    wbkgd(center_win_border.get(),COLOR_PAIR(CPI_REGION_BORDER)  );


    mvwprintw(center_win_ptr, 0,0, "This is some sample text.\nType any key to continue...");
    RawWindowModel rwm{};
    RawWindowView  rwv{};
    RawWindowController rwc{};
    // RawWindowWidget * center_widget = new RawWindowWidget{ rwm, rwv, rwc, WT_NC_WINDOW};
    std::shared_ptr<RawWindowWidget> center_widget = std::make_shared<RawWindowWidget>(rwm, rwv, rwc, WT_NC_WINDOW);
    layout->regions.emplace_back(
        BorderedWindow{ center_win_border, center_win} ,
        center_widget,
        layout,
        "main"
    );
    layout->setFocusedRegion(1); // center window

    WindowPtr status_win{
        derwin(root_win_ptr, STATUS_REGION_HEIGHT, cols,  rows - STATUS_REGION_HEIGHT - 1, 0),
        DEL_WIN };

    // layout->setFocusedRegion(0); // so menubar is focused when app starts.

    return layout;
}

void resize_layout( Layout& layout ) {
    // layout resize is always going to depend on the specific widgets and arrangements
    // in every unique application
    // for now we only have the menubar and main window to resize.

    // todo temp made no-op
    return;

    BorderedWindow bwin = layout.menubar_region()->bordered_window();

    int new_rows, new_cols;
    getmaxyx(stdscr, new_rows, new_cols);
    wresize( layout.root_window.get(), new_rows, new_cols);

    int menubar_height;

    Region * menu_region = layout.region_for_tag("menubar");

    WINDOW * border_win_ptr = bwin.border.get();
    WINDOW * content_win_ptr = bwin.content.get();

    // log_printlnf("menu border bounds : %s", window_bounds(border_win_ptr).toString().c_str());
    // log_printlnf("menu content bounds : %s", window_bounds(content_win_ptr).toString().c_str());


    /*if ( layout.focusedRegion().tag() == "menubar") {
        // 3 rows, border + content
        menubar_height = MENUBAR_HEIGHT;
        // order matters here
        wresize_s( border_win_ptr, menubar_height, new_cols, "menubar border focused");
        wresize_s( content_win_ptr, MENUBAR_CONTENT_HEIGHT, new_cols - 2, "menubar border focused");
        mvwin_s( content_win_ptr, 1, 1 , "menubar content focused");
        mvderwin_s( content_win_ptr, 1, 1);
    } else {
        // single row
        menubar_height = MENUBAR_CONTENT_HEIGHT;
        mvderwin_s( content_win_ptr, 0, 0, "menubar content unfocused");
        mvwin_s(content_win_ptr, 0, 0 , "menubar content unfocused");

        wresize_s( border_win_ptr, menubar_height, new_cols, "menubar border unfocused"); // border and content are now same size and at 0,0
        int y, x;
        getparyx(content_win_ptr, y, x) ;
        log_printlnf("getparyx returns y:%d, x:%d", y, x);
        wresize_s( content_win_ptr, MENUBAR_CONTENT_HEIGHT, new_cols, "menubar content unfocused");
        log_printlnf("wresize_s content bounds : %s", window_bounds(content_win_ptr).toString().c_str());
    }

    log_printlnf("menu border bounds : %s", window_bounds(border_win_ptr).toString().c_str());
    log_printlnf("menu content bounds : %s", window_bounds(content_win_ptr).toString().c_str());*/


    Region * main_region = layout.region_for_tag("main");
    WINDOW * main_win_border_ptr = main_region->border_win().get();
    WINDOW * main_win_content_ptr = main_region->content_win().get();

    if (layout.focusedRegion().tag() == "main") {

    }


    if (main_region) {
        log_printlnf("found main_region, resizing");
        mvwin_s(main_win_border_ptr, menubar_height, 0 );
        mvwin_s(main_win_content_ptr, menubar_height + 1, 1 );
        wresize_s(main_win_border_ptr, new_rows - menubar_height -  STATUS_REGION_HEIGHT, new_cols);
        wresize_s(main_win_content_ptr, new_rows - menubar_height -  STATUS_REGION_HEIGHT - 2, new_cols - 2);
    }

    layout.draw();

    /*
       if (!widget->is_resizeable_x() && !widget->is_resizeable_y()) {
            return; // not resizeable
        }
        int new_lines = widget->is_resizeable_x() ? new_layout_bounds.size.width : getmaxx(window.get());
        int new_rows  = widget->is_resizeable_y() ? new_layout_bounds.size.height : getmaxx(window.get());
    */
}

struct EventInfo {
    enum Kind {
        NONE, ASCII, KEYCODE, MOUSE,
    };

    Kind kind{NONE};
    bool is_ctrl{};  // ctrl key or ctrl+ASCII combination, e.g., tab, ctrl-Q.

    union  {
        char   ascii{0};
        int    key_code;
        MEVENT m_event;
    };

    [[nodiscard]] const char * kind_name() const {
        switch (kind) {
            case ASCII:
                return "ASCII";
            case KEYCODE:
                return "KEYCODE";
            case MOUSE:
                return "MOUSE";
            case NONE:
            default:
                return "NONE";
        }
    }

    [[nodiscard]] std::string repr() const {
        std::string str;
        switch (kind) {
            case ASCII:
                str = std::format(
                    "EventInfo{{ .kind={}, .ascii={}, .is_ctrl={} }}", kind_name(), ascii, is_ctrl );
                break;
            case KEYCODE:
                str = std::format(
                    "EventInfo{{ .kind={}, .key_code={}, .is_ctrl={} }}", kind_name(), key_code, is_ctrl );
                break;
            case MOUSE:
                str = std::format(
                    "EventInfo{{ .kind={}, .x={}, .y={}, .bstate={} }}", kind_name(), m_event.x, m_event.y, m_event.bstate );
                break;
            case NONE:
            default:
                str = std::format(
                    "EventInfo{{ .kind=NONE, .key_code={} }}", key_code );
                break;
        }
        return str;
    }
};

void main_event_loop( Layout& layout ) {
    WINDOW * root_win_ptr = layout.root_window.get();
    bool is_running = true;
    while ( is_running ) {
        wint_t ch;
        int ret = wget_wch(root_win_ptr, &ch); // blocks
        if (ret == ERR ) {
            continue;
        }

        if (ret == OK ) {
            log_printlnf("MEL: ret=OK, ch=0%o : 0x%x : dec %d : (char)'%c'", ch, ch, ch, ch);
        } else {
            log_printlnf("MEL: ret=KEY_CODE_YES, keycode=0%o : 0x%X : dec %d ", ch, ch, ch );
        }

        EventInfo event;
        if (ret == OK) {
            event.kind = EventInfo::ASCII;
            event.ascii = (char)ch;
            if (ch < 0x20) {
                event.is_ctrl = true;
            }
        } else if (ret == KEY_CODE_YES) {
            if (ch == KEY_MOUSE) {
                MEVENT mevent;
                if (getmouse(&mevent) == OK) {
                    event.kind = EventInfo::MOUSE;
                    event.m_event = mevent;
                } else {
                    log_printlnf("getmouse() failed");
                    continue;
                }
            } else {
                event.kind = EventInfo::KEYCODE;
                event.key_code = ch;
            }
        }

        // -----------------------------------------------------------------
        //   Quit
        // -----------------------------------------------------------------

        if ( event.kind == EventInfo::ASCII && event.ascii == CTRL('q')) {
            // todo this should start the quitting process, not quit immediately.
            // allows the user to save unfinished work,etc, and to cancel the quit request.
            break; // quit event loop
        }

        // give the currently focused Region a chance to process the event:
        bool event_handled{false};
        switch (event.kind) {
            case EventInfo::ASCII:
                event_handled = layout.handle_key(event.ascii);
                break;
            case EventInfo::KEYCODE:
                event_handled = layout.handle_key(event.key_code);
                break;
            case EventInfo::MOUSE:
                event_handled = layout.handle_mouse_event(event.m_event);
                break;
            case EventInfo::NONE:
            default:
                break;
        }

        if (event_handled) {
            doupdate();
            continue;
        }


        if ( event.kind == EventInfo::ASCII ) {
            // Handle ASCII characters and ctrl+ASCII combinations
            if ( event.ascii < 0x20 ) {
                // ctrl key or ctrl+ASCII combination
                switch (event.ascii) {
                    case KEY_TAB: {
                        // todo give the focused region a chance to consume the tab first.
                        layout.focus_next();

                        // todo temp resize layout so we can make menubar smaller when not focused
                        resize_layout(layout);

                        break;
                    }
                    case KEY_ESC: {
                        // activate the menubar
                        log_printlnf("MEL: KEY_ESC pressed");
                        const Region * mb_region = layout.menubar_region();
                        if (mb_region) {
                            log_printlnf("Found mb_region");
                            WindowPtr win = mb_region->content_win();
                            mb_region->widget()->handle_key( {.bounds = window_bounds(win.get()), .win = win }, ch);
                        }
                        break;
                    }
                }
            } else {
                // regular ASCII character



            }

        } else if (event.kind == EventInfo::MOUSE) {
            // determine if a mouse click is in a Region, and if so, forward that event
            bool handled = layout.handle_mouse_event(event.m_event);

        } else if (event.kind == EventInfo::KEYCODE ) {
            switch (event.key_code) {
                case KEY_RESIZE: {
                    resize_layout(layout);
                    break;
                }

                case KEY_ALT_F2: {
                    // activate the menubar
                    log_printlnf("MEL: KEY_ALT_F2 pressed");
                    const Region * mb_region = layout.menubar_region();
                    if (mb_region) {
                        log_printlnf("Found mb_region");
                        WindowPtr win = mb_region->content_win();
                        mb_region->widget()->handle_key( {.bounds = window_bounds(win.get()), .win = win }, ch);
                    }
                    break;
                }

                case KEY_ALT_TAB: {
                    // focus next region
                    layout.focus_next();
                    break;
                }

                case KEY_BTAB: {
                    layout.focus_previous();
                    break;
                }

                case KEY_F(3): {
                    resize_layout(layout);
                    break;
                }

                default: {

                    break;
                }
            }
        } else {
            log_printlnf("Unknown EventInfo: %s", event.repr().c_str());
        }

        // if the event is a keyboard event, forward it to the currently focused Region.
        // if the Region can't handle it, we try to handle it here. Otherwise, the event is unhandled.
        // if the event is a mouse button event, we see if we can handle it first, or if we need to
        // forward it to a Region, not necessarily the focused region. A mouse click in a non-focused Region
        // may cause that Region to be focused.

        doupdate();

        // process menu command
        const Region * menu_region = layout.menubar_region();
        const std::shared_ptr<IWidget> w = menu_region->widget();
        MenuResult result = dynamic_cast<MenuBarWidget *>(w.get())->controller.take_result();
        if (result.has_value()) {
            const MenuSelection& ms = result.value();
            // dispatch on the action?
            if (ms.action_id == ACTION_ID_QUIT) {
                ungetch(CTRL('q'));
            }
        }

    } // while ( is_running ) {
}



int main(int argc, const char * logfile_path) {
    setup_terminal_environment();

    // todo temp debug during development so we don't have to manually pass a logfile name all the time
    logfile_path = logfile_path ? logfile_path : "./mazes_1_log.txt";
    // if a log file name was provided, use it to init the logging system
    init_log_file(logfile_path);

    // init ncurses environment for this specific application
    initscr();
    disable_rep();
    // we want to capture each keystroke as it happens instead of waiting for enter/newline.
    // we can use cbreak() (character break) or raw() for this.
    // raw() intercepts every character and passes it directly to us.
    // cbreak() is like raw(), but it lets the terminal capture control keys like ctrl-C, ctrl-Z, ctrl-X
    // since we need to use ctrl-C for copy, ctrl-X for cut, etc. in our app, we use raw() here
    raw();
    // cbreak();
    // don't print the user's keypress. we want full control of what gets printed
    noecho();
    // convert special keys from an ANSI escape sequence to a single key-code. Simplifies key processing.
    // note that keyok() is more fine-grained. It allows enabling/disabling individual keycodes.
    // keypad( true) enables a particular set of keys, but not all.
    // this has to be called on any window from which you want to get keyboard input. different windows
    // can have different states (true/false) set for each.
    keypad(stdscr, true);
    // key codes are synthetic. A key like `up-arrow` sends an escape sequence of 2 or more characters to
    // ncurses. when keypad(true) is called on a window, those sequences are combined into a single key code.
    // when ncurses sees the first key in the sequence, the escape key, it must wait some period of time to see
    // if other characters are sent as part of a single sequence. Then it can treat that entire sequence as one
    // key code. set_escdelay() sets how long (in milliseconds)  ncurses waits after an escape for more
    // characters to arrive. the default is 1000 (1 second) which means after pressing the esc key, ncurses waits a full
    // second. This makes processing a single esc press very tedious. So we set this to a small value where the wait
    // is imperceptible to a human, but still slow enough for the keyboard to send all the characters in the sequence.
    // note it cannot be set to 0, or no escape sequences can ever be processed as a single sequence.
    set_escdelay(25); // a good value is 25-50 ms.
    // set_escdelay(150);

    // hide the visible cursor indicator, normally it's a vertical or horizontal line, or a block. It can blink. These
    // options are set in the Terminal's settings menu. we have no control over these via ncurses. But we can show
    // or hide it. We hide it because we control where on the screen the user can enter data, and when we want to
    // get data from the user we will set the cursor position and then enable the indicator.
    // curs_set(1) shows the cursor
    curs_set(0);

    // sets how long ncurses waits after a mouse button click before it sends us that event. It needs to wait a bit
    // to see if the user clicks a second or third time in some time window, so it can report that as a double or
    // triple button click. If the app doesn't use double-clicks then it can feel sluggish after every mouse click while
    // it waits for another click before timing out. This command sets how long it will wait. Depending on the kind of
    // app, you might adjust this number depending on where on the screen the mouse is, or what window has the focus.
    mouseinterval(25); // in ms. default is ~167ms.

    // if needed : set_mouse_enabled(true); enable_bracketed_paste(input_win)
    set_mouse_enabled(true);

    // has_mouse() must be called *after* mousemask(ALL_MOUSE_EVENTS, nullptr);
    if (has_mouse()) {
        log_printlnf("terminal supports mouse events.");
    } else {
        log_printlnf("has_mouse returned false");
    }

    // nodelay/notimeout/keypad (or keyok) per window as needed
    // if using color, start_color(), create colors and color pairs

    GlobalState gstate{ .color_state = ColorState::NONE, .popup_manager = MenuPopupManager{} };

    // test_colors();

    if (try_start_color(&gstate)) {
        init_app_colors();
    } else {
        log_printf("start_color() failed\n");
    }


    log_printf("after init_app_colors: gstate->%d\n", static_cast<int>(gstate.color_state));

    // we don't use stdscr, but we erase and refresh it once here
    werase(stdscr);
    wrefresh(stdscr);

    log_printf("Initialization completed\n");
    // background now has "default" colors assigned
    // in Terminal, this includes support for transparency. If the default terminal colors include
    // transparency, those are honored. This doesn't work in Ghosttty though.
    // wbkgd(stdscr, COLOR_PAIR(0));

    // create the Layout
    // this Layout will have:
    // menu bar region
    // main region
    // text input region
    // status bar region
    // == 4 regions
    std::shared_ptr<Layout> main_layout = create_layout( gstate);

    main_layout->draw();
    doupdate(); // copies contents of newscr to curscr and the Terminal screen

    // start main event loop

    // todo temp key define
    int rc = define_key(SEQ_ALT_F2, KEY_ALT_F2);  // maps to F7 on my Mac Terminal
    log_printlnf("main: define_key KEY_ALT_F2 returns %d" , rc);

    rc = define_key(SEQ_ALT_TAB, KEY_ALT_TAB);
    log_printlnf("main: define_key KEY_ALT_TAB returns %d" , rc);

    rc = define_key(SEQ_ESC_ESC, KEY_ESC_ESC);
    log_printlnf("main: define_key KEY_ESC_ESC returns %d" , rc);


    main_event_loop(*main_layout);

    // prevents extraneous ANSI sequences from appearing on terminal's prompt line
    // after program exits.
    // todo move into cleanup code
   drain_event_buffer(main_layout->root_window.get(), nullptr);


    // Normal exit: atexit(cleanup_terminal) automatically performs
    // escape code reset, calls endwin(), and does termios restoration
    return 0;
}








}
