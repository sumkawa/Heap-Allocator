#include "alloc_api.h"
#include <stddef.h>
#include <stdint.h>

static uint8_t* g_heap_start = NULL;
static size_t g_heap_size = 0;

void myalloc_init(void* heap, size_t heap_size) {
    g_heap_start = (uint8_t*)heap;
    g_heap_size = heap_size;
    // TODO: Implement buddy allocator initialization
}

void* mymalloc(size_t size) {
    (void)size;
    // TODO: Implement buddy allocator malloc
    return NULL;
}

void myfree(void* p) {
    (void)p;
    // TODO: Implement buddy allocator free
}

void* myrealloc(void* p, size_t size) {
    (void)p;
    (void)size;
    // TODO: Implement buddy allocator realloc
    return NULL;
}

void myalloc_dump(void) {
    // TODO: Implement buddy allocator debug dump
}
