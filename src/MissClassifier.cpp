#include "MissClassifier.h"

namespace cachesim {

MissClassifier::MissClassifier(std::uint32_t num_sets, std::uint32_t ways)
    : total_lines_(num_sets * ways) {}

MissType MissClassifier::classify(std::uint64_t block_addr, bool cache_was_full) {
    if (ever_seen_.find(block_addr) == ever_seen_.end()) {
        ever_seen_.insert(block_addr);
        return MissType::COLD;
    }

    // Since it's a re-reference miss, it must be either CAPACITY or CONFLICT.
    if (cache_was_full) {
        return MissType::CAPACITY;
    }
    return MissType::CONFLICT;
}

void MissClassifier::recordEviction(std::uint64_t block_addr) {
    evicted_blocks_.insert(block_addr);
}

void MissClassifier::removeSeen(std::uint64_t block_addr) {
    ever_seen_.erase(block_addr);
}

void MissClassifier::reset() {
    ever_seen_.clear();
    evicted_blocks_.clear();
}

}  // namespace cachesim
