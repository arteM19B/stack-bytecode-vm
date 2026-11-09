#include "bytecode.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read16(FILE *f) {
    int lo = fgetc(f);
    int hi = fgetc(f);
    return lo < 0 || hi < 0 ? -1 : lo + 256 * hi;
}

static bool valid(Instruction i, const Program *p) {
    switch (i.op) {
    case LOAD:
    case STORE:
        return i.arg < LOCALS;
    case JMP:
    case JZ:
        return i.arg < p->count;
    case GET:
    case SET:
        return i.arg < FIELDS;
    case CONST:
        return i.arg < p->constants;
    default:
        return i.arg == 0;
    }
}

static bool decode(FILE *f, Program *p) {
    char magic[4];
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "SVM1", 4))
        return false;
    int k = read16(f);
    int n = read16(f);
    if (k < 0 || n <= 0)
        return false;
    p->constants = k;
    p->count = n;
    p->pool = calloc(k, sizeof *p->pool);
    p->code = calloc(n, sizeof *p->code);
    if ((k && !p->pool) || !p->code)
        return false;
    for (int i = 0; i < k; ++i) {
        int lo = read16(f);
        int hi = read16(f);
        if (lo < 0 || hi < 0)
            return false;
        int32_t signed_hi = hi < 32768 ? hi : hi - 65536;
        p->pool[i] = signed_hi * 65536 + lo;
    }
    for (int i = 0; i < n; ++i) {
        int op = fgetc(f);
        int arg = read16(f);
        if (op < 0 || op >= OP_COUNT || arg < 0)
            return false;
        p->code[i] = (Instruction){(Op)op, (uint16_t)arg};
        if (!valid(p->code[i], p))
            return false;
    }
    return fgetc(f) == EOF && !ferror(f);
}

void free_program(Program *p) {
    free(p->code);
    free(p->pool);
}

int load_program(const char *path, Program *p) {
    *p = (Program){0};
    FILE *f = fopen(path, "rb");
    if (!f) {
        perror(path);
        return 0;
    }
    bool ok = decode(f, p);
    fclose(f);
    if (!ok) {
        fprintf(stderr, "%s: invalid bytecode or insufficient memory\n", path);
        free_program(p);
    }
    return ok;
}
