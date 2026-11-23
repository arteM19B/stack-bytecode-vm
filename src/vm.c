#include "memory.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

static void drop(Heap *h, Roots *r) {
    assign(h, &r->stack[--r->sp], (Value){0});
}

static const char *binary(Op op, Value l, Value r, Value *out) {
    if (op == EQ) {
        *out = boolean(equal(l, r));
        return NULL;
    }
    if (l.type != V_INT || r.type != V_INT)
        return "expected integers";
    int64_t x = l.number, y = r.number, z;
    if ((op == DIV || op == MOD) && !y)
        return "division by zero";
    switch (op) {
    case ADD:
        z = x + y;
        break;
    case SUB:
        z = x - y;
        break;
    case MUL:
        z = x * y;
        break;
    case DIV:
        z = x / y;
        break;
    case MOD:
        z = x % y;
        break;
    case LT:
        *out = boolean(x < y);
        return NULL;
    case GT:
        *out = boolean(x > y);
        return NULL;
    default:
        return "invalid binary operator";
    }
    if (z < INT32_MIN || z > INT32_MAX)
        return "integer overflow";
    *out = integer((int32_t)z);
    return NULL;
}

static const char *run(const Program *p, Roots *r, Heap *h, unsigned *ip) {
    Value *s = r->stack;
    while (*ip < p->count) {
        if (h->metrics)
            h->metrics->instructions++;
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
                assign(h, &r->locals[a], s[n - 1]);
            drop(h, r);
            continue;
        case GC:
            collect(h);
            continue;
        case NEW: {
            if (n == STACK_MAX)
                return "stack overflow";
            Object *obj = allocate(h);
            if (!obj)
                return "out of heap memory";
            result = (Value){V_OBJ, .obj = obj};
            break;
        }
        case GET:
            if (!n)
                return "stack underflow";
            if (s[n - 1].type != V_OBJ)
                return "expected object";
            assign(h, &s[n - 1], s[n - 1].obj->field[a]);
            continue;
        case SET:
            if (n < 2)
                return "stack underflow";
            if (s[n - 2].type != V_OBJ)
                return "expected object";
            assign(h, &s[n - 2].obj->field[a], s[n - 1]);
            drop(h, r);
            drop(h, r);
            continue;
        case JMP:
            *ip = a;
            continue;
        case NOT:
        case JZ:
            if (!n)
                return "stack underflow";
            if (s[n - 1].type != V_BOOL)
                return "expected boolean";
            if (ins.op == NOT)
                s[n - 1].boolean = !s[n - 1].boolean;
            else {
                if (!s[n - 1].boolean)
                    *ip = a;
                drop(h, r);
            }
            continue;
        case ADD:
        case SUB:
        case MUL:
        case DIV:
        case MOD:
        case LT:
        case GT:
        case EQ: {
            if (n < 2)
                return "stack underflow";
            const char *error = binary(ins.op, s[n - 2], s[n - 1], &result);
            if (error)
                return error;
            drop(h, r);
            drop(h, r);
            break;
        }
        default:
            return "unsupported opcode";
        }
        if (r->sp == STACK_MAX)
            return "stack overflow";
        assign(h, &s[r->sp++], result);
    }
    return "missing HALT";
}

bool execute(const Program *p, const Collector *gc, size_t bytes, Report report) {
    Roots roots = {0};
    Heap heap;
    if (!heap_init(&heap, &roots, gc, bytes)) {
        fprintf(stderr, "cannot initialize heap\n");
        return false;
    }

    Metrics metrics = {0};
    if (report.csv)
        heap.metrics = &metrics;
    unsigned ip = 0;
    uint64_t start = now_ns();
    const char *error = run(p, &roots, &heap, &ip);
    uint64_t elapsed = now_ns() - start;
    if (report.time_only)
        fprintf(stderr, "%" PRIu64 ",%" PRIu64 "\n", elapsed, peak_rss());
    bool saved = !report.csv || export_metrics(&heap, report, elapsed, !error);
    free(metrics.samples);
    heap_destroy(&heap);
    if (error)
        fprintf(stderr, "instruction %u: %s\n", ip ? ip - 1 : 0, error);
    return !error && saved;
}
