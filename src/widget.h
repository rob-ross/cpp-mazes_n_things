//  widget.h
//
//  Created by Rob Ross on 11/21/26.
//
//  Copyright (c) 2026.  All rights reserved.

/*

Design overview:

Layout owns Regions and focus.
Region owns an IWidget and the associated drawing WINDOW*. Region's Bounds are delegated to its Widget
WidgetContext temporarily communicates those values during rendering.
View renders within the supplied content window, a WINDOW*.
Widget delegates to its view and controller.

MenuModel, MenuBarModel, TextInputModel, etc.: pure state.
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

using Coord = Coordinate;

struct WindowDeleter {
    // todo we have to consider how to delete the associated border and content windows.
    // there is a parent relationship among them, and children must be deleted before parents.
    // and there is a different delete method for derived windows vs new windows.
    void operator()(WINDOW* window) const noexcept {
        if (window != nullptr) {
            delwin(window);
        }
    }
} ;

// used by shared_ptr to delete a ncurses WINDOW*
inline WindowDeleter DEL_WIN;

using WindowPtr = std::shared_ptr<WINDOW>;

struct WidgetProperties {
    bool is_focusable{true}; // view property
    bool is_editable{true}; // model property?
    bool is_disabled{false};  // view property
    bool is_invisible{false}; // view property
    bool is_animating{false}; // view property
};

struct WidgetContext {
    Bounds bounds;
    WindowPtr win{};
    bool is_focused{};
    WidgetProperties state;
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
    virtual bool handle_key(const WidgetContext &context, const EventInfo &key_event) = 0;
    virtual bool handle_mouse_event( const WidgetContext& context, MEVENT event ) = 0;

    [[nodiscard]] virtual WidgetType widget_type() const = 0;
    [[nodiscard]] virtual bool is_resizeable_x() const = 0;
    [[nodiscard]] virtual bool is_resizeable_y()  const = 0;
    virtual void set_resizable(bool resize_x, bool resize_y) = 0;

    virtual void focusEnter(const WidgetContext& context) = 0;
    virtual void focusExit(const WidgetContext& context) = 0;

    virtual bool isFocusable() = 0;
    virtual void setFocusable(bool is_focusable) = 0;
    virtual bool isEditable() = 0;
    virtual void setEditable(bool is_editable) = 0;
    virtual bool isDisabled() = 0;
    virtual void setDisabled(bool is_disabled) = 0;
    virtual bool isInvisible() = 0;
    virtual void setInvisible(bool is_invisible) = 0;
    virtual bool isAnimating() = 0;
    virtual void setAnimating(bool is_animating) = 0;

    [[nodiscard]] virtual WidgetProperties getState() const = 0;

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
    WidgetProperties state;

public:
    Widget() = default;

    Widget( const Model &model_, const View &view_, const Controller &controller_, const WidgetType type)
        : model(model_),
          view(view_),
          controller(controller_),
          widget_type_(type)  { }

    bool handle_key(const WidgetContext &context, const EventInfo &key_event) override {
        return controller.handle_key( context, model, view, key_event );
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

    void focusEnter(const WidgetContext& context) override {
        controller.focusEnter(context, model, view);
    }

    void focusExit(const WidgetContext& context) override {
        controller.focusExit(context, model, view);
        curs_set(0);  // hide the cursor when losing focus. A widget that needs a cursor can show it.
    }

    bool isFocusable() override {
        return state.is_focusable;
    }

    void setFocusable(bool is_focusable) override {
        state.is_focusable = is_focusable;
    }

    bool isEditable() override{
        return state.is_editable;
    }

    void setEditable(bool is_editable) override{
        state.is_editable = is_editable;
    }

    bool isDisabled() override{
        return state.is_disabled;
    }

    void setDisabled(bool is_disabled) override{
        state.is_disabled = is_disabled;
    }

    bool isInvisible() override{
        return state.is_invisible;
    }

    void setInvisible(bool is_invisible) override{
        state.is_invisible = is_invisible;
    }

    bool isAnimating() override{
        return state.is_animating;
    }

    void setAnimating(bool is_animating) override{
        state.is_animating = is_animating;
    }

    [[nodiscard]] WidgetProperties getState() const  override {
        return state;
    }
};


// -----------------------------------------------------------------
//   Raw Window Widget
// -----------------------------------------------------------------

struct RawWindowModel{};

struct RawWindowView {
    static void draw( const WidgetContext& context, const RawWindowModel& model ) {
        WINDOW* win = context.win.get();
        werase(win);
        wnoutrefresh(win);
    }
};

struct RawWindowController {
    static bool handle_key(const WidgetContext &context, RawWindowModel& model, RawWindowView& view, const EventInfo& key_event ) {
        return false;
    }
    static bool handle_mouse_event(
            const WidgetContext& context,  RawWindowModel& model, RawWindowView& view, MEVENT event) {
        return false;
    }
    static void focusEnter(const WidgetContext &context, RawWindowModel &model, RawWindowView &view){};
    static void focusExit(const WidgetContext &context, RawWindowModel &model, RawWindowView &view){};
};

using RawWindowWidget = Widget<RawWindowModel, RawWindowView, RawWindowController>;


struct BorderedWindow {
    // note: we expect (in general) that `border` is a  top-level window and content is its sub-window
    WindowPtr border{};    // if content has no border, this may be null
    WindowPtr content{};   // typically subwindow of border, if not, it's a subwindow of the Layout's root_window.
    BorderedWindow( WindowPtr b, WindowPtr c) : border{std::move(b)}, content{std::move(c)}  {}
};


//// ------------------------------------------------------------
////
////    REGION
////
//// ------------------------------------------------------------


class Region {
    BorderedWindow bwin_;
    std::shared_ptr<IWidget> widget_;
    // Use region.layout.lock() when temporarily accessing the parent, and check whether the resulting shared_ptr is non-null.
    std::weak_ptr<Layout> layout;
    const std::string tag_{};
    const int id_;
    bool is_focused_{};

    inline static int id_seq{0}; // to generate unique region ids. Not thread safe.

public:

    Region(
        BorderedWindow bwin,
        std::shared_ptr<IWidget> w, // shared_ptr
        std::weak_ptr<Layout> l,
        std::string  tag,
        int id )
          : bwin_{std::move( bwin )},
            widget_{std::move(w)},
            layout(std::move(l)),
            tag_{std::move(tag)},
            id_{id} { }




    /**
     *  Returns an int that can be used as a unique Region id. These are computed at runtime
     *  so they may not be the same between execution sessions.
     *  Not thread safe.
     * @return the next unique monotonically incrementing int counter value.
     */
    static int nextID();

    [[nodiscard]] int getID() const;

    [[nodiscard]] bool contains(Coord c) const;

    [[nodiscard]] WidgetContext make_context() const;

    [[nodiscard]] BorderedWindow bordered_window() const;

    [[nodiscard]] WindowPtr border_win() const;

    [[nodiscard]] WindowPtr content_win() const;

    // Returns the Widget associated with this Region
    [[nodiscard]]  std::shared_ptr<IWidget> widget() const ;

    // Returns the string tag used when creating the widget. Used as a means of finding a particular Region in the
    // Layout's regions vector.
    [[nodiscard]] std::string tag() const;

    // Normally, bounds of the border window, the parent to the content window.
    // If border window is null, uses content window bounds
    [[nodiscard]] Bounds bounds() const ;

    [[nodiscard]] bool isFocused() const ;

    void setFocused(bool is_focused);

    [[nodiscard]] bool isFocusable() const ;

    void draw(bool is_focused);

    void draw_noupdate();

};


//// ------------------------------------------------------------
////
////    LAYOUT
////
//// ------------------------------------------------------------


// a Layout is designed to take up the entire terminal screen.
// it's useful to have special members for the MenuBar and MainWindow regions.
struct Layout {
    WindowPtr root_window;
    std::vector<Region> regions{};
    std::size_t focused_region_index{}; // index in `regions`
    std::size_t last_focused_region_index{};
    bool is_active{};


    void draw();

    [[nodiscard]] bool handle_key( const EventInfo& key_event );

    [[nodiscard]] bool handle_mouse_event(MEVENT event);

    // returns the Region containing the MenuBarWidget, or nullptr if no such Region exists
    [[nodiscard]] const Region * menubar_region() const;

    [[nodiscard]] Region * region_for_tag(const std::string& tag);

    void focus_next();

    void focus_previous();

    void setFocusedRegion( int index);

    void setFocusedRegion( Region& region_to_focus);

    [[nodiscard]] const Region& focusedRegion() const;

private:
    void change_focused_region( size_t new_index);

};


} // namespace mazes_n_things

#endif //MAZES_N_THINGS_WIDGET_H


