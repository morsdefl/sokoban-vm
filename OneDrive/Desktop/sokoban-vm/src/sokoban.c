#include "sokoban.h"
#include "vm.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const VmInst LOGIC_PROGRAM[] = {
    { VM_STEP_DIR,  0, -1 }, /* вверх */
    { VM_STEP_DIR,  0,  1 }, /* вниз */
    { VM_STEP_DIR, -1,  0 }, /* влево */
    { VM_STEP_DIR,  1,  0 }, /* вправо */
    { VM_CHECK_WIN, 0,  0 }, /* проверить победу */
    { VM_HALT,      0,  0 }
};

static const VmInst WIN_PROGRAM[] = {
    { VM_CHECK_WIN, 0,  0 },
    { VM_HALT,      0,  0 }
};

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

void game_init(GameState *g) {
    int y = 0;
    g->width = 0;
    g->moves = 0;
    g->pushes = 0;
    g->player_x = 0;
    g->player_y = 0;

    while (LEVEL_1[y] != NULL && y < MAX_H) {
        int len = (int)strlen(LEVEL_1[y]);
        if (len > MAX_W) {
            len = MAX_W;
        }
        if (len > g->width) {
            g->width = len;
        }
        for (int x = 0; x < len; x++) {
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
    /* Делаем локальную копию, так как vm_run принимает неконстантный указатель */
    GameState copy = *g;
    VmContext vm = { 0, -1, 0 };
    vm_run(&copy, &vm, WIN_PROGRAM, sizeof(WIN_PROGRAM) / sizeof(WIN_PROGRAM[0]));
    return vm.won;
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

int game_step(GameState *g, char cmd) {
    VmContext vm = { cmd, -1, 0 };
    vm_run(g, &vm, LOGIC_PROGRAM, sizeof(LOGIC_PROGRAM) / sizeof(LOGIC_PROGRAM[0]));
    return vm.last_status;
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
        if (line[0] == '\0' || line[0] == '\n') {
            continue;
        }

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