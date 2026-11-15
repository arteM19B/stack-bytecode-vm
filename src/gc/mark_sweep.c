#include "memory.h"

// Серые объекты уже помечены, но их поля ещё не просмотрены.
static void mark(Heap *h, Value *slot) {
    if (slot->type != V_OBJ || slot->obj->state == MARKED)
        return;
    Object *obj = slot->obj;
    obj->state = MARKED;
    obj->next = h->gray;
    h->gray = obj;
}

static void trace_and_sweep(Heap *h) {
    visit_roots(h, mark);
    while (h->gray) {
        Object *obj = h->gray;
        h->gray = obj->next;
        obj->next = NULL;
        for (unsigned i = 0; i < FIELDS; ++i)
            mark(h, &obj->field[i]);
    }
    for (size_t i = 0; i < h->cursor; i++) {
        Object *obj = &h->space[i];
        if (obj->state == MARKED)
            obj->state = WHITE;
        else if (obj->state == WHITE)
            recycle(h, obj);
    }
}

const Collector mark_sweep = {.name = "mark-sweep", .collect = trace_and_sweep};
