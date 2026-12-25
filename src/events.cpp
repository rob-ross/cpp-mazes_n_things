//  events.cpp
//
//  Created by Rob Ross on 12/23/26.
//
//  Copyright (c) 2026.  All rights reserved.


#include "events.h"

#include <cstring>

#include "keys.h"
#include "ncutils.h"

namespace mazes_n_things {

// note this code assumes NCURSES_MOUSE_VERSION > 1, and actually that NCURSES_MOUSE_VERSION == 2
// v2 gets rid of the reserved events to squeeze in an extra button5 group.
static mmask_t BUTTON1_BITS = BUTTON1_RELEASED | BUTTON1_PRESSED | BUTTON1_CLICKED | BUTTON1_DOUBLE_CLICKED | BUTTON1_TRIPLE_CLICKED ;
static mmask_t BUTTON2_BITS = BUTTON2_RELEASED | BUTTON2_PRESSED | BUTTON2_CLICKED | BUTTON2_DOUBLE_CLICKED | BUTTON2_TRIPLE_CLICKED ;
static mmask_t BUTTON3_BITS = BUTTON3_RELEASED | BUTTON3_PRESSED | BUTTON3_CLICKED | BUTTON3_DOUBLE_CLICKED | BUTTON3_TRIPLE_CLICKED ;
static mmask_t BUTTON4_BITS = BUTTON4_RELEASED | BUTTON4_PRESSED | BUTTON4_CLICKED | BUTTON4_DOUBLE_CLICKED | BUTTON4_TRIPLE_CLICKED ;
static mmask_t BUTTON5_BITS = BUTTON5_RELEASED | BUTTON5_PRESSED | BUTTON5_CLICKED | BUTTON5_DOUBLE_CLICKED | BUTTON5_TRIPLE_CLICKED ;

struct flag_name {
    uint32_t mask;
    const char *name;
};

static const  flag_name flags[] = {
    // button 1
    { BUTTON1_RELEASED, "BUTTON1_RELEASED" },                       // bit 0
    { BUTTON1_PRESSED,  "BUTTON1_PRESSED"  },                       // bit 1
    { BUTTON1_CLICKED,  "BUTTON1_CLICKED"  },                       // bit 2
    { BUTTON1_DOUBLE_CLICKED,  "BUTTON1_DOUBLE_CLICKED"  },         // bit 3
    { BUTTON1_TRIPLE_CLICKED,  "BUTTON1_TRIPLE_CLICKED"  },         // bit 4

    // button 2
    { BUTTON2_RELEASED, "BUTTON2_RELEASED" },                       // bit 5
    { BUTTON2_PRESSED,  "BUTTON2_PRESSED"  },                       // bit 6
    { BUTTON2_CLICKED,  "BUTTON2_CLICKED"  },                       // bit 7
    { BUTTON2_DOUBLE_CLICKED,  "BUTTON2_DOUBLE_CLICKED"  },         // bit 8
    { BUTTON2_TRIPLE_CLICKED,  "BUTTON2_TRIPLE_CLICKED"  },         // bit 9

        // button 3
    { BUTTON3_RELEASED, "BUTTON3_RELEASED" },                       // bit 10
    { BUTTON3_PRESSED,  "BUTTON3_PRESSED"  },                       // bit 11
    { BUTTON3_CLICKED,  "BUTTON3_CLICKED"  },                       // bit 12
    { BUTTON3_DOUBLE_CLICKED,  "BUTTON3_DOUBLE_CLICKED"  },         // bit 13
    { BUTTON3_TRIPLE_CLICKED,  "BUTTON3_TRIPLE_CLICKED"  },         // bit 14

        // button 4
    { BUTTON4_RELEASED, "BUTTON4_RELEASED" },                       // bit 15
    { BUTTON4_PRESSED,  "BUTTON4_PRESSED"  },                       // bit 16
    { BUTTON4_CLICKED,  "BUTTON4_CLICKED"  },                       // bit 17
    { BUTTON4_DOUBLE_CLICKED,  "BUTTON4_DOUBLE_CLICKED"  },         // bit 18
    { BUTTON4_TRIPLE_CLICKED,  "BUTTON4_TRIPLE_CLICKED"  },         // bit 19

        // button 5
    { BUTTON5_RELEASED, "BUTTON5_RELEASED" },                       // bit 20
    { BUTTON5_PRESSED,  "BUTTON5_PRESSED"  },                       // bit 21
    { BUTTON5_CLICKED,  "BUTTON5_CLICKED"  },                       // bit 22
    { BUTTON5_DOUBLE_CLICKED,  "BUTTON5_DOUBLE_CLICKED"  },         // bit 23
    { BUTTON5_TRIPLE_CLICKED,  "BUTTON5_TRIPLE_CLICKED"  },         // bit 24

    { BUTTON_CTRL,      "BUTTON_CTRL"      },                       // bit 25
    { BUTTON_SHIFT,     "BUTTON_SHIFT"     },                       // bit 26
    { BUTTON_ALT,       "BUTTON_ALT"       },                       // bit 27

    { REPORT_MOUSE_POSITION,       "REPORT_MOUSE_POSITION"       }, // bit 28

};

static const char * name_for_mouse_event(MEVENT event) {
    mmask_t bstate = event.bstate;
    static char  buf[256];
    buf[0] = '\0';

    for (unsigned shift = 0; shift < 29; shift++) {
        if (  (bstate >> shift) & (mmask_t)1 ) {
            strcat(buf, ", ");
            strcat(buf, flags[shift].name );
        }
    }
    return buf;
}


//// ------------------------------------------------------------
////
////    EventInfo
////
//// ------------------------------------------------------------


EventInfo::EventInfo( int wget_wch_result,  wint_t ch ) {
    if (wget_wch_result == OK) {
        kind = EventInfo::CHARACTER;
        character = ch;
        if (ch < 0x20 or ch == KEY_DELETE) {
            is_ctrl = true;
        }
    } else if (wget_wch_result == KEY_CODE_YES) {
        if (ch == KEY_MOUSE) {
            MEVENT mevent;
            if (getmouse(&mevent) == OK) {
                kind = EventInfo::MOUSE;
                log_printlnf("EventInfo: bstate=0x%016lx, %s",
                    static_cast<unsigned long>(mevent.bstate), name_for_mouse_event(mevent));
                m_event = mevent;
            } else {
                log_printlnf("EventInfo::EventInfo() : getmouse() failed");
            }
        } else {
            kind = EventInfo::KEYCODE;
            key_code = ch;
        }
    } else if ( wget_wch_result == ERR ) {
        kind = ERROR;
        character = 0;
    }
}

EventInfo::EventInfo( wint_t *ch ) : kind{ UNDEFINED }, undef_seq{} {
    int i = 0;
    while ( *ch and i < 32 ) {
        undef_seq[i++] = *ch++;
    }
}

EventInfo EventInfo::nextEvent(WINDOW *win_ptr) {
    wint_t ch;
    const int ret = wget_wch(win_ptr, &ch);
    if (ret == ERR) {
        return EventInfo{ERR, 0};
    }
    if ( ret == OK && ch == 27) {
        wint_t buf[32]{};
        buf[0] = KEY_ESC;
        int char_count = drain_event_buffer(win_ptr, &buf[1]);
        if (char_count == 0 ) {
            return EventInfo{ret, ch};
        }
        // undefined key sequence
        return EventInfo{ buf };
    }
    return EventInfo{ret, ch};

    // Some terminals encode Shift+Option+Arrow as ESC followed by
    // the ncurses key code (for example KEY_LEFT == 0x0104), not
    // as one byte escape sequence that define_key() can match.
    // In general, if we get an ESC character immediately followed by
    // other characters, ncurses is returning an unmapped sequence.
    // so we will collect these characters and report them as not defined.
}

[[nodiscard]] const char * EventInfo::kind_name() const {
    switch (kind) {
        case CHARACTER:
            return "CHARACTER";
        case KEYCODE:
            return "KEYCODE";
        case MOUSE:
            return "MOUSE";
        case ERROR:
            return "ERROR";
        case UNDEFINED:
            return "UNDEFINED";
        case NONE:
        default:
            return "NONE";
    }
}

[[nodiscard]] std::string EventInfo::repr() const {
    std::string str;
    switch (kind) {
        case CHARACTER:
            str = std::format(
                "EventInfo{{ .kind={0}, .is_ctrl={1}, wchar: '{2}' oct:{3:#o} U+{3:04X} dec:{3:d}  }}",
                            kind_name(), is_ctrl, to_utf8(character) , character  );
            break;
        case KEYCODE:
            str = std::format(
                "EventInfo{{ .kind={0}, .is_ctrl={1}, .key_code: oct:{2:#o} 0x{2:04X} dec:{2:d} }}",
                    kind_name(), is_ctrl, key_code );
            break;
        case MOUSE:
            str = std::format(
                "EventInfo{{ .kind={}, .x={}, .y={}, .bstate=0x{:04X} }}",
                    kind_name(), m_event.x, m_event.y, m_event.bstate );
            break;
        case UNDEFINED: {
            str = "EventInfo{ .kind=UNDEFINED";
            const wint_t *ptr = undef_seq;
            while ( *ptr ) {
                str += std::format(
                ", {0:#o}|0x{0:04X}", *ptr++ );
            }
            break;
        }
        case ERROR:
            str = std::format(
                "EventInfo{{ .kind=ERROR }}" );
            break;
        case NONE:
        default:
            str = std::format(
                "EventInfo{{ .kind=NONE, .key_code: oct:{0:#o} 0x{0:04X} dec:{0:d} }}", key_code );
            break;
    }
    return str;
}


//// ------------------------------------------------------------
////
////    MEventInfo
////
//// ------------------------------------------------------------

MEventInfo::MEventInfo( MEVENT m_event ) : m_event{m_event} {
    mmask_t bstate = m_event.bstate;
    if ( bstate & BUTTON1_BITS ) {
        button_num = 1;
    } else if ( bstate & BUTTON2_BITS ) {
        button_num = 2;
    } else if ( bstate & BUTTON3_BITS ) {
        button_num = 3;
    } else if ( bstate & BUTTON4_BITS ) {
        button_num = 4;
    } else if ( bstate & BUTTON5_BITS ) {
        button_num = 5;
    }

    button_name =  std::format("Button {:d} ", button_num) + name_for_mouse_event(m_event);

    if (button_num == 0) {
        kind = UNDEFINED;
        return;
    }

    if (NCURSES_MOUSE_MASK(button_num, NCURSES_BUTTON_RELEASED) & bstate) {
        kind = RELEASED;
    } else if (NCURSES_MOUSE_MASK(button_num, NCURSES_BUTTON_PRESSED) & bstate) {
        kind = PRESSED;
    } else if (NCURSES_MOUSE_MASK(button_num, NCURSES_BUTTON_CLICKED) & bstate) {
        kind = CLICKED;
    } else if (NCURSES_MOUSE_MASK(button_num, NCURSES_DOUBLE_CLICKED) & bstate) {
        kind = DOUBLE_CLICKED;
    } else if (NCURSES_MOUSE_MASK(button_num, NCURSES_TRIPLE_CLICKED) & bstate) {
        kind = TRIPLE_CLICKED;
    }
}

[[nodiscard]] const char * MEventInfo::kind_name() const {
    switch (kind) {
        case RELEASED:
            return "RELEASED";
        case PRESSED:
            return "PRESSED";
        case CLICKED:
            return "CLICKED";
        case DOUBLE_CLICKED:
            return "DOUBLE_CLICKED";
        case TRIPLE_CLICKED:
            return "TRIPLE_CLICKED";
        case ERROR:
            return "ERROR";
        case UNDEFINED:
            return "UNDEFINED";
        case NONE:
        default:
            return "NONE";
    }
}


[[nodiscard]] std::string MEventInfo::repr() const {
    std::string str = std::format(
                    "MEventInfo{{ .button_num={} .kind={}, .x={}, .y={}, .bstate=0x{:04X},  .event_flags={} }}",
                        button_num, kind_name(), m_event.x, m_event.y, m_event.bstate, button_name );
    return str;
}




} // namespace mazes_n_things
