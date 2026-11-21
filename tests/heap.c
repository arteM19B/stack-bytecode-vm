#include "memory.h"
#include <assert.h>
#include <stdio.h>

static void graph(const Collector *gc) {
    Roots roots = {.sp = 1};
    Heap heap;
    assert(heap_init(&heap, &roots, gc, 8 * sizeof(Object)));
    Value *a = &roots.stack[0], *b = &roots.locals[63];
    assign(&heap, a, (Value){V_OBJ, .obj = allocate(&heap)});
    assign(&heap, b, (Value){V_OBJ, .obj = allocate(&heap)});
    assign(&heap, &a->obj->field[0], *b);
    assign(&heap, &a->obj->field[1], *b);
    assign(&heap, &b->obj->field[0], *a);
    assign(&heap, b, *b);
    if (gc == &reference_counting) {
        assert(a->obj->refs == 2 && b->obj->refs == 3);
    }
    for (int i = 0; i < 10; i++) {
        Object *before = a->obj;
        collect(&heap);
        assert((a->obj != before) == gc->semispaces);
        assert(heap.used == 2);
        assert(a->obj->field[0].obj == b->obj && a->obj->field[1].obj == b->obj);
        assert(b->obj->field[0].obj == a->obj);
    }
    assign(&heap, b, (Value){0});
    collect(&heap);
    assert(heap.used == 2);
    assign(&heap, a, (Value){0});
    collect(&heap);
    assert(heap.used == (gc == &reference_counting ? 2u : 0u));
    heap_destroy(&heap);
}

static void chain(void) {
    Heap h;
    Roots roots = {0};
    Value *head = roots.locals;
    assert(heap_init(&h, &roots, &reference_counting, 100000 * sizeof(Object)));
    for (int i = 0; i < 100000; ++i) {
        Object *node = allocate(&h);
        assert(node);
        assign(&h, &node->field[0], *head);
        assign(&h, head, (Value){V_OBJ, .obj = node});
        assert(node->refs == 1);
    }
    assert(!allocate(&h));
    assign(&h, head, (Value){0});
    assert(h.used == 0 && allocate(&h));
    heap_destroy(&h);
}

int main(void) {
    graph(&mark_sweep);
    graph(&copying);
    graph(&reference_counting);
    chain();
    puts("heap: OK");
}
