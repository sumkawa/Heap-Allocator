#include "alloc_api.h"
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>
#include <algorithm>

static constexpr size_t HEAP_SIZE = 1024 * 1024;  // 1 MB heap
static std::byte heap_mem[HEAP_SIZE];

struct BenchResult {
    const char* name;
    size_t iterations;
    double total_ms;
    double ops_per_sec;
    AllocMetrics metrics;
};

static double now_ms() {
    using namespace std::chrono;
    return duration<double, std::milli>(
        steady_clock::now().time_since_epoch()
    ).count();
}

static void reset_heap() {
    std::memset(heap_mem, 0, HEAP_SIZE);
    myalloc_init(heap_mem, HEAP_SIZE);
}

static void print_result(const BenchResult& r) {
    printf("\n--- %s ---\n", r.name);
    printf("Iterations:        %zu\n", r.iterations);
    printf("Total time:        %.2f ms\n", r.total_ms);
    printf("Ops/sec:           %.0f\n", r.ops_per_sec);
    printf("Malloc calls:      %zu\n", r.metrics.malloc_count);
    printf("Free calls:        %zu\n", r.metrics.free_count);
    printf("Failed allocs:     %zu\n", r.metrics.failed_allocs);
    printf("Peak bytes used:   %zu\n", r.metrics.total_bytes_allocated);
    printf("Free blocks:       %zu\n", r.metrics.current_free_blocks);
    printf("Largest free:      %zu\n", r.metrics.largest_free_block);
    printf("Fragmentation:     %.2f%%\n", r.metrics.fragmentation_ratio * 100.0);
}

BenchResult bench_sequential_alloc_free(size_t alloc_size, size_t count) {
    reset_heap();
    
    std::vector<void*> ptrs;
    ptrs.reserve(count);
    
    double start = now_ms();
    
    for (size_t i = 0; i < count; i++) {
        void* p = mymalloc(alloc_size);
        if (p) ptrs.push_back(p);
    }
    for (void* p : ptrs) {
        myfree(p);
    }
    
    double end = now_ms();
    AllocMetrics m = myalloc_get_metrics();
    
    return BenchResult{
        "Sequential Alloc/Free",
        count * 2,
        end - start,
        (count * 2) / ((end - start) / 1000.0),
        m
    };
}

BenchResult bench_random_alloc_free(size_t min_size, size_t max_size, size_t ops) {
    reset_heap();
    
    std::mt19937 rng(42);
    std::uniform_int_distribution<size_t> size_dist(min_size, max_size);
    std::uniform_int_distribution<int> op_dist(0, 1);
    
    std::vector<void*> ptrs;
    
    double start = now_ms();
    
    for (size_t i = 0; i < ops; i++) {
        if (ptrs.empty() || (op_dist(rng) == 0 && ptrs.size() < 1000)) {
            void* p = mymalloc(size_dist(rng));
            if (p) ptrs.push_back(p);
        } else {
            std::uniform_int_distribution<size_t> idx_dist(0, ptrs.size() - 1);
            size_t idx = idx_dist(rng);
            myfree(ptrs[idx]);
            ptrs.erase(ptrs.begin() + idx);
        }
    }
    
    for (void* p : ptrs) {
        myfree(p);
    }
    
    double end = now_ms();
    AllocMetrics m = myalloc_get_metrics();
    
    return BenchResult{
        "Random Alloc/Free",
        ops,
        end - start,
        ops / ((end - start) / 1000.0),
        m
    };
}

BenchResult bench_fragmentation_stress() {
    reset_heap();
    
    std::vector<void*> ptrs;
    
    double start = now_ms();
    
    for (int round = 0; round < 3; round++) {
        for (size_t s = 8; s <= 512; s *= 2) {
            for (int i = 0; i < 50; i++) {
                void* p = mymalloc(s);
                if (p) ptrs.push_back(p);
            }
        }
        
        for (size_t i = 0; i < ptrs.size(); i += 2) {
            myfree(ptrs[i]);
            ptrs[i] = nullptr;
        }
        
        ptrs.erase(std::remove(ptrs.begin(), ptrs.end(), nullptr), ptrs.end());
    }
    
    for (void* p : ptrs) {
        myfree(p);
    }
    
    double end = now_ms();
    AllocMetrics m = myalloc_get_metrics();
    
    return BenchResult{
        "Fragmentation Stress",
        3 * 6 * 50,
        end - start,
        (3 * 6 * 50) / ((end - start) / 1000.0),
        m
    };
}

BenchResult bench_realloc_pattern() {
    reset_heap();
    
    double start = now_ms();
    
    for (int i = 0; i < 100; i++) {
        void* p = mymalloc(16);
        for (size_t s = 32; s <= 4096; s *= 2) {
            void* np = myrealloc(p, s);
            if (np) p = np;
        }
        myfree(p);
    }
    
    double end = now_ms();
    AllocMetrics m = myalloc_get_metrics();
    
    return BenchResult{
        "Realloc Growing",
        100 * 8,
        end - start,
        (100 * 8) / ((end - start) / 1000.0),
        m
    };
}

