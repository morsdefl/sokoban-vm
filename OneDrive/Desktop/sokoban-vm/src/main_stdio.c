#define _POSIX_C_SOURCE 200809L

#include "sokoban.h"
#include <ctype.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <conio.h>
#include <io.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

static int g_line_mode = 0;
static int g_first_render = 1;
static int g_board_row = 3;

#if !defined(_WIN32)
static struct termios g_orig_termios;
static int g_termios_saved = 0;
static volatile sig_atomic_t g_interrupted = 0;

static void cursor_set_visible(int visible) {
    if (g_line_mode || !isatty(STDOUT_FILENO)) {
        return;
    }
    fputs(visible ? "\x1b[?25h" : "\x1b[?25l", stdout);
    fflush(stdout);
}

static void term_restore(void) {
    if (g_termios_saved) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &g_orig_termios);
        g_termios_saved = 0;
    }
    if (!g_line_mode && isatty(STDOUT_FILENO)) {
        fputs("\x1b[?25h\n", stdout);
        fflush(stdout);
    }
}

static void on_signal(int sig) {
    (void)sig;
    g_interrupted = 1;
    term_restore();
    _exit(128 + sig);
}

static int term_enable_raw(void) {
    if (!isatty(STDIN_FILENO)) {
        return 0;
    }
    if (tcgetattr(STDIN_FILENO, &g_orig_termios) != 0) {
        return 0;
    }
    g_termios_saved = 1;
    atexit(term_restore);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    struct termios raw = g_orig_termios;
    raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        term_restore();
        return 0;
    }
    return 1;
}

static int read_raw_cmd(char *out_cmd) {
    unsigned char c = 0;

    while (!g_interrupted) {
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n == 1) {
            break;
        }
        if (n == 0) {
            return 0;
        }
    }
    if (g_interrupted) {
        return 0;
    }

    if (c == 3) {
        *out_cmd = 'Q';
        return 1;
    }

    /* Стрелки ANSI: ESC [ A/B/C/D */
    if (c == 0x1B) {
        unsigned char seq[2];
        if (read(STDIN_FILENO, &seq[0], 1) == 1 && seq[0] == '[') {
            if (read(STDIN_FILENO, &seq[1], 1) == 1) {
                if (seq[1] == 'A') { *out_cmd = 'W'; return 1; }
                if (seq[1] == 'B') { *out_cmd = 'S'; return 1; }
                if (seq[1] == 'C') { *out_cmd = 'D'; return 1; }
                if (seq[1] == 'D') { *out_cmd = 'A'; return 1; }
            }
        }
        *out_cmd = '?';
        return 1;
    }

    *out_cmd = (char)toupper((unsigned char)c);
    return 1;
}
#else
static void cursor_set_visible(int visible) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        CONSOLE_CURSOR_INFO info;
        if (GetConsoleCursorInfo(hOut, &info)) {
            info.bVisible = visible ? TRUE : FALSE;
            SetConsoleCursorInfo(hOut, &info);
        }
    }
}

static void win_restore_cursor(void) {
    cursor_set_visible(1);
}

/* Маппинг байтов CP866 для русской раскладки (W/A/S/D/X/Q) */
static char map_cp866_ru(unsigned char b) {
    switch (b) {
        case 0xA6: case 0x86: return 'W'; /* ц / Ц */
        case 0xAB: case 0x8B: return 'A'; /* ф / Ф */
        case 0xEB: case 0x9B: return 'S'; /* ы / Ы */
        case 0xA2: case 0x82: return 'D'; /* в / В */
        case 0xE7: case 0x97: return 'X'; /* ч / Ч */
        case 0xA9: case 0x89: return 'Q'; /* й / Й */
        default: return 0;
    }
}

