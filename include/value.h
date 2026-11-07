#ifndef VALUE_H
#define VALUE_H
#include <stdbool.h>
#include <stdint.h>

typedef struct Object Object;
typedef struct {
    enum { V_NIL, V_INT, V_BOOL, V_OBJ } type;
    union {
        int32_t number;
        bool boolean;
        Object *obj;
    };
} Value;

static inline Value integer(int32_t n) {
    return (Value){V_INT, .number = n};
}
static inline Value boolean(bool b) {
    return (Value){V_BOOL, .boolean = b};
}
bool equal(Value l, Value r);
void print_value(Value v);
#endif
