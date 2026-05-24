#include <gtest/gtest.h>
#include "CacheHierarchy.h"

using namespace cachesim;

// PROPERTY: L1 miss that hits in L2 must increment l2_hits and leave DRAM accesses unchanged.
// SETUP: L1=1KB, L2=4KB, direct-mapped, block=64B.
// ASSERT: Access A, B (evicts A from L1), A -> L2 hit = 1, DRAM = 2.
TEST(Hierarchy, T29L1MissL2Hit) {
    CacheConfig l1_cfg{.size_kb = 1, .block_size = 64, .associativity = 1};
    CacheConfig l2_cfg{.size_kb = 4, .block_size = 64, .associativity = 1, .name = "L2"};
    CacheHierarchy h(l1_cfg, l2_cfg);
    
    h.access(0x0, AccessType::READ);   // L1 miss, L2 miss (DRAM load)
    h.access(0x400, AccessType::READ); // L1 miss, L2 miss (DRAM load, evicts 0x0 from L1)
    
    auto res = h.access(0x0, AccessType::READ); // L1 miss, L2 hit
    EXPECT_TRUE(res.hit); // Hit in the hierarchy!
    
    auto s = h.getStats();
    EXPECT_EQ(s.l2.hits, 1U);
    EXPECT_EQ(s.main_mem_accesses, 2U);
}

// PROPERTY: Misses in both L1 and L2 must increment DRAM accesses.
// SETUP: L1=1KB, L2=4KB, block=64B.
// ASSERT: First access to A increments DRAM accesses to 1.
TEST(Hierarchy, T30DoubleMiss) {
    CacheConfig l1_cfg{.size_kb = 1, .block_size = 64, .associativity = 1};
    CacheConfig l2_cfg{.size_kb = 4, .block_size = 64, .associativity = 1};
    CacheHierarchy h(l1_cfg, l2_cfg);
    
    h.access(0x0, AccessType::READ);
    auto s = h.getStats();
    EXPECT_EQ(s.main_mem_accesses, 1U);
}

// PROPERTY: AMAT is calculated correctly based on local hit/miss latencies.
// SETUP: L1=1KB, L2=4KB, block=64B.
//        Access A (miss-miss), A (hit-hit).
// ASSERT: |computed AMAT - expected| < 0.01.
TEST(Hierarchy, T31AMATEquation) {
    CacheConfig l1_cfg{.size_kb = 1, .block_size = 64, .associativity = 1};
    CacheConfig l2_cfg{.size_kb = 4, .block_size = 64, .associativity = 1};
    CacheHierarchy h(l1_cfg, l2_cfg);
    
    h.access(0x0, AccessType::READ); // L1 miss (0/1), L2 miss (0/1), DRAM
    h.access(0x0, AccessType::READ); // L1 hit (1/2), L2 no-access (0/1)
    
    // L1 hits = 1, L1 misses = 1 (L1 total = 2, L1 miss rate = 0.5)
    // L2 hits = 0, L2 misses = 1 (L2 total = 1, L2 miss rate = 1.0)
    // AMAT = L1_hit + L1_miss_rate * (L2_hit + L2_miss_rate * MEM)
    // AMAT = 4 + 0.5 * (12 + 1.0 * 200) = 4 + 0.5 * 212 = 4 + 106 = 110.0
    
    double computed = h.computeAMAT();
    EXPECT_NEAR(computed, 110.0, 0.01);
}
