#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "maze00_map.h"

typedef struct {
    int width;
    int height;
    int min_window_width;
    int min_window_height;
    SDL_Point title;
    SDL_Point controls;
    SDL_Rect board_panel;
    SDL_Rect footer_panel;
    int board_padding;
    int footer_padding;
    int footer_line_height;
    int tile_gap;
    int min_tile_size;
    int player_radius_divisor;
    int title_size;
    int text_size;
} Layout;

static const Layout layout = {
    .width = 640,
    .height = 650,
    .min_window_width = 400,
    .min_window_height = 410,
    .title = { 40, 28 },
    .controls = { 42, 74 },
    .board_panel = { 40, 120, 560, 426 },
    .footer_panel = { 40, 566, 560, 66 },
    .board_padding = 14,
    .footer_padding = 11,
    .footer_line_height = 23,
    .tile_gap = 2,
    .min_tile_size = 5,
    .player_radius_divisor = 4,
    .title_size = 32,
    .text_size = 17
};

static const SDL_Color ink = { 28, 42, 62, 255 };
static const SDL_Color muted = { 79, 96, 119, 255 };
static const SDL_Color green = { 18, 107, 71, 255 };
static const SDL_Color blue = { 27, 85, 196, 255 };
static const SDL_Color panel = { 255, 255, 255, 255 };
static const SDL_Color background = { 255, 255, 255, 255 };
static const SDL_Color wall = { 44, 62, 87, 255 };
static const SDL_Color passage = { 223, 232, 244, 255 };
static const SDL_Color goal = { 181, 230, 203, 255 };

typedef struct {
    Game game;
    bool invalid_key;
    TTF_Font *title_font;
    TTF_Font *text_font;
} App;

static const char *status_text(const App *app)
{
    if (app->game.cleared)
        return "ゴール！おめでとう！";
    return "";
}

static void set_color(SDL_Renderer *renderer, SDL_Color color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

static void fill_rect(SDL_Renderer *renderer, SDL_Rect rect, SDL_Color color)
{
    set_color(renderer, color);
    SDL_RenderFillRect(renderer, &rect);
}

static bool draw_text(  SDL_Renderer *renderer, TTF_Font *font, const char *text,
                        SDL_Point anchor, SDL_Color color, bool centered)
{
    if (*text == '\0')
        return true;

    SDL_Surface *surface = TTF_RenderUTF8_Blended(font, text, color);
    if (surface == NULL)
        return false;

    SDL_Rect rect = { anchor.x, anchor.y, surface->w, surface->h };
    if (centered) {
        rect.x -= rect.w / 2;
        rect.y -= rect.h / 2;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    if (texture == NULL)
        return false;

    bool ok = SDL_RenderCopy(renderer, texture, NULL, &rect) == 0;
    SDL_DestroyTexture(texture);
    return ok;
}

static bool draw_header(SDL_Renderer *renderer, const App *app)
{
    return  draw_text(renderer, app->title_font, "MAZE GAME", layout.title, ink, false) &&
            draw_text(renderer, app->text_font,
                    "WASD / 矢印キーで移動     Q / Esc で終了",
                    layout.controls, muted, false);
}

static void draw_player(SDL_Renderer *renderer, SDL_Point center, int radius, bool cleared)
{
    set_color(renderer, cleared ? green : blue);
    int x = radius;
    for (int y = 0; y <= radius; ++y) {
        while (x * x + y * y > radius * radius)
            --x;
        SDL_RenderDrawLine(renderer, center.x - x, center.y + y, center.x + x, center.y + y);
        if (y != 0)
            SDL_RenderDrawLine(renderer, center.x - x, center.y - y, center.x + x, center.y - y);
    }
}

static bool draw_grid(SDL_Renderer *renderer, const App *app)
{
    SDL_Rect board = layout.board_panel;
    fill_rect(renderer, board, panel);

    const Game *game = &app->game;
    const Maze *maze = game->maze;
    int tile_w = (board.w - 2 * layout.board_padding) / maze->width;
    int tile_h = (board.h - 2 * layout.board_padding) / maze->height;
    int size = tile_w < tile_h ? tile_w : tile_h;
    if (size < layout.min_tile_size) {
        SDL_Point center = { board.x + board.w / 2, board.y + board.h / 2 };
        return draw_text(renderer, app->text_font, "盤面が大きすぎます。", center, muted, true);
    }

    int left = board.x + (board.w - maze->width * size) / 2;
    int top = board.y + (board.h - maze->height * size) / 2;
    for (int y = 0; y < maze->height; ++y) {
        for (int x = 0; x < maze->width; ++x) {
            SDL_Rect tile = {
                left + x * size, top + y * size, size - layout.tile_gap, size - layout.tile_gap
            };
            SDL_Point center = { tile.x + tile.w / 2, tile.y + tile.h / 2 };
            char cell = maze->rows[y][x];
            SDL_Color color = passage;
            if (cell == '#')
                color = wall;
            else if (cell == 'G')
                color = goal;
            fill_rect(renderer, tile, color);

            if (x == game->x && y == game->y) {
                draw_player(renderer, center, size / layout.player_radius_divisor, game->cleared);
            } else if (cell == 'S' || cell == 'G') {
                char label[] = { cell, '\0' };
                if (!draw_text(renderer, app->text_font, label, center, ink, true))
                    return false;
            }
        }
    }
    return true;
}

static bool draw_footer(SDL_Renderer *renderer, const App *app)
{
    fill_rect(renderer, layout.footer_panel, panel);
    SDL_Point position = {
        layout.footer_panel.x + layout.footer_padding,
        layout.footer_panel.y + layout.footer_padding
    };
    SDL_Point status = { position.x, position.y + layout.footer_line_height };
    char location[64];
    snprintf(location, sizeof location, "現在位置  (%d, %d)", app->game.x + 1, app->game.maze->height - app->game.y);

    return  draw_text(renderer, app->text_font, location, position, ink, false) &&
            draw_text(renderer, app->text_font, status_text(app), status, app->game.cleared ? green : muted, false);
}

static bool draw_frame(SDL_Renderer *renderer, const App *app)
{
    set_color(renderer, background);
    if (SDL_RenderClear(renderer) != 0 || !draw_header(renderer, app) ||
        !draw_grid(renderer, app) || !draw_footer(renderer, app))
        return false;

    SDL_RenderPresent(renderer);
    return true;
}

static bool key_action(SDL_Keycode key, Action *action)
{
    switch (key) {
    case SDLK_w: case SDLK_UP:    *action = ACTION_UP; return true;
    case SDLK_s: case SDLK_DOWN:  *action = ACTION_DOWN; return true;
    case SDLK_a: case SDLK_LEFT:  *action = ACTION_LEFT; return true;
    case SDLK_d: case SDLK_RIGHT: *action = ACTION_RIGHT; return true;
    case SDLK_q: case SDLK_ESCAPE: *action = ACTION_QUIT; return true;
    default: return false;
    }
}

static bool handle_event(App *app, const SDL_Event *event)
{
    if (event->type == SDL_QUIT ||
        (event->type == SDL_WINDOWEVENT && event->window.event == SDL_WINDOWEVENT_CLOSE)) {
        game_apply(&app->game, ACTION_QUIT);
        return false;
    }
    if (event->type == SDL_WINDOWEVENT)
        return  event->window.event == SDL_WINDOWEVENT_EXPOSED ||
                event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                event->window.event == SDL_WINDOWEVENT_RESTORED;

    if (event->type != SDL_KEYDOWN || event->key.repeat ||
        (event->key.keysym.mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) != 0)
        return false;

    SDL_Keycode key = event->key.keysym.sym;
    Action action;
    if (key_action(key, &action)) {
        game_apply(&app->game, action);
        app->invalid_key = false;
        return !app->game.quit_requested;
    }

    /* SDL scancode-based keys (Shift, Ctrl, F1, etc.) are outside Unicode. */
    if (!app->game.cleared && key >= 0x20 && key <= 0x10ffff &&
        (key < 0x7f || key >= 0xa0)) {
        app->invalid_key = true;
        return true;
    }
    return false;
}

static bool run_game(SDL_Renderer *renderer, App *app)
{
    bool redraw = true;
    while (!app->game.quit_requested) {
        if (redraw && !draw_frame(renderer, app))
            return false;

        SDL_Event event;
        if (SDL_WaitEvent(&event) == 0)
            return false;
        redraw = handle_event(app, &event);
    }
    return true;
}

static bool open_font_pair(App *app, const char *path)
{
    TTF_Font *text = TTF_OpenFont(path, layout.text_size);
    if (text == NULL)
        return false;
    if (TTF_GlyphIsProvided(text, 0x8ff7) == 0 || TTF_GlyphIsProvided(text, 0x77e2) == 0) {
        TTF_CloseFont(text);
        return false;
    }

    TTF_Font *title = TTF_OpenFont(path, layout.title_size);
    if (title == NULL) {
        TTF_CloseFont(text);
        return false;
    }
    TTF_SetFontStyle(title, TTF_STYLE_BOLD);
    app->text_font = text;
    app->title_font = title;
    return true;
}

#define FONT_REL_PATH "assets/fonts/BIZUDPGothic-Regular.ttf"

static bool open_fonts(App *app)
{
    const char *override = getenv("MAZE00_FONT");
    if (override != NULL && *override != '\0')
        return open_font_pair(app, override);

    char *base = SDL_GetBasePath();
    if (base == NULL)
        return false;

    char path[1024];
    int n = snprintf(path, sizeof path, "%s%s", base, FONT_REL_PATH);
    SDL_free(base);
    if (n < 0 || (size_t)n >= sizeof path)
        return false;

    return open_font_pair(app, path);
}

int main(void)
{
    const Maze maze = maze00_map();
    App app = { 0 };
    if (game_init(&app.game, &maze) != GAME_INIT_OK) {
        fputs("迷路データが不正です。各行の長さと S・G の個数を確認してください。\n", stderr);
        return EXIT_FAILURE;
    }

    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL2 の初期化に失敗しました。%s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "SDL2_ttf の初期化に失敗しました。%s\n", TTF_GetError());
        SDL_Quit();
        return EXIT_FAILURE;
    }

    int result = EXIT_FAILURE;
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    if (!open_fonts(&app)) {
        fputs("日本語フォントを開けません。MAZE00_FONT にフォントファイルを指定してください。\n",
                stderr);
        goto done;
    }

    window = SDL_CreateWindow("MAZE GAME", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                layout.width, layout.height,
                                SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (window == NULL)
        goto sdl_error;

    SDL_SetWindowMinimumSize(window, layout.min_window_width, layout.min_window_height);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL)
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (renderer == NULL || SDL_RenderSetLogicalSize(renderer, layout.width, layout.height) != 0)
        goto sdl_error;

    SDL_StopTextInput();
    if (!run_game(renderer, &app))
        goto sdl_error;
    result = EXIT_SUCCESS;
    goto done;

sdl_error:
    fprintf(stderr, "ゲーム画面を実行できません。%s\n", SDL_GetError());
done:
    if (renderer != NULL)
        SDL_DestroyRenderer(renderer);
    if (window != NULL)
        SDL_DestroyWindow(window);
    if (app.title_font != NULL)
        TTF_CloseFont(app.title_font);
    if (app.text_font != NULL)
        TTF_CloseFont(app.text_font);
    TTF_Quit();
    SDL_Quit();
    return result;
}
