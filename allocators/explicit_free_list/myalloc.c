#include "alloc_api.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>

#define BOTTOM_THREE_BITS 0x7u
#define FREE_BIT 0x1u

// static in this context means that these are private to only this file
static uint8_t* g_heap_start = NULL;
static size_t g_heap_size = 0;

// Free list head
static BlockHeader* free_list = NULL;

// Metrics tracking
static size_t s_total_bytes_allocated = 0;
static size_t s_user_bytes_allocated = 0;
static size_t s_bytes_requested = 0;
static size_t s_bytes_freed = 0;
static size_t s_malloc_count = 0;
static size_t s_free_count = 0;
static size_t s_realloc_count = 0;
static size_t s_failed_allocs = 0;

//
// HELPER METHODS
//
/*
Remove given block from free list
*/
void remove_from_free_list(BlockHeader* block) {
    BlockHeader* prev = block->prev;
    BlockHeader* next = block->next;
    // first element in linked list
    if (prev == NULL) {
        free_list = next;
    } else {
        prev->next = next;
    }
    if (next != NULL) next->prev = prev;

    // then set block pointers to null
    block->next = NULL;
    block->prev = NULL;
}

/*
Get next block pointer
*/
BlockHeader* get_next_block(BlockHeader* block) {
    size_t block_size = block->status & ~(size_t)BOTTOM_THREE_BITS;
    return (BlockHeader*)((uint8_t*)block + block_size);
}

/*
Get block size
*/
size_t get_block_size(BlockHeader* block) {
    return block->status & ~(size_t)BOTTOM_THREE_BITS;
}

/*
Set block status as free (preserves size, sets free bit)
*/
void set_block_free(BlockHeader* block, size_t size) {
    block->status = (size & ~(size_t)BOTTOM_THREE_BITS) | FREE_BIT;
}

/*
Initialize heap with given memory region.
*/
void myalloc_init(void* heap, size_t heap_size) {
    g_heap_start = (uint8_t*)heap;
    g_heap_size = heap_size;

    // Reset metrics
    s_total_bytes_allocated = 0;
    s_user_bytes_allocated = 0;
    s_bytes_requested = 0;
    s_bytes_freed = 0;
    s_malloc_count = 0;
    s_free_count = 0;
    s_realloc_count = 0;
    s_failed_allocs = 0;

    // Initialize free list with one big block spanning the heap
    free_list = (BlockHeader*)g_heap_start;
    free_list->next = NULL;
    free_list->prev = NULL;

    // Block size aligned to 8 bytes, with free bit set
    size_t aligned = heap_size & ~(size_t)BOTTOM_THREE_BITS;
    free_list->status = aligned | FREE_BIT;
}

//
// MAIN METHODS
//
/*
Allocates size bytes, and returns pointer to allocated memory

Allocate by using best fit block, headers will contain info.

Also need to setup header struct
*/
void* mymalloc(size_t size) {
    if (size == 0) {
        return NULL;
    }
    
    s_malloc_count++;
    s_bytes_requested += size;
    
    // Find best fit block
    BlockHeader* best_fit_block = NULL;
    size_t best_size = (size_t)-1;
    BlockHeader* curr = free_list;

    // round up to multiple of 8, and INCLUDE size of header required
    size_t need = (size + sizeof(BlockHeader) + 7) & ~(size_t)BOTTOM_THREE_BITS;

    // walk through free list; invariant is that all these are free
    while (curr != NULL) {
        size_t curr_status = curr->status;
        
        // Skip if somehow not free (defensive check)
        if ((curr_status & FREE_BIT) == 0) { 
            curr = curr->next; 
            continue; 
        }

        size_t available_space = curr_status & ~(size_t)BOTTOM_THREE_BITS;

        if (available_space >= need && available_space < best_size) {
            best_size = available_space;
            best_fit_block = curr;
        }
        curr = curr->next;
    }

    // No suitable block found
    if (best_fit_block == NULL) {
        s_failed_allocs++;
        return NULL;
    }
    
    // Remove block from free list
    remove_from_free_list(best_fit_block);
    
    // Split the block if remainder is large enough
    size_t remainder = best_size - need;
    size_t allocated_size;

    if (remainder >= sizeof(BlockHeader) + 8) {
        BlockHeader* new_block = (BlockHeader *)((uint8_t*)best_fit_block + need);
        new_block->status = remainder | FREE_BIT;
        new_block->prev = NULL;
        new_block->next = free_list;
        if (free_list) free_list->prev = new_block;
        free_list = new_block;
        
        allocated_size = need;
    } else {
        // Give whole block (no split)
        allocated_size = best_size;
    }
    
    // Mark block as allocated (clear free bit)
    best_fit_block->status = allocated_size & ~(size_t)BOTTOM_THREE_BITS;
    
    // Update metrics
    s_total_bytes_allocated += allocated_size;
    s_user_bytes_allocated += size;

    return (void *)((uint8_t*)best_fit_block + sizeof(BlockHeader));
}

