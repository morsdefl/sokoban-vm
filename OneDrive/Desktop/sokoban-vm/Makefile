CC         ?= gcc
WINCC      ?= x86_64-w64-mingw32-gcc
CFLAGS     ?= -std=c99 -Wall -Wextra -Wpedantic -O2

SRCS        = src/vm.c src/sokoban.c src/main_stdio.c
TARGET      = sokoban

GUI_SRCS    = src/vm.c src/sokoban.c src/main_win32.c
GUI_TARGET  = sokoban_gui.exe

TEST_SRCS   = src/vm.c src/sokoban.c tests/test_sokoban.c
TEST_BIN    = tests/test_sokoban

BOOT_SRC    = src/boot.asm
BOOT_IMG    = sokoban.img

.PHONY: all linux win gui web unit-test test clean boot

all: linux

linux:
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

win:
	$(WINCC) $(CFLAGS) $(SRCS) -o $(TARGET).exe

gui:
	$(WINCC) $(CFLAGS) $(GUI_SRCS) -o $(GUI_TARGET) -lgdi32 -mwindows

web:
	emcc $(CFLAGS) $(SRCS) -o $(TARGET).html

unit-test:
	$(CC) $(CFLAGS) $(TEST_SRCS) -o $(TEST_BIN)
	./$(TEST_BIN)

test: linux unit-test
	python3 tests/run_tests.py ./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe $(GUI_TARGET) $(TARGET).html $(TARGET).js $(TARGET).wasm $(BOOT_IMG) $(TEST_BIN) $(TEST_BIN).exe

boot:
	nasm -f bin $(BOOT_SRC) -o $(BOOT_IMG)
	wc -c < $(BOOT_IMG)