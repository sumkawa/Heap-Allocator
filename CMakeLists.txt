cmake_minimum_required(VERSION 3.20)
project(heap_alloc LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest) # enables add_test()

# -----------------------
# GoogleTest
# -----------------------
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# -----------------------
# Options
# -----------------------
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(ENABLE_BENCH "Build benchmarks" OFF)

if (ENABLE_ASAN AND NOT MSVC)
  add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address)
endif()

# -----------------------
# Allocator implementations
# -----------------------
set(ALLOCATOR_IMPLS
  implicit_free_list
  explicit_free_list
  buddy
)

foreach(impl IN LISTS ALLOCATOR_IMPLS)
  add_library(alloc_${impl} STATIC
    allocators/${impl}/myalloc.c
  )
  target_include_directories(alloc_${impl} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
  )

  if (MSVC)
    target_compile_options(alloc_${impl} PRIVATE /W4)
  else()
    target_compile_options(alloc_${impl} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endforeach()

# -----------------------
# Test runner(s)
# -----------------------
# Build one executable per allocator impl, but all reuse the same test sources.
set(TEST_SOURCES
  tests/test_basic.cpp
  tests/test_coalesce.cpp
  tests/test_realloc.cpp
)

foreach(impl IN LISTS ALLOCATOR_IMPLS)
  add_executable(tests_${impl} ${TEST_SOURCES})
  target_link_libraries(tests_${impl} PRIVATE alloc_${impl} GTest::gtest_main)
  target_include_directories(tests_${impl} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

  if (MSVC)
    target_compile_options(tests_${impl} PRIVATE /W4)
  else()
    target_compile_options(tests_${impl} PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  # Register with ctest
  add_test(NAME ${impl}_correctness COMMAND tests_${impl})
endforeach()

# -----------------------
# Benchmarks
# -----------------------
if (ENABLE_BENCH)
  foreach(impl IN LISTS ALLOCATOR_IMPLS)
    add_executable(bench_${impl} bench/bench_alloc.cpp)
    target_link_libraries(bench_${impl} PRIVATE alloc_${impl})
    target_include_directories(bench_${impl} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

    add_test(NAME ${impl}_bench_smoke COMMAND bench_${impl} --smoke)
  endforeach()
endif()
