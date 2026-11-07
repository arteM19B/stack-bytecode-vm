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

bool equal(Value l, Value r) {
    if (l.type != r.type)
        return false;
    switch (l.type) {
    case V_NIL:
        return true;
    case V_BOOL:
        return l.boolean == r.boolean;
    case V_INT:
        return l.number == r.number;
    case V_OBJ:
        return l.obj == r.obj;
    }
    return false;
}
