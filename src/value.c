#include "value.h"
#include <inttypes.h>
#include <stdio.h>

void print_value(Value v) {
    switch (v.type) {
    case V_INT:
        printf("%" PRId32 "\n", v.number);
        break;
    case V_BOOL:
        puts(v.boolean ? "true" : "false");
        break;
    case V_NIL:
        puts("nil");
        break;
    case V_OBJ:
        puts("<object>");
        break;
    }
}
