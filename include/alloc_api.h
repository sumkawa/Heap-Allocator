#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void myalloc_init(void* heap, size_t heap_size);
void* mymalloc(size_t n);
void* myrealloc(void* p, size_t n);
void  myfree(void* p);

// Debug and visualization
void  myalloc_dump(void);

// Metrics structure for benchmarking and analysis
typedef struct AllocMetrics {
    size_t total_bytes_allocated;   // total bytes used (including headers)
    size_t user_bytes_allocated;    // bytes actually usable by user
    size_t bytes_requested;         // cumulative bytes requested via malloc
    size_t bytes_freed;             // cumulative bytes freed
    size_t malloc_count;            // number of malloc calls
    size_t free_count;              // number of free calls
    size_t realloc_count;           // number of realloc calls
    size_t failed_allocs;           // number of failed allocations
    size_t current_free_blocks;     // number of blocks in free list
    size_t largest_free_block;      // size of largest free block
    size_t heap_size;               // total heap size
    double fragmentation_ratio;     // internal fragmentation metric
} AllocMetrics;

// Get current allocator metrics
AllocMetrics myalloc_get_metrics(void);

// Reset metrics (useful between benchmark runs)
void myalloc_reset_metrics(void);

// Block header for explicit free list
typedef struct BlockHeader {
    // status: bottom 3 bits encode flags (bit 0 = free)
    // upper bits encode block size (always 8-byte aligned)
    size_t status;
    struct BlockHeader* next;
    struct BlockHeader* prev;
} BlockHeader;

#ifdef __cplusplus
}
#endif
