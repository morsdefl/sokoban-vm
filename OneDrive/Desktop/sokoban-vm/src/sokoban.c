#include "sokoban.h"
#include <stdio.h>
#include <ctype.h>
#include <string.h>

/* Классический тестовый уровень (стена #, цель ., ящик $, ящик на цели *, игрок @, игрок на цели +) */
static const char *LEVEL_1[] = {
    "#######",
    "# . # #",
    "#  $  #",
    "# .@$ #",
    "#     #",
    "#######",
    NULL
};

static int is_goal_cell(char c) {
    return (c == '.' || c == '*' || c == '+');
}

static int is_box_cell(char c) {
    return (c == '$' || c == '*');
}

void game_init(GameState *g) {
    int y = 0;
    g->width = 0;
    g->moves = 0;
    g->pushes = 0;
    g->player_x = 0;
    g->player_y = 0;

    while (LEVEL_1[y] != NULL && y < MAX_H) {
        int len = (int)strlen(LEVEL_1[y]);
        if (len > g->width) g->width = len;
        for (int x = 0; x < len && x < MAX_W; x++) {
            char c = LEVEL_1[y][x];
            g->grid[y][x] = c;
            if (c == '@' || c == '+') {
                g->player_x = x;
                g->player_y = y;
            }
        }
        g->grid[y][len] = '\0';
        y++;
    }
    g->height = y;
}

int game_is_won(const GameState *g) {
    for (int y = 0; y < g->height; y++) {
        for (int x = 0; x < g->width; x++) {
            if (g->grid[y][x] == '$') {
                return 0; /* Есть ящик не на цели */
            }
        }
    }
    return 1;
}

void game_render(const GameState *g, const PlatformIO *io) {
    char buf[128];
    for (int y = 0; y < g->height; y++) {
        io->print(g->grid[y]);
        io->print("\n");
    }
    snprintf(buf, sizeof(buf), "Moves: %d | Pushes: %d\n", g->moves, g->pushes);
    io->print(buf);
}

static void leave_cell(GameState *g, int x, int y) {
    g->grid[y][x] = is_goal_cell(g->grid[y][x]) ? '.' : ' ';
}

static void enter_player(GameState *g, int x, int y) {
    g->grid[y][x] = is_goal_cell(g->grid[y][x]) ? '+' : '@';
    g->player_x = x;
    g->player_y = y;
}

static void enter_box(GameState *g, int x, int y) {
    g->grid[y][x] = is_goal_cell(g->grid[y][x]) ? '*' : '$';
}

int game_step(GameState *g, char cmd) {
    int dx = 0, dy = 0;
    cmd = (char)toupper((unsigned char)cmd);

    if (cmd == 'W' || cmd == 'U') dy = -1;
    else if (cmd == 'S' || cmd == 'D') dy = 1;
    else if (cmd == 'A' || cmd == 'L') dx = -1;
    else if (cmd == 'R') dx = 1;
    else return -1;

    int nx = g->player_x + dx;
    int ny = g->player_y + dy;
    if (ny < 0 || ny >= g->height || nx < 0 || nx >= g->width) return 0;

    char target = g->grid[ny][nx];
    if (target == '#') return 0;

    if (is_box_cell(target)) {
        int bx = nx + dx;
        int by = ny + dy;
        if (by < 0 || by >= g->height || bx < 0 || bx >= g->width) return 0;
        char beyond = g->grid[by][bx];
        if (beyond == '#' || is_box_cell(beyond)) return 0;

        enter_box(g, bx, by);
        g->pushes++;
    }

    leave_cell(g, g->player_x, g->player_y);
    enter_player(g, nx, ny);
    g->moves++;
    return 1;
}

void game_run(GameState *g, const PlatformIO *io) {
    char line[64];
    io->print("SOKOBAN\nCommands: U/D/L/R (or W/A/S), X - restart, Q - quit\n\n");

    while (1) {
        game_render(g, io);
        if (game_is_won(g)) {
            io->print("LEVEL CLEARED!\n");
            break;
        }
        io->print("> ");
        if (!io->read_line(line, sizeof(line))) {
            break;
        }
        if (line[0] == '\0' || line[0] == '\n') continue;

        char cmd = (char)toupper((unsigned char)line[0]);
        if (cmd == 'Q') {
            io->print("QUIT\n");
            break;
        }
        if (cmd == 'X') {
            game_init(g);
            io->print("RESTARTED\n");
            continue;
        }
        int res = game_step(g, cmd);
        if (res == -1) {
            io->print("UNKNOWN COMMAND\n");
        } else if (res == 0) {
            io->print("BLOCKED\n");
        }
    }
}