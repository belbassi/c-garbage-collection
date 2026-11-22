#include "gc.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct node {
    int value;
    struct node *next;
} node;

int main(void)
{
    gc_heap heap;
    gc_heap_init(&heap);

    node *head = gc_alloc(&heap, sizeof(*head));
    node *tail = gc_alloc(&heap, sizeof(*tail));
    node *garbage = gc_alloc(&heap, sizeof(*garbage));
    if (head == NULL || tail == NULL || garbage == NULL) {
        fputs("allocation failed\n", stderr);
        gc_heap_destroy(&heap);
        return EXIT_FAILURE;
    }

    head->value = 10;
    head->next = tail;
    tail->value = 20;
    tail->next = NULL;
    garbage->value = 99;
    garbage->next = NULL;

    gc_root head_root;
    if (!gc_root_add(&heap, &head_root, &head)) {
        fputs("could not register root\n", stderr);
        gc_heap_destroy(&heap);
        return EXIT_FAILURE;
    }

    size_t reclaimed = 0;
    if (!gc_collect(&heap, &reclaimed)) {
        fputs("collection failed\n", stderr);
        gc_root_remove(&heap, &head_root);
        gc_heap_destroy(&heap);
        return EXIT_FAILURE;
    }

    printf("Rooted list: %d -> %d\n", head->value, head->next->value);
    printf("First collection reclaimed %zu object(s); %zu remain.\n",
           reclaimed, gc_live_objects(&heap));

    gc_root_remove(&heap, &head_root);
    if (!gc_collect(&heap, &reclaimed)) {
        fputs("collection failed\n", stderr);
        gc_heap_destroy(&heap);
        return EXIT_FAILURE;
    }
    printf("After removing the root, reclaimed %zu object(s); %zu remain.\n",
           reclaimed, gc_live_objects(&heap));

    gc_heap_destroy(&heap);
    return EXIT_SUCCESS;
}
