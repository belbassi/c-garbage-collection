#ifndef C_GARBAGE_COLLECTION_GC_H
#define C_GARBAGE_COLLECTION_GC_H

#include <stddef.h>

struct gc_object;

typedef struct gc_root {
    const void *slot_address;
    struct gc_root *next;
} gc_root;

typedef struct gc_heap {
    struct gc_object *objects;
    gc_root *roots;
    size_t object_count;
    size_t bytes_live;
} gc_heap;

void gc_heap_init(gc_heap *heap);
void *gc_alloc(gc_heap *heap, size_t size);

/* Register the address of a pointer variable that should keep objects alive. */
int gc_root_add(gc_heap *heap, gc_root *root, const void *slot_address);
void gc_root_remove(gc_heap *heap, gc_root *root);

/* Returns 1 on success, or 0 if mark bookkeeping could not be allocated.
 * On failure, no objects are swept. */
int gc_collect(gc_heap *heap, size_t *reclaimed_objects);

size_t gc_live_objects(const gc_heap *heap);
size_t gc_live_bytes(const gc_heap *heap);
void gc_heap_destroy(gc_heap *heap);

#endif
