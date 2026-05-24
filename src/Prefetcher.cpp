#include "Prefetcher.h"

namespace cachesim {

Prefetcher::Prefetcher(std::uint32_t degree) : degree_(degree) {}

std::vector<std::uint64_t> Prefetcher::onMiss(std::uint64_t missed_block_addr,
                                              std::uint32_t block_size) {
    (void)block_size;
    std::vector<std::uint64_t> prefetch_list;
    if (degree_ == 0) {
        return prefetch_list;
    }

    for (std::uint32_t i = 1; i <= degree_; ++i) {
        std::uint64_t target = missed_block_addr + i;
        prefetch_list.push_back(target);
        outstanding_.insert(target);
        ++issued_;
    }
    return prefetch_list;
}

void Prefetcher::recordHit(std::uint64_t block_addr) {
    if (outstanding_.find(block_addr) != outstanding_.end()) {
        ++used_;
        outstanding_.erase(block_addr);
    }
}

void Prefetcher::recordEviction(bool was_prefetched, bool was_used) {
    if (was_prefetched && !was_used) {
        ++wasted_;
    }
}

PrefetchStats Prefetcher::getStats() const {
    return PrefetchStats{
        .issued = issued_,
        .used = used_,
        .wasted = wasted_
    };
}

void Prefetcher::reset() {
    issued_ = 0;
    used_ = 0;
    wasted_ = 0;
    outstanding_.clear();
}

}  // namespace cachesim
