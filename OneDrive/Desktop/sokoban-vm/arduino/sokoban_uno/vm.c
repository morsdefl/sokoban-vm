#include "vm.h"
#include <ctype.h>

static int is_goal_cell(char c) {
    return (c == '.' || c == '*' || c == '+');
}

static int is_box_cell(char c) {
    return (c == '$' || c == '*');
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

static int exec_step_dir(GameState *g, int dx, int dy) {
    int nx = g->player_x + dx;
    int ny = g->player_y + dy;
    if (ny < 0 || ny >= g->height || nx < 0 || nx >= g->width) {
        return 0;
    }

    char target = g->grid[ny][nx];
    if (target == '#') {
        return 0;
    }

    if (is_box_cell(target)) {
        int bx = nx + dx;
        int by = ny + dy;
        if (by < 0 || by >= g->height || bx < 0 || bx >= g->width) {
            return 0;
        }
        char beyond = g->grid[by][bx];
        if (beyond == '#' || is_box_cell(beyond)) {
            return 0;
        }
        enter_box(g, bx, by);
        g->pushes++;
    }

    leave_cell(g, g->player_x, g->player_y);
    enter_player(g, nx, ny);
    g->moves++;
    return 1;
}

static int exec_check_win(const GameState *g) {
    for (int y = 0; y < g->height; y++) {
        for (int x = 0; x < g->width; x++) {
            if (g->grid[y][x] == '$') {
                return 0;
            }
        }
    }
    return 1;
}

static int cmd_matches_dir(char cmd, int8_t dx, int8_t dy) {
    char c = (char)toupper((unsigned char)cmd);
    if (dx == 0 && dy == -1) {
        return (c == 'W' || c == 'U');
    }
    if (dx == 0 && dy == 1) {
        return (c == 'S');
    }
    if (dx == -1 && dy == 0) {
        return (c == 'A' || c == 'L');
    }
    if (dx == 1 && dy == 0) {
        return (c == 'D' || c == 'R');
    }
    return 0;
}

void vm_run(GameState *g, VmContext *vm, const VmInst *code, size_t code_len) {
    vm->last_status = -1;

    for (size_t pc = 0; pc < code_len; pc++) {
        VmInst inst = code[pc];

        switch (inst.op) {
            case VM_HALT:
                return;

            case VM_STEP_DIR:
                if (cmd_matches_dir(vm->cmd, inst.arg0, inst.arg1)) {
                    vm->last_status = exec_step_dir(g, inst.arg0, inst.arg1);
                }
                break;

            case VM_CHECK_WIN:
                vm->won = exec_check_win(g);
                break;

            default:
                vm->last_status = -1;
                return;
        }
    }
}

void vm_inst_encode_be(VmInst inst, uint8_t out_be[4]) {
    uint32_t word = 0;
    word |= ((uint32_t)(uint8_t)inst.op) << 24;
    word |= ((uint32_t)(uint8_t)inst.arg0) << 16;
    word |= ((uint32_t)(uint8_t)inst.arg1) << 8;

    out_be[0] = (uint8_t)((word >> 24) & 0xFFu);
    out_be[1] = (uint8_t)((word >> 16) & 0xFFu);
    out_be[2] = (uint8_t)((word >> 8) & 0xFFu);
    out_be[3] = (uint8_t)(word & 0xFFu);
}

VmInst vm_inst_decode_be(const uint8_t in_be[4]) {
    uint32_t word = ((uint32_t)in_be[0] << 24) |
                    ((uint32_t)in_be[1] << 16) |
                    ((uint32_t)in_be[2] << 8)  |
                    ((uint32_t)in_be[3]);

    VmInst inst;
    inst.op = (uint8_t)((word >> 24) & 0xFFu);
    inst.arg0 = (int8_t)((word >> 16) & 0xFFu);
    inst.arg1 = (int8_t)((word >> 8) & 0xFFu);
    return inst;
}