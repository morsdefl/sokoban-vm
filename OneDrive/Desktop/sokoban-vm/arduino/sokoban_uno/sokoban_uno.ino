#include <Arduino.h>

extern "C" {
#include "sokoban.h"
}

static GameState g_game;

static void serial_print(const char *text) {
    Serial.print(text);
}

static int serial_read_line(char *buf, size_t size) {
    if (size < 2) {
        return 0;
    }

    while (Serial.available() == 0) {
    }

    size_t idx = 0;
    while (idx + 1 < size) {
        while (Serial.available() == 0) {
            delay(5);
        }
        char c = (char)Serial.read();
        if (c == '\r') {
            continue;
        }
        if (c == '\n') {
            break;
        }
        buf[idx++] = c;
        if (idx == 1 && (c == 'w' || c == 'W' ||
                         c == 'a' || c == 'A' ||
                         c == 's' || c == 'S' ||
                         c == 'd' || c == 'D' ||
                         c == 'u' || c == 'U' ||
                         c == 'l' || c == 'L' ||
                         c == 'r' || c == 'R' ||
                         c == 'x' || c == 'X' ||
                         c == 'q' || c == 'Q')) {
            break;
        }
    }
    buf[idx] = '\0';
    return 1;
}

static PlatformIO g_io = { serial_print, serial_read_line };

void setup() {
    Serial.begin(9600);
    while (!Serial) {
        ;
    }
    game_init(&g_game);
}

void loop() {
    game_run(&g_game, &g_io);
    while (1) {
        delay(1000);
    }
}