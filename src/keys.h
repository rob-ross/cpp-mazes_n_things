//  keys.h
//
//  Created by Rob Ross on 11/20/26.
//
//  Copyright (c) 2026.  All rights reserved.

/*

int ret = wget_wch(window, &ch);

ret: ERR, OK, or KEY_CODE_YES

ERR:
    no input, ignore event
OK:
    ASCII value of a pressed key. (Only reports keys mapped to ASCII characters)
    also reports ctrl key down + ASCII char, e.g., ctrl-A
KEY_CODE_YES:
    Pseudo-character tokens outside ASCII range.
    E.g., arrow keys, function keys, keypad keys, etc.
    You only get these events if you have called keypad(win, true).


To see the sequences used for key combinations on various terminals:
in the terminal type:
 od -An -tx1 OR cat -v
then type the key combination you want to check, e.g., alt-F2.
press enter/return
The byte sequence is displayed. These are ASCII bytes.
ctrl-D, perhaps more than once,  to send EOF

How to convert od output:
    Include every byte shown by od, in order:
    Printable ASCII bytes become literal characters.
    Control bytes become C/C++ escapes such as \033, \t, or \x1b.
    Do not include spaces inserted by od.

Example:
    1b 5b 32 37 3b 33 3b 31 31 33 7e
maps to:
    "\033[27;3;113~"

The conversion is:
    1b → ESC → \033
    5b → [
    32 → 2
    37 → 7
    3b → ;
    33 → 3
    3b → ;
    31 31 33 → 113
    7e → ~

Sequences are CSI, or CSU-u
For example, xterm’s modifyOtherKeys may produce:
ESC [ 27 ; modifier ; keycode ~
2  Shift
3  Alt
5  Ctrl
7  Ctrl+Alt

defining keycodes:

CONTROL:
Control keys don't need to be defined with define_key().
They are reported with "OK" return from wget_wch(window, &ch).
If ch < 0x20, it's a control key and can be checked with a CTRL() macro, like:
    if ( ch < 0x20 and ch == CTRL("A") ) ...

You must verify the ch is < 0x20 before comparing with the macro otherwise you'll get false result for
wide chars > 0x7F.

You must use an uppercase letter in the macro.
Note that only ASCII letters and a few symbols can be used with a control-key modifier.
There is no distinction at the keyboard between ctrl-q and ctrl-Q. But if you press
ctrl-shift-q, that sequence is not sent to ncurses, at least in Terminal app.

ALT/OPTION:
Very simple to encode, but you just use define_key().
Upper case and lower case characters are supported and are distinct.
The encoding sequence is ESC followed by the character.
Examples:
alt-b      : define_key("\033b", KEY_ALT_B);       // note lowercase "b"
shift-alt-b: define_key("\033B", KEY_SHIFT_ALT_B); // note uppercase "B"

define_keys() creates a mapping from a sequence to a keycode. A sequence is mapped to exactly one keycode

More complicated sequences:
Needed to define key codes for function keys, keypad keys, special keys, with and without modifiers

Example : shift-alt-left-arrow:
define_key("\033[1;4D", KEY_SHIFT_ALT_LEFT_ARROW);

• ESC (0x1B) begins an escape/control sequence.
• [ identifies a CSI sequence, meaning “Control Sequence Introducer.”
• 1 is the CSI parameter before the semicolon. For cursor keys it commonly means the base form of the key.
• ; separates numeric parameters.
• 4 is the modifier value in the xterm-style modifier convention.
• D identifies the left-arrow final key code.

For xterm-style modified keys, the modifier value is usually 1 + modifier bits:
Shift       2
Alt         3
Shift+Alt   4
Ctrl        5
Ctrl+Alt    7

So ESC [ 1 ; 4 D means modified left arrow, with 4 conventionally representing Shift+Alt.
The exact sequences are terminal-emulator configuration, not universal ANSI laws; applications
should ideally obtain them through terminfo or accept the terminal’s configured form.

ESC [ 1 ; 4 D
      │   │ │
      │   │ └─ final: left arrow
      │   └─── modifier: Shift+Alt
      └─────── cursor-key form/base parameter

Arrow key character mappings:
ESC [ C  right arrow
ESC [ D  left arrow
ESC [ A  up arrow
ESC [ B  down arrow

*/



#ifndef MAZES_N_THINGS_KEYS_H
#define MAZES_N_THINGS_KEYS_H

#include <utility>
#include <vector>
#include <string>

#include "ncurses_compat.h"

