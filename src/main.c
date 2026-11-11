#include "vm.h"
#include <stdio.h>

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: vm file.bc\n");
        return 2;
    }
    Program p;
    if (!load_program(argv[1], &p))
        return 2;
    bool ok = execute(&p, 1048576);
    free_program(&p);
    return ok ? 0 : 1;
}
