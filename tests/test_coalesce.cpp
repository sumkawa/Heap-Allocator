#include <gtest/gtest.h>
#include "alloc_api.h"
#include <array>
#include <cstddef>
#include <vector>

class CoalesceTest : public ::testing::Test {
protected:
    static constexpr size_t HEAP_SIZE = 4096;
    std::array<std::byte, HEAP_SIZE> heap{};

    void SetUp() override {
        heap.fill(std::byte{0});
        myalloc_init(heap.data(), heap.size());
    }
};

TEST_F(CoalesceTest, CoalesceRequiredRight) {
    // Two adjacent blocks we want to coalesce.
    void* a = mymalloc(512);
    void* b = mymalloc(512);
    ASSERT_NE(a, nullptr);
    ASSERT_NE(b, nullptr);

    // Fill up the remaining heap so that an 800-byte allocation is impossible
    // unless a and b are freed+coalesced.
    std::vector<void*> fillers;

    // Keep allocating chunks to consume the wilderness / any big remainder.
    // Size doesn't matter too much; 256 is usually safe.
    while (true) {
        void* p = mymalloc(256);
        if (!p) break;
        fillers.push_back(p);
    }

    // Now verify that 800 cannot be satisfied from "some other big free block".
    void* pre = mymalloc(800);
    ASSERT_EQ(pre, nullptr);

    // Free adjacent blocks; coalescing should create a chunk big enough for 800.
    myfree(b);
    myfree(a);

    void* t = mymalloc(800);

    myalloc_dump();

    ASSERT_NE(t, nullptr);



    myfree(t);

    // Cleanup fillers
    for (void* p : fillers) myfree(p);
}

TEST_F(CoalesceTest, CoalesceRequiredLeft) {
    // Two adjacent blocks we want to coalesce.
    void* a = mymalloc(512);
    void* b = mymalloc(512);
    ASSERT_NE(a, nullptr);
    ASSERT_NE(b, nullptr);

    // Fill up the remaining heap so that an 800-byte allocation is impossible
    // unless a and b are freed+coalesced.
    std::vector<void*> fillers;

    // Keep allocating chunks to consume the wilderness / any big remainder.
    // Size doesn't matter too much; 256 is usually safe.
    while (true) {
        void* p = mymalloc(256);
        if (!p) break;
        fillers.push_back(p);
    }

    // Now verify that 800 cannot be satisfied from "some other big free block".
    void* pre = mymalloc(800);
    ASSERT_EQ(pre, nullptr);

    // Free adjacent blocks; coalescing should create a chunk big enough for 800.
    myfree(a);
    myfree(b);

    void* t = mymalloc(800);

    myalloc_dump();

    ASSERT_NE(t, nullptr);



    myfree(t);

    // Cleanup fillers
    for (void* p : fillers) myfree(p);
}
