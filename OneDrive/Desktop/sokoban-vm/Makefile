CC      ?= gcc
CFLAGS  ?= -std=c99 -Wall -Wextra -Wpedantic -O2
SRCS     = src/sokoban.c src/main_stdio.c
TARGET   = sokoban
BOOT_SRC = src/boot.asm
BOOT_IMG = sokoban.img

.PHONY: all linux win web test clean

all: linux

linux:
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

win:
	x86_64-w64-mingw32-gcc $(CFLAGS) $(SRCS) -o $(TARGET).exe

web:
	emcc $(CFLAGS) $(SRCS) -o $(TARGET).html

test: linux
	python3 tests/run_tests.py ./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe $(TARGET).html $(TARGET).js $(TARGET).wasms

boot:
	nasm -f bin $(BOOT_SRC) -o $(BOOT_IMG)
	wc -c < $(BOOT_IMG)