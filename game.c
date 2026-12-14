#include "game.h"

#include <string.h>

GameInitResult game_init(Game *game, const Maze *maze)
{
    if (game == NULL || maze == NULL || maze->rows == NULL ||
        maze->width <= 0 || maze->height <= 0)
        return GAME_INIT_INVALID_ARGUMENT;

    Game initial = { .maze = maze, .last_event = GAME_EVENT_NONE };
    bool has_start = false;
    bool has_goal = false;

    for (int y = 0; y < maze->height; ++y) {
        const char *row = maze->rows[y];
        if (row == NULL || strlen(row) != (size_t)maze->width)
            return GAME_INIT_INVALID_ROW;

        for (int x = 0; x < maze->width; ++x) {
            switch (row[x]) {
            case '#':
            case '.':
                break;
            case 'S':
                if (has_start)
                    return GAME_INIT_INVALID_START_COUNT;
                has_start = true;
                initial.x = x;
                initial.y = y;
                break;
            case 'G':
                if (has_goal)
                    return GAME_INIT_INVALID_GOAL_COUNT;
                has_goal = true;
                break;
            default:
                return GAME_INIT_INVALID_TILE;
            }
        }
    }

    if (!has_start)
        return GAME_INIT_INVALID_START_COUNT;
    if (!has_goal)
        return GAME_INIT_INVALID_GOAL_COUNT;

    *game = initial;
    return GAME_INIT_OK;
}

GameEvent game_apply(Game *game, Action action)
{
    if (action == ACTION_QUIT) {
        game->quit_requested = true;
        return GAME_EVENT_NONE;
    }

    if (game->cleared || game->quit_requested)
        return GAME_EVENT_NONE;

    int x = game->x;
    int y = game->y;
    switch (action) {
    case ACTION_UP:    --y; break;
    case ACTION_DOWN:  ++y; break;
    case ACTION_LEFT:  --x; break;
    case ACTION_RIGHT: ++x; break;
    default: return GAME_EVENT_NONE;
    }

    const Maze *maze = game->maze;
    if (x < 0 || x >= maze->width || y < 0 || y >= maze->height) {
        game->last_event = GAME_EVENT_OUT_OF_BOUNDS;
    } else if (maze->rows[y][x] == '#') {
        game->last_event = GAME_EVENT_WALL;
    } else {
        game->x = x;
        game->y = y;
        game->cleared = maze->rows[y][x] == 'G';
        game->last_event = GAME_EVENT_MOVED;
    }
    return game->last_event;
}