namespace mazes_n_things {

#ifndef CTRL
#define CTRL(x) ( (x) & 0x1F )
#endif

// ncurses provides these kinds of keyboard shortcuts
// ctrl + lowercase ASCII char.
//  Char in range of 0x20 - 0x1F (exclusive). Does not distinguish between upper and lower case.
// meta key + ASCII char or key code.
//  Defined by calling define_key() with an escape sequence and a unique key code > KEY_MAX
//  the meta key is ALT or OPTION. Example sequence : "\033a" For option + a (lowercase a).
//  NOTE: This must be enabled in the user's terminal by selecting "Use Option/Alt key as Meta key"
//  case is distinguished, so option-a is distinct from option-A. When enabled, and the user presses
//  meta (option/alt) + 'a',  the terminal encodes this as the sequence "\033a". If keypad(true) has been called,
//  ncurses intercepts the multibyte sequence and translates it into a higher level semantic event with the
//  keycode used to define this sequence via define_keys("\033a", KEY_ALT_A), for example.
// ctrl + meta + lowercase ASCII char
//  example,  ctrl + option + A.  lowercase only
// in KEYBOARD_SHORTCUT, some combinations are not allowed:
// ctrl + shift + char : not allowed
// ctrl + option + shift + char  : not allowed

/*
    Mnemonic shortcuts are displayed after the menu item.
    Possible values are:
    ⌥ (Option / Alt): U+2325
    ⇧ (Shift): U+21E7
    ⌃ (Control): U+2303
    The display order is Shift, Control, Option, Letter.
    todo : order should be ctrl - alt - shift
    At most, 2 modifier keys are used
    Examples:
    ⌃Z, ⌥Z, ⌃⌥A, ⇧⌥B
 */
struct KEYBOARD_SHORTCUT {
    // these are mutually exclusive, suggests a scoped enum
    bool is_ctrl;
    bool is_ctrl_alt;
    bool is_alt;
    bool is_shift_alt;

    // key:
    // ASCII code of char if 0x20 >= char < 0x7F
    // control code (char & 0x1F) if key is ctrl + char, where 0x41 >= char < 0x60
    // or a keycode if char > 0x1F.
    int  key;
    unsigned control_shortcut;
};


#ifndef KEY_ESC
#define KEY_ESC 27 // 0x1B, octal 033
#endif

#define KEY_TAB 9 // 0x09, octal 011
#define KEY_DELETE  0x127




// Constants to support GNU Readline text editing shortcuts
constexpr int KEY_CTRL_A = CTRL('A'); // beginning of line, also KEY_HOME
constexpr int KEY_CTRL_E = CTRL('E'); // end of line, also KEY_END
constexpr int KEY_CTRL_B = CTRL('B'); // back 1 char, also KEY_LEFT
constexpr int KEY_CTRL_F = CTRL('F'); // forward 1 char, also KEY_RIGHT
constexpr int KEY_CTRL_H = CTRL('H'); // delete prev character, also KEY_BACKSPACE
constexpr int KEY_CTRL_D = CTRL('D'); // delete next character, also KEY_DC
constexpr int KEY_CTRL_K = CTRL('K'); // cut to end of line ("kill")
constexpr int KEY_CTRL_U = CTRL('U'); // cut to start of line
constexpr int KEY_CTRL_W = CTRL('W'); // cut previous word
constexpr int KEY_CTRL_Y = CTRL('Y'); // paste/yank
constexpr int KEY_CTRL_C = CTRL('C'); // Copy current selection
constexpr int KEY_CTRL_X = CTRL('X'); // Cut current selection
constexpr int KEY_CTRL_V = CTRL('V'); // paste from app clipboard

// Constants for define_keys()
enum KeyCodes {
    AD_HOC_KEY_START = KEY_MAX + 1000,
    KEY_ALT_B,           // also maps to alt-left arrow, backward 1 word
    KEY_ALT_F,          // also option+right, forward 1 word,
    KEY_ALT_W,          // copy previous word
    KEY_ALT_A,          // select all

    KEY_ALT_SHIFT_B,
    KEY_ALT_SHIFT_F,

    KEY_ALT_TAB,

    KEY_CTRL_ALT_LEFT,


    KEY_PASTE_START,
    KEY_PASTE_END,

    KEY_LAST

};

struct KeycodeSequences {
    int keycode;
    std::string name;
    std::vector<std::string> sequences;

