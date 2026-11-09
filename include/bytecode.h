#ifndef BYTECODE_H
#define BYTECODE_H
#include <stdint.h>

enum { STACK_MAX = 1024, LOCALS = 64, FIELDS = 2 };
typedef enum {
    HALT,
    CONST,
    TRUE,
    FALSE,
    NIL,
    DUP,
    POP,
    LOAD,
    STORE,
    ADD,
    SUB,
    MUL,
    DIV,
    MOD,
    EQ,
    LT,
    GT,
    NOT,
    JMP,
    JZ,
    NEW,
    GET,
    SET,
    PRINT,
    GC,
    OP_COUNT
} Op;

typedef struct {
    Op op;
    uint16_t arg;
} Instruction;

typedef struct {
    uint16_t constants, count;
    int32_t *pool;
    Instruction *code;
} Program;

int load_program(const char *path, Program *p);
void free_program(Program *p);
#endif
