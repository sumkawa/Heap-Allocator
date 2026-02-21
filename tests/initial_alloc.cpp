#include "alloc_api.h"
#include <array>
#include <cstddef>

int main() {
    std::array<std::byte, 1024> heap{};
    myalloc_init(heap.data(), heap.size());

    void* p = mymalloc(16);
    myfree(p);

    myalloc_dump();
}
