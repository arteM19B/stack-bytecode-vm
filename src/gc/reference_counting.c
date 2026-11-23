#include "memory.h"

// Стек освобождения хранится в самих объектах с нулевым счётчиком.
static void cascade(Heap *h, Object *pending) {
    while (pending) {
        Object *obj = pending;
        pending = obj->next;
        for (unsigned i = 0; i < FIELDS; i++) {
            Value child = obj->field[i];
            if (child.type == V_OBJ && --child.obj->refs == 0) {
                child.obj->next = pending;
                pending = child.obj;
            }
        }
        recycle(h, obj);
    }
}

static void write_ref(Heap *h, Value *slot, Value value) {
    Metrics *m = h->metrics;
    uint64_t start = m ? now_ns() : 0;
    Value old = *slot;
    // Сначала удерживаем новое значение. Оно может быть полем старого объекта.
    if (value.type == V_OBJ)
        value.obj->refs++;
    *slot = value;
    bool release = old.type == V_OBJ && --old.obj->refs == 0;
    if (m)
        m->rc_ns += now_ns() - start;
    if (release) {
        start = m ? now_ns() : 0;
        cascade(h, old.obj);
        if (m)
            record_pause(m, now_ns() - start);
    }
}

const Collector reference_counting = {.name = "ref-counting", .write = write_ref};
