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
