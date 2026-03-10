#include "gc.h"
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

// End of text, data, and bss segments
extern char etext, edata, end;

// Metadata Struct for Managed Heap Blocks
typedef struct GC_Block {
    size_t size;
    bool marked;
    struct GC_Block *next;
    char data[]; // Flexible array member for payload
} GC_Block;

static GC_Block *head = NULL;
static void *stack_bottom = NULL;
static size_t total_allocated = 0;
static size_t threshold = 1024 * 1024; // Initial threshold: 1MB

void gc_init(void *bottom) {
    stack_bottom = bottom;
    head = NULL;
    total_allocated = 0;
}

// Check if a potential pointer points to the payload of an allocated block
static GC_Block *get_block_from_ptr(void *ptr) {
    if (!ptr) return NULL;

    // Iterate through the Block List
    for (GC_Block *curr = head; curr != NULL; curr = curr->next) {
        void *start = curr->data;
        void *end_ptr = curr->data + curr->size;

        // Conservative check: pointer could be anywhere inside the block (interior pointer)
        if (ptr >= start && ptr < end_ptr) {
            return curr;
        }
    }
    return NULL;
}

// Recursive Marking function
static void mark_region(void *start, void *end_ptr) {
    if (start > end_ptr) {
        void *tmp = start;
        start = end_ptr;
        end_ptr = tmp;
    }

    // Align start pointer to avoid unaligned access (8 bytes on 64-bit systems)
    uintptr_t s = (uintptr_t)start;
    s &= ~(sizeof(void*) - 1);
    void **p = (void **)s;

    // Treat the region as a giant array of words
    while ((void *)p < end_ptr) {
        void *val = *p; // The "False Positive" Problem: conservative assumption
        GC_Block *block = get_block_from_ptr(val);

        // If it points to an allocated block and it's not marked yet
        if (block && !block->marked) {
            block->marked = true; // Mark as "Live"
            // Recursive Marking: check if this block contains pointers to other blocks
            mark_region(block->data, block->data + block->size);
        }
        p++; // Step through 8 bytes at a time
    }
}

void gc_collect(void) {
    if (!stack_bottom) return;

    // 1. Mark phase
    // Finding the Stack Top using intrinsic
    void *stack_top = __builtin_frame_address(0);

    // Root Scanning: scan the Stack
    mark_region(stack_top, stack_bottom);

    // Root Scanning: scan the Static Data Segment (data and bss)
    mark_region(&etext, &end);

    // 2. Sweep phase (The Cleanup)
    GC_Block **curr = &head;
    while (*curr != NULL) {
        GC_Block *entry = *curr;
        if (entry->marked) {
            // If marked: Unmark it for the next cycle and leave it alone
            entry->marked = false;
            curr = &entry->next;
        } else {
            // If not marked: Free the memory and remove it from the list
            *curr = entry->next;
            total_allocated -= entry->size;
            free(entry);
        }
    }

    // Dynamic threshold adjustment
    threshold = total_allocated * 2;
    if (threshold < 1024 * 1024) {
        threshold = 1024 * 1024;
    }
}

// The Allocation Function
void *gc_malloc(size_t size) {
    // Check if we need to trigger a Garbage Collection Cycle
    if (total_allocated + size > threshold) {
        gc_collect();
    }

    // Call the system malloc with enough space for the metadata header + data
    GC_Block *block = malloc(sizeof(GC_Block) + size);
    if (!block) return NULL;

    // Create the metadata header
    block->size = size;
    block->marked = false; // 0 for garbage/not marked
    block->next = head;

    // Add the block to the global "Allocated List"
    head = block;

    total_allocated += size;

    return block->data;
}

void gc_destroy(void) {
    GC_Block *curr = head;
    while (curr != NULL) {
        GC_Block *next = curr->next;
        free(curr);
        curr = next;
    }
    head = NULL;
    total_allocated = 0;
}
