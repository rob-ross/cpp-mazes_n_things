//  raw_widget.h
//
//  Created by Rob Ross on 12/21/26.
//
//  Copyright (c) 2026.  All rights reserved.


#ifndef MAZES_N_THINGS_RAW_WIDGET_H
#define MAZES_N_THINGS_RAW_WIDGET_H
#include <ncurses.h>

#include "menus.h"

namespace mazes_n_things {
struct WidgetContext;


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

    static bool handle_mouse_event( const WidgetContext& context,  RawWindowModel& model, RawWindowView& view, MEVENT event) {
        // todo temp testing. Put up a popup menu
        // todo put the window up near the mouse click.
        MEventInfo mevent{event};
        if (mevent.isPressOrClick() and mevent.button_num == 3 ) {
            MenuPopupManager::getInstance().activate_popup(1, {event.x, event.y});
        }
        return true;
    }
    static void focusEnter(const WidgetContext &context, RawWindowModel &model, RawWindowView &view){};
    static void focusExit(const WidgetContext &context, RawWindowModel &model, RawWindowView &view){};
};

using RawWindowWidget = Widget<RawWindowModel, RawWindowView, RawWindowController>;




} // namespace mazes_n_things

#endif //MAZES_N_THINGS_RAW_WIDGET_H
