#ifndef PREFETCHER_H
#define PREFETCHER_H

#include "Types.h"
#include <vector>
#include <unordered_set>

namespace cachesim {

class Prefetcher {
public:
    explicit Prefetcher(std::uint32_t degree);

    std::vector<std::uint64_t> onMiss(std::uint64_t missed_block_addr,
                                      std::uint32_t block_size);

    void recordHit(std::uint64_t block_addr); 
    void recordEviction(bool was_prefetched, bool was_used);

    [[nodiscard]] PrefetchStats getStats() const;
    void reset();

private:
    std::uint32_t degree_{0};
    std::uint64_t issued_{0};
    std::uint64_t used_{0};
    std::uint64_t wasted_{0};
    std::unordered_set<std::uint64_t> outstanding_;
};

}  // namespace cachesim

#endif // PREFETCHER_H
