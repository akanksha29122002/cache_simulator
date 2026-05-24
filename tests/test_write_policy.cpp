#include <gtest/gtest.h>
#include "Cache.h"

using namespace cachesim;

// PROPERTY: Write-Back caches defer memory writebacks until dirty block evictions.
// SETUP: 2-way LRU WRITE_BACK cache. Write X, evict X.
// ASSERT: Write to X sets writeback_occurred=false. Evicting X sets writeback_occurred=true.
TEST(WritePolicy, T25WriteBackDeferred) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 2, .write_policy = WritePolicy::WRITE_BACK};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // Load A (0x0)
    auto res1 = cache.access(0x0, AccessType::WRITE); // Write hit A (marked dirty)
    EXPECT_FALSE(res1.writeback_occurred);
    EXPECT_EQ(cache.getStats().writebacks, 0U);
    
    cache.access(0x400, AccessType::READ); // Load B
    auto res2 = cache.access(0x800, AccessType::READ); // Load C, evicts A
    
    EXPECT_TRUE(res2.writeback_occurred);
    EXPECT_EQ(res2.evicted_addr, 0x0ULL);
    EXPECT_EQ(cache.getStats().writebacks, 1U);
}

// PROPERTY: Write-Through caches update both cache and outer memory immediately upon writes.
// SETUP: 2-way WRITE_THROUGH cache. Write X.
// ASSERT: Write to X sets writeback_occurred=true immediately. Line valid=true, dirty=false.
TEST(WritePolicy, T26WriteThroughImmediate) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 2, .write_policy = WritePolicy::WRITE_THROUGH};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // Load A (0x0)
    auto res = cache.access(0x0, AccessType::WRITE); // Write hit A
    
    EXPECT_TRUE(res.writeback_occurred);
    EXPECT_EQ(cache.getStats().writebacks, 1U);
}

// PROPERTY: Write-allocate misses load the block into the cache upon write misses.
// SETUP: WRITE_ALLOCATE cache. Write miss on X.
// ASSERT: After write miss, subsequent access to X hits.
TEST(WritePolicy, T27WriteAllocateMiss) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4, .write_alloc = WriteAlloc::WRITE_ALLOCATE};
    Cache cache(cfg);
    
    cache.access(0x1000, AccessType::WRITE); // Write miss
    auto res = cache.access(0x1000, AccessType::READ);  // Read check
    EXPECT_TRUE(res.hit);
}

// PROPERTY: No-write-allocate misses update outer memory directly and do NOT load the block into the cache.
// SETUP: NO_WRITE_ALLOCATE cache. Write miss on X.
// ASSERT: After write miss, subsequent access to X still misses.
TEST(WritePolicy, T28NoWriteAllocateMiss) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4, .write_alloc = WriteAlloc::NO_WRITE_ALLOCATE};
    Cache cache(cfg);
    
    cache.access(0x1000, AccessType::WRITE); // Write miss (writes to outer memory directly)
    auto res = cache.access(0x1000, AccessType::READ);  // Read check
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.miss_type, MissType::COLD);
}
