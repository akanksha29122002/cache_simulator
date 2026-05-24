#include <gtest/gtest.h>
#include "Cache.h"

using namespace cachesim;

// PROPERTY: In a single-line cache, every distinct block access evicts the previous block, yielding zero hit rate.
// SETUP: Size=64B, block=64B, assoc=1.
// ASSERT: Accessing A, B, A, B yields zero hits, 100% misses.
TEST(EdgeCases, T32SingleLineCache) {
    CacheConfig cfg{.size_kb = 1, .block_size = 1024, .associativity = 1}; // Single-line 1KB cache
    Cache cache(cfg);
    
    EXPECT_FALSE(cache.access(0x0, AccessType::READ).hit);
    EXPECT_FALSE(cache.access(0x1000, AccessType::READ).hit);
    EXPECT_FALSE(cache.access(0x0, AccessType::READ).hit);
    EXPECT_FALSE(cache.access(0x1000, AccessType::READ).hit);
    
    EXPECT_EQ(cache.getStats().hits, 0U);
    EXPECT_EQ(cache.getStats().misses, 4U);
    EXPECT_NEAR(cache.getStats().hitRate(), 0.0, 0.0001);
}

// PROPERTY: A trace with exactly 1 transaction must yield 1 cold miss, 0 hits, and 0.0 hit rate.
// SETUP: L1 cache. Access 0x1000.
// ASSERT: total=1, hits=0, misses=1, hitRate=0.0.
TEST(EdgeCases, T33SingleTransaction) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    
    cache.access(0x1000, AccessType::READ);
    
    auto s = cache.getStats();
    EXPECT_EQ(s.total_accesses, 1U);
    EXPECT_EQ(s.hits, 0U);
    EXPECT_EQ(s.misses, 1U);
    EXPECT_NEAR(s.hitRate(), 0.0, 0.0001);
}

// PROPERTY: Infinite repetitions of a single address block must approach a 100% hit rate.
// SETUP: Load once, hit 999 times.
// ASSERT: hit_rate == 0.999 (> 0.998).
TEST(EdgeCases, T34InfiniteRepeats) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    
    cache.access(0x1000, AccessType::READ); // Cold miss
    for (int i = 0; i < 999; ++i) {
        cache.access(0x1000, AccessType::READ); // Hits
    }
    
    auto s = cache.getStats();
    EXPECT_EQ(s.total_accesses, 1000U);
    EXPECT_EQ(s.hits, 999U);
    EXPECT_EQ(s.misses, 1U);
    EXPECT_GT(s.hitRate(), 0.998);
}

// PROPERTY: An empty trace must initialize all statistical registers to zero with no crashes.
// SETUP: L1 cache, no accesses.
// ASSERT: All stats counters are 0.
TEST(EdgeCases, T35EmptyTrace) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    
    auto s = cache.getStats();
    EXPECT_EQ(s.total_accesses, 0U);
    EXPECT_EQ(s.hits, 0U);
    EXPECT_EQ(s.misses, 0U);
    EXPECT_NEAR(s.hitRate(), 0.0, 0.0001);
}
