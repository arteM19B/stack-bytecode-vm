#include "memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Collector *lookup(const char *name) {
    const Collector *all[] = {&mark_sweep, &copying, &reference_counting};
    for (size_t i = 0; i < sizeof all / sizeof all[0]; i++)
        if (!strcmp(name, all[i]->name))
            return all[i];
    return NULL;
}

int main(int argc, char **argv) {
    size_t bytes = 1048576;
    const Collector *gc = &mark_sweep;
    const char *path = NULL;
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (!strncmp(arg, "--gc=", 5))
            gc = lookup(arg + 5);
        else if (!strncmp(arg, "--heap-size=", 12)) {
            const char *size = arg + 12;
            if (strspn(size, "0123456789") != strlen(size))
                goto usage;
            unsigned long long n = strtoull(size, NULL, 10);
            if (!n || n > 1073741824)
                goto usage;
            bytes = (size_t)n;
        } else if (*arg != '-' && !path)
            path = arg;
        else
            goto usage;
    }
    if (!gc || !path)
        goto usage;
    Program p;
    if (!load_program(path, &p))
        return 2;
    bool ok = execute(&p, gc, bytes);
    free_program(&p);
    return ok ? 0 : 1;
usage:
    fprintf(stderr, "usage: vm [--gc=NAME] [--heap-size=BYTES] file.bc\n");
    return 2;
}
