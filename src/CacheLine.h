#ifndef CACHELINE_H
#define CACHELINE_H

#include <cstdint>

namespace cachesim {

// Represents a single physical cache line in silicon SRAM arrays.
struct CacheLine {
    // -------------------------------------------------------------
    // REGISTER FIELDS (Silicon Layout Mapping)
    // -------------------------------------------------------------

    // Hardware Valid Bit: 1-bit register.
    // Invariant: If valid == false, tag and dirty state are architecturally ignored.
    bool valid{false};

    // Hardware Dirty Bit: 1-bit register.
    // Invariant: Dirty bit may only be true when valid is true.
    bool dirty{false};

    // Hardware Tag Array Register: 64-bit tag register.
    // Invariant: Tag matches the upper physical address slice of the resident memory line.
    std::uint64_t tag{0};

    // Data Store Array: 64-bit mock data placeholder.
    // Invariant: The simulator stores this mock value as a verification sanity check.
    std::uint64_t data{0};

    // Hardware Age Tracker / Timer: 64-bit LRU recency tick register.
    // Invariant: Higher last_used means more recently referenced; used for eviction.
    std::uint64_t last_used{0};

    // Hardware Load Sequence Register: 64-bit FIFO insertion cycle register.
    // Invariant: Tracks absolute cycle of block loading; ignores subsequent hits.
    std::uint64_t load_order{0};

    // Hardware Prefetched Flag: tracks if line was loaded via prefetching.
    bool prefetched{false};

    // Hardware Prefetch Used Flag: tracks if prefetch hit a subsequent demand request.
    bool prefetch_used{false};

    // -------------------------------------------------------------
    // INTERFACES (Method contracts)
    // -------------------------------------------------------------

    // Resets all hardware registers to power-on reset state.
    // Postcondition: valid == false, dirty == false, tag == 0, data == 0, age/fifo == 0, prefetch = false.
    void invalidate() {
        valid = false;
        dirty = false;
        tag = 0;
        data = 0;
        last_used = 0;
        load_order = 0;
        prefetched = false;
        prefetch_used = false;
    }

    // Asserts active validity invariant.
    [[nodiscard]] bool isValid() const {
        return valid;
    }

    // Asserts coherency dirty invariant.
    [[nodiscard]] bool isDirty() const {
        return valid && dirty;
    }

    // Returns tag comparison bits.
    [[nodiscard]] std::uint64_t getTag() const {
        return tag;
    }
};

}  // namespace cachesim

#endif // CACHELINE_H
