//  ncutils.h
//
//  Created by Rob Ross on 10/23/26.
//
//  Copyright (c) 2026.  All rights reserved.

// utility functions for working with ncurses

#ifndef MAZES_N_THINGS_NCUTILS_H
#define MAZES_N_THINGS_NCUTILS_H

#include <format>

#include "ncurses_compat.h"
#include <string>

#include <climits>
#include <cwchar>

namespace mazes_n_things {

    // macros to translate a printable ASCII value to/from its control-modified key code
#ifndef CTRL
#define CTRL(x) ( (x) & 0x1F )
#endif

#ifndef UNCTRL
#define UNCTRL(c) ((c) + 0x40 )   // '@'
#endif

#ifndef KEY_ESC
#define KEY_ESC 033 // decimal 27, hex 0x1B, octal 033
#endif

constexpr int MAX_ASCII = 0x1F;

/*
Range — a region specified by two endpoints.
ClosedRange — both endpoints included.
HalfOpenRange — start included, end excluded.
Span — a region specified by a starting position and length.

position: Where something is located.
origin: The reference point from which its position and dimensions are measured.
size: How large something is.
dimensions: Its width and height.

Position generally identifies where something is located relative to some coordinate system.
Origin identifies the reference point of a coordinate system or geometric object.
You could have a screen position, window-relative position, or parent-relative position,
and the member name would remain appropriate.

Rserve "origin" for situations where you're explicitly discussing the reference point of a coordinate system
or geometric transformation.
 */


struct ClosedRange{
    // represents the closed range [start,end]
    int start{}; // inclusive
    int end{};   // inclusive

    [[nodiscard]] int length() const {
        return end - start + 1;
    }
};

struct HalfOpenRange{
    // represents the half-open range [start,end)
    int start{}; // inclusive
    int end{};   // exclusive

    [[nodiscard]] int length() const {
        return end - start;
    }
};

// Span is a HalfOpenRange but with different semantics, {start, length} vs {start, end}
struct Span {
    int start{};
    int length{};
};

struct Coordinate {
    int x{};
    int y{};

    [[nodiscard]] std::string repr() const {
        return std::format(
            "Coordinate{{ .x={}, .y={} }}", x, y
        );
    }

    [[nodiscard]] std::string toString() const {
        return std::format(
            "x:{}, y:{}", x, y
        );
    }
};

struct Extent {
    int width{};
    int height{};

    [[nodiscard]] std::string repr() const {
        return std::format(
            "Extent{{ .width={}, .height={} }}", width, height
        );
    }

    [[nodiscard]] std::string toString() const {
        return std::format(
            "width:{}, height:{}", width, height
        );
    }
};

struct Bounds {
    Coordinate position{};
    Extent     size{};

    [[nodiscard]] bool contains(const Coordinate pos) const {
        return (
            pos.x >= position.x && pos.y >= position.y &&
            pos.x < ( position.x + size.width) && pos.y < (position.y + size.height)
        );
    }

    [[nodiscard]] std::string repr() const {
        return std::format(
            "Bounds{{ {}, {} }}",
            position.toString(),
            size.toString()
        );
    }

    [[nodiscard]] std::string toString() const {
        return std::format(
            "x:{}, y:{}, width:{}, height:{}", position.x, position.y, size.width, size.height
        );
    }
};

struct TextRange {
    std::string text{};
    ClosedRange range{};
};

/**
 * Temporarily hides the cursor and restores it when this guard goes out of scope
 *
 * Example:
 *      void some_modal_operation() {
            ScopedCursorHide hidden_cursor;

           // Perform any number of drawing operations.
           // Display menus, dialogs, etc.
           // Process keyboard and mouse input.

        } // Cursor position and visibility automatically restored.
 */
class ScopedCursorHide {
    int saved_y_{};
    int saved_x_{};
    int saved_visibility_{ERR};

public:
    ScopedCursorHide() {
        getsyx(saved_y_, saved_x_);
        saved_visibility_ = curs_set(0);
    }

