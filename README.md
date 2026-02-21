# Heap-Allocator

Building my own heap allocator, with different versions, benchmarking, and efficiency testing.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Run all correctness tests for all allocators
ctest --test-dir build --output-on-failure

# Run one allocator's tests
./build/tests_buddy

# Run a benchmark
./build/bench_buddy

# Run a build
cmake --build build 2>&1

cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

To run specific tests:

```
./build/tests_explicit_free_list
./build/tests_implicit_free_list
./build/tests_buddy
```
