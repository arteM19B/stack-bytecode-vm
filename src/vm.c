#include "vm.h"
#include <stdio.h>

static void assign(Value *slot, Value value) {
    *slot = value;
}

static void drop(Roots *r) {
    assign(&r->stack[--r->sp], (Value){0});
}

static const char *run(const Program *p, Roots *r, unsigned *ip) {
    Value *s = r->stack;
    while (*ip < p->count) {
        Instruction ins = p->code[(*ip)++];
        unsigned a = ins.arg, n = r->sp;
        Value result;
        switch (ins.op) {
        case HALT:
            return NULL;
        case CONST:
            result = integer(p->pool[a]);
            break;
        case TRUE:
        case FALSE:
            result = boolean(ins.op == TRUE);
            break;
        case NIL:
            result = (Value){0};
            break;
        case LOAD:
            result = r->locals[a];
            break;
        case DUP:
            if (!n)
                return "stack underflow";
            result = s[n - 1];
            break;
        case PRINT:
        case POP:
        case STORE:
            if (!n)
                return "stack underflow";
            if (ins.op == PRINT)
                print_value(s[n - 1]);
            if (ins.op == STORE)
                assign(&r->locals[a], s[n - 1]);
            drop(r);
            continue;
        default:
            return "unsupported opcode";
        }
        if (r->sp == STACK_MAX)
            return "stack overflow";
        assign(&s[r->sp++], result);
    }
    return "missing HALT";
}

bool execute(const Program *p) {
    Roots roots = {0};
    unsigned ip = 0;
    const char *error = run(p, &roots, &ip);
    if (error)
        fprintf(stderr, "instruction %u: %s\n", ip ? ip - 1 : 0, error);
    return !error;
}
