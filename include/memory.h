#ifndef MEMORY_H
#define MEMORY_H
#include "vm.h"

struct Object {
    Value field[FIELDS];
    Object *next;
    uint32_t refs;
    enum { FREE_SLOT, WHITE, MARKED } state;
};

typedef struct {
    Object *arena, *available;
    size_t capacity, cursor, used;
} Heap;

bool heap_init(Heap *h, size_t bytes);
void heap_destroy(Heap *h);
Object *allocate(Heap *h);
void recycle(Heap *h, Object *obj);
#endif
