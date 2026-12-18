//  keys.cpp
//
//  Created by Rob Ross on 11/20/26.
//
//  Copyright (c) 2026.  All rights reserved.



#include "keys.h"

#include "ncutils.h"

namespace mazes_n_things {


void define_known_keys() {


    define_key("\033b", KEY_ALT_B);
    define_key("\033f", KEY_ALT_F);
    define_key("\033w", KEY_ALT_W);
    define_key("\033a", KEY_ALT_A);
    define_key("\033B", KEY_SHIFT_ALT_B);
    define_key("\033F", KEY_SHIFT_ALT_F);
    // xterm-style encoding for Shift+Option+Left Arrow.
    define_key("\033[1;4D", KEY_SHIFT_ALT_B);
    // xterm-style encoding for Shift+Option+Right Arrow.
    define_key("\033[1;4C", KEY_SHIFT_ALT_F);
    // Some terminal configurations encode Shift+Option as modifier 3.
    define_key("\033[1;3D", KEY_SHIFT_ALT_B);
    define_key("\033[1;3C", KEY_SHIFT_ALT_F);

    define_key("^[[1;7D", KEY_CTRL_ALT_LEFT); // sent by Ghosttty, not Terminal

    // todo temp key define
    int rc = define_key(SEQ_ALT_F2, KEY_ALT_F2);  // maps to F7 on my Mac Terminal
    log_printlnf("main: define_key KEY_ALT_F2 returns %d" , rc);

    rc = define_key(SEQ_ALT_TAB, KEY_ALT_TAB);
    log_printlnf("main: define_key KEY_ALT_TAB returns %d" , rc);

    rc = define_key(SEQ_ESC_ESC, KEY_ESC_ESC);
    log_printlnf("main: define_key KEY_ESC_ESC returns %d" , rc);
}


} //namespace mazes_n_things
