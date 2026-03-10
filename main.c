#include <stdio.h>
#include <stdlib.h>
#include "gc.h"

// Define some structures to demonstrate nested pointers
typedef struct Node {
    int value;
    struct Node *next;
} Node;

// Global pointer to demonstrate static scanning
Node *global_node = NULL;

void create_garbage() {
    // These nodes will be unreachable after this function returns
    Node *n1 = gc_malloc(sizeof(Node));
    Node *n2 = gc_malloc(sizeof(Node));
    if (n1 && n2) {
        n1->value = 1;
        n2->value = 2;
        n1->next = n2;
        n2->next = NULL;
        printf("Created garbage nodes %d and %d at %p and %p\n", n1->value, n2->value, (void*)n1, (void*)n2);
    }
}

Node* create_live_list() {
    // These nodes will be returned and kept alive on the stack/globals
    Node *n1 = gc_malloc(sizeof(Node));
    Node *n2 = gc_malloc(sizeof(Node));
    Node *n3 = gc_malloc(sizeof(Node));
    if (n1 && n2 && n3) {
        n1->value = 10;
        n2->value = 20;
        n3->value = 30;
        n1->next = n2;
        n2->next = n3;
        n3->next = NULL;
        printf("Created live nodes %d, %d, %d\n", n1->value, n2->value, n3->value);
    }
    return n1;
}

int main(void) {
    // Initialize the Garbage Collector
    int stack_var = 0;
    gc_init(&stack_var);

    printf("--- Garbage Collector Test ---\n\n");

    printf("Phase 1: Creating garbage...\n");
    create_garbage();

    printf("\nPhase 2: Forcing garbage collection...\n");
    gc_collect();
    printf("Collection complete. Garbage nodes should be freed.\n");

    printf("\nPhase 3: Creating live data (linked list)...\n");
    Node *list = create_live_list();

    printf("\nPhase 4: Setting a global variable...\n");
    global_node = gc_malloc(sizeof(Node));
    if (global_node) {
        global_node->value = 100;
        global_node->next = NULL;
        printf("Global node created with value %d at %p\n", global_node->value, (void*)global_node);
    }

    printf("\nPhase 5: Forcing another garbage collection...\n");
    gc_collect();
    printf("Collection complete. Live list and global node should still be accessible.\n");

    if (list) {
        printf("Live list still accessible: %d -> %d -> %d\n",
               list->value, list->next->value, list->next->next->value);
    }
    if (global_node) {
        printf("Global node still accessible: %d\n", global_node->value);
    }

    printf("\nPhase 6: Destroying the Garbage Collector...\n");
    gc_destroy();
    printf("All memory freed.\n");

    return 0;
}
