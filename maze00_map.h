#ifndef MAZE00_MAP_H
#define MAZE00_MAP_H

#include "game.h"

/* Default board for the GUI. The core accepts other Maze values. */
static inline Maze maze00_map(void)
{
    static const char *const rows[] = {
        "#####",
        "#..G#",
        "#.#.#",
        "#S..#",
        "#####"
    };

    return (Maze){
        .width = 5,
        .height = (int)(sizeof rows / sizeof rows[0]),
        .rows = rows
    };
}

#endif
