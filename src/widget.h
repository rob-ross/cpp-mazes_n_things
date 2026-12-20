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
    // todo I think ViewState from Widget needs to be included here
    // void * state{nullptr};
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
//   NCurses Window Widget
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

// -----------------------------------------------------------------
//   Region
// -----------------------------------------------------------------


class Region {
    BorderedWindow bwin_;
    // WindowPtr window;
    std::shared_ptr<IWidget> widget_;
    // Use region.layout.lock() when temporarily accessing the parent, and check whether the resulting shared_ptr is non-null.
    std::weak_ptr<Layout> layout;
    const std::string tag_{};
    const int id_;
    bool is_focused_{};

    bool is_focusable_{true}; // todo this belongs in the Widget state.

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


    [[nodiscard]] int getID() const{
        return id_;
    }

    /**
     *  Returns an int that can be used as a unique Region id. These are computed at runtime
     *  so they may not be the same between execution sessions.
     *  Not thread safe.
     * @return the next unique monotonically incrementing int counter value.
     */
    static int nextID() {
        return id_seq++;
    }

    [[nodiscard]] bool contains(Point p) const {
        return bounds().contains(p);
    }

    [[nodiscard]] WidgetContext make_context() const {
        return { .bounds = bounds(), .win = bwin_.content, .is_focused = is_focused_, .state = widget_->getState()};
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

    // bounds of the border window, the parent to the content window
    [[nodiscard]] Bounds bounds() const {
        if (bwin_.border.get()) {
            return window_bounds(bwin_.border.get());
        }
        return window_bounds(bwin_.content.get());
    }

    [[nodiscard]] bool isFocused() const {
        return is_focused_;
    }


    void setFocused(bool is_focused) {
        is_focused_ = is_focused;
        if (is_focused) {
            widget_->focusEnter(make_context());
        } else {
            widget_->focusExit(make_context());
        }
    }


    [[nodiscard]] bool isFocusable() const {
        return is_focusable_;
    }

    void setFocusable(bool is_focusable) {
        is_focusable_ = is_focusable;
    }

    // bounds pertain to the parent border window that holds
    // the derived content window
    // todo: should we also change the content window's border?
    void setBounds( Bounds b)   {
        WINDOW * border_win_ptr = bwin_.border.get();
        mvwin_s( border_win_ptr, b.position.y, b.position.x , b.toString().c_str());
        wresize_s( border_win_ptr, b.size.height, b.size.width, b.toString().c_str());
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

    void draw_noupdate() {
        WINDOW * border_win = bwin_.border.get();
        if (border_win) {
            werase(bwin_.border.get());
            if (isFocused()) {
                box(bwin_.border.get(), 0, 0);
            }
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
    std::size_t focused_region_index{}; // index in `regions`
    std::size_t last_focused_region_index{};
    bool is_active{};


    void draw()  {
        std::size_t index{};
        werase( root_window.get() );
        wnoutrefresh(root_window.get()); // this is important
        for (auto& region : regions) {
            region.draw_noupdate();
            index++;
        }

        doupdate();
    }


    [[nodiscard]] bool handle_key( const EventInfo& key_event ) {
        if (focused_region_index < regions.size() && regions[focused_region_index].widget()) {
            return regions[focused_region_index].widget()->handle_key( regions[focused_region_index].make_context(), key_event);
        }
        return false;
    }

    [[nodiscard]] bool handle_mouse_event(MEVENT event)  {
        for (auto& region: regions ) {
            if (region.contains( {.x = event.x, .y = event.y } )) {
                if (region.widget()) {
                    if (region.widget()->isFocusable()) {
                        // give region the focus
                        setFocusedRegion(region);
                    }
                    bool handled =  region.widget()->handle_mouse_event( region.make_context(), event );
                    if (handled) {
                        return true;
                    }
                }
                break;
            }
        }
        return false;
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

private:
    void change_focused_region(const size_t new_index) {
        if ( new_index == focused_region_index || !regions[new_index].isFocusable()) {
            // already the focused region, nothing to do
            return;
        }
        last_focused_region_index = focused_region_index;
        // draw currently focused region without focus highlight
        regions[focused_region_index].setFocused(false);
        regions[focused_region_index].draw_noupdate();
        // draw newly focused region with focus highlight
        regions[new_index].setFocused(true);
        regions[new_index].draw_noupdate();
        focused_region_index = new_index;
        doupdate();
    }

public:
    void focus_next() {
        const size_t start_index = focused_region_index;
        size_t next_index =  (focused_region_index + 1) % regions.size();
        while (!regions[next_index].isFocusable() and next_index != start_index) {
            next_index =  (next_index + 1) % regions.size();;
        }
        change_focused_region(next_index);
    }

    void focus_previous() {
        const size_t start_index = focused_region_index;
        size_t prev_index = (focused_region_index + regions.size() - 1) % regions.size();
        while (!regions[prev_index].isFocusable() and prev_index != start_index) {
            prev_index = (prev_index + regions.size() - 1) % regions.size();
        }
        change_focused_region(prev_index);
    }

    void setFocusedRegion( int index) {
        if ( !regions[index].isFocusable() ){
            log_printlnf("setFocusedRegion(%d): region is not focusable", index);
            return;
        }
        change_focused_region(index);
    }

    void setFocusedRegion( Region& region_to_focus)  {
        for (const auto & region : regions) {
            const int id = region_to_focus.getID();
            if ( region.getID() == id ) {
                setFocusedRegion(id);
                break;
            }
        }
    }

    [[nodiscard]] const Region& focusedRegion() const {
        return regions[focused_region_index];
    }

};


} // namespace mazes_n_things

#endif //MAZES_N_THINGS_WIDGET_H


