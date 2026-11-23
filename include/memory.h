#ifndef MEMORY_H
#define MEMORY_H
#include "metrics.h"
#include "vm.h"

struct Object {
    Value field[FIELDS];
    Object *next; // свободный список, очередь обхода или адрес пересылки
    uint32_t refs;
    enum { FREE_SLOT, WHITE, MARKED } state;
};

typedef struct Heap Heap;
typedef struct {
    const char *name;
    bool semispaces;
    void (*collect)(Heap *);
    void (*write)(Heap *, Value *, Value);
} Collector;

struct Heap {
    const Collector *gc;
    Roots *roots;
    Metrics *metrics;
    Object *arena, *space, *available, *gray;
    size_t capacity, cursor, used;
};

extern const Collector mark_sweep, copying, reference_counting;
bool heap_init(Heap *h, Roots *roots, const Collector *gc, size_t bytes);
void heap_destroy(Heap *h);
void visit_roots(Heap *h, void (*visit)(Heap *, Value *));
void collect(Heap *h);
Object *allocate(Heap *h);
void recycle(Heap *h, Object *obj);
static inline void assign(Heap *h, Value *slot, Value value) {
    if (h->gc->write && (slot->type == V_OBJ || value.type == V_OBJ))
        h->gc->write(h, slot, value);
    else
        *slot = value;
}
bool export_metrics(Heap *h, Report report, uint64_t elapsed, bool ok);
bool execute(const Program *program, const Collector *gc, size_t bytes, Report report);
#endif
