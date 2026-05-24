#ifndef TYPES_H
#define TYPES_H

#include <cstdint>
#include <string>

namespace cachesim {

enum class ReplacementPolicy { LRU, FIFO, PLRU };
enum class WritePolicy { WRITE_BACK, WRITE_THROUGH };
enum class WriteAlloc { WRITE_ALLOCATE, NO_WRITE_ALLOCATE };
enum class AccessType { READ, WRITE };
enum class MissType { NONE, COLD, CONFLICT, CAPACITY };

struct CacheConfig {
    std::uint32_t size_kb{32};
    std::uint32_t block_size{64};
    std::uint32_t associativity{4};
    ReplacementPolicy replacement{ReplacementPolicy::LRU};
    WritePolicy write_policy{WritePolicy::WRITE_BACK};
    WriteAlloc write_alloc{WriteAlloc::WRITE_ALLOCATE};
    std::uint32_t prefetch_degree{0};
    std::string name{"L1"};
};

struct MemAccess {
    std::uint64_t addr{0};
    AccessType type{AccessType::READ};
    std::uint32_t line_num{0};
};

struct AccessResult {
    bool hit{false};
    MissType miss_type{MissType::NONE};
    bool writeback_occurred{false};
    bool prefetch_triggered{false};
    std::uint32_t cycles{1};
    std::uint64_t evicted_addr{0};
    std::uint64_t tag{0};
    std::uint64_t index{0};
    std::uint64_t offset{0};
    std::uint32_t way{0};
};

struct PrefetchStats {
    std::uint64_t issued{0};
    std::uint64_t used{0};
    std::uint64_t wasted{0};

    [[nodiscard]] double accuracy() const {
        return issued == 0 ? 0.0 : static_cast<double>(used) / static_cast<double>(issued);
    }
};

struct CacheStats {
    std::uint64_t total_accesses{0};
    std::uint64_t hits{0};
    std::uint64_t misses{0};
    std::uint64_t cold_misses{0};
    std::uint64_t conflict_misses{0};
    std::uint64_t capacity_misses{0};
    std::uint64_t write_hits{0};
    std::uint64_t write_misses{0};
    std::uint64_t writebacks{0};
    std::uint64_t reads{0};
    std::uint64_t writes{0};
    PrefetchStats prefetch;

    [[nodiscard]] double hitRate() const {
        return total_accesses == 0 ? 0.0 : static_cast<double>(hits) / static_cast<double>(total_accesses);
    }

    [[nodiscard]] double missRate() const {
        return total_accesses == 0 ? 0.0 : static_cast<double>(misses) / static_cast<double>(total_accesses);
    }

    [[nodiscard]] double coldMissRate() const {
        return misses == 0 ? 0.0 : static_cast<double>(cold_misses) / static_cast<double>(misses);
    }

    [[nodiscard]] double conflictMissRate() const {
        return misses == 0 ? 0.0 : static_cast<double>(conflict_misses) / static_cast<double>(misses);
    }

    [[nodiscard]] double capacityMissRate() const {
        return misses == 0 ? 0.0 : static_cast<double>(capacity_misses) / static_cast<double>(misses);
    }

    [[nodiscard]] std::string toJson() const;
    [[nodiscard]] std::string toCsv() const;
    void prettyPrint() const;
};

struct HierarchyStats {
    CacheStats l1;
    CacheStats l2;
    std::uint64_t main_mem_accesses{0};
    double amat{0.0};

    [[nodiscard]] std::string toJson() const;
};

inline std::string to_string(ReplacementPolicy p) {
    if (p == ReplacementPolicy::FIFO) return "FIFO";
    if (p == ReplacementPolicy::PLRU) return "PLRU";
    return "LRU";
}

inline std::string to_string(WritePolicy wp) {
    return wp == WritePolicy::WRITE_BACK ? "WRITE_BACK" : "WRITE_THROUGH";
}

inline std::string to_string(WriteAlloc wa) {
    return wa == WriteAlloc::WRITE_ALLOCATE ? "WRITE_ALLOCATE" : "NO_WRITE_ALLOCATE";
}

inline std::string to_string(AccessType at) {
    return at == AccessType::READ ? "R" : "W";
}

inline std::string to_string(MissType mt) {
    if (mt == MissType::COLD) return "COLD";
    if (mt == MissType::CONFLICT) return "CONFLICT";
    if (mt == MissType::CAPACITY) return "CAPACITY";
    return "NONE";
}

}  // namespace cachesim

#endif // TYPES_H
