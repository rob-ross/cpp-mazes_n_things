//  widget.cpp
//
//  Created by Rob Ross on 11/21/26.
//
//  Copyright (c) 2026.  All rights reserved.

#include "widget.h"

namespace mazes_n_things {

//// ------------------------------------------------------------
////
////    REGION
////
//// ------------------------------------------------------------


// -----------------------------------------------------------------
//   Static member functions
// -----------------------------------------------------------------

int Region::nextID() {
    return id_seq++;
}


// -----------------------------------------------------------------
//   Non-static member functions
// -----------------------------------------------------------------


[[nodiscard]] int Region::getID() const{
    return id_;
}

[[nodiscard]] bool Region::contains(Point p) const {
    return bounds().contains(p);
}

[[nodiscard]] WidgetContext Region::make_context() const {
    return { .bounds = bounds(), .win = bwin_.content, .is_focused = is_focused_, .state = widget_->getState()};
}

[[nodiscard]] BorderedWindow Region::bordered_window() const {
    return bwin_;
}

[[nodiscard]] WindowPtr Region::border_win() const {
    return bwin_.border;
}

[[nodiscard]] WindowPtr Region::content_win() const {
    return bwin_.content;
}

[[nodiscard]]  std::shared_ptr<IWidget> Region::widget() const {
    return widget_;
}

[[nodiscard]] std::string Region::tag() const {
    return tag_;
}

// bounds of the border window, the parent to the content window
[[nodiscard]] Bounds Region::bounds() const {
    if (bwin_.border.get()) {
        return window_bounds(bwin_.border.get());
    }
    return window_bounds(bwin_.content.get());
}

[[nodiscard]] bool Region::isFocused() const {
    return is_focused_;
}


void Region::setFocused(bool is_focused) {
    is_focused_ = is_focused;
    if (is_focused) {
        widget_->focusEnter(make_context());
    } else {
        widget_->focusExit(make_context());
    }
}


[[nodiscard]] bool Region::isFocusable() const {
    return is_focusable_;
}

void Region::setFocusable(bool is_focusable) {
    is_focusable_ = is_focusable;
}


void Region::draw(bool is_focused) {
    werase(bwin_.border.get());
    if (is_focused) {
        box(bwin_.border.get(), 0, 0);
    }
    widget_->draw( make_context() );
    wnoutrefresh( bwin_.border.get());
    wnoutrefresh( bwin_.content.get());
    doupdate();
}

void Region::draw_noupdate() {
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











//// ------------------------------------------------------------
////
////    LAYOUT
////
//// ------------------------------------------------------------


void Layout::draw()  {
    std::size_t index{};
    werase( root_window.get() );
    wnoutrefresh(root_window.get()); // this is important
    for (auto& region : regions) {
        region.draw_noupdate();
        index++;
    }
    doupdate();
}


[[nodiscard]] bool Layout::handle_key( const EventInfo& key_event ) {
    if (focused_region_index < regions.size() && regions[focused_region_index].widget()) {
        return regions[focused_region_index].widget()->handle_key( regions[focused_region_index].make_context(), key_event);
    }
    return false;
}

[[nodiscard]] bool Layout::handle_mouse_event(MEVENT event)  {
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
[[nodiscard]] const Region * Layout::menubar_region() const {
    for (auto& region: regions ) {
        if (region.widget()->widget_type() == WT_MENUBAR ) {
            return &region;
        }
    }
    return nullptr;
}

[[nodiscard]] Region * Layout::region_for_tag(const std::string& tag) {
    for (auto& region: regions) {
        if (region.tag() == tag ) {
            return &region;
        }
    }
    return nullptr;
}


void Layout::change_focused_region(const size_t new_index) {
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


void Layout::focus_next() {
    const size_t start_index = focused_region_index;
    size_t next_index =  (focused_region_index + 1) % regions.size();
    while (!regions[next_index].isFocusable() and next_index != start_index) {
        next_index =  (next_index + 1) % regions.size();;
    }
    change_focused_region(next_index);
}

void Layout::focus_previous() {
    const size_t start_index = focused_region_index;
    size_t prev_index = (focused_region_index + regions.size() - 1) % regions.size();
    while (!regions[prev_index].isFocusable() and prev_index != start_index) {
        prev_index = (prev_index + regions.size() - 1) % regions.size();
    }
    change_focused_region(prev_index);
}

void Layout::setFocusedRegion( int index) {
    if ( !regions[index].isFocusable() ){
        log_printlnf("setFocusedRegion(%d): region is not focusable", index);
        return;
    }
    change_focused_region(index);
}

void Layout::setFocusedRegion( Region& region_to_focus)  {
    for (const auto & region : regions) {
        const int id = region_to_focus.getID();
        if ( region.getID() == id ) {
            setFocusedRegion(id);
            break;
        }
    }
}

[[nodiscard]] const Region& Layout::focusedRegion() const {
    return regions[focused_region_index];
}


} // namespace mazes_n_things
