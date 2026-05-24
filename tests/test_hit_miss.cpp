#include <gtest/gtest.h>
#include "Cache.h"

using namespace cachesim;

// PROPERTY: First-ever reference to an address must result in a cache miss.
// SETUP: Cache L1 size=32KB, block=64B, assoc=4.
// ASSERT: access(0x1000) returns hit=false.
TEST(HitMiss, T06ColdMiss) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    auto res = cache.access(0x1000, AccessType::READ);
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.miss_type, MissType::COLD);
}

// PROPERTY: Re-accessing a previously cached line without intervening evictions must hit.
// SETUP: Cache L1. First access 0x1000.
// ASSERT: Second access to 0x1000 returns hit=true.
TEST(HitMiss, T07HitOnReuse) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    cache.access(0x1000, AccessType::READ);
    auto res = cache.access(0x1000, AccessType::READ);
    EXPECT_TRUE(res.hit);
}

// PROPERTY: Re-accessing a block after it has been evicted from the cache must miss.
// SETUP: 1KB Cache block=64B direct-mapped (16 sets).
//        Line 0x0 maps to Set 0. Line 0x400 also maps to Set 0 (evicts 0x0).
// ASSERT: Third access to 0x0 returns hit=false (evicted by 0x400).
TEST(HitMiss, T08EvictThenReAccess) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 1};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);    // cold miss
    cache.access(0x400, AccessType::READ);  // cold miss mapping to same set, evicts 0x0
    auto res = cache.access(0x0, AccessType::READ); // conflict miss
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.miss_type, MissType::CONFLICT);
}

// PROPERTY: Multi-set residency is maintained; sets don't interfere.
// SETUP: 0x0 maps to Set 0. 0x40 maps to Set 1.
// ASSERT: Re-accessing both in succession yields hits.
TEST(HitMiss, T09MultiSetResidency) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);
    cache.access(0x40, AccessType::READ);
    
    EXPECT_TRUE(cache.access(0x0, AccessType::READ).hit);
    EXPECT_TRUE(cache.access(0x40, AccessType::READ).hit);
}

// PROPERTY: Write hits under write-back caches must set dirty=true without flushing writebacks.
// SETUP: L1 Cache, WRITE_BACK.
// ASSERT: Write hit returns hit=true, writeback_occurred=false.
TEST(HitMiss, T10WriteBackHit) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4, .write_policy = WritePolicy::WRITE_BACK};
    Cache cache(cfg);
    
    cache.access(0x1000, AccessType::READ); // Load line
    auto res = cache.access(0x1000, AccessType::WRITE); // Write hit
    
    EXPECT_TRUE(res.hit);
    EXPECT_FALSE(res.writeback_occurred);
    EXPECT_EQ(cache.getStats().writebacks, 0U);
}

// PROPERTY: Write misses under write-allocate caches must allocate the block and mark it dirty.
// SETUP: L1 Cache, WRITE_BACK, WRITE_ALLOCATE.
// ASSERT: After write miss, subsequent read hits, writebacks count is 0.
TEST(HitMiss, T11WriteAllocateMiss) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4, .write_policy = WritePolicy::WRITE_BACK, .write_alloc = WriteAlloc::WRITE_ALLOCATE};
    Cache cache(cfg);
    
    auto res1 = cache.access(0x1000, AccessType::WRITE); // Write miss
    EXPECT_FALSE(res1.hit);
    
    auto res2 = cache.access(0x1000, AccessType::READ); // Read check
    EXPECT_TRUE(res2.hit);
    EXPECT_EQ(cache.getStats().writebacks, 0U);
}
