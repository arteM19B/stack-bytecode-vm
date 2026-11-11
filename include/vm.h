#ifndef VM_H
#define VM_H
#include "bytecode.h"
#include "value.h"
#include <stddef.h>

typedef struct {
    Value stack[STACK_MAX], locals[LOCALS];
    unsigned sp;
} Roots;
bool execute(const Program *program, size_t bytes);
#endif
