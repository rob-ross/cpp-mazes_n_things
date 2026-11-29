//  menu.h
//
//  Created by Rob Ross on 11/20/26.
//
//  Copyright (c) 2026.  All rights reserved.

//

#ifndef MAZES_N_THINGS_MENU_H
#define MAZES_N_THINGS_MENU_H

#include "ncurses_compat.h"
#include <menu.h>
#include <panel.h>

#include <vector>
#include <string>
#include <unordered_map>

#include "colors.h"
#include "ncutils.h"
#include "widget.h"

namespace mazes_n_things {

// -----------------------------------------------------------------
//   Forward Declarations
// -----------------------------------------------------------------

struct MenuItemModel;
class MenuPopupManager;
class MenuPopup;
struct WidgetContext;

bool process_menubar_click( const WidgetContext& context, MenuBarModel& mb, const MEVENT &event, MenuPopupManager& popup_manager);
// todo should this be a member function of MenuPopupManager?
MENU * create_menu(const std::vector<MenuItemModel> &item_data, Coordinate origin);
WINDOW * create_menu_window(  std::vector<MenuItemModel> &item_data, Coordinate origin);
void activate_menubar_menu_dropdown(
        const WidgetContext &menubar_context, int menu_index, MenuBarModel &mb, MenuPopupManager &pm );
void draw_menu_separators( MENU *menu ) ;


// -----------------------------------------------------------------
//   Item model
// -----------------------------------------------------------------



struct MenuItemModel {
    std::string name;
    std::string desc;
    int         action_id{};  // this will let us associate a menu item with an action
    int         shortcut{};
    // are these pure model states or view states?
    bool        is_separator{}; // true when this is a separator line
    bool        is_disabled{};
    bool        is_selected{};

};


// -----------------------------------------------------------------
//   Menu Popup
// -----------------------------------------------------------------


struct MenuModel {
    int id{}; // must be unique
    std::string title;
    std::vector<MenuItemModel> items;
    int selected_item{-1};
};


struct MenuView {
    void draw( const WidgetContext& context, const MenuModel& model ) ;
    void blink_selected_menu_item(const WidgetContext& context, const MenuModel& model) {
        if (model.selected_item == -1 ) {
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
            draw(context, model);
            update_panels();
            doupdate();
            napms(sleep_ms); // sleep for sleep_ms

            init_pair(CPI_MENU_BODY_HIGHLIGHT, menu_body_highlight_fore_color_index, menu_body_highlight_back_color_index);
            draw(context, model);
            update_panels();
            doupdate();
            napms(sleep_ms); // sleep for sleep_ms
            init_pair(CPI_MENU_BODY_HIGHLIGHT, menu_body_fore_color_index, menu_body_back_color_index);
        }

        // restore original highlight color
        init_pair(CPI_MENU_BODY_HIGHLIGHT, menu_body_highlight_fore_color_index, menu_body_highlight_back_color_index);
    }
};

struct MenuController {

    void handle_key( const WidgetContext& context, MenuModel& model, MenuView& view,   int key);
    bool handle_mouse_event( const WidgetContext& context, MenuModel& model,  MenuView& view, const MEVENT &event ) ;

};

using MenuPopupWidget = Widget<MenuModel, MenuView, MenuController>;


// -----------------------------------------------------------------
//   Menubar
// -----------------------------------------------------------------



struct MenuBarModel {
    std::vector<TextRange> titles{};
    // todo this might need to be vector<MenuModel&>
    std::vector<MenuModel>  menus{};
    int             selected_menu{};
};

struct MenuBarView {
    static void draw( const WidgetContext& context, const MenuBarModel& model) ;
};


struct MenuBarController {
    explicit MenuBarController(MenuPopupManager& pm) : popup_manager{pm} {};

    static void handle_key( const WidgetContext& context, MenuBarModel& model,  MenuBarView& view, int key) { }

    bool handle_mouse_event( const WidgetContext& context, MenuBarModel& model, MenuBarView& view, const MEVENT &event ) const {
        bool handled = false;
        // for now, we just handle clicks in the menubar.
        if (context.bounds.contains( {.x = event.x, .y = event.y})) {
            if (event.bstate & ( BUTTON1_PRESSED | BUTTON1_CLICKED)) {
                handled =  process_menubar_click(context, model, event, popup_manager);
            }
        }
        return handled;
    }

private:
    MenuPopupManager& popup_manager;
};

using MenuBarWidget = Widget<MenuBarModel, MenuBarView, MenuBarController>;


// -----------------------------------------------------------------
//   Popup
// -----------------------------------------------------------------


class MenuPopup : public MenuPopupWidget {
public:
    MenuPopup(const MenuModel &model_, const MenuView &view_, const MenuController &controller_, WINDOW * menu_sub_win,   Coordinate origin)
        : Widget(model_,view_, controller_ ), menu_sub_win_{menu_sub_win}, origin_{origin} {}


    ~MenuPopup() override {
        // todo order??
        // at the moment, when a MenuPopup is created and added to the MenuPopupManager,
        // it has effectively static storage duration. It lives the entire program life.
        // so this destructor is not needed *in this case.* However, we want to make this more
        // portable and robust so we'll have to circle back to this. We'll need to use
        // shared_ptr for these ncurses objects we manage.
        // unpost_menu(menu_);
        // we need to wrap these pointers in shared/unique pointers.
        // WINDOW * win = window();
        // WINDOW * sub = subwindow();
        // ITEM ** items = menu_items(menu_);
        // free_menu(menu_);
        // free(items);
        // delwin(sub);
        // delwin(win);
    }


    void show( PANEL* target_panel, Coordinate pos = { .x = 0, .y = 0 }) {
        view.draw( { window_bounds(menu_sub_win_), menu_sub_win_}, model);
        // create the panel for displaying the menu
        // if ( !target_panel_ ) {
        //     target_panel_ = new_panel(window());
        // }
        // Bring the panel to the top and draw it
        show_panel(target_panel);
        top_panel(target_panel);
        // Ensure separator rules overwrite default item text before display
        // draw_menu_separators(menu_);

        update_panels();
        doupdate();

    }
    void hide();
    void handle_input(int key);

    [[nodiscard]] Coordinate origin() const {
        return origin_;
    }


    [[nodiscard]] WINDOW * window() const {
        return wgetparent(menu_sub_win_) ? wgetparent(menu_sub_win_) : menu_sub_win_;
    }

    [[nodiscard]] WINDOW * subwindow() const {
        return menu_sub_win_;
    }

private:
    WINDOW*   menu_sub_win_;
    Coordinate origin_;

};


// -----------------------------------------------------------------
//   Popup manager
// -----------------------------------------------------------------



class MenuPopupManager {
public:

    void add_popup(int id, MenuPopup popup) {
        popup_menus.emplace(id, popup);
    }

    MenuPopup popup_for_id(int id) {
        return popup_menus.at(id);
    }

    [[nodiscard]] bool contains_id(const int id) const {
        return popup_menus.contains(id);
    }

    void activate_menubar_popup(int id, MenuBarModel& mbm, Point pos) {
        MenuPopup mp = popup_for_id(id);
        // mp.show(pos);


    }

    void activate_popup(int id, Point pos);

private:
    std::unordered_map<int, MenuPopup> popup_menus;
};





} //mazes_n_things

#endif //MAZES_N_THINGS_MENU_H
