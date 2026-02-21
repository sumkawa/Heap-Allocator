#include <gtest/gtest.h>
#include "alloc_api.h"
#include <array>
#include <cstddef>

class CoalesceTest : public ::testing::Test {
protected:
    static constexpr size_t HEAP_SIZE = 4096;
    std::array<std::byte, HEAP_SIZE> heap{};

    void SetUp() override {
        heap.fill(std::byte{0});
        myalloc_init(heap.data(), heap.size());
    }
};

TEST_F(CoalesceTest, FreeAdjacentBlocksCoalesce) {
    void* p1 = mymalloc(64);
    void* p2 = mymalloc(64);
    void* p3 = mymalloc(64);

    ASSERT_NE(p1, nullptr);
    ASSERT_NE(p2, nullptr);
    ASSERT_NE(p3, nullptr);

    myfree(p1);
    myfree(p2);
    myfree(p3);

    // After freeing all three adjacent blocks, we should be able to allocate
    // a larger block if coalescing works properly
    // TODO: Add more specific coalescing verification once implemented
}
