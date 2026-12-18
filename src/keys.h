//  keys.h
//
//  Created by Rob Ross on 11/20/26.
//
//  Copyright (c) 2026.  All rights reserved.


/*

int ret = wget_wch(root_win, &ch);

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
 od -An -tx1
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


*/



#ifndef MAZES_N_THINGS_KEYS_H
#define MAZES_N_THINGS_KEYS_H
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

constexpr char SEQ_ALT_F2[] = "\033[1;3Q";
constexpr int  KEY_ALT_F2 = KEY_F(7); // todo temp this is what Terminal uses for some reason

constexpr char SEQ_ALT_TAB[] = "\033\t";
constexpr int  KEY_ALT_TAB = KEY_MAX + 1; // todo temp for now. This needs to be unique

constexpr char SEQ_ESC_ESC[] = "\033\033";
constexpr int  KEY_ESC_ESC = KEY_MAX + 2; // todo temp for now. This needs to be unique

// Constants to support GNU Readline text editing shortcuts
constexpr int KEY_CTRL_A = CTRL('A'); // beginning of line, also KEY_HOME
constexpr int KEY_CTRL_E = CTRL('E'); // end of line, also KEY_END
constexpr int KEY_CTRL_B = CTRL('B'); // back 1 char, also KEY_LEFT
constexpr int KEY_CTRL_F = CTRL('F'); // forward 1 char, also KEY_RIGHT

constexpr int KEY_ALT_B = 700; // back 1 word, also option+left
constexpr int KEY_ALT_F = 701; // forward 1 word, also option+right
constexpr int KEY_CTRL_H = CTRL('H'); // delete prev character, also KEY_BACKSPACE
constexpr int KEY_CTRL_D = CTRL('D'); // delete next character, also KEY_DC
constexpr int KEY_CTRL_K = CTRL('K'); // cut to end of line ("kill")
constexpr int KEY_CTRL_U = CTRL('U'); // cut to start of line
constexpr int KEY_CTRL_W = CTRL('W'); // cut previous word
constexpr int KEY_ALT_W   = 702; // copy previous word
constexpr int KEY_CTRL_Y = CTRL('Y'); // paste/yank

constexpr int KEY_CTRL_C = CTRL('C'); // Copy current selection
constexpr int KEY_CTRL_X = CTRL('X'); // Cut current selection
constexpr int KEY_CTRL_V = CTRL('V'); // paste from app clipboard
constexpr int KEY_ALT_A  = 703; // select all

// todo these are placeholder numbers for now
// constexpr int KEY_PASTE_START = 0x1003;
// constexpr int KEY_PASTE_END   = 0x1004;
constexpr int KEY_PASTE_START = 0x703;
constexpr int KEY_PASTE_END   = 0x704;
constexpr int KEY_SHIFT_ALT_B = 0x705;
constexpr int KEY_SHIFT_ALT_F = 0x706;

constexpr int KEY_CTRL_ALT_LEFT = 0x707;

void define_known_keys();

} // namespace mazes_n_things
#endif //MAZES_N_THINGS_KEYS_H
