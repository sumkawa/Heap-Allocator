#include <gtest/gtest.h>
#include "alloc_api.h"
#include <array>
#include <cstddef>

class AllocatorTest : public ::testing::Test {
protected:
    static constexpr size_t HEAP_SIZE = 4096;
    std::array<std::byte, HEAP_SIZE> heap{};

    void SetUp() override {
        heap.fill(std::byte{0});
        myalloc_init(heap.data(), heap.size());
    }
};

TEST_F(AllocatorTest, MallocReturnsNonNull) {
    void* p = mymalloc(16);
    ASSERT_NE(p, nullptr);
    myfree(p);
}

TEST_F(AllocatorTest, MallocReturnsAlignedPointer) {
    void* p = mymalloc(1);
    ASSERT_NE(p, nullptr);
    EXPECT_EQ(reinterpret_cast<uintptr_t>(p) % 8, 0u);
    myfree(p);
}

TEST_F(AllocatorTest, MultipleMallocSucceeds) {
    void* p1 = mymalloc(32);
    void* p2 = mymalloc(64);
    void* p3 = mymalloc(128);

    ASSERT_NE(p1, nullptr);
    ASSERT_NE(p2, nullptr);
    ASSERT_NE(p3, nullptr);

    EXPECT_NE(p1, p2);
    EXPECT_NE(p2, p3);
    EXPECT_NE(p1, p3);

    myfree(p1);
    myfree(p2);
    myfree(p3);
}

TEST_F(AllocatorTest, MallocZeroSizeReturnsNullOrValid) {
    void* p = mymalloc(0);
    if (p != nullptr) {
        myfree(p);
    }
}

TEST_F(AllocatorTest, FreeAndReallocate) {
    void* p1 = mymalloc(64);
    ASSERT_NE(p1, nullptr);
    myfree(p1);

    void* p2 = mymalloc(64);
    ASSERT_NE(p2, nullptr);
    myfree(p2);
}

TEST_F(AllocatorTest, MallocExhaustsHeap) {
    void* p = mymalloc(HEAP_SIZE * 2);
    EXPECT_EQ(p, nullptr);
}
