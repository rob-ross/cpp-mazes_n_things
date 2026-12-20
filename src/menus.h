//  menu.h
//
//  Created by Rob Ross on 11/20/26.
//
//  Copyright (c) 2026.  All rights reserved.

//

#ifndef MAZES_N_THINGS_MENU_H
#define MAZES_N_THINGS_MENU_H

#include <cassert>

#include "ncurses_compat.h"
#include <menu.h>
#include <panel.h>

#include <utility>
#include <vector>
#include <string>
#include <unordered_map>
#include <optional>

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

struct DropdownState;

// todo should this be a member function of MenuPopupManager?

BorderedWindow create_menu_window(  std::vector<MenuItemModel> &item_data, Coord origin);


// -----------------------------------------------------------------
//   Item model
// -----------------------------------------------------------------



struct MenuItemModel {
    std::string name;
    std::string desc;
    int         shortcut{};
    int         action_id{};  // this will let us associate a menu item with an action
    // are these pure model states or view states?
    bool        is_separator{}; // true when this is a separator line
    bool        is_disabled{};
    bool        is_selected{};

};


// -----------------------------------------------------------------
//   Menu
// -----------------------------------------------------------------


struct MenuModel {
    int id{}; // must be unique
    std::string title;
    std::vector<MenuItemModel> items;
    int selected_item{-1};
};


struct MenuView {
    static void draw( const WidgetContext& context, const MenuModel& model ) ;
};

struct MenuController {

    static bool handle_key(const WidgetContext& context, MenuModel& model, MenuView& view, const EventInfo &key_event);
    static bool handle_mouse_event( const WidgetContext& context, MenuModel& model,  MenuView& view, const MEVENT &event ) ;
    static void focusEnter(const WidgetContext &context, MenuModel &model, MenuView &view);
    static void focusExit(const WidgetContext &context, MenuModel &model, MenuView &view);

};

using MenuPopupWidget = Widget<MenuModel, MenuView, MenuController>;


//// ------------------------------------------------------------
////
////    Menu Bar
////
//// ------------------------------------------------------------



struct MenuBarModel {
    std::vector<TextRange>     titles{};
    std::vector<MenuModel>     menus{};
    std::optional<std::size_t> highlighted_menu_index{};

    void selectNextTitle() {
        size_t index = highlighted_menu_index.value_or( -1);
        index = (index + 1 ) % titles.size();
        highlighted_menu_index = index;
    }

    void selectPrevTitle() {
        size_t index = highlighted_menu_index.value_or( 1);
        index = (index + titles.size() -  1 ) % titles.size();
        highlighted_menu_index = index;
    }
};

struct MenuBarView {
    static void draw( const WidgetContext& context, const MenuBarModel& model) ;
};

struct MenuSelection {
    int menu_id;
    int item_index;
    int action_id;
    std::string item_name;
};

using MenuResult = std::optional<MenuSelection>;

struct MenuBarController {
    bool handle_key(const WidgetContext &menubar_context, MenuBarModel &model, MenuBarView &view, const EventInfo &key_event);
    bool handle_mouse_event( const WidgetContext& context, MenuBarModel& model, MenuBarView& view, const MEVENT &event ) ;
    static void focusEnter(const WidgetContext &context, MenuBarModel &model, MenuBarView &view);
    static void focusExit(const WidgetContext &context, MenuBarModel &model, MenuBarView &view);
    MenuResult take_result();

private:
    MenuResult pending_result_;
    std::size_t last_focused_region_index{}; // so we can change focus back after selecting a menu item
};

using MenuBarWidget = Widget<MenuBarModel, MenuBarView, MenuBarController>;




//// ------------------------------------------------------------
////
////    MenuPopup
////
//// ------------------------------------------------------------


class MenuPopup : public MenuPopupWidget {
public:
    MenuPopup(
        const MenuModel &model_,
        const MenuView &view_,
        const MenuController &controller_,
        BorderedWindow bwin,
        Coord origin )
        : Widget(
            model_, view_, controller_ ,WT_MENU),
            bordered_window_{std::move(bwin)},
            origin_{origin} {

        // From the user perspective a popup menu has focus when it's active, but these are temporary overlays.
        // Popups are modal and run their own event loop while active, so events aren't propagated up
        // to the Region or Layout. Thus, the framework does not consider a popup menu to be "focused"  when active.
        MenuPopupWidget::setFocusable(false);
        MenuPopupWidget::setEditable(false);
    }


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
        // delwin(sub);
        // delwin(win);
    }


    void show( PANEL* target_panel, Coord pos = { .x = 0, .y = 0 });
    void hide();
    void handle_input(int key);

    [[nodiscard]] Coord origin() const ;

    [[nodiscard]] WindowPtr border_win() const ;

    [[nodiscard]] Bounds border_bounds() const ;

    [[nodiscard]] WindowPtr content_win() const;

    [[nodiscard]] Bounds content_bounds() const;

    [[nodiscard]] WidgetContext make_context() const;

private:
    BorderedWindow bordered_window_;
    Coord origin_;

};  // class MenuPopup


//// ------------------------------------------------------------
////
////    MenuPopupManager
////
//// ------------------------------------------------------------


/**
 *  Manages an unordered map of MenuPopups by int id.
 *
 */
class MenuPopupManager {
public:

    static MenuPopupManager& getInstance() {
        static MenuPopupManager instance;
        return instance;
    }

    MenuPopupManager(const MenuPopupManager&) = delete;
    MenuPopupManager& operator=(const MenuPopupManager&) = delete;
    MenuPopupManager(MenuPopupManager&&) = delete;
    MenuPopupManager& operator=(MenuPopupManager&&) = delete;

    void add_popup(int id, MenuPopup popup);

    MenuPopup popup_for_id(int menu_id);

    [[nodiscard]] bool contains_id( int menu_id) const ;

    MenuResult activate_menubar_popup(
        const WidgetContext &menubar_context,
        MenuBarModel& model,
        int menu_id,
        int menu_index,
        Coord pos) ;

    MenuResult modal_menubar_event_loop(
        const WidgetContext &menubar_context,
        MenuBarModel& model,
        DropdownState state,
        PANEL *target_panel);

    void activate_popup(int id, Coord pos);

private:
    MenuPopupManager() = default;
    std::unordered_map<int, MenuPopup> popup_menus;
};





} //mazes_n_things

#endif //MAZES_N_THINGS_MENU_H