    KeycodeSequences(int keycode, std::string name, const char* const* seqs)
        : keycode(keycode),
          name(std::move(name))  {
        for (std::size_t index = 0; seqs[index] != nullptr; ++index) {
            sequences.emplace_back(seqs[index]);
        }

    }
};


/*
 *order of modifiers: ctrl + alt + shift
 *
Duplicate native mappings:
Arrow Keys:
Left Arrow:   '^[[D'      built-in KEY_LEFT
Right Arrow:  '^[[C'      built-in KEY_RIGHT
Up Arrow:     '^[[A'      built-in KEY_UP
Down Arrow:   '^[[B'      built-in KEY_DOWN

Ctrl Left   '^[[1;5D', built-in, kLFT5    conflicts with Mission Control spaces
Ctrl Right  '^[[1;5C', built-in, kRIT5
Ctrl Up
    Terminal: same as KEY_UP,   Ghosttty: '^[[1;5A', built-in, kUP5 = 580 dec
Ctrl Down:
    Terminal: same as KEY_DOWN, Ghosttty: '^[[1;5B', built-in, kDN5 = 539 dec

Alt Left    '^[b'
Alt Right   '^[f'
Alt Up
    Terminal: '^[^[[A'  Ghosttty: '^[[1;3A',  built-in, kUP3 = 578 dec
Alt Down
    Terminal: '^[^[[B'  Ghosttty:  '^[[1;3B', built-in, kDN3 = 537 dec


Shift Left    '^[[1;2D' built-in, KEY_SLEFT
Shift Right   '^[[1;2C' build-in, KEY_SRIGHT
Shift Up
    Terminal: same as KEY_UP,   Ghosttty: '^[[1;2A', built-in, KEY_SR
Shift Down
    Terminal: same as KEY_DOWN, Ghosttty: '^[[1;2B', built-in,  KEY_SF





ctrl + alt
    Left    Term: '^[^[[D'                      Ghosttty: '^[[1;7D' built-in, kLFT7 = 561 dec
    Right   Term: '^[^[[C'                      Ghosttty: '^[[1;7C' built-in, kRIT7 = 576 dec
    Up      Term: '^[^[[A'  (Same as alt-up)    Ghosttty: '^[[1;7A' built-in, kUP7  = 582 dec
    Down    Term: '^[^[[B'  (Same as alt-down   Ghosttty: '^[[1;7B' built-in  kDN7  = 541 dec¬

ctrl + shift
    Left    Term: '^[[D'   (Same as KEY_LEFT)   Ghosttty: '^[[1;6D' built-in kLFT6 = 560 dec
    Right   Term:  ^[[C'   (Same as KEY_RIGHT   Ghosttty: '^[[1;6C' built-in kRIT6 = 575 dec
    Up      Term: '^[[A'   (Same as KEY_UP)     Ghosttty: '^[[1;6A' built-in kUP6 = 581 dec
    Down    Term: '^[[B'   (Same as KEY_DOWN)  Ghosttty   '^[[1;6B' built-in kDN6 = 540 dec

alt + shift
    Left    Term: '^[^[[D'  (same as ctrl-alt-left)     Ghosttty: '^[[1;4D' built-in, kLFT4 = 558 dec
    Right   Term: '^[^[[C'  (same as ctrl-alt-right)    Ghosttty: '^[[1;4C' built-in, kRIT4 = 573
    Up      Term: '^[^[[A'  (Same as alt-up)            Ghosttty: '^[[1;4A' built-in, kUP4  = 579 dec
    Down    Term: '^[^[[B'  (Same as alt-down)          Ghosttty: '^[[1;4B' built-in  kDN4  = 538 dec

ctrl + alt + shift
    Left    Term: '^[^[[D' (same as ctrl-alt-left)  Ghosttty: '^[[1;8A'
    Right   Term: '^[^[[C' (same as ctrl-alt-right) Ghosttty: '^[[1;8C'
    Up      Term: '^[^[[A' (Same as alt-up),        Ghosttty: '^[[1;8A'
    Down    Term: '^[^[[B' (Same as alt-down),      Ghosttty: '^[[1;8B'
 **/




// constexpr char SEQ_ESC_ESC[] = "\033\033";
// constexpr int  KEY_ESC_ESC = KEY_MAX + 2; // todo temp for now. This needs to be unique

// constexpr char SEQ_ALT_F2[] = "\033[1;3Q";
// constexpr int  KEY_ALT_F2 = KEY_F(7); // todo temp this is what Terminal uses for some reason


void define_known_keys();

} // namespace mazes_n_things
#endif //MAZES_N_THINGS_KEYS_H
