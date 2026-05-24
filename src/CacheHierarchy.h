#ifndef CACHEHIERARCHY_H
#define CACHEHIERARCHY_H

#include "Cache.h"

namespace cachesim {

class CacheHierarchy {
public:
    CacheHierarchy(CacheConfig l1_cfg, CacheConfig l2_cfg);

    AccessResult access(std::uint64_t addr, AccessType type);

    // AMAT = L1_hit_time + L1_miss_rate * (L2_hit_time + L2_miss_rate * mem_latency)
    [[nodiscard]] double computeAMAT() const;

    [[nodiscard]] HierarchyStats getStats() const;
    [[nodiscard]] std::string toJson() const;

    static constexpr std::uint32_t L1_HIT_CYCLES = 4;
    static constexpr std::uint32_t L2_HIT_CYCLES = 12;
    static constexpr std::uint32_t MEM_CYCLES    = 200;

    // Reset both caches.
    void reset();

private:
    Cache l1_;
    Cache l2_;
    mutable HierarchyStats stats_;
};

}  // namespace cachesim

#endif // CACHEHIERARCHY_H
