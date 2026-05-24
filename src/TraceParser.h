#ifndef TRACEPARSER_H
#define TRACEPARSER_H

#include "Types.h"
#include <vector>
#include <string>

namespace cachesim {

class TraceParser {
public:
    // Format: one access per line:
    //   "R 0x1a2b3c4d" — read
    //   "W 0x1a2b3c4d" — write
    //   Lines starting with '#' are comments, blank lines skipped.
    // Throws std::runtime_error("line N: <reason>") on malformed input.
    static std::vector<MemAccess> parse(const std::string& filepath);

    // Generates synthetic trace with controlled locality:
    //   temporal_locality: 0.0 = random, 1.0 = always re-access recent blocks
    //   spatial_locality:  0.0 = random, 1.0 = always access adjacent block
    //   read_ratio:        fraction of accesses that are reads [0.0, 1.0]
    //   seed:              for reproducibility
    static std::vector<MemAccess> generate(
        std::uint32_t num_accesses,
        std::uint32_t working_set_blocks,
        float temporal_locality,
        float spatial_locality,
        float read_ratio,
        std::uint64_t block_size,
        std::uint64_t seed = 42
    );
};

}  // namespace cachesim

#endif // TRACEPARSER_H
