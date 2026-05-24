#include <gtest/gtest.h>
#include "Cache.h"
#include "TraceParser.h"
#include <iostream>
#include <iomanip>

using namespace cachesim;

namespace {
double run_regression_trace(const std::string& path, const CacheConfig& cfg) {
    Cache cache(cfg);
    auto accesses = TraceParser::parse(path);
    for (const auto& access : accesses) {
        cache.access(access.addr, access.type);
    }
    return cache.getStats().hitRate();
}
}

// PROPERTY: Validates cold misses limit workload, expected hit rate: 0.000.
// SETUP: size=32KB, block=64B, ways=4, LRU.
// ASSERT: EXPECT_NEAR(actual, 0.000, 0.001).
TEST(ReferenceTraces, T36ColdOnly) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    double rate = run_regression_trace("traces/cold_only.trace", cfg);
    
    if (std::abs(rate - 0.000) > 0.001) {
        std::cerr << "Expected: 0.000  Actual: " << std::fixed << std::setprecision(3) << rate 
                  << "  Delta: " << std::abs(rate - 0.000) << "  [FAIL]\n";
    }
    EXPECT_NEAR(rate, 0.000, 0.001);
}

// PROPERTY: Validates high warm-cache locality workload, expected hit rate: 0.900.
// SETUP: size=32KB, block=64B, ways=4, LRU.
// ASSERT: EXPECT_NEAR(actual, 0.900, 0.001).
TEST(ReferenceTraces, T37Perfect) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    double rate = run_regression_trace("traces/perfect.trace", cfg);
    
    if (std::abs(rate - 0.900) > 0.001) {
        std::cerr << "Expected: 0.900  Actual: " << std::fixed << std::setprecision(3) << rate 
                  << "  Delta: " << std::abs(rate - 0.900) << "  [FAIL]\n";
    }
    EXPECT_NEAR(rate, 0.900, 0.001);
}

// PROPERTY: Validates conflict thrashing on 2-way 8-set configurations, expected hit rate: 0.000.
// SETUP: size=1KB, block=64B, ways=2 (8 sets), LRU.
// ASSERT: EXPECT_NEAR(actual, 0.000, 0.001).
TEST(ReferenceTraces, T38Thrash2Way) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 2};
    double rate = run_regression_trace("traces/thrash_2way.trace", cfg);
    
    if (std::abs(rate - 0.000) > 0.001) {
        std::cerr << "Expected: 0.000  Actual: " << std::fixed << std::setprecision(3) << rate 
                  << "  Delta: " << std::abs(rate - 0.000) << "  [FAIL]\n";
    }
    EXPECT_NEAR(rate, 0.000, 0.001);
}

// PROPERTY: Validates linear sequential scan workload, expected hit rate: 0.000.
// SETUP: size=32KB, block=64B, ways=4, LRU.
// ASSERT: EXPECT_NEAR(actual, 0.000, 0.001).
TEST(ReferenceTraces, T39Sequential) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    double rate = run_regression_trace("traces/sequential.trace", cfg);
    
    if (std::abs(rate - 0.000) > 0.001) {
        std::cerr << "Expected: 0.000  Actual: " << std::fixed << std::setprecision(3) << rate 
                  << "  Delta: " << std::abs(rate - 0.000) << "  [FAIL]\n";
    }
    EXPECT_NEAR(rate, 0.000, 0.001);
}

// PROPERTY: Validates interleaved read/write workload, expected hit rate: 0.850.
// SETUP: size=32KB, block=64B, ways=4, LRU.
// ASSERT: EXPECT_NEAR(actual, 0.850, 0.001).
TEST(ReferenceTraces, T40MixedRW) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    double rate = run_regression_trace("traces/mixed_rw.trace", cfg);
    
    if (std::abs(rate - 0.850) > 0.001) {
        std::cerr << "Expected: 0.850  Actual: " << std::fixed << std::setprecision(3) << rate 
                  << "  Delta: " << std::abs(rate - 0.850) << "  [FAIL]\n";
    }
    EXPECT_NEAR(rate, 0.850, 0.001);
}

// PROPERTY: Validates complex compiler hot working set workload, expected hit rate: 0.920.
// SETUP: size=32KB, block=64B, ways=4, LRU.
// ASSERT: EXPECT_NEAR(actual, 0.920, 0.001).
TEST(ReferenceTraces, T41GccSynthetic) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    double rate = run_regression_trace("traces/gcc_synthetic.trace", cfg);
    
    if (std::abs(rate - 0.920) > 0.001) {
        std::cerr << "Expected: 0.920  Actual: " << std::fixed << std::setprecision(3) << rate 
                  << "  Delta: " << std::abs(rate - 0.920) << "  [FAIL]\n";
    }
    EXPECT_NEAR(rate, 0.920, 0.001);
}
