#ifndef CACHESET_H
#define CACHESET_H

#include "CacheLine.h"
#include "Types.h"
#include <vector>

namespace cachesim {

// Represents a set of N ways inside a cache set array.
class CacheSet {
public:
    explicit CacheSet(std::size_t ways);

    // Returns index of matching valid line, or -1 on miss.
    // Postcondition: If hit and policy is LRU/PLRU, updates recency state.
    int lookup(std::uint64_t tag, std::uint64_t cycle);

    // Allocates a cache line using the specified replacement policy.
    // Returns a copy of the evicted CacheLine (caller handles writeback if valid & dirty).
    // Precondition: Tag not already present (lookup returned -1).
    CacheLine allocate(std::uint64_t tag, std::uint64_t cycle,
                       ReplacementPolicy policy, std::uint64_t load_ctr);

    [[nodiscard]] bool isFull() const;
    [[nodiscard]] float getOccupancy() const;
    [[nodiscard]] int getLRUWay() const;
    [[nodiscard]] int getFIFOWay() const;
    [[nodiscard]] int getPLRUWay() const; // pseudo-LRU via N-1 bit tree

    void updatePLRU(int way);
    void reset();

    std::vector<CacheLine> lines;

private:
    std::size_t ways_;
    
    // Flat bitmask representing Tree-PLRU direction bits (up to 32 bits for up to 32-way cache)
    std::uint32_t plru_bits_{0};
};

}  // namespace cachesim

#endif // CACHESET_H
