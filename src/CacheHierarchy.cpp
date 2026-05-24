#include "CacheHierarchy.h"

namespace cachesim {

CacheHierarchy::CacheHierarchy(CacheConfig l1_cfg, CacheConfig l2_cfg)
    : l1_(l1_cfg), l2_(l2_cfg) {}

AccessResult CacheHierarchy::access(std::uint64_t addr, AccessType type) {
    // 1. Query L1 cache.
    AccessResult l1_res = l1_.access(addr, type, true);
    
    if (l1_res.hit) {
        l1_res.cycles = L1_HIT_CYCLES;
        return l1_res;
    }

    // L1 Miss: We must query L2.
    // Handle L1 dirty eviction writeback to L2.
    if (l1_res.writeback_occurred && l1_res.evicted_addr != 0) {
        // Writeback evicted dirty line from L1 to L2 silently (no demand stats tracking).
        l2_.access(l1_res.evicted_addr, AccessType::WRITE, false);
    }

    // 2. Query L2 cache.
    AccessResult l2_res = l2_.access(addr, type, true);

    if (l2_res.hit) {
        // L1 Miss, L2 Hit.
        l1_res.cycles = L1_HIT_CYCLES + L2_HIT_CYCLES; // 4 + 12 = 16 cycles
        l1_res.way = l2_res.way;
        l1_res.hit = true;
    } else {
        // L1 Miss, L2 Miss: We must fetch from main DRAM.
        l1_res.cycles = L1_HIT_CYCLES + L2_HIT_CYCLES + MEM_CYCLES; // 4 + 12 + 200 = 216 cycles
        l1_res.way = l2_res.way;
        ++stats_.main_mem_accesses;

        // Propagate L2 dirty eviction writeback to memory (if any).
        if (l2_res.writeback_occurred && l2_res.evicted_addr != 0) {
            // Writeback to DRAM.
        }
    }

    return l1_res;
}

double CacheHierarchy::computeAMAT() const {
    const CacheStats l1_stats = l1_.getStats();
    const CacheStats l2_stats = l2_.getStats();

    const double l1_miss_rate = l1_stats.missRate();
    const double l2_miss_rate = l2_stats.missRate();

    return static_cast<double>(L1_HIT_CYCLES) +
           l1_miss_rate * (static_cast<double>(L2_HIT_CYCLES) + l2_miss_rate * static_cast<double>(MEM_CYCLES));
}

HierarchyStats CacheHierarchy::getStats() const {
    stats_.l1 = l1_.getStats();
    stats_.l2 = l2_.getStats();
    stats_.amat = computeAMAT();
    return stats_;
}

std::string CacheHierarchy::toJson() const {
    return getStats().toJson();
}

void CacheHierarchy::reset() {
    l1_.reset();
    l2_.reset();
    stats_ = HierarchyStats{};
}

}  // namespace cachesim
