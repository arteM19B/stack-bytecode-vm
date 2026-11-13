#include "memory.h"
#include <stdlib.h>

const Collector baseline = {.name = "baseline"};

void visit_roots(Heap *h, void (*visit)(Heap *, Value *)) {
    Roots *r = h->roots;
    for (unsigned i = 0; i < r->sp; i++)
        visit(h, &r->stack[i]);
    for (unsigned i = 0; i < LOCALS; i++)
        visit(h, &r->locals[i]);
}

void collect(Heap *h) {
    if (h->gc->collect)
        h->gc->collect(h);
}

bool heap_init(Heap *h, Roots *roots, const Collector *gc, size_t bytes) {
    size_t spaces = gc->semispaces ? 2 : 1;
    *h = (Heap){.roots = roots, .gc = gc, .capacity = bytes / sizeof(Object) / spaces};
    if (!h->capacity)
        return false;
    h->space = h->arena = calloc(spaces * h->capacity, sizeof(Object));
    return h->arena != NULL;
}

void heap_destroy(Heap *h) {
    free(h->arena);
}

void recycle(Heap *h, Object *obj) {
    obj->state = FREE_SLOT;
    obj->next = h->available;
    h->available = obj;
    h->used--;
}

Object *allocate(Heap *h) {
    if (h->used == h->capacity)
        collect(h);
    Object *obj = h->available;
    if (obj)
        h->available = obj->next;
    else if (h->cursor < h->capacity)
        obj = &h->space[h->cursor++];
    else
        return NULL;
    *obj = (Object){.state = WHITE};
    h->used++;
    return obj;
}
