#include "sokoban.h"
#include <stdio.h>

static void stdio_print(const char *text) {
    fputs(text, stdout);
    fflush(stdout);
}

static int stdio_read_line(char *buf, size_t size) {
    return fgets(buf, (int)size, stdin) != NULL;
}

int main(void) {
    GameState game;
    PlatformIO io = { stdio_print, stdio_read_line };
    game_init(&game);
    game_run(&game, &io);
    return 0;
}