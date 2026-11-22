#include "gc.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct gc_object {
    struct gc_object *next;
    size_t size;
    int marked;
    max_align_t payload_alignment;
    unsigned char data[];
} gc_object;

typedef struct mark_stack {
    gc_object **items;
    size_t length;
    size_t capacity;
} mark_stack;

void gc_heap_init(gc_heap *heap)
{
    if (heap == NULL) {
        return;
    }
    heap->objects = NULL;
    heap->roots = NULL;
    heap->object_count = 0;
    heap->bytes_live = 0;
}

void *gc_alloc(gc_heap *heap, size_t size)
{
    if (heap == NULL || size > SIZE_MAX - sizeof(gc_object)) {
        return NULL;
    }

    /* Give zero-sized requests a distinct, addressable payload as well. */
    const size_t payload_size = size == 0 ? 1 : size;
    if (payload_size > SIZE_MAX - sizeof(gc_object)) {
        return NULL;
    }

    gc_object *object = calloc(1, sizeof(*object) + payload_size);
    if (object == NULL) {
        return NULL;
    }
    object->size = payload_size;
    object->next = heap->objects;
    heap->objects = object;
    heap->object_count++;
    heap->bytes_live += payload_size;
    return object->data;
}

int gc_root_add(gc_heap *heap, gc_root *root, const void *slot_address)
{
    if (heap == NULL || root == NULL || slot_address == NULL) {
        return 0;
    }
    for (gc_root *current = heap->roots; current != NULL; current = current->next) {
        if (current == root) {
            return 0;
        }
    }
    root->slot_address = slot_address;
    root->next = heap->roots;
    heap->roots = root;
    return 1;
}

void gc_root_remove(gc_heap *heap, gc_root *root)
{
    if (heap == NULL || root == NULL) {
        return;
    }
    gc_root **link = &heap->roots;
    while (*link != NULL && *link != root) {
        link = &(*link)->next;
    }
    if (*link == root) {
        *link = root->next;
        root->slot_address = NULL;
        root->next = NULL;
    }
}

static gc_object *find_containing_object(gc_heap *heap, uintptr_t address)
{
    for (gc_object *object = heap->objects; object != NULL; object = object->next) {
        const uintptr_t start = (uintptr_t)(void *)object->data;
        if (address >= start && address - start < object->size) {
            return object;
        }
    }
    return NULL;
}

static int mark_candidate(gc_heap *heap, uintptr_t address, mark_stack *stack)
{
    gc_object *object = find_containing_object(heap, address);
    if (object == NULL || object->marked) {
        return 1;
    }

    if (stack->length == stack->capacity) {
        const size_t new_capacity = stack->capacity == 0 ? 16 : stack->capacity * 2;
        if (new_capacity < stack->capacity ||
            new_capacity > SIZE_MAX / sizeof(*stack->items)) {
            return 0;
        }
        gc_object **new_items = realloc(stack->items,
                                        new_capacity * sizeof(*stack->items));
        if (new_items == NULL) {
            return 0;
        }
        stack->items = new_items;
        stack->capacity = new_capacity;
    }

    object->marked = 1;
    stack->items[stack->length++] = object;
    return 1;
}

static int mark_from_roots(gc_heap *heap, mark_stack *stack)
{
    for (gc_root *root = heap->roots; root != NULL; root = root->next) {
        void *value = NULL;
        memcpy(&value, root->slot_address, sizeof(value));
        if (!mark_candidate(heap, (uintptr_t)value, stack)) {
            return 0;
        }
    }

    while (stack->length != 0) {
        gc_object *object = stack->items[--stack->length];
        for (size_t offset = 0;
             offset <= object->size && object->size - offset >= sizeof(uintptr_t);
             offset += sizeof(uintptr_t)) {
            uintptr_t candidate = 0;
            memcpy(&candidate, object->data + offset, sizeof(candidate));
            if (!mark_candidate(heap, candidate, stack)) {
                return 0;
            }
        }
    }
    return 1;
}

int gc_collect(gc_heap *heap, size_t *reclaimed_objects)
{
    if (heap == NULL) {
        return 0;
    }
    if (reclaimed_objects != NULL) {
        *reclaimed_objects = 0;
    }
    for (gc_object *object = heap->objects; object != NULL; object = object->next) {
        object->marked = 0;
    }

    mark_stack stack = {0};
    if (!mark_from_roots(heap, &stack)) {
        for (gc_object *object = heap->objects; object != NULL; object = object->next) {
            object->marked = 0;
        }
        free(stack.items);
        return 0;
    }
    free(stack.items);

    size_t reclaimed = 0;
    gc_object **link = &heap->objects;
    while (*link != NULL) {
        gc_object *object = *link;
        if (object->marked) {
            link = &object->next;
            continue;
        }
        *link = object->next;
        heap->object_count--;
        heap->bytes_live -= object->size;
        reclaimed++;
        free(object);
    }
    if (reclaimed_objects != NULL) {
        *reclaimed_objects = reclaimed;
    }
    return 1;
}

size_t gc_live_objects(const gc_heap *heap)
{
    return heap == NULL ? 0 : heap->object_count;
}

size_t gc_live_bytes(const gc_heap *heap)
{
    return heap == NULL ? 0 : heap->bytes_live;
}

void gc_heap_destroy(gc_heap *heap)
{
    if (heap == NULL) {
        return;
    }
    gc_object *object = heap->objects;
    while (object != NULL) {
        gc_object *next = object->next;
        free(object);
        object = next;
    }
    heap->objects = NULL;
    heap->roots = NULL;
    heap->object_count = 0;
    heap->bytes_live = 0;
}
