#ifndef MAZES_N_THINGS_NCURSES_COMPAT_H
#define MAZES_N_THINGS_NCURSES_COMPAT_H

#if __has_include(<ncursesw.h>)
#include <ncursesw.h>
#else
#include <ncurses.h>
#endif

#endif // MAZES_N_THINGS_NCURSES_COMPAT_H