void myfree(void* p) {
    if (!p) return;

    // go back to block header
    BlockHeader* block = (BlockHeader*)((uint8_t*)p - sizeof(BlockHeader));
    size_t s = block->status;
    
    // already free, so s & 1u will be 1
    if (s & FREE_BIT) {
        return;
    }
    
    s_free_count++;
    size_t block_size = get_block_size(block);
    s_bytes_freed += block_size - sizeof(BlockHeader);
    s_total_bytes_allocated -= block_size;
    s_user_bytes_allocated -= (block_size - sizeof(BlockHeader));
    
    // Set block status bit as free
    block->status |= FREE_BIT;
    
    // Insert into linked list at head
    block->prev = NULL;

    // check to make sure free_list is not NULL before dereferencing
    block->next = free_list;
    if (free_list) free_list->prev = block;
    free_list = block;

    // Coalesce with adjacent free blocks to the right
    BlockHeader* next_block = get_next_block(block);

    while ((uint8_t*)next_block < (g_heap_start + g_heap_size) && (next_block->status & FREE_BIT)) {
        size_t next_size = get_block_size(next_block);
        remove_from_free_list(next_block);

        // merge sizes, keep free bit set
        block_size += next_size;
        set_block_free(block, block_size);

        next_block = get_next_block(block);
    }
}

void* myrealloc(void* p, size_t size) {
    if (!p) return mymalloc(size);
    if (size == 0) { myfree(p); return NULL; }

    s_realloc_count++;
    
    BlockHeader* block = (BlockHeader*)((uint8_t*)p - sizeof(BlockHeader));

    // realloc on a free block is invalid
    if (block->status & FREE_BIT) return NULL;

    size_t old_block_size = get_block_size(block);
    size_t old_payload = old_block_size - sizeof(BlockHeader);

    // Already big enough
    if (size <= old_payload) return p;

    void* np = mymalloc(size);
    if (!np) return NULL;

    size_t to_copy = old_payload < size ? old_payload : size;
    memcpy(np, p, to_copy);
    myfree(p);

    return np;
}

/*
Reset all metrics counters (useful between benchmark runs).
*/
void myalloc_reset_metrics(void) {
    s_total_bytes_allocated = 0;
    s_user_bytes_allocated = 0;
    s_bytes_requested = 0;
    s_bytes_freed = 0;
    s_malloc_count = 0;
    s_free_count = 0;
    s_realloc_count = 0;
    s_failed_allocs = 0;
}

/*
Count free blocks and find largest free block.
*/
static void count_free_list_stats(size_t* count, size_t* largest) {
    *count = 0;
    *largest = 0;
    BlockHeader* curr = free_list;
    while (curr != NULL) {
        (*count)++;
        size_t sz = get_block_size(curr);
        if (sz > *largest) *largest = sz;
        curr = curr->next;
    }
}

/*
Get current allocator metrics.
*/
AllocMetrics myalloc_get_metrics(void) {
    AllocMetrics m;
    m.total_bytes_allocated = s_total_bytes_allocated;
    m.user_bytes_allocated = s_user_bytes_allocated;
    m.bytes_requested = s_bytes_requested;
    m.bytes_freed = s_bytes_freed;
    m.malloc_count = s_malloc_count;
    m.free_count = s_free_count;
    m.realloc_count = s_realloc_count;
    m.failed_allocs = s_failed_allocs;
    m.heap_size = g_heap_size;
    
    count_free_list_stats(&m.current_free_blocks, &m.largest_free_block);
    
    // Fragmentation ratio: overhead / total allocated
    // (how much extra we used beyond what user requested)
    if (s_user_bytes_allocated > 0) {
        m.fragmentation_ratio = (double)(s_total_bytes_allocated - s_user_bytes_allocated) 
                               / (double)s_total_bytes_allocated;
    } else {
        m.fragmentation_ratio = 0.0;
    }
    
    return m;
}

