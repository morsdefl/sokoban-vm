# Sokoban (C99 + Virtual Machine)

Кроссплатформенная реализация классической игры **Sokoban** на языке **C99** с вынесением игровой логики в собственную мини-виртуальную машину.

## Архитектура

* **Ядро (`src/sokoban.h`, `src/sokoban.c`)** — хранит состояние уровня (`GameState`), отвечает за инициализацию, отрисовку через `PlatformIO` и главный цикл игры.
* **Мини-виртуальная машина (`src/vm.h`, `src/vm.c`)** — исполняет байткод-инструкции (`VM_STEP_DIR`, `VM_CHECK_WIN`, `VM_HALT`) и поддерживает каноническое `big-endian` кодирование/декодирование инструкций (`vm_inst_encode_be`, `vm_inst_decode_be`).
* **Загрузчик (`src/boot.asm`)** — 16-битный загрузочный сектор (`512` байт).
* **Arduino UNO (`arduino/sokoban_uno/sokoban_uno.ino`)** — запуск ядра и мини-ВМ на микроконтроллере **ATmega328P** (2 КБ SRAM) с вводом-выводом через `Serial` (`9600` бод).
* **Интерфейсы и платформы:**
  * Консоль (`src/main_stdio.c`) — Linux / Windows (`make linux`, `make win`, поддержка `--stdio`);
  * Окно Windows (`src/main_win32.c`) — Win32 GDI (`make gui`);
  * Графика SDL2 (`src/main_sdl.c`) — клавиатура, клик мышью и touch-ввод;
  * Web (`Makefile`, цель `web`) — сборка через Emscripten (`emcc`).

## Процессоры и разрядность

В проекте представлены различные архитектуры и режимы разрядности:
* **64-бит (`x86_64`)** — основные консольные и графические сборки (`make linux`, `make win`, `make gui`).
* **16-бит (`x86` real mode, `BITS 16`)** — загрузочный сектор `src/boot.asm`, собираемый в образ `sokoban.img` (`make boot`).
* **8-бит микроконтроллер (`AVR` / ATmega328P)** — скетч `sokoban_uno.ino` для Arduino UNO (`9600` бод через `Serial`; расход SRAM около 34% от 2048 байт).

Дополнительно в мини-ВМ (`src/vm.c`) реализовано каноническое `big-endian` кодирование и декодирование инструкций (`vm_inst_encode_be`, `vm_inst_decode_be`), чтобы формат инструкций не зависел от порядка байт процессора.

## Ввод и управление

* **Клавиатура:** `W/A/S/D` или `U/D/L/R` / стрелки — ходы и толкание ящиков; `X` / `R` — рестарт уровня; `Q` / `Esc` — выход.
* **SDL2 (`src/main_sdl.c`):** поддерживается клавиатура, клик мышью (ход в соседнюю клетку или нажатие кнопки Restart) и touch-ввод (`SDL_FINGERDOWN`).
* **Arduino UNO (`Serial`, 9600 бод):** отправка команд (`w`, `a`, `s`, `d`, `u`, `l`, `r`, `x`, `q`) в монитор порта с выводом карты и счётчиков `Moves` / `Pushes`.

## Сборка

```bash
make linux      # Linux (консоль)
make win        # Windows (консоль, через mingw-w64)
make gui        # Windows (GUI на Win32 GDI)
make web        # Web / WASM (через emcc)
make boot       # Загрузочный образ sokoban.img (через nasm)
make clean      # Удалить собранные файлы