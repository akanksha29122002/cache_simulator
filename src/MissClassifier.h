#ifndef MISSCLASSIFIER_H
#define MISSCLASSIFIER_H

#include "Types.h"
#include <unordered_set>

namespace cachesim {

// Implements Hill's 3C miss classification model used in computer architecture:
//   COLD     (Compulsory): First-ever access to this block in the entire run
//   CONFLICT : Block was cached before but evicted (room existed elsewhere)
//   CAPACITY : Cache was completely full; eviction was globally necessary
class MissClassifier {
public:
    explicit MissClassifier(std::uint32_t num_sets = 0, std::uint32_t ways = 0);

    // Classify a cache miss. Call ONLY on misses, never on hits.
    // Postcondition: ever_seen_ contains block_addr.
    MissType classify(std::uint64_t block_addr, bool cache_was_full);

    // Call when a line is evicted so conflict detection works correctly.
    void recordEviction(std::uint64_t block_addr);
    void removeSeen(std::uint64_t block_addr);
    void reset();

private:
    std::unordered_set<std::uint64_t> ever_seen_;
    std::unordered_set<std::uint64_t> evicted_blocks_;
    std::uint32_t total_lines_{0}; // = num_sets * ways, for capacity detection
};

}  // namespace cachesim

#endif // MISSCLASSIFIER_H
