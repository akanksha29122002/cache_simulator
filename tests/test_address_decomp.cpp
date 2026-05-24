#include <gtest/gtest.h>
#include "Cache.h"

using namespace cachesim;

// PROPERTY: Validates offset/index/tag widths for standard 32KB 4-way CacheConfig.
// SETUP: CacheConfig L1 size=32KB, block=64B, assoc=4.
// ASSERT: num_sets=128, index_bits=7, offset_bits=6, tag_bits=51.
TEST(AddressDecomp, T01StandardConfig) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    EXPECT_EQ(cache.num_sets, 128U);
    EXPECT_EQ(cache.offset_bits, 6U);
    EXPECT_EQ(cache.index_bits, 7U);
    EXPECT_EQ(cache.tag_bits, 51U);
}

// PROPERTY: Validates parameters for smaller direct-mapped configurations.
// SETUP: CacheConfig size=8KB, block=32B, assoc=1.
// ASSERT: num_sets=256, index_bits=8, offset_bits=5, tag_bits=51.
TEST(AddressDecomp, T02SmallDirectMapped) {
    CacheConfig cfg{.size_kb = 8, .block_size = 32, .associativity = 1};
    Cache cache(cfg);
    EXPECT_EQ(cache.num_sets, 256U);
    EXPECT_EQ(cache.offset_bits, 5U);
    EXPECT_EQ(cache.index_bits, 8U);
    EXPECT_EQ(cache.tag_bits, 51U);
}

// PROPERTY: Validates fully associative address parsing (associativity=0).
// SETUP: CacheConfig size=32KB, block=64B, assoc=0.
// ASSERT: num_sets=1, index_bits=0, tag_bits=58.
TEST(AddressDecomp, T03FullyAssociative) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 0};
    Cache cache(cfg);
    EXPECT_EQ(cache.num_sets, 1U);
    EXPECT_EQ(cache.offset_bits, 6U);
    EXPECT_EQ(cache.index_bits, 0U);
    EXPECT_EQ(cache.tag_bits, 58U);
}

// PROPERTY: Verifies decomposition of zero address boundary.
// SETUP: CacheConfig size=32KB, block=64B, assoc=4.
// ASSERT: decompose(0x0) returns tag=0, index=0, offset=0.
TEST(AddressDecomp, T04AddressZero) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    
    // Decompose address 0x0
    auto res = cache.access(0x0, AccessType::READ);
    EXPECT_EQ(res.tag, 0U);
    EXPECT_EQ(res.index, 0U);
    EXPECT_EQ(res.offset, 0U);
}

// PROPERTY: Asserts exact bit-slicing partitions on complex 64-bit addresses.
// SETUP: CacheConfig size=32KB, block=64B, assoc=4.
// ASSERT: decompose(0xDEADBEEFCAFEBABE) tags/indexes matches manual mask shifts.
TEST(AddressDecomp, T05ComplexAddress) {
    CacheConfig cfg{.size_kb = 32, .block_size = 64, .associativity = 4};
    Cache cache(cfg);
    
    std::uint64_t addr = 0xDEADBEEFCAFEBABEULL;
    auto res = cache.access(addr, AccessType::READ);
    
    // offset_bits=6, index_bits=7
    std::uint64_t expected_offset = addr & 0x3FULL;
    std::uint64_t expected_index = (addr >> 6U) & 0x7FULL;
    std::uint64_t expected_tag = addr >> 13U;

    EXPECT_EQ(res.offset, expected_offset);
    EXPECT_EQ(res.index, expected_index);
    EXPECT_EQ(res.tag, expected_tag);
}
