# C Garbage Collection

A small educational mark-and-sweep garbage collector written in C. It manages
objects allocated from a single heap, starts marking from explicitly registered
root pointer slots, and conservatively scans object payloads for pointers to
other managed objects. It then sweeps unmarked objects.

## Build and run

```sh
make
./gc_demo
make clean
```

The example builds a two-node linked list, registers its head as a root, and
allocates one unreachable object. The first collection keeps the list and frees
the unreachable object. After removing the root, the next collection frees the
remaining list.

## API sketch

```c
gc_heap heap;
gc_heap_init(&heap);

struct item *root_pointer = gc_alloc(&heap, sizeof(*root_pointer));
gc_root root;
gc_root_add(&heap, &root, &root_pointer);

size_t reclaimed = 0;
gc_collect(&heap, &reclaimed);

gc_root_remove(&heap, &root);
gc_heap_destroy(&heap);
```

Register the **address** of each pointer variable that must keep a managed
object alive, and remove the root before its storage goes out of scope. Pointers
inside managed objects are discovered conservatively, so arbitrary integer data
that happens to resemble a managed address can retain an object. The collector
is single-threaded, non-moving, and intended for learning—not as a production
allocator or a replacement for careful ownership design.

## Limitations

- Only allocations made with `gc_alloc` belong to the managed heap.
- C stack and global variables are not scanned automatically; register roots
  explicitly.
- The collector does not run automatically when allocating; call `gc_collect`
  when appropriate.
- Payload scanning is conservative and may keep unreachable objects alive due
  to false pointer-like values.
