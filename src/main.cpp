#include "Cache.h"
#include "CacheHierarchy.h"
#include "TraceParser.h"
#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>
#include <filesystem>
#include <cmath>
#include <fstream>
#include <algorithm>

using namespace cachesim;

namespace {

ReplacementPolicy parse_replacement(const std::string& str) {
    if (str == "LRU") return ReplacementPolicy::LRU;
    if (str == "FIFO") return ReplacementPolicy::FIFO;
    if (str == "PLRU") return ReplacementPolicy::PLRU;
    throw std::invalid_argument("Invalid replacement policy: " + str);
}

std::string trim_spaces(const std::string& str) {
    auto start = std::find_if_not(str.begin(), str.end(), [](unsigned char ch) {
        return std::isspace(ch);
    });
    auto end = std::find_if_not(str.rbegin(), str.rend(), [](unsigned char ch) {
        return std::isspace(ch);
    }).base();
    return start < end ? std::string(start, end) : std::string();
}

bool perform_cli_validation(const std::string& validate_file, const CacheStats& stats) {
    std::ifstream file(validate_file);
    if (!file) {
        std::cerr << "Validation Error: Unable to open validation file: " << validate_file << "\n";
        return false;
    }

    std::string line;
    bool all_passed = true;

    while (std::getline(file, line)) {
        // Strip comment hashes
        auto hash_pos = line.find('#');
        if (hash_pos != std::string::npos) {
            line = line.substr(0, hash_pos);
        }

        line = trim_spaces(line);
        if (line.empty()) continue;

        auto delim_pos = line.find('=');
        if (delim_pos == std::string::npos) {
            delim_pos = line.find(':');
        }

        if (delim_pos == std::string::npos) {
            continue;
        }

        std::string key = trim_spaces(line.substr(0, delim_pos));
        std::string val_str = trim_spaces(line.substr(delim_pos + 1));
        if (key.empty() || val_str.empty()) continue;

        try {
            if (key == "total_accesses") {
                std::uint64_t expected = std::stoull(val_str);
                if (stats.total_accesses != expected) {
                    std::cerr << "Validation FAIL: total_accesses expected=" << expected << " actual=" << stats.total_accesses << "\n";
                    all_passed = false;
                }
            } else if (key == "hits") {
                std::uint64_t expected = std::stoull(val_str);
                if (stats.hits != expected) {
                    std::cerr << "Validation FAIL: hits expected=" << expected << " actual=" << stats.hits << "\n";
                    all_passed = false;
                }
            } else if (key == "misses") {
                std::uint64_t expected = std::stoull(val_str);
                if (stats.misses != expected) {
                    std::cerr << "Validation FAIL: misses expected=" << expected << " actual=" << stats.misses << "\n";
                    all_passed = false;
                }
            } else if (key == "cold_misses") {
                std::uint64_t expected = std::stoull(val_str);
                if (stats.cold_misses != expected) {
                    std::cerr << "Validation FAIL: cold_misses expected=" << expected << " actual=" << stats.cold_misses << "\n";
                    all_passed = false;
                }
            } else if (key == "conflict_misses") {
                std::uint64_t expected = std::stoull(val_str);
                if (stats.conflict_misses != expected) {
                    std::cerr << "Validation FAIL: conflict_misses expected=" << expected << " actual=" << stats.conflict_misses << "\n";
                    all_passed = false;
                }
            } else if (key == "capacity_misses") {
                std::uint64_t expected = std::stoull(val_str);
                if (stats.capacity_misses != expected) {
                    std::cerr << "Validation FAIL: capacity_misses expected=" << expected << " actual=" << stats.capacity_misses << "\n";
                    all_passed = false;
                }
            } else if (key == "writebacks") {
                std::uint64_t expected = std::stoull(val_str);
                if (stats.writebacks != expected) {
                    std::cerr << "Validation FAIL: writebacks expected=" << expected << " actual=" << stats.writebacks << "\n";
                    all_passed = false;
                }
            } else if (key == "hit_rate") {
                double expected = std::stod(val_str);
                double actual = stats.hitRate();
                if (std::abs(actual - expected) > 0.001) {
                    std::cerr << "Validation FAIL: hit_rate expected=" << expected << " actual=" << actual << "\n";
                    all_passed = false;
                }
            } else if (key == "miss_rate") {
                double expected = std::stod(val_str);
                double actual = stats.missRate();
                if (std::abs(actual - expected) > 0.001) {
                    std::cerr << "Validation FAIL: miss_rate expected=" << expected << " actual=" << actual << "\n";
                    all_passed = false;
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "Validation Error: Parsing metric '" << key << "' (" << e.what() << ")\n";
            all_passed = false;
        }
    }
    return all_passed;
}

void print_comparisons_table(const std::vector<MemAccess>& trace, std::uint64_t block_size) {
    const std::vector<std::pair<std::string, CacheConfig>> configs = {
        {"16KB 2-way LRU WB", CacheConfig{.size_kb = 16, .block_size = static_cast<std::uint32_t>(block_size), .associativity = 2, .replacement = ReplacementPolicy::LRU}},
        {"32KB 1-way LRU WB", CacheConfig{.size_kb = 32, .block_size = static_cast<std::uint32_t>(block_size), .associativity = 1, .replacement = ReplacementPolicy::LRU}},
        {"32KB 2-way LRU WB", CacheConfig{.size_kb = 32, .block_size = static_cast<std::uint32_t>(block_size), .associativity = 2, .replacement = ReplacementPolicy::LRU}},
        {"32KB 4-way LRU WB", CacheConfig{.size_kb = 32, .block_size = static_cast<std::uint32_t>(block_size), .associativity = 4, .replacement = ReplacementPolicy::LRU}},
        {"32KB 4-way FIFO WB", CacheConfig{.size_kb = 32, .block_size = static_cast<std::uint32_t>(block_size), .associativity = 4, .replacement = ReplacementPolicy::FIFO}},
        {"32KB 4-way PLRU WB", CacheConfig{.size_kb = 32, .block_size = static_cast<std::uint32_t>(block_size), .associativity = 4, .replacement = ReplacementPolicy::PLRU}},
        {"64KB 8-way LRU WB", CacheConfig{.size_kb = 64, .block_size = static_cast<std::uint32_t>(block_size), .associativity = 8, .replacement = ReplacementPolicy::LRU}},
        {"128KB 16-way LRU WB", CacheConfig{.size_kb = 128, .block_size = static_cast<std::uint32_t>(block_size), .associativity = 16, .replacement = ReplacementPolicy::LRU}}
    };

    std::cout << "---------------------------------------------------------------------------------\n"
              << "  Config                              | Hit Rate | Cold% | Conflict% | Capacity%\n"
              << "---------------------------------------------------------------------------------\n";
              
    for (const auto& entry : configs) {
        Cache sim(entry.second);
        for (const auto& access : trace) {
            sim.access(access.addr, access.type);
        }
        const auto s = sim.getStats();
        
        std::cout << std::left << std::setw(38) << entry.first << "| " 
                  << std::fixed << std::setprecision(1) << (s.hitRate() * 100.0) << "%    | "
                  << std::setw(6) << static_cast<int>(s.coldMissRate() * 100.0) << "% | "
                  << std::setw(10) << static_cast<int>(s.conflictMissRate() * 100.0) << "% | "
                  << static_cast<int>(s.capacityMissRate() * 100.0) << "%\n";
    }
    std::cout << "---------------------------------------------------------------------------------\n";
}

}  // namespace

int main(int argc, char** argv) {
    try {
        CacheConfig l1_cfg;
        CacheConfig l2_cfg{.size_kb = 256, .block_size = 64, .associativity = 8, .replacement = ReplacementPolicy::PLRU, .name = "L2"};
        
        std::string trace_file;
        std::string validate_file;
        std::uint32_t generate_count = 0;
        bool use_l2 = false;
        bool verbose = false;
        bool json = false;
        bool compare = false;

        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            
            auto get_value = [&](const std::string& name) -> std::string {
                if (i + 1 >= argc) {
                    throw std::invalid_argument(name + " requires an associated value.");
                }
                return argv[++i];
            };

            if (arg == "--size") {
                l1_cfg.size_kb = static_cast<std::uint32_t>(std::stoul(get_value(arg)));
            } else if (arg == "--block") {
                l1_cfg.block_size = static_cast<std::uint32_t>(std::stoul(get_value(arg)));
                l2_cfg.block_size = l1_cfg.block_size;
            } else if (arg == "--ways") {
                l1_cfg.associativity = static_cast<std::uint32_t>(std::stoul(get_value(arg)));
            } else if (arg == "--policy") {
                l1_cfg.replacement = parse_replacement(get_value(arg));
            } else if (arg == "--write-back") {
                l1_cfg.write_policy = WritePolicy::WRITE_BACK;
            } else if (arg == "--write-through") {
                l1_cfg.write_policy = WritePolicy::WRITE_THROUGH;
            } else if (arg == "--write-alloc") {
                l1_cfg.write_alloc = WriteAlloc::WRITE_ALLOCATE;
            } else if (arg == "--no-write-alloc") {
                l1_cfg.write_alloc = WriteAlloc::NO_WRITE_ALLOCATE;
            } else if (arg == "--prefetch") {
                l1_cfg.prefetch_degree = static_cast<std::uint32_t>(std::stoul(get_value(arg)));
            } else if (arg == "--trace") {
                trace_file = get_value(arg);
            } else if (arg == "--generate") {
                generate_count = static_cast<std::uint32_t>(std::stoul(get_value(arg)));
            } else if (arg == "--l2") {
                use_l2 = true;
            } else if (arg == "--l2-size") {
                l2_cfg.size_kb = static_cast<std::uint32_t>(std::stoul(get_value(arg)));
            } else if (arg == "--l2-ways") {
                l2_cfg.associativity = static_cast<std::uint32_t>(std::stoul(get_value(arg)));
            } else if (arg == "--verbose") {
                verbose = true;
            } else if (arg == "--json") {
                json = true;
            } else if (arg == "--validate") {
                validate_file = get_value(arg);
            } else if (arg == "--compare") {
                compare = true;
            } else {
                std::cerr << "Error: Unknown argument '" << arg << "'\n";
                return 2;
            }
        }

        // Trace transactions loader
        std::vector<MemAccess> trace;
        if (generate_count > 0) {
            trace = TraceParser::generate(generate_count, 32, 0.6F, 0.7F, 0.8F, l1_cfg.block_size);
        } else if (!trace_file.empty()) {
            trace = TraceParser::parse(trace_file);
        }

        if (compare) {
            print_comparisons_table(trace, l1_cfg.block_size);
            return 0;
        }

        if (use_l2) {
            CacheHierarchy hierarchy(l1_cfg, l2_cfg);
            for (const auto& access : trace) {
                const auto res = hierarchy.access(access.addr, access.type);
                if (verbose) {
                    std::cout << to_string(access.type) << " 0x" << std::hex << access.addr << std::dec
                              << " tag=" << res.tag << " index=" << res.index << " offset=" << res.offset
                              << " " << (res.hit ? "HIT" : "MISS") << " " << to_string(res.miss_type)
                              << " set=" << res.index << " cycles=" << res.cycles << "\n";
                }
            }
            
            if (!validate_file.empty()) {
                const bool passed = perform_cli_validation(validate_file, hierarchy.getStats().l1);
                if (!passed) {
                    std::cerr << "Hierarchy validation FAILED.\n";
                    return 1;
                }
                std::cout << "Hierarchy validation PASSED.\n";
                return 0;
            }

            if (json) {
                std::cout << hierarchy.toJson() << "\n";
            } else {
                std::cout << "\n=== LEVEL-1 CACHE STATS ===\n";
                hierarchy.getStats().l1.prettyPrint();
                std::cout << "\n=== LEVEL-2 CACHE STATS ===\n";
                hierarchy.getStats().l2.prettyPrint();
                std::cout << "\n=== HIERARCHY GLOBAL STATS ===\n"
                          << "Main Memory Accesses: " << hierarchy.getStats().main_mem_accesses << "\n"
                          << "AMAT Latency:          " << hierarchy.getStats().amat << " cycles\n";
            }
            return 0;
        }

        Cache cache(l1_cfg);
        for (const auto& access : trace) {
            const auto res = cache.access(access.addr, access.type);
            if (verbose) {
                std::cout << to_string(access.type) << " 0x" << std::hex << access.addr << std::dec
                          << " tag=" << res.tag << " index=" << res.index << " offset=" << res.offset
                          << " " << (res.hit ? "HIT" : "MISS") << " " << to_string(res.miss_type)
                          << " set=" << res.index << " cycles=" << res.cycles << "\n";
            }
        }

        if (!validate_file.empty()) {
            const bool passed = perform_cli_validation(validate_file, cache.getStats());
            if (!passed) {
                std::cerr << "Single-level cache validation FAILED.\n";
                return 1;
            }
            std::cout << "Single-level cache validation PASSED.\n";
            return 0;
        }

        if (json) {
            std::cout << cache.toJson() << "\n";
        } else {
            cache.getStats().prettyPrint();
        }

    } catch (const std::exception& e) {
        std::cerr << "Cache Simulator Error: " << e.what() << "\n";
        return 2;
    }
    return 0;
}
