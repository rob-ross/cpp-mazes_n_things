//  terminal_probe.cpp
//
//  Created by Rob Ross on 12/23/26.
//
//  Copyright (c) 2026.  All rights reserved.

// quick utility to see how a terminal reports mouse events.

namespace mazes_n_things {



#include <cstdio>
#include <unistd.h>

int main() {
    std::printf("\033[?1000h\033[?1006h");
    std::fflush(stdout);

    unsigned char buffer[256];
    while (true) {
        const ssize_t count = read(STDIN_FILENO, buffer, sizeof(buffer));
        if (count <= 0) break;

        for (ssize_t i = 0; i < count; ++i)
            std::printf("%02X ", buffer[i]);
        std::printf("\n");
        std::fflush(stdout);
    }

    std::printf("\033[?1006l\033[?1000l");

    return 0;
}

} // namespace mazes_n_things
