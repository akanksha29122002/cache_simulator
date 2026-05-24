#include "Cache.h"
#include <stdexcept>
#include <sstream>
#include <cassert>
#include <iomanip>
#include <algorithm>
#include <iostream>

namespace cachesim {

Cache::Cache(const CacheConfig& cfg)
    : cfg_(cfg), prefetcher_(cfg.prefetch_degree) {
    
    validateConfig(cfg_);

    offset_bits = log2_exact(cfg_.block_size);
    const std::uint32_t total_bytes = cfg_.size_kb * 1024U;
    const std::uint32_t total_lines = total_bytes / cfg_.block_size;
    
    std::uint32_t effective_assoc = cfg_.associativity;
    if (cfg_.associativity == 0) {
        effective_assoc = total_lines;
        num_sets = 1;
    } else {
        num_sets = total_lines / effective_assoc;
    }

    index_bits = log2_exact(num_sets);
    tag_bits = 64U - index_bits - offset_bits;

    assert(tag_bits + index_bits + offset_bits == 64U);
    assert(num_sets >= 1);
    assert(effective_assoc >= 1);

    sets_.reserve(num_sets);
    for (std::uint32_t i = 0; i < num_sets; ++i) {
        sets_.emplace_back(effective_assoc);
    }

    classifier_ = MissClassifier(num_sets, effective_assoc);
}

AccessResult Cache::access(std::uint64_t addr, AccessType type) {
    return access(addr, type, true);
}

AccessResult Cache::access(std::uint64_t addr, AccessType type, bool count_stats) {
    if (count_stats) {
        ++cycle_;
    }

    AddrFields f = decompose(addr);
    std::uint64_t block = block_addr(addr);

    if (count_stats) {
        prefetcher_.recordHit(block);
    }

    CacheSet& set = sets_[f.index];
    int way = set.lookup(f.tag, cycle_);

    AccessResult res;
    res.tag = f.tag;
    res.index = f.index;
    res.offset = f.offset;
    res.cycles = 1;

    if (way != -1) {
        res.hit = true;
        res.miss_type = MissType::NONE;
        res.way = way;

        CacheLine& line = set.lines[static_cast<std::size_t>(way)];
        if (line.prefetched && !line.prefetch_used) {
            line.prefetch_used = true;
            if (count_stats) {
                ++stats_.prefetch.used;
            }
        }

        if (type == AccessType::WRITE) {
            if (cfg_.write_policy == WritePolicy::WRITE_BACK) {
                line.dirty = true;
            } else {
                res.writeback_occurred = true;
                if (count_stats) {
                    ++stats_.writebacks;
                }
            }
            if (count_stats) {
                ++stats_.write_hits;
            }
        }

        if (count_stats) {
            ++stats_.hits;
            ++stats_.total_accesses;
            if (type == AccessType::READ) {
                ++stats_.reads;
            } else {
                ++stats_.writes;
            }
        }
        return res;
    }

    res.hit = false;
    bool cache_was_full = std::all_of(sets_.begin(), sets_.end(), [](const CacheSet& s) {
        return s.isFull();
    });

    res.miss_type = classifier_.classify(block, cache_was_full);

    if (count_stats) {
        ++stats_.misses;
        ++stats_.total_accesses;
        if (type == AccessType::READ) {
            ++stats_.reads;
        } else {
            ++stats_.writes;
            ++stats_.write_misses;
        }

        if (res.miss_type == MissType::COLD) {
            ++stats_.cold_misses;
        } else if (res.miss_type == MissType::CONFLICT) {
            ++stats_.conflict_misses;
        } else if (res.miss_type == MissType::CAPACITY) {
            ++stats_.capacity_misses;
        }
    }

    if (type == AccessType::WRITE && cfg_.write_alloc == WriteAlloc::NO_WRITE_ALLOCATE) {
        res.writeback_occurred = true;
        if (count_stats) {
            ++stats_.writebacks;
        }
        classifier_.removeSeen(block);

        if (count_stats && cfg_.prefetch_degree > 0) {
            auto pref_blocks = prefetcher_.onMiss(block, cfg_.block_size);
            for (auto p_block : pref_blocks) {
                std::uint64_t pref_addr = p_block * cfg_.block_size;
                if (!contains(pref_addr)) {
                    access(pref_addr, AccessType::READ, false);
                }
            }
        }
        return res;
    }

    CacheLine evicted = set.allocate(f.tag, cycle_, cfg_.replacement, load_ctr_++);

    if (evicted.valid) {
        std::uint64_t evicted_addr = reconstruct_addr(evicted.tag, f.index);
        res.evicted_addr = evicted_addr;

        classifier_.recordEviction(block_addr(evicted_addr));
        prefetcher_.recordEviction(evicted.prefetched, evicted.prefetch_used);
        
        if (evicted.prefetched && !evicted.prefetch_used && count_stats) {
            ++stats_.prefetch.wasted;
        }

        if (evicted.dirty && cfg_.write_policy == WritePolicy::WRITE_BACK) {
            res.writeback_occurred = true;
            if (count_stats) {
                ++stats_.writebacks;
            }
        }
    }

    int new_way = set.lookup(f.tag, cycle_);
    assert(new_way != -1);
    
    if (!count_stats) {
        set.lines[static_cast<std::size_t>(new_way)].prefetched = true;
        set.lines[static_cast<std::size_t>(new_way)].prefetch_used = false;
    } else {
        set.lines[static_cast<std::size_t>(new_way)].prefetched = false;
        set.lines[static_cast<std::size_t>(new_way)].prefetch_used = false;
    }

    if (type == AccessType::WRITE) {
        if (cfg_.write_policy == WritePolicy::WRITE_BACK) {
            set.lines[static_cast<std::size_t>(new_way)].dirty = true;
        } else {
            res.writeback_occurred = true;
            if (count_stats) {
                ++stats_.writebacks;
            }
        }
    }

    if (count_stats && cfg_.prefetch_degree > 0) {
        auto pref_blocks = prefetcher_.onMiss(block, cfg_.block_size);
        if (!pref_blocks.empty()) {
            res.prefetch_triggered = true;
            for (auto p_block : pref_blocks) {
                std::uint64_t pref_addr = p_block * cfg_.block_size;
                if (!contains(pref_addr)) {
                    access(pref_addr, AccessType::READ, false);
                }
            }
        }
    }

    return res;
}

bool Cache::contains(std::uint64_t addr) const {
    AddrFields f = decompose(addr);
    const CacheSet& set = sets_[f.index];
    for (const auto& line : set.lines) {
        if (line.valid && line.tag == f.tag) {
            return true;
        }
    }
    return false;
}

void Cache::flush() {
    for (std::size_t s = 0; s < sets_.size(); ++s) {
        for (auto& line : sets_[s].lines) {
            if (line.valid && line.dirty) {
                ++stats_.writebacks;
                line.dirty = false;
            }
        }
    }
}

void Cache::reset() {
    for (auto& set : sets_) {
        set.reset();
    }
    classifier_.reset();
    prefetcher_.reset();
    stats_ = CacheStats{};
    cycle_ = 0;
    load_ctr_ = 0;
}

CacheStats Cache::getStats() const {
    CacheStats s = stats_;
    s.prefetch = prefetcher_.getStats();
    return s;
}

std::string Cache::dumpState() const {
    std::ostringstream os;
    os << "sets=" << num_sets << " ways=" << cfg_.associativity << "\n";
    for (std::size_t s = 0; s < sets_.size(); ++s) {
        os << "set " << s << ":";
        for (const auto& line : sets_[s].lines) {
            os << " [v=" << line.valid << " d=" << line.dirty << " tag=0x"
               << std::hex << line.tag << std::dec << " lu=" << line.last_used << "]";
        }
        os << "\n";
    }
    return os.str();
}

std::string Cache::toJson() const {
    return getStats().toJson();
}

Cache::AddrFields Cache::decompose(std::uint64_t addr) const {
    const std::uint64_t offset_mask = (1ULL << offset_bits) - 1ULL;
    const std::uint64_t index_mask = index_bits == 0 ? 0ULL : ((1ULL << index_bits) - 1ULL);
    return AddrFields{
        addr >> (offset_bits + index_bits),
        index_bits == 0 ? 0ULL : ((addr >> offset_bits) & index_mask),
        addr & offset_mask
    };
}

void Cache::validateConfig(const CacheConfig& cfg) {
    if (cfg.size_kb == 0) {
        throw std::invalid_argument("Size must be positive nonzero KB.");
    }
    if (cfg.block_size < 4) {
        throw std::invalid_argument("Block size must be >= 4 bytes.");
    }
    if ((cfg.block_size & (cfg.block_size - 1)) != 0) {
        throw std::invalid_argument("Block size must be a power of two.");
    }

    const std::uint32_t total_bytes = cfg.size_kb * 1024U;
    const std::uint32_t total_lines = total_bytes / cfg.block_size;
    if (total_lines == 0) {
        throw std::invalid_argument("SRAM capacity is smaller than single cache line size.");
    }

    if (cfg.associativity > 0) {
        if ((cfg.associativity & (cfg.associativity - 1)) != 0) {
            throw std::invalid_argument("Associativity must be a power of two.");
        }
        if (total_lines < cfg.associativity) {
            throw std::invalid_argument("Associativity exceeds total available cache lines.");
        }
        if ((total_lines % cfg.associativity) != 0) {
            throw std::invalid_argument("SRAM lines must divide evenly by way associativity.");
        }
        
        std::uint32_t test_sets = total_lines / cfg.associativity;
        if ((test_sets & (test_sets - 1)) != 0) {
            throw std::invalid_argument("Sets count must be a power of two.");
        }
    }
}

std::uint32_t Cache::log2_exact(std::uint32_t x) {
    if (x == 0) return 0;
    std::uint32_t bits = 0;
    while (x > 1) {
        if ((x & 1) != 0) {
            throw std::invalid_argument("Value is not an exact power of two.");
        }
        x >>= 1;
        ++bits;
    }
    return bits;
}

}  // namespace cachesim
