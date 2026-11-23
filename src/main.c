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
    Report report = {0};
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (!strncmp(arg, "--gc=", 5))
            gc = lookup(arg + 5);
        else if (!strncmp(arg, "--csv=", 6))
            report.csv = arg + 6;
        else if (!strncmp(arg, "--pauses=", 9))
            report.pauses = arg + 9;
        else if (!strcmp(arg, "--time-only"))
            report.time_only = true;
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
    if ((report.pauses &&
         (!report.csv || !strcmp(report.csv, report.pauses) || !strcmp(path, report.pauses))) ||
        (report.csv && (report.time_only || !strcmp(path, report.csv))))
        goto usage;
    Program p;
    if (!load_program(path, &p))
        return 2;
    bool ok = execute(&p, gc, bytes, report);
    free_program(&p);
    return ok ? 0 : 1;
usage:
    fprintf(stderr, "usage: vm [--gc=NAME] [--heap-size=BYTES] [--time-only | --csv=FILE "
                    "[--pauses=FILE]] file.bc\n");
    return 2;
}
