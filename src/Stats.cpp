#include "Stats.h"
#include <iomanip>
#include <sstream>
#include <iostream>

namespace cachesim {

std::string CacheStats::toJson() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(6);
    os << "{\n"
       << "  \"total_accesses\": " << total_accesses << ",\n"
       << "  \"hits\": " << hits << ",\n"
       << "  \"misses\": " << misses << ",\n"
       << "  \"hit_rate\": " << hitRate() << ",\n"
       << "  \"miss_rate\": " << missRate() << ",\n"
       << "  \"cold_misses\": " << cold_misses << ",\n"
       << "  \"conflict_misses\": " << conflict_misses << ",\n"
       << "  \"capacity_misses\": " << capacity_misses << ",\n"
       << "  \"cold_miss_rate\": " << coldMissRate() << ",\n"
       << "  \"conflict_miss_rate\": " << conflictMissRate() << ",\n"
       << "  \"capacity_miss_rate\": " << capacityMissRate() << ",\n"
       << "  \"write_hits\": " << write_hits << ",\n"
       << "  \"write_misses\": " << write_misses << ",\n"
       << "  \"writebacks\": " << writebacks << ",\n"
       << "  \"reads\": " << reads << ",\n"
       << "  \"writes\": " << writes << ",\n"
       << "  \"prefetch_issued\": " << prefetch.issued << ",\n"
       << "  \"prefetch_used\": " << prefetch.used << ",\n"
       << "  \"prefetch_accuracy\": " << prefetch.accuracy() << "\n"
       << "}";
    return os.str();
}

std::string CacheStats::toCsv() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(6);
    os << "Metric,Value\n"
       << "total_accesses," << total_accesses << "\n"
       << "hits," << hits << "\n"
       << "misses," << misses << "\n"
       << "hit_rate," << hitRate() << "\n"
       << "miss_rate," << missRate() << "\n"
       << "cold_misses," << cold_misses << "\n"
       << "conflict_misses," << conflict_misses << "\n"
       << "capacity_misses," << capacity_misses << "\n"
       << "write_hits," << write_hits << "\n"
       << "write_misses," << write_misses << "\n"
       << "writebacks," << writebacks << "\n"
       << "reads," << reads << "\n"
       << "writes," << writes << "\n"
       << "prefetch_issued," << prefetch.issued << "\n"
       << "prefetch_used," << prefetch.used << "\n"
       << "prefetch_wasted," << prefetch.wasted << "\n"
       << "prefetch_accuracy," << prefetch.accuracy() << "\n";
    return os.str();
}

void CacheStats::prettyPrint() const {
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "==================================================\n"
              << "            CACHE SIMULATION METRICS              \n"
              << "==================================================\n"
              << "Total Accesses:       " << total_accesses << "\n"
              << "Reads:                " << reads << "\n"
              << "Writes:               " << writes << "\n"
              << "--------------------------------------------------\n"
              << "Cache Hits:           " << hits << " (" << hitRate() * 100.0 << "%)\n"
              << "Cache Misses:         " << misses << " (" << missRate() * 100.0 << "%)\n"
              << "--------------------------------------------------\n"
              << "Miss Breakdown (Hill's 3C Classification):\n"
              << "  Compulsory (Cold):  " << cold_misses << " (" << coldMissRate() * 100.0 << "% of misses)\n"
              << "  Set Conflict:       " << conflict_misses << " (" << conflictMissRate() * 100.0 << "% of misses)\n"
              << "  Global Capacity:    " << capacity_misses << " (" << capacityMissRate() * 100.0 << "% of misses)\n"
              << "--------------------------------------------------\n"
              << "Write Coherence Actions:\n"
              << "  Write Hits:         " << write_hits << "\n"
              << "  Write Misses:       " << write_misses << "\n"
              << "  Dirty Writebacks:   " << writebacks << "\n"
              << "--------------------------------------------------\n"
              << "Speculative Prefetching:\n"
              << "  Issued Prefetches:  " << prefetch.issued << "\n"
              << "  Consumed Prefetches:" << prefetch.used << "\n"
              << "  Wasted Prefetches:  " << prefetch.wasted << "\n"
              << "  Prefetch Accuracy:  " << prefetch.accuracy() * 100.0 << "%\n"
              << "==================================================\n";
}

std::string HierarchyStats::toJson() const {
    std::ostringstream os;
    os << std::fixed << std::setprecision(6);
    os << "{\n"
       << "  \"l1\": " << l1.toJson() << ",\n"
       << "  \"l2\": " << l2.toJson() << ",\n"
       << "  \"main_mem_accesses\": " << main_mem_accesses << ",\n"
       << "  \"amat\": " << amat << "\n"
       << "}";
    return os.str();
}

}  // namespace cachesim
