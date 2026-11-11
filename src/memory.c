#include "memory.h"
#include <stdlib.h>

bool heap_init(Heap *h, size_t bytes) {
    *h = (Heap){.capacity = bytes / sizeof(Object)};
    if (!h->capacity)
        return false;
    h->arena = calloc(h->capacity, sizeof(Object));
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
    Object *obj = h->available;
    if (obj)
        h->available = obj->next;
    else if (h->cursor < h->capacity)
        obj = &h->arena[h->cursor++];
    else
        return NULL;
    *obj = (Object){.state = WHITE};
    h->used++;
    return obj;
}
