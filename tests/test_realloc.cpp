#include <gtest/gtest.h>
#include "alloc_api.h"
#include <array>
#include <cstddef>
#include <cstring>

class ReallocTest : public ::testing::Test {
protected:
    static constexpr size_t HEAP_SIZE = 4096;
    std::array<std::byte, HEAP_SIZE> heap{};

    void SetUp() override {
        heap.fill(std::byte{0});
        myalloc_init(heap.data(), heap.size());
    }
};

TEST_F(ReallocTest, ReallocNullActsLikeMalloc) {
    void* p = myrealloc(nullptr, 64);
    ASSERT_NE(p, nullptr);
    myfree(p);
}

TEST_F(ReallocTest, ReallocZeroSizeActsLikeFree) {
    void* p = mymalloc(64);
    ASSERT_NE(p, nullptr);

    void* result = myrealloc(p, 0);
    EXPECT_EQ(result, nullptr);
}

TEST_F(ReallocTest, ReallocPreservesData) {
    constexpr size_t INITIAL_SIZE = 32;
    constexpr size_t NEW_SIZE = 64;

    void* p = mymalloc(INITIAL_SIZE);
    ASSERT_NE(p, nullptr);

    std::memset(p, 0xAB, INITIAL_SIZE);

    void* np = myrealloc(p, NEW_SIZE);
    ASSERT_NE(np, nullptr);

    unsigned char* bytes = static_cast<unsigned char*>(np);
    for (size_t i = 0; i < INITIAL_SIZE; ++i) {
        EXPECT_EQ(bytes[i], 0xAB) << "Data not preserved at index " << i;
    }

    myfree(np);
}

TEST_F(ReallocTest, ReallocSmallerSizeSucceeds) {
    void* p = mymalloc(128);
    ASSERT_NE(p, nullptr);

    void* np = myrealloc(p, 32);
    ASSERT_NE(np, nullptr);

    myfree(np);
}
