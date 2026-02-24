#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "alloc_api.h"
#include <array>
#include <cstddef>
#include <map>

int main(int argc, char *argv[])
{
    static constexpr size_t HEAP_SIZE = 4096;
    std::array<std::byte, HEAP_SIZE> heap{};

    return 0;
}
