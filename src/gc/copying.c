#include "memory.h"

static void forward(Heap *h, Value *slot) {
    if (slot->type != V_OBJ)
        return;
    Object *old = slot->obj;
    // Первое ребро создаёт копию, остальные используют адрес пересылки.
    if (!old->next) {
        Object *copy = &h->space[h->cursor++];
        *copy = *old;
        old->next = copy;
    }
    slot->obj = old->next;
}

static void cheney(Heap *h) {
    h->space = h->space == h->arena ? h->arena + h->capacity : h->arena;
    h->cursor = 0;
    visit_roots(h, forward);
    // Очередь необработанных объектов занимает диапазон [scan, cursor).
    for (size_t scan = 0; scan < h->cursor; ++scan)
        for (unsigned i = 0; i < FIELDS; ++i)
            forward(h, &h->space[scan].field[i]);
    h->used = h->cursor;
}

const Collector copying = {.name = "copying", .semispaces = true, .collect = cheney};
