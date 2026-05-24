#include "TraceParser.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <random>
#include <algorithm>

namespace cachesim {

std::vector<MemAccess> TraceParser::parse(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file) {
        file.open("../" + filepath);
    }
    if (!file) {
        throw std::runtime_error("Unable to open trace file: " + filepath);
    }

    std::vector<MemAccess> accesses;
    std::string line;
    std::uint32_t line_num = 0;

    while (std::getline(file, line)) {
        ++line_num;

        // Skip leading whitespace if present
        std::size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) {
            continue; // Blank line
        }

        if (line[first] == '#') {
            continue; // Comment line
        }

        std::string active_line = line.substr(first);
        std::istringstream iss(active_line);
        char op = '\0';
        std::string addr_str;
        std::string extra;

        if (!(iss >> op >> addr_str) || (iss >> extra)) {
            throw std::runtime_error("line " + std::to_string(line_num) + ": malformed transaction structure");
        }

        if (op != 'R' && op != 'W') {
            throw std::runtime_error("line " + std::to_string(line_num) + ": invalid access operation '" + op + "'");
        }

        std::size_t parsed_len = 0;
        std::uint64_t addr = 0;
        try {
            addr = std::stoull(addr_str, &parsed_len, 0);
        } catch (const std::exception&) {
            throw std::runtime_error("line " + std::to_string(line_num) + ": invalid memory address format");
        }

        if (parsed_len != addr_str.length()) {
            throw std::runtime_error("line " + std::to_string(line_num) + ": extra trailing character in address suffix");
        }

        MemAccess access;
        access.addr = addr;
        access.type = (op == 'R' ? AccessType::READ : AccessType::WRITE);
        access.line_num = line_num;
        accesses.push_back(access);
    }

    return accesses;
}

std::vector<MemAccess> TraceParser::generate(
    std::uint32_t num_accesses,
    std::uint32_t working_set_blocks,
    float temporal_locality,
    float spatial_locality,
    float read_ratio,
    std::uint64_t block_size,
    std::uint64_t seed
) {
    std::vector<MemAccess> generated;
    std::mt19937_64 rng(seed);
    std::uniform_real_distribution<float> dist(0.0F, 1.0F);

    if (working_set_blocks == 0) {
        working_set_blocks = 1;
    }

    std::vector<std::uint64_t> working_set;
    working_set.reserve(working_set_blocks);
    
    // Seed initial working set blocks
    std::uint64_t base_block = 0x1000ULL;
    for (std::uint32_t i = 0; i < working_set_blocks; ++i) {
        working_set.push_back(base_block + i);
    }

    std::uint64_t current_block = base_block;

    for (std::uint32_t i = 0; i < num_accesses; ++i) {
        const float r_val = dist(rng);
        const float t_val = dist(rng);
        
        AccessType type = (dist(rng) < read_ratio) ? AccessType::READ : AccessType::WRITE;

        if (t_val < temporal_locality && !working_set.empty()) {
            // Re-access recent block from working set
            std::size_t idx = static_cast<std::size_t>(rng() % working_set.size());
            current_block = working_set[idx];
        } else if (r_val < spatial_locality) {
            // Access consecutive block (Spatial stride)
            current_block = current_block + 1;
            // Evict and replace a random block in working set
            if (!working_set.empty()) {
                std::size_t idx = static_cast<std::size_t>(rng() % working_set.size());
                working_set[idx] = current_block;
            }
        } else {
            // Completely random block jump
            current_block = rng() % 0x10000000ULL;
            if (!working_set.empty()) {
                std::size_t idx = static_cast<std::size_t>(rng() % working_set.size());
                working_set[idx] = current_block;
            }
        }

        MemAccess access;
        access.addr = current_block * block_size;
        access.type = type;
        access.line_num = i + 1;
        generated.push_back(access);
    }

    return generated;
}

}  // namespace cachesim
