#include "alloc_api.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define BOTTOM_THREE_BITS 0x7u

// static in this context means that these are private to only this file
static uint8_t* g_heap_start = NULL;
static size_t g_heap_size = 0;

// free list
static BlockHeader* free_list = NULL;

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
Sets up the heap as a simple array of heap size
*/
void myalloc_init(void* heap, size_t heap_size) {
    g_heap_start = (uint8_t*)heap;
    g_heap_size = heap_size;

    free_list = (BlockHeader*)g_heap_start;
    free_list->next = NULL;
    free_list->prev = NULL;

    // Block size should include the header; also keep it aligned.
    size_t aligned = heap_size & ~(size_t)BOTTOM_THREE_BITS;

    // If bit0==1 means "free", set it.
    free_list->status = aligned | 1ull;
}

/*
Allocates size bytes, and returns pointer to allocated memory

Allocate by using best fit block, headers will contain info.

Also need to setup header struct
*/
void* mymalloc(size_t size) {
    // need to keep track of best size and best fitting block so far
    BlockHeader* best_fit_block = NULL;
    size_t best_size = (size_t)-1;
    BlockHeader* curr = free_list;

    // round up to multiple of 8
    size_t need = (size + sizeof(BlockHeader) + 7) & ~(size_t)BOTTOM_THREE_BITS;

    // walk through free list; invariant is that all these are free
    while (curr != NULL) {
        size_t curr_status = curr->status;
        // skip if not free
        if ((curr_status & 1ull) == 0) { curr = curr->next; continue; }
        // // get whether this is available
        // size_t available = curr_status & 1u;

        // get available space AKA upper 61 bits
        size_t available_space = curr_status & ~7;


        if (available_space >= need && (available_space < best_size || best_fit_block == NULL)) {
            best_size = available_space;
            best_fit_block = curr;
        }
        curr = curr->next;
    }

    // see if we actually have a candidate block to allocate
    if (best_fit_block == NULL) {
        return NULL;
    }
    // remove block from free list
    remove_from_free_list(best_fit_block);
    best_fit_block->status = need & ~(size_t)BOTTOM_THREE_BITS;

    // SPLIT THE BLOCK
    size_t remainder = best_size - need;

    // only split if there's space available
    if (remainder >= sizeof(BlockHeader) + 8) {
        BlockHeader* new_block = (BlockHeader *)((uint8_t*)best_fit_block + need);
        // Set block status bit as free
        new_block->status = remainder | 1ull;
        // Insert into linked list
        new_block->prev = NULL;

        // check to make sure free_list is not NULL before dereferencing
        new_block->next = free_list;
        if (free_list) free_list->prev = new_block;
        free_list = new_block;
    } else {
        // give whole block
        best_fit_block->status = (best_size & ~(size_t)BOTTOM_THREE_BITS); // ensure flags cleared
    }

    // pointer arithmetic on BlockHeader* scales by sizeof(BlockHeader) already
    return (void *)((uint8_t*)best_fit_block + sizeof(BlockHeader));
}

void myfree(void* p) {
    if (!p) return;

    // go back to block header
    BlockHeader* block = (BlockHeader*)((uint8_t*)p - sizeof(BlockHeader));
    size_t s = block->status;
    // already free, so s & 1u will be 1
    if (s & 1u) {
        return;
    }
    // Set block status bit as free
    block->status |= 1ull;
    // Insert into linked list
    block->prev = NULL;

    // check to make sure free_list is not NULL before dereferencing
    block->next = free_list;
    if (free_list) free_list->prev = block;
    free_list = block;

    // check if blocks to right are free ((uint8_t*)best_fit_block + sizeof(BlockHeader));
    size_t block_size = block->status & ~(size_t)BOTTOM_THREE_BITS;
    BlockHeader* next_block = (BlockHeader*)((uint8_t*)block + block_size);
    while ((uint8_t*)next_block < (g_heap_start + g_heap_size) && next_block->status & 1u) {
        size_t next_size = next_block->status & ~(size_t)BOTTOM_THREE_BITS;
        remove_from_free_list(next_block);

        // merge sizes, keep free bit set
        block_size += next_size;
        block->status = block_size | 1ull;

        next_block = (BlockHeader*)((uint8_t*)block + block_size);
    }
}

void* myrealloc(void* p, size_t size) {
    if (!p) return mymalloc(size);
    if (size == 0) { myfree(p); return NULL; }

    BlockHeader* block = (BlockHeader*)((uint8_t*)p - sizeof(BlockHeader));
    size_t s = block->status;

    // if bit0==1 means free:
    if (s & 1ull) return NULL; // realloc on a free block is invalid

    size_t old_block_size = s & ~7ull;
    size_t old_payload = old_block_size - sizeof(BlockHeader);

    if (size <= old_payload) return p;

    void* np = mymalloc(size);
    if (!np) return NULL;

    size_t to_copy = old_payload < size ? old_payload : size;
    memcpy(np, p, to_copy);
    myfree(p);

    return np;
}

void myalloc_dump(void) {

}