    ~ScopedCursorHide() {
        setsyx(saved_y_, saved_x_);
        doupdate();

        if (saved_visibility_ != ERR) {
            curs_set(saved_visibility_);
        }
    }

    ScopedCursorHide(const ScopedCursorHide&) = delete;
    ScopedCursorHide& operator=(const ScopedCursorHide&) = delete;
};

// string util method
inline std::string to_utf8(wint_t character) {
    std::mbstate_t state{};
    char buffer[MB_LEN_MAX];

    const auto len = std::wcrtomb(
        buffer, static_cast<wchar_t>(character), &state);

    if (len == static_cast<std::size_t>(-1))
        return "\uFFFD";  // Unicode replacement character

    return std::string(buffer, len);
}



// -----------------------------------------------------------------
//      mouse handling
// -----------------------------------------------------------------

// calling this will clobber the mouse moved settings. If you need to enable mouse moved events
// as well, call set_mouse_moved_enabled(true) after calling set_mouse_enabled(true)
void set_mouse_enabled(bool enable);

// this enables mouse-moved event reporting, including drag events
void set_mouse_moved_enabled(bool enable);

/*
Shape names: Modern terminals follow standard CSS cursor names such as default, pointer, text, crosshair,
wait, grab, grabbing, not-allowed, and resize arrows like ew-resize or ns-resize
*/
void set_mouse_pointer(const char *shape);

// -----------------------------------------------------------------
//      copy/paste
// -----------------------------------------------------------------

bool copy_to_system_clipboard(const wchar_t *text, size_t len);
size_t paste_from_system_clipboard(wchar_t *dest, size_t max_capacity, bool strip_ctrl_chars);


// -----------------------------------------------------------------
//      Logging
// -----------------------------------------------------------------


void init_log_file(const char * log_filename);
void close_log_file();

#if defined(__GNUC__) || defined(__clang__)
#define MAZES_PRINTF_FORMAT(fmt, args) __attribute__((format(printf, fmt, args)))
#else
#define MAZES_PRINTF_FORMAT(fmt, args)
#endif

void log_printf(const char *fmt, ...) MAZES_PRINTF_FORMAT(1, 2);
void log_printlnf(const char *fmt, ...) MAZES_PRINTF_FORMAT(1, 2);

void log_printlnf();
void fprint_current_date_and_time(FILE* file, bool include_year);

// -----------------------------------------------------------------
//      setup / config / restore ncurses environment
// -----------------------------------------------------------------

void setup_terminal_environment();
// must be called *after* initscr()
void disable_rep();
void enable_bracketed_paste();

// the cleanup exit handler will call this, so you only would need to call this yourself
// if you wanted to temporarily disable this mode during program execution
void disable_bracketed_paste();

// returns true if a utf-8 locale was set, false if not
bool init_utf8_locale();


// -----------------------------------------------------------------
//   misc
// -----------------------------------------------------------------

bool in_range(int value, HalfOpenRange range);
bool in_range(int value, ClosedRange range);
int random_int(int min_inclusive, int max_inclusive);
Bounds window_bounds( const WINDOW * win);

// calls wresize but checks result and logs errors
int wresize_s(WINDOW * win, int new_rows, int new_cols, const char * msg = "");
// calls mvwin but checks result and logs errors
int mvwin_s(WINDOW * win, int new_y, int new_x, const char * msg = "");
int mvderwin_s(WINDOW * win, int new_y, int new_x, const char * msg = "");

// Consumes and discards any pending characters arriving in rapid succession after an ESC.
// If out_buff is not nullptr, the discarded chars will be written to the buffer, which must
// have sufficient size. 10 elements should be good enough?
int drain_event_buffer(WINDOW *win, wint_t * out_buff);

} //namespace mazes_n_things
#endif //MAZES_N_THINGS_NCUTILS_H