BenchResult bench_small_allocs() {
    reset_heap();
    
    constexpr size_t COUNT = 10000;
    std::vector<void*> ptrs;
    ptrs.reserve(COUNT);
    
    double start = now_ms();
    
    for (size_t i = 0; i < COUNT; i++) {
        void* p = mymalloc(8 + (i % 64));
        if (p) ptrs.push_back(p);
    }
    
    for (void* p : ptrs) {
        myfree(p);
    }
    
    double end = now_ms();
    AllocMetrics m = myalloc_get_metrics();
    
    return BenchResult{
        "Small Allocs (8-72 bytes)",
        COUNT * 2,
        end - start,
        (COUNT * 2) / ((end - start) / 1000.0),
        m
    };
}

BenchResult bench_large_allocs() {
    reset_heap();
    
    constexpr size_t COUNT = 100;
    std::vector<void*> ptrs;
    
    double start = now_ms();
    
    for (size_t i = 0; i < COUNT; i++) {
        void* p = mymalloc(4096 + (i * 1024));
        if (p) ptrs.push_back(p);
    }
    
    for (void* p : ptrs) {
        myfree(p);
    }
    
    double end = now_ms();
    AllocMetrics m = myalloc_get_metrics();
    
    return BenchResult{
        "Large Allocs (4K-100K)",
        COUNT * 2,
        end - start,
        (COUNT * 2) / ((end - start) / 1000.0),
        m
    };
}

void run_benchmarks() {
    printf("=========================================\n");
    printf("       HEAP ALLOCATOR BENCHMARKS\n");
    printf("=========================================\n");
    printf("Heap size: %zu bytes (%zu KB)\n", HEAP_SIZE, HEAP_SIZE / 1024);
    
    std::vector<BenchResult> results;
    
    results.push_back(bench_sequential_alloc_free(64, 5000));
    results.push_back(bench_small_allocs());
    results.push_back(bench_large_allocs());
    results.push_back(bench_random_alloc_free(16, 512, 10000));
    results.push_back(bench_fragmentation_stress());
    results.push_back(bench_realloc_pattern());
    
    for (const auto& r : results) {
        print_result(r);
    }
    
    printf("\n=========================================\n");
    printf("               SUMMARY\n");
    printf("=========================================\n");
    printf("%-30s %12s %12s\n", "Benchmark", "Ops/sec", "Frag%%");
    printf("---------------------------------------------------------\n");
    for (const auto& r : results) {
        printf("%-30s %12.0f %11.2f%%\n", 
               r.name, r.ops_per_sec, r.metrics.fragmentation_ratio * 100.0);
    }
    printf("\n");
}

void run_smoke_test() {
    printf("Running smoke test...\n");
    reset_heap();
    
    void* p1 = mymalloc(64);
    void* p2 = mymalloc(128);
    void* p3 = mymalloc(256);
    
    if (!p1 || !p2 || !p3) {
        printf("FAIL: Basic allocation failed\n");
        exit(1);
    }
    
    myfree(p2);
    void* p4 = mymalloc(100);
    
    if (!p4) {
        printf("FAIL: Reuse of freed block failed\n");
        exit(1);
    }
    
    myfree(p1);
    myfree(p3);
    myfree(p4);
    
    AllocMetrics m = myalloc_get_metrics();
    if (m.total_bytes_allocated != 0) {
        printf("WARNING: Leaked %zu bytes\n", m.total_bytes_allocated);
    }
    
    printf("Smoke test PASSED\n");
}

void show_heap_visualization() {
    printf("\n=== HEAP VISUALIZATION DEMO ===\n");
    reset_heap();
    
    void* a = mymalloc(256);
    void* b = mymalloc(512);
    void* c = mymalloc(1024);
    void* d = mymalloc(128);
    
    printf("\nAfter 4 allocations (256, 512, 1024, 128):\n");
    myalloc_dump();
    
    myfree(b);
    printf("\nAfter freeing 512-byte block:\n");
    myalloc_dump();
    
    void* e = mymalloc(200);
    printf("\nAfter allocating 200 bytes (should use freed space):\n");
    myalloc_dump();
    
    myfree(a);
    myfree(c);
    myfree(d);
    myfree(e);
}

int main(int argc, char* argv[]) {
    bool smoke_only = false;
    bool show_viz = false;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--smoke") == 0) {
            smoke_only = true;
        }
        if (strcmp(argv[i], "--viz") == 0 || strcmp(argv[i], "--dump") == 0) {
            show_viz = true;
        }
    }
    
    if (smoke_only) {
        run_smoke_test();
        return 0;
    }
    
    if (show_viz) {
        show_heap_visualization();
        return 0;
    }
    
    run_benchmarks();
    return 0;
}