static int read_raw_cmd(char *out_cmd) {
    int ch = _getch();
    if (ch == EOF) {
        return 0;
    }
    if (ch == 3) {
        *out_cmd = 'Q';
        return 1;
    }
    /* Расширенные коды стрелок в консоли Windows */
    if (ch == 0 || ch == 0xE0) {
        int ext = _getch();
        if (ext == 72) { *out_cmd = 'W'; return 1; }
        if (ext == 80) { *out_cmd = 'S'; return 1; }
        if (ext == 77) { *out_cmd = 'D'; return 1; }
        if (ext == 75) { *out_cmd = 'A'; return 1; }
        *out_cmd = '?';
        return 1;
    }

    char ru = map_cp866_ru((unsigned char)ch);
    if (ru != 0) {
        *out_cmd = ru;
        return 1;
    }

    *out_cmd = (char)toupper((unsigned char)ch);
    return 1;
}
#endif

static void move_to_row_start(int row) {
#if defined(_WIN32)
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        COORD pos;
        pos.X = 0;
        pos.Y = (SHORT)row;
        SetConsoleCursorPosition(hOut, pos);
    }
#else
    char seq[32];
    snprintf(seq, sizeof(seq), "\x1b[%d;1H", row + 1);
    fputs(seq, stdout);
#endif
}

static void clear_screen_home(void) {
#if defined(_WIN32)
    system("cls");
#else
    fputs("\x1b[2J\x1b[H", stdout);
#endif
}

static void stdio_print(const char *text) {
    if (g_line_mode) {
        fputs(text, stdout);
        fflush(stdout);
        return;
    }

    if (strncmp(text, "SOKOBAN\n", 8) == 0) {
        clear_screen_home();
        g_first_render = 1;
        g_board_row = 3;
        fputs("SOKOBAN\n", stdout);
        fputs("WASD / Arrows: move | R/L/U/D: dir | X: restart | Q: quit\n\n", stdout);
        fflush(stdout);
        return;
    }

    if (strncmp(text, "Commands: ", 10) == 0) {
        return;
    }

    if (strncmp(text, "#######\n", 8) == 0) {
        if (!g_first_render) {
            move_to_row_start(g_board_row);
        }
        g_first_render = 0;
        fputs(text, stdout);
        fflush(stdout);
        return;
    }

    if (strcmp(text, "> ") == 0 ||
        strcmp(text, "BLOCKED\n") == 0 ||
        strcmp(text, "UNKNOWN COMMAND\n") == 0 ||
        strcmp(text, "RESTARTED\n") == 0) {
        return;
    }

    fputs(text, stdout);
    fflush(stdout);
}

static int stdio_read_line(char *buf, size_t size) {
    if (size < 2) {
        return 0;
    }
    if (g_line_mode) {
        return fgets(buf, (int)size, stdin) != NULL;
    }

    char cmd = 0;
#if !defined(_WIN32)
    if (!read_raw_cmd(&cmd)) {
        return 0;
    }
#else
    if (!_isatty(_fileno(stdin))) {
        return fgets(buf, (int)size, stdin) != NULL;
    }
    if (!read_raw_cmd(&cmd)) {
        return 0;
    }
#endif
    buf[0] = cmd;
    buf[1] = '\n';
    buf[2] = '\0';
    return 1;
}

int main(int argc, char **argv) {
    GameState game;
    PlatformIO io = { stdio_print, stdio_read_line };

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--stdio") == 0) {
            g_line_mode = 1;
        }
    }

#if !defined(_WIN32)
    if (!g_line_mode) {
        if (!term_enable_raw()) {
            g_line_mode = 1;
        } else {
            cursor_set_visible(0);
        }
    }
#else
    if (!g_line_mode) {
        if (!_isatty(_fileno(stdin))) {
            g_line_mode = 1;
        } else {
            atexit(win_restore_cursor);
            cursor_set_visible(0);
        }
    }
#endif

    game_init(&game);
    game_run(&game, &io);

#if !defined(_WIN32)
    term_restore();
#else
    cursor_set_visible(1);
#endif
    return 0;
}