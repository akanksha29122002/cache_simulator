#include "CacheSet.h"
#include <algorithm>
#include <cassert>

namespace cachesim {

CacheSet::CacheSet(std::size_t ways) : ways_(ways), plru_bits_(0) {
    assert(ways_ > 0);
    lines.resize(ways_);
}

int CacheSet::lookup(std::uint64_t tag, std::uint64_t cycle) {
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].valid && lines[i].tag == tag) {
            lines[i].last_used = cycle;
            updatePLRU(static_cast<int>(i));
            return static_cast<int>(i);
        }
    }
    return -1;
}

CacheLine CacheSet::allocate(std::uint64_t tag, std::uint64_t cycle,
                             ReplacementPolicy policy, std::uint64_t load_ctr) {
    // Search for an invalid (empty) slot first.
    int alloc_way = -1;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!lines[i].valid) {
            alloc_way = static_cast<int>(i);
            break;
        }
    }

    CacheLine evicted;
    if (alloc_way != -1) {
        // Empty slot found; no eviction.
        evicted.valid = false;
    } else {
        // Cache set is full; select victim based on replacement policy.
        if (policy == ReplacementPolicy::FIFO) {
            alloc_way = getFIFOWay();
        } else if (policy == ReplacementPolicy::PLRU) {
            alloc_way = getPLRUWay();
        } else {
            alloc_way = getLRUWay();
        }
        assert(alloc_way >= 0 && static_cast<std::size_t>(alloc_way) < lines.size());
        evicted = lines[static_cast<std::size_t>(alloc_way)];
    }

    // Allocate selected way.
    CacheLine& dest = lines[static_cast<std::size_t>(alloc_way)];
    dest.valid = true;
    dest.dirty = false;
    dest.tag = tag;
    dest.data = 0;
    dest.last_used = cycle;
    dest.load_order = load_ctr;

    // Update PLRU state.
    updatePLRU(alloc_way);

    return evicted;
}

bool CacheSet::isFull() const {
    return std::all_of(lines.begin(), lines.end(), [](const CacheLine& line) {
        return line.valid;
    });
}

float CacheSet::getOccupancy() const {
    std::size_t active = std::count_if(lines.begin(), lines.end(), [](const CacheLine& line) {
        return line.valid;
    });
    return static_cast<float>(active) / static_cast<float>(ways_);
}

int CacheSet::getLRUWay() const {
    std::size_t oldest = 0;
    std::uint64_t min_age = lines[0].last_used;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        if (lines[i].last_used < min_age) {
            min_age = lines[i].last_used;
            oldest = i;
        }
    }
    return static_cast<int>(oldest);
}

int CacheSet::getFIFOWay() const {
    std::size_t oldest = 0;
    std::uint64_t min_order = lines[0].load_order;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        if (lines[i].load_order < min_order) {
            min_order = lines[i].load_order;
            oldest = i;
        }
    }
    return static_cast<int>(oldest);
}

int CacheSet::getPLRUWay() const {
    if (ways_ <= 1) {
        return 0;
    }
    
    std::size_t node = 0;
    std::size_t low = 0;
    std::size_t high = ways_;
    
    // Max PLRU depth logic based on ways count (standard binary tree traversal).
    while (high - low > 1) {
        // Read PLRU decision bit from flat bitmask.
        const bool bit = (plru_bits_ & (1U << node)) != 0;
        const std::size_t mid = low + (high - low) / 2;
        
        if (bit) {
            // Bit is 1: Pointing to right subtree.
            low = mid;
            node = 2 * node + 2;
        } else {
            // Bit is 0: Pointing to left subtree.
            high = mid;
            node = 2 * node + 1;
        }
    }
    
    return static_cast<int>(std::min(low, ways_ - 1));
}

void CacheSet::updatePLRU(int way) {
    if (ways_ <= 1) {
        return;
    }
    
    std::size_t node = 0;
    std::size_t low = 0;
    std::size_t high = ways_;
    
    while (high - low > 1) {
        const std::size_t mid = low + (high - low) / 2;
        if (static_cast<std::size_t>(way) < mid) {
            // Accessed left half: Set bit to 1 to point away (to right).
            plru_bits_ |= (1U << node);
            high = mid;
            node = 2 * node + 1;
        } else {
            // Accessed right half: Clear bit to 0 to point away (to left).
            plru_bits_ &= ~(1U << node);
            low = mid;
            node = 2 * node + 2;
        }
    }
}

void CacheSet::reset() {
    for (auto& line : lines) {
        line.invalidate();
    }
    plru_bits_ = 0;
}

}  // namespace cachesim
