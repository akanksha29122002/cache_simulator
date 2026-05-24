#ifndef CACHE_H
#define CACHE_H

#include "Types.h"
#include "CacheSet.h"
#include "MissClassifier.h"
#include "Prefetcher.h"
#include <vector>
#include <string>

namespace cachesim {

class Cache {
public:
    explicit Cache(const CacheConfig& cfg);

    AccessResult access(std::uint64_t addr, AccessType type);
    AccessResult access(std::uint64_t addr, AccessType type, bool count_stats);

    void flush();
    void reset();
    
    [[nodiscard]] CacheStats getStats() const;
    [[nodiscard]] std::string dumpState() const;
    [[nodiscard]] std::string toJson() const;

    std::uint32_t num_sets{1};
    std::uint32_t index_bits{0};
    std::uint32_t offset_bits{0};
    std::uint32_t tag_bits{64};

    bool contains(std::uint64_t addr) const;

private:
    CacheConfig cfg_;
    std::vector<CacheSet> sets_;
    MissClassifier classifier_;
    Prefetcher prefetcher_;
    CacheStats stats_;
    
    std::uint64_t cycle_{0};
    std::uint64_t load_ctr_{0};

    struct AddrFields {
        std::uint64_t tag;
        std::uint64_t index;
        std::uint64_t offset;
    };
    
    [[nodiscard]] AddrFields decompose(std::uint64_t addr) const;
    
    static void validateConfig(const CacheConfig& cfg);
    static std::uint32_t log2_exact(std::uint32_t x);
    
    [[nodiscard]] std::uint64_t block_addr(std::uint64_t addr) const {
        return addr / cfg_.block_size;
    }
    
    [[nodiscard]] std::uint64_t reconstruct_addr(std::uint64_t tag, std::uint64_t index) const {
        return ((tag << index_bits) | index) << offset_bits;
    }
};

}  // namespace cachesim

#endif // CACHE_H
