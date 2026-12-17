#ifndef SOKOBAN_VM_H
#define SOKOBAN_VM_H

#include "sokoban.h"
#include <stdint.h>

/* Коды операций нашей виртуальной машины */
typedef enum {
    VM_HALT = 0,       /* Остановить выполнение программы */
    VM_STEP_DIR = 1,   /* Сделать ход в направлении из регистра cmd: arg0=dx, arg1=dy */
    VM_CHECK_WIN = 2   /* Проверить победу: записать 1 или 0 в vm->won */
} VmOpcode;

typedef struct {
    uint8_t op;
    int8_t arg0;
    int8_t arg1;
} VmInst;

typedef struct {
    char cmd;          /* Входная команда ('W','A','S','D' и т.д.) */
    int last_status;   /* 1 - ход успешен, 0 - упёрлись, -1 - неверная команда */
    int won;           /* 1 - уровень пройден, 0 - нет */
} VmContext;

void vm_run(GameState *g, VmContext *vm, const VmInst *code, size_t code_len);

void vm_inst_encode_be(VmInst inst, uint8_t out_be[4]);
VmInst vm_inst_decode_be(const uint8_t in_be[4]);

#endif