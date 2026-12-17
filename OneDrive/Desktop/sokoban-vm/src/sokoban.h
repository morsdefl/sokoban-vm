#ifndef SOKOBAN_H
#define SOKOBAN_H

#include <stddef.h>

#define MAX_W 16
#define MAX_H 16

typedef struct {
    int width;
    int height;
    int player_x;
    int player_y;
    int moves;
    int pushes;
    char grid[MAX_H][MAX_W + 1];
} GameState;

/* Абстракция ввода-вывода: реализуется под конкретную платформу */
typedef struct {
    void (*print)(const char *text);
    int (*read_line)(char *buf, size_t size);
} PlatformIO;

void game_init(GameState *g);
void game_render(const GameState *g, const PlatformIO *io);
int  game_is_won(const GameState *g);
/* Возвращает: 1 — ход сделан, 0 — упёрлись в стену/ящик, -1 — неверная команда */
int  game_step(GameState *g, char cmd);
void game_run(GameState *g, const PlatformIO *io);

#endif