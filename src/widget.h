//  widget.h
//
//  Created by Rob Ross on 11/21/26.
//
//  Copyright (c) 2026.  All rights reserved.

/*

Design overview:

Layout owns regions and focus.
Region owns Bounds, an IWidget, and the associated drawing window.
WidgetContext temporarily communicates those values during rendering.
View renders within the supplied rectangle.
Widget delegates to its view and controller.

MenuBarModel, TextInputModel, etc.: pure state.
Widget views: ncurses rendering and ncurses resource adapters.
Widget controllers: input-to-model logic.
*/

#ifndef MAZES_N_THINGS_WIDGET_H
#define MAZES_N_THINGS_WIDGET_H

#include "ncurses_compat.h"

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

#include "ncutils.h"

namespace mazes_n_things {
struct Layout;
struct MenuBarModel;
struct TextRange;

using Point = Coordinate;

struct WindowDeleter {
    void operator()(WINDOW* window) const noexcept {
        if (window != nullptr) {
            delwin(window);
        }
    }
} ;

inline WindowDeleter DEL_WIN;

using WindowPtr = std::shared_ptr<WINDOW>;


// TODO context needs to support more than just WINDOW. e.g., MENU, maybe PAD, FORM, PANEL?
// maybe use variants for this?
struct WidgetContext {
    Bounds bounds;
    WindowPtr win{};
    // void * state{nullptr};
};

enum WidgetType {
    WT_NONE = 0,
    WT_MENUBAR = 1,
    WT_MENU,
    WT_NC_WINDOW, // generic ncurses WINDOW*
    WT_CHECKBOX,
    WT_RB_GROUP,
    WT_LABEL,
    WT_INPUT_TEXT,
    WT_PAD_VIEWPORT,
    WT_MAX,
};

struct IWidget {
    virtual ~IWidget() = default;

    virtual void draw(const WidgetContext&) = 0;
    virtual bool handle_key(const WidgetContext &context, int key) = 0;
    virtual bool handle_mouse_event( const WidgetContext& context, MEVENT event ) = 0;

    [[nodiscard]] virtual WidgetType widget_type() const = 0;
    [[nodiscard]] virtual bool is_resizeable_x() const = 0;
    [[nodiscard]] virtual bool is_resizeable_y()  const = 0;
    virtual void set_resizable(bool resize_x, bool resize_y) = 0;
};



template<class Model, class View, class Controller>
class Widget : public IWidget {


public:
    // public for now. Should these be access methods?
    Model model;
    View view;
    Controller controller;

private:
    WidgetType widget_type_{};
    bool resizable_x{};
    bool resizable_y{};

    struct ViewState {
        bool is_focused{}; // view property
        bool is_editable{}; // model property?
        bool is_disabled{};  // view property
        bool is_invisible{}; // view property
        bool is_animating{}; // view property
    };

public:
    Widget() = default;

    Widget( const Model &model_, const View &view_, const Controller &controller_, const WidgetType type)
        : model(model_),
          view(view_),
          controller(controller_),
          widget_type_(type)  {
    }

    bool handle_key(const WidgetContext &context, int key) override {
        return controller.handle_key( context, model, view, key );
    }

    bool handle_mouse_event(const WidgetContext& context, MEVENT event) override {
        return controller.handle_mouse_event( context, model, view, event );
    }

    void draw( const WidgetContext& context) override {
        view.draw(context, model);
    }

    [[nodiscard]] WidgetType widget_type() const override {
        return widget_type_;
    }

    [[nodiscard]] bool is_resizeable_x() const override{
        return resizable_x;
    }

    [[nodiscard]] bool is_resizeable_y() const override{
        return resizable_y;
    }

    void set_resizable(bool resize_x, bool resize_y) override {
        resizable_x = resize_x;
        resizable_y = resize_y;
    }

};


// -----------------------------------------------------------------
//   NCurses Window Widget
// -----------------------------------------------------------------

struct RawWindowModel{};
struct RawWindowView {
    void draw( const WidgetContext& context, const RawWindowModel& model ) {
        WINDOW* win = context.win.get();
        werase(win);
        wnoutrefresh(win);
        // touchwin(wgetparent(context.win.get()));
        log_printlnf("RawWindowView::draw called");
    }
};
struct RawWindowController {
    bool handle_key(const WidgetContext &context, RawWindowModel& model, RawWindowView& view, int key) {
        return false;
    }
    bool handle_mouse_event(
            const WidgetContext& context,  RawWindowModel& model, RawWindowView& view, MEVENT event) {
        return false;
    }
};


using RawWindowWidget = Widget<RawWindowModel, RawWindowView, RawWindowController>;



struct BorderedWindow {
    // note: we expect (in general) that `border` is a  top-level window and content is its sub-window
    WindowPtr border{};
    WindowPtr content{};   // typically subwindow of border

