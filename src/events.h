//  events.h
//
//  Created by Rob Ross on 12/23/26.
//
//  Copyright (c) 2026.  All rights reserved.


#ifndef MAZES_N_THINGS_EVENTS_H
#define MAZES_N_THINGS_EVENTS_H


#include <cwctype>
#include <ncurses.h>
#include <string>

namespace mazes_n_things {


struct EventInfo {
    enum Kind {
        ERROR = ERR, NONE = 0, CHARACTER, KEYCODE, MOUSE, UNDEFINED
    };

    Kind kind{NONE};
    bool is_ctrl{};  // ctrl key or ctrl+ASCII combination, e.g., tab, ctrl-Q.

    union  {
        std::wint_t   character;
        int      key_code;
        MEVENT   m_event;
        wint_t   undef_seq[32];
    };

    // This must be created immediately after calling
    // `int result = wget_wch(window, &ch_)`
    //  use `EventInfo event{result, ch};`
    EventInfo( int wget_wch_result,  wint_t ch ) ;

    EventInfo( wint_t *ch );

    static EventInfo nextEvent(WINDOW *win_ptr);

    [[nodiscard]] bool isKeyCode() const {
        return kind == KEYCODE;
    }

    [[nodiscard]] bool isCharacter() const {
        return kind == CHARACTER;
    }

    [[nodiscard]] bool isCtrlChar() const {
        return kind == CHARACTER and is_ctrl;
    }

    [[nodiscard]] bool isMouse() const {
        return kind == MOUSE;
    }

    [[nodiscard]] bool isErr() const {
        return kind == ERROR;
    }

    [[nodiscard]] bool isUndefined() const {
        return kind == UNDEFINED;
    }

    [[nodiscard]] const char * kind_name() const;

    [[nodiscard]] std::string repr() const;
};

struct MEventInfo {
    enum Kind {
        ERROR = ERR, NONE = 0, RELEASED, PRESSED, CLICKED, DOUBLE_CLICKED, TRIPLE_CLICKED, UNDEFINED
    };
    // todo deal with mouse move/tracking events. We probably want to poll for a bit, e.g. 25 ms, capturing
    // any mouse move event in that period and providing a history list, and a start/end state for positions.
    // we can filter duplicates to streamline the data. By wrapping chunks of the events we keep the main
    // event loop free of the noise, but still have the detailed events if needed by the controllers.
    Kind kind{NONE};
    MEVENT m_event;
    int button_num{0};
    std::string button_name{"unknown button"};

    explicit MEventInfo( MEVENT m_event ) ;

    [[nodiscard]] const char * kind_name() const ;

    [[nodiscard]] bool buttonNum() const {
        return button_num;
    }

    [[nodiscard]] std::string buttonName() const {
        return button_name;
    }

    [[nodiscard]] bool isPressOrClick() const {
        return kind == PRESSED or kind == CLICKED;
    }

    [[nodiscard]] bool isPress() const{
        return kind == PRESSED;
    }

    [[nodiscard]] bool isClick() const {
        return kind == CLICKED;
    }

    [[nodiscard]] bool isRelease() const {
        return kind == RELEASED;
    }

    [[nodiscard]] bool isDoubleClick() const {
        return kind == DOUBLE_CLICKED;
    }

    [[nodiscard]] bool isTriplelick() const {
        return kind == TRIPLE_CLICKED;
    }

    [[nodiscard]] bool isUndefined() const {
        return kind == UNDEFINED;
    }

    [[nodiscard]] bool isError() const {
        return kind == ERROR;
    }

    [[nodiscard]] bool isNone() const {
        return kind == NONE;
    }

    [[nodiscard]] std::string repr() const;

};




} // namespace mazes_n_things

#endif //MAZES_N_THINGS_EVENTS_H
