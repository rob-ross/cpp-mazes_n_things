//  keys.cpp
//
//  Created by Rob Ross on 11/20/26.
//
//  Copyright (c) 2026.  All rights reserved.



#include "keys.h"

#include "ncutils.h"

namespace mazes_n_things {

#define ALT(C) "\033" C

constexpr const char * const SEQ_KEY_ALT_B[]{ ALT("b")  , nullptr };

constexpr const char * const SEQ_KEY_ALT_F[]{ ALT("f")  , nullptr };
constexpr const char * const SEQ_KEY_ALT_W[]{ ALT("w")  , nullptr };
constexpr const char * const SEQ_KEY_ALT_A[]{ ALT("a")  , nullptr };
constexpr const char * const SEQ_KEY_ALT_TAB[]{ ALT("\t") , nullptr };

constexpr const char * const SEQ_KEY_CTRL_ALT_LEFT[]{ALT("\033[D"), nullptr };  //todo does this work?


constexpr const char * const SEQ_KEY_ALT_SHIFT_B[]{ ALT("B"), ALT("[1;4D"), ALT("\033[D"), nullptr};
constexpr const char * const SEQ_KEY_ALT_SHIFT_F[]{ALT("F"), ALT("[1;4C"), ALT("\033[C"), nullptr};


constexpr const char * const  SEQ_KEY_PASTE_START[]{ALT("[200~"), nullptr };
constexpr const char * const  SEQ_KEY_PASTE_END[]  {ALT("[201~"), nullptr };


void define_known_keys() {
    log_printlnf("enter define_known_keys()");

    /*
     *  Notes;
     *  to be safe, you can remove the sequence first before mapping it:
     *  define_key(nullptr, keycode); // remove bindings for this key code
     *  define_key(sequence, 0);        // remove the binding for this sequence
     *  check return code of define_key() for ERR
     *  check if bindings already exist to prevent duplicates/ collisions:
     *  char * keybound(int key-code, int count); // gets sequence for a keycode, or null if none
     *  int key_defined(const char * definition);  // get keycode for a sequence, or 0 if not defined.
     *  int keyok(int key-code, bool bf); - enable or disable a key code
     */

    std::vector<KeycodeSequences> keycodes;
    keycodes.reserve((KEY_LAST - AD_HOC_KEY_START) + 1);

    keycodes.emplace_back( KEY_ALT_B, "KEY_ALT_B", SEQ_KEY_ALT_B  );
    keycodes.emplace_back( KEY_ALT_F, "KEY_ALT_F", SEQ_KEY_ALT_F  );

    keycodes.emplace_back( KEY_ALT_W, "KEY_ALT_W", SEQ_KEY_ALT_W  );
    keycodes.emplace_back( KEY_ALT_A, "KEY_ALT_A", SEQ_KEY_ALT_A  );

    keycodes.emplace_back( KEY_ALT_SHIFT_B, "KEY_ALT_SHIFT_B", SEQ_KEY_ALT_SHIFT_B  );
    keycodes.emplace_back( KEY_ALT_SHIFT_F, "KEY_ALT_SHIFT_F", SEQ_KEY_ALT_SHIFT_F  );

    bool no_errors{true};
    for (auto& key : keycodes) {
        for (auto& seq : key.sequences) {
            int result = define_key(seq.c_str(), key.keycode);
            std::string str = seq;
            std::string::size_type escape_pos;
            while ((escape_pos = str.find('\033')) != std::string::npos) {
                str.replace(escape_pos, 1, "\\e" );
            }
            if (result != OK) {
                no_errors = false;
                log_printlnf("define_keys('%s'), %s) returned %d", str.c_str(), key.name.c_str(), result);
            }
            else {
                log_printlnf("define_keys('%s'), %s) succeeded", str.c_str(), key.name.c_str());
            }
        }
    }
    log_printf("exiting define_known_keys()");
    if (no_errors) {
        log_printlnf(": no errors occurred.");
    }
    log_printlnf("");

    // define_key("\033b", KEY_ALT_B);
    // define_key("\033f", KEY_ALT_F);
    // define_key("\033w", KEY_ALT_W);
    // define_key("\033a", KEY_ALT_A);
    //
    // define_key("\033B", KEY_ALT_SHIFT_B);
    // define_key("\033F", KEY_ALT_SHIFT_F);
    // // xterm-style encoding for Shift+Option+Left Arrow.
    // define_key("\033[1;4D", KEY_ALT_SHIFT_B);
    // // xterm-style encoding for Shift+Option+Right Arrow.
    // define_key("\033[1;4C", KEY_ALT_SHIFT_F);
    // // for mac Terminal
    // define_key("\033\033[D", KEY_ALT_SHIFT_B);
    // define_key("\033\033[C", KEY_ALT_SHIFT_F);
    // Some terminal configurations encode Shift+Option as modifier 3.
    // define_key("\033[1;3D", KEY_SHIFT_ALT_B);
    // define_key("\033[1;3C", KEY_SHIFT_ALT_F);

    // define_key("^[[1;7D", KEY_CTRL_ALT_LEFT); // sent by Ghosttty, not Terminal

    int rc;
    // todo temp key define
    // int rc = define_key(SEQ_ALT_F2, KEY_ALT_F2);  // maps to F7 on my Mac Terminal
    // log_printlnf("main: define_key KEY_ALT_F2 returns %d" , rc);

    // rc = define_key(SEQ_ALT_TAB, KEY_ALT_TAB);
    // log_printlnf("main: define_key KEY_ALT_TAB returns %d" , rc);

    // rc = define_key(SEQ_ESC_ESC, KEY_ESC_ESC);
    // log_printlnf("main: define_key KEY_ESC_ESC returns %d" , rc);
}


} //namespace mazes_n_things
