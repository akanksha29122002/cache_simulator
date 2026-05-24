#include <gtest/gtest.h>
#include "Cache.h"

using namespace cachesim;

// PROPERTY: LRU evicts the least recently accessed line.
// SETUP: 2-way LRU cache, map 3 addresses to set 0.
// ASSERT: Accessing A, B, A, then C evicts B.
TEST(Replacement, T12LRU2Way) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 2, .replacement = ReplacementPolicy::LRU};
    Cache cache(cfg); // 8 sets total
    
    // Address offsets: 0x0 (A), 0x400 (B), 0x800 (C) all map to Set 0
    cache.access(0x0, AccessType::READ);   // A loaded (way 0)
    cache.access(0x400, AccessType::READ); // B loaded (way 1)
    cache.access(0x0, AccessType::READ);   // A touched (MRU is A, LRU is B)
    
    auto res = cache.access(0x800, AccessType::READ); // C loaded, evicts B
    EXPECT_EQ(res.evicted_addr, 0x400ULL);
}

// PROPERTY: Touch on way 0 shifts LRU pointer to way 1 under 4-way association.
// SETUP: 4-way LRU cache, map 5 addresses to set 0.
// ASSERT: Fill A, B, C, D; touch A; insert E -> B is evicted.
TEST(Replacement, T13LRU4Way) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 4, .replacement = ReplacementPolicy::LRU};
    Cache cache(cfg); // 4 sets total
    
    // Addrs map to Set 0: 0x0 (A), 0x100 (B), 0x200 (C), 0x300 (D), 0x400 (E)
    cache.access(0x0, AccessType::READ);   // A (way 0)
    cache.access(0x100, AccessType::READ); // B (way 1)
    cache.access(0x200, AccessType::READ); // C (way 2)
    cache.access(0x300, AccessType::READ); // D (way 3)
    
    cache.access(0x0, AccessType::READ);   // Touch A (MRU=A; LRU=B)
    
    auto res = cache.access(0x400, AccessType::READ); // E loaded, evicts B (way 1)
    EXPECT_EQ(res.evicted_addr, 0x100ULL);
}

// PROPERTY: Write hits must update the LRU recency timestamp (writes = accesses).
// SETUP: 2-way LRU cache.
// ASSERT: Load A, B; write A; insert C -> B is evicted.
TEST(Replacement, T14WriteUpdatesLRU) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 2, .replacement = ReplacementPolicy::LRU};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // A
    cache.access(0x400, AccessType::READ); // B
    cache.access(0x0, AccessType::WRITE);  // Write A (MRU=A)
    
    auto res = cache.access(0x800, AccessType::READ); // C loaded, evicts B
    EXPECT_EQ(res.evicted_addr, 0x400ULL);
}

// PROPERTY: Reset clears the internal replacement state accurately.
// SETUP: Load A, B, reset, load C.
// ASSERT: No eviction recorded on C load.
TEST(Replacement, T15ResetLRUState) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 2, .replacement = ReplacementPolicy::LRU};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);
    cache.access(0x400, AccessType::READ);
    cache.reset();
    
    auto res = cache.access(0x800, AccessType::READ);
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.evicted_addr, 0ULL);
}

// PROPERTY: FIFO evicts the oldest resident block regardless of hits.
// SETUP: 2-way FIFO cache.
// ASSERT: Load A, B, insert C -> A is evicted.
TEST(Replacement, T16FIFOEviction) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 2, .replacement = ReplacementPolicy::FIFO};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // A
    cache.access(0x400, AccessType::READ); // B
    
    auto res = cache.access(0x800, AccessType::READ); // C evicts A
    EXPECT_EQ(res.evicted_addr, 0x0ULL);
}

// PROPERTY: FIFO ignores re-reference hits when determining the oldest resident way.
// SETUP: 2-way FIFO cache.
// ASSERT: Load A, B; touch A; insert C -> A is still evicted (FIFO != LRU).
TEST(Replacement, T17FIFOPreservesEvictionOrder) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 2, .replacement = ReplacementPolicy::FIFO};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // A
    cache.access(0x400, AccessType::READ); // B
    cache.access(0x0, AccessType::READ);   // Touch A
    
    auto res = cache.access(0x800, AccessType::READ); // C evicts A
    EXPECT_EQ(res.evicted_addr, 0x0ULL);
}

// PROPERTY: Tree-PLRU flips binary direction bits to point away from the accessed block.
// SETUP: 4-way PLRU cache, fill set 0 with A, B, C, D.
// ASSERT: Touch MRU pathways, verify that subsequent evictions select the expected candidate.
TEST(Replacement, T18PLRUTreeTraversal) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 4, .replacement = ReplacementPolicy::PLRU};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);   // A (way 0)
    cache.access(0x100, AccessType::READ); // B (way 1)
    cache.access(0x200, AccessType::READ); // C (way 2)
    cache.access(0x300, AccessType::READ); // D (way 3)
    
    // Touch C (way 2), then A (way 0), then B (way 1) to point PLRU bits to way 3
    cache.access(0x200, AccessType::READ);
    cache.access(0x0, AccessType::READ);
    cache.access(0x100, AccessType::READ);

    // Eviction must point to the untouched way 3 (D)
    auto res = cache.access(0x400, AccessType::READ);
    EXPECT_EQ(res.evicted_addr, 0x300ULL);
}

// PROPERTY: Tree-PLRU bits reset to 0 after cache resets.
// SETUP: 4-way PLRU cache, fill, reset.
// ASSERT: Subsequent allocations do not trigger evictions.
TEST(Replacement, T19PLRUStateReset) {
    CacheConfig cfg{.size_kb = 1, .block_size = 64, .associativity = 4, .replacement = ReplacementPolicy::PLRU};
    Cache cache(cfg);
    
    cache.access(0x0, AccessType::READ);
    cache.access(0x100, AccessType::READ);
    cache.reset();
    
    auto res = cache.access(0x200, AccessType::READ);
    EXPECT_FALSE(res.hit);
    EXPECT_EQ(res.evicted_addr, 0ULL);
}