    BorderedWindow( WindowPtr b, WindowPtr c) : border{std::move(b)}, content{std::move(c)}  {}
};

// -----------------------------------------------------------------
//   Region
// -----------------------------------------------------------------


class Region {
    BorderedWindow bwin_;
    // WindowPtr window;
    std::shared_ptr<IWidget> widget_;
    // Use region.layout.lock() when temporarily accessing the parent, and check whether the resulting shared_ptr is non-null.
    std::weak_ptr<Layout> layout;
    Bounds bounds_{};
    const std::string tag_{};

public:

    Region(
        BorderedWindow bwin,
        std::shared_ptr<IWidget> w, // shared_ptr
        std::weak_ptr<Layout> l,
        Bounds region_bounds,
        std::string  tag_)
          : bwin_{std::move( bwin )},
            widget_{std::move(w)},
            layout(std::move(l)),
            bounds_(region_bounds),
            tag_{std::move(tag_)}    { }


    [[nodiscard]] bool contains(Point p) const {
        return bounds_.contains(p);
    }

    [[nodiscard]] WidgetContext make_context() const {
        return { .bounds = bounds_, .win = bwin_.content };
    }

    [[nodiscard]] BorderedWindow bordered_window() const {
        return bwin_;
    }

    [[nodiscard]] WindowPtr border_win() const {
        return bwin_.border;
    }

    [[nodiscard]] WindowPtr content_win() const {
        return bwin_.content;
    }

    [[nodiscard]]  std::shared_ptr<IWidget> widget() const {
        return widget_;
    }

    [[nodiscard]] std::string tag() const {
        return tag_;
    }

    Bounds bounds() {
        return bounds_;
    }

    void setBounds( Bounds b)   {
        bounds_ = b;
    }

    void draw(bool is_focused) {
        werase(bwin_.border.get());
        if (is_focused) {
            box(bwin_.border.get(), 0, 0);
        }
        widget_->draw( make_context() );
        wnoutrefresh( bwin_.border.get());
        wnoutrefresh( bwin_.content.get());
        doupdate();
    }

    void draw_noupdate(bool is_focused) {
        werase(bwin_.border.get());
        if (is_focused) {
            box(bwin_.border.get(), 0, 0);
        }
        widget_->draw( make_context() );
        wnoutrefresh( bwin_.border.get());
        wnoutrefresh( bwin_.content.get());
    }

};

// a Layout is designed to take up the entire terminal screen.
// it's useful to have special members for the MenuBar and MainWindow regions.
struct Layout {
    WindowPtr root_window;
    std::vector<Region> regions{};
    std::size_t focused_region{}; // index in `regions`
    bool is_active{};


    void draw()  {
        std::size_t index{};
        werase( root_window.get() );
        wnoutrefresh(root_window.get()); // this is important
        for (auto& region : regions) {
            region.draw_noupdate(index == focused_region);
            index++;
        }

        doupdate();
    }



    [[nodiscard]] bool handle_key(int key) {
        if (focused_region < regions.size() && regions[focused_region].widget()) {
            return regions[focused_region].widget()->handle_key( regions[focused_region].make_context(), key);
        }
        return false;
    }

    [[nodiscard]] bool handle_mouse_event(MEVENT event) const {
        bool handled = false;
        for (auto& region: regions ) {
            if (region.contains( {.x = event.x, .y = event.y } )) {
                if (region.widget()) {
                    handled =  region.widget()->handle_mouse_event( region.make_context(), event );
                    if (handled) {
                        wnoutrefresh(root_window.get());
                    }
                }
                break;
            }
        }
        return handled;
    }

    // returns the Region containing the MenuBarWidget, or nullptr if no such Region exists
    [[nodiscard]] const Region * menubar_region() const {
        for (auto& region: regions ) {
            if (region.widget()->widget_type() == WT_MENUBAR ) {
                return &region;
            }
        }
        return nullptr;
    }

    [[nodiscard]] Region * region_for_tag(const std::string& tag)  {
        for (auto& region: regions) {
            if (region.tag() == tag ) {
                return &region;
            }
        }
        return nullptr;
    }

    // focus the next region in the region vector
    void focus_next() {
        size_t next_index = (focused_region + 1) % regions.size();
        // draw currently focused region without focus highlight
        regions[focused_region].draw_noupdate(false);
        // draw newly focused region with focus highlight
        regions[next_index].draw_noupdate(true);
        focused_region = next_index;
        doupdate();
    }

    // focus the previous region in the region vector
    void focus_previous() {
        size_t prev_index = (focused_region + regions.size() - 1) % regions.size();
        regions[focused_region].draw_noupdate(false);
        regions[prev_index].draw_noupdate(true);
        focused_region = prev_index;
        doupdate();
    }

};


} // namespace mazes_n_things

#endif //MAZES_N_THINGS_WIDGET_H


