#ifndef GC_H
#define GC_H

#include <stddef.h>

// Initialize the garbage collector.
// stack_bottom should be a pointer to a local variable in the main function
// to determine the base of the stack.
void gc_init(void *stack_bottom);

// Allocate memory managed by the garbage collector.
void *gc_malloc(size_t size);

// Force a garbage collection cycle.
void gc_collect(void);

// Destroy the garbage collector, freeing all managed memory.
void gc_destroy(void);

#endif // GC_H
