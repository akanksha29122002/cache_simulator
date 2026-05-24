#include <gtest/gtest.h>
#include "Cache.h"

using namespace cachesim;

// PROPERTY: First access to an address block in the entire simulation must be classified as COLD.
// SETUP: 32KB cache.
// ASSERT: access(0x1000) yields miss_type=COLD.
TEST(MissClassification, T20ColdMiss) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    
    auto res = cache.access(0x1000, AccessType::READ);
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.miss_type, MissType::COLD);
}

// PROPERTY: Re-accessing an evicted block when the cache had empty space elsewhere must be classified as CONFLICT.
// SETUP: 1KB Cache block=64B direct-mapped (16 sets).
//        Fill Set 0, evict, re-access.
// ASSERT: Re-accessing yields CONFLICT miss.
TEST(MissClassification, T21ConflictMiss) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 1};
    Cache cache(cfg); // Cache is NOT completely full (only Set 0 occupied)
    
    cache.access(0x0, AccessType::READ);   // A loaded (COLD)
    cache.access(0x400, AccessType::READ); // B loaded, evicts A (COLD)
    
    auto res = cache.access(0x0, AccessType::READ); // A re-accessed
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.miss_type, MissType::CONFLICT);
}

// PROPERTY: Re-accessing an evicted block when the cache is globally full must be classified as CAPACITY.
// SETUP: Single-line cache (size=block=64B, ways=1).
//        Fill cache, access new address, re-access old address.
// ASSERT: Re-accessing yields CAPACITY miss.
TEST(MissClassification, T22CapacityMiss) {
    CacheConfig cfg{.size_kb = 1, .block_size = 1024, .associativity = 1}; // 1 line cache
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // A (COLD) - Cache is now full
    cache.access(0x1000, AccessType::READ); // B (COLD) - Evicts A
    
    auto res = cache.access(0x0, AccessType::READ); // A re-accessed (Cache full)
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.miss_type, MissType::CAPACITY);
}

// PROPERTY: Once a block is classified as COLD, subsequent misses on it must NOT be COLD.
// SETUP: Direct-mapped cache.
// ASSERT: After eviction and re-access, miss type is CONFLICT.
TEST(MissClassification, T23ColdNotRepeated) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 1};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // COLD
    cache.access(0x400, AccessType::READ); // COLD, evicts 0x0
    
    auto res1 = cache.access(0x0, AccessType::READ); // CONFLICT
    EXPECT_EQ(res1.miss_type, MissType::CONFLICT);
    
    cache.access(0x400, AccessType::READ); // COLD/CONFLICT evicts 0x0
    auto res2 = cache.access(0x0, AccessType::READ); // CONFLICT again
    EXPECT_EQ(res2.miss_type, MissType::CONFLICT);
}

// PROPERTY: Interleaved hits do not alter Hill's 3C classifications.
// SETUP: A (cold miss) -> A (hit) -> B (evicts A) -> A (re-access).
// ASSERT: Final re-access of A yields CONFLICT miss.
TEST(MissClassification, T24HitInterleaved) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 1};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // COLD
    cache.access(0x0, AccessType::READ);   // HIT
    cache.access(0x400, AccessType::READ); // COLD, evicts 0x0
    
    auto res = cache.access(0x0, AccessType::READ);
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.miss_type, MissType::CONFLICT);
}