/*
Print visual representation of heap layout.
Shows each block with its status (A=allocated, F=free) and size.
*/
void myalloc_dump(void) {
    printf("\n");
    printf("=== HEAP DUMP ===\n");
    printf("Heap: %p - %p (size: %zu bytes)\n", 
           (void*)g_heap_start, 
           (void*)(g_heap_start + g_heap_size), 
           g_heap_size);
    printf("\n");
    
    // Walk through heap linearly (not free list)
    printf("Block Layout:\n");
    printf("%-6s %-18s %-10s %-8s %-10s\n", 
           "Index", "Address", "Size", "Status", "Payload");
    printf("--------------------------------------------------------------\n");
    
    uint8_t* ptr = g_heap_start;
    size_t aligned_size = g_heap_size & ~(size_t)BOTTOM_THREE_BITS;
    int block_index = 0;
    
    while (ptr < g_heap_start + aligned_size) {
        BlockHeader* block = (BlockHeader*)ptr;
        size_t block_size = get_block_size(block);
        int is_free = (block->status & FREE_BIT) ? 1 : 0;
        size_t payload = block_size - sizeof(BlockHeader);
        
        if (block_size == 0) {
            printf("ERROR: Zero-size block at %p\n", (void*)ptr);
            break;
        }
        
        printf("%-6d %p %-10zu %-8s %-10zu\n",
               block_index,
               (void*)block,
               block_size,
               is_free ? "[FREE]" : "[USED]",
               payload);
        
        ptr += block_size;
        block_index++;
    }
    
    printf("\n");
    
    // Visual bar representation
    printf("Visual (each char ~%zu bytes):\n[", g_heap_size / 64 > 0 ? g_heap_size / 64 : 1);
    
    ptr = g_heap_start;
    size_t chars_printed = 0;
    size_t bytes_per_char = g_heap_size / 64;
    if (bytes_per_char == 0) bytes_per_char = 1;
    
    while (ptr < g_heap_start + aligned_size && chars_printed < 64) {
        BlockHeader* block = (BlockHeader*)ptr;
        size_t block_size = get_block_size(block);
        int is_free = (block->status & FREE_BIT) ? 1 : 0;
        
        if (block_size == 0) break;
        
        size_t chars_for_block = (block_size + bytes_per_char - 1) / bytes_per_char;
        if (chars_for_block == 0) chars_for_block = 1;
        
        char c = is_free ? '.' : '#';
        for (size_t i = 0; i < chars_for_block && chars_printed < 64; i++) {
            printf("%c", c);
            chars_printed++;
        }
        
        ptr += block_size;
    }
    printf("]\n");
    printf("Legend: # = allocated, . = free\n\n");
    
    // Print metrics summary
    AllocMetrics m = myalloc_get_metrics();
    printf("=== METRICS ===\n");
    printf("Malloc calls:       %zu\n", m.malloc_count);
    printf("Free calls:         %zu\n", m.free_count);
    printf("Realloc calls:      %zu\n", m.realloc_count);
    printf("Failed allocs:      %zu\n", m.failed_allocs);
    printf("Bytes requested:    %zu\n", m.bytes_requested);
    printf("Bytes freed:        %zu\n", m.bytes_freed);
    printf("User bytes used:    %zu\n", m.user_bytes_allocated);
    printf("Total bytes used:   %zu (includes headers)\n", m.total_bytes_allocated);
    printf("Free blocks:        %zu\n", m.current_free_blocks);
    printf("Largest free:       %zu bytes\n", m.largest_free_block);
    printf("Fragmentation:      %.2f%%\n", m.fragmentation_ratio * 100.0);
    printf("Heap utilization:   %.2f%%\n", 
           g_heap_size > 0 ? (double)m.total_bytes_allocated / g_heap_size * 100.0 : 0.0);
    printf("================\n\n");
}
