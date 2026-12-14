#ifndef MAZE00_GAME_H
#define MAZE00_GAME_H

#include <stdbool.h>

/* Each row is a NUL-terminated string of width ASCII tiles. */
typedef struct {
    int width;
    int height;
    const char *const *rows;
} Maze;

typedef enum {
    ACTION_UP,
    ACTION_DOWN,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_QUIT
} Action;

typedef enum {
    GAME_EVENT_NONE,
    GAME_EVENT_MOVED,
    GAME_EVENT_WALL,
    GAME_EVENT_OUT_OF_BOUNDS
} GameEvent;

typedef enum {
    GAME_INIT_OK,
    GAME_INIT_INVALID_ARGUMENT,
    GAME_INIT_INVALID_ROW,
    GAME_INIT_INVALID_TILE,
    GAME_INIT_INVALID_START_COUNT,
    GAME_INIT_INVALID_GOAL_COUNT
} GameInitResult;

typedef struct {
    const Maze *maze;
    int x;
    int y;
    bool cleared;
    bool quit_requested;
    GameEvent last_event;
} Game;

/* The caller owns maze and its rows and keeps them unchanged while in use.
 * On failure, game is unchanged. */
GameInitResult game_init(Game *game, const Maze *maze);

/* Requires a successfully initialized game. Quit is accepted after clearing.
 * A quit or ignored action returns NONE and preserves last_event. */
GameEvent game_apply(Game *game, Action action);

#endif
