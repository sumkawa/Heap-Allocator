#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
void myalloc_init(void* heap, size_t heap_size);
void* mymalloc(size_t n);
void* myrealloc(void* p, size_t n);
void  myfree(void* p);

// optional debug hook (no-op allowed)
void  myalloc_dump(void);

// typedef is used to create a new name or alias for existing data type
// provides synonym for existing one
// without it we'd have to say struct BlockHeader everytime
typedef struct BlockHeader {
    // status: we know each address is a multiple of 2^3, so bottom 3 bits are zeros
    // we can therefore use bottom 3 bits to store free status
    size_t status;
    // ext and prev pointer, allow pointers to self
    // ext and prev pointer, allow pointers to self
    struct BlockHeader* next;
    struct BlockHeader* prev;
} BlockHeader;

#ifdef __cplusplus
}
#endif
