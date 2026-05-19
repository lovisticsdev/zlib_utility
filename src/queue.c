#include <stdlib.h>
#include <string.h>
#include "queue.h"
#include "debug.h"

#define QUEUE_CAP 512

typedef struct {
    void* node;
    unsigned int priority;
    int min_symbol;  // Minimum symbol in subtree for tie-breaking
} item_t;

static item_t heap[QUEUE_CAP];
static size_t heap_size;

/**
 * Compare two items: returns true if a should come before b (has higher priority).
 * Primary: lower frequency wins
 * Secondary: lower min_symbol wins (lexicographical tie-breaking per instructor)
 * 
 * Instructor clarification: "Lexicographical priority should be preserved. 
 * AB should be treated as 'less frequent' than D."
 */
static inline int item_less_than(const item_t* a, const item_t* b) {
    if (a->priority != b->priority)
        return a->priority < b->priority;
    return a->min_symbol < b->min_symbol;
}

/**
 * Enqueues node with priority and min_symbol for tie-breaking.
 * Per instructor: "AB should be treated as 'less frequent' than D"
 * meaning lower min_symbol wins when frequencies are equal.
 */
void enqueue_with_symbol(void* node, unsigned int priority, int min_symbol) {
    if (heap_size >= QUEUE_CAP) {
        debug("queue has reached max size, exiting...");
        return;
    }
    size_t i = heap_size++;
    heap[i].node = node;
    heap[i].priority = priority;
    heap[i].min_symbol = min_symbol;
    
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        // If parent should come before child (or equal), we're done
        if (item_less_than(&heap[parent], &heap[i]) || 
            (heap[parent].priority == heap[i].priority && 
             heap[parent].min_symbol <= heap[i].min_symbol)) break;
        // Swap
        item_t tmp = heap[parent];
        heap[parent] = heap[i];
        heap[i] = tmp;
        i = parent;
    }
}

/**
 * Enqueues arbitrary pointer node with priority.
 * Uses min_symbol = 0 as default (for backward compatibility).
 */
void enqueue(void* node, unsigned int priority) {
    enqueue_with_symbol(node, priority, 0);
}

/**
 * Dequeues the item with highest priority (lowest frequency).
 * When frequencies tie, returns the item with smaller min_symbol.
 */
void* dequeue() {
    if (heap_size == 0) return NULL;
    void* out = heap[0].node;
    heap[0] = heap[--heap_size];
    size_t i = 0;
    
    for (;;) {
        size_t left = 2 * i + 1;
        size_t right = 2 * i + 2;
        size_t smallest = i;
        
        if (left < heap_size && item_less_than(&heap[left], &heap[smallest]))
            smallest = left;
        if (right < heap_size && item_less_than(&heap[right], &heap[smallest]))
            smallest = right;
        
        if (smallest == i) break;
        
        item_t tmp = heap[i];
        heap[i] = heap[smallest];
        heap[smallest] = tmp;
        i = smallest;
    }
    return out;
}

int queue_empty(void) {
    return heap_size == 0;
}

size_t queue_size(void) {
    return heap_size;
}

void queue_clear(void) {
    heap_size = 0;
}