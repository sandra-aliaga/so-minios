#pragma once

#include <cstdint>

namespace minios::sync {

struct SyncMetrics {
    std::uint64_t acquisitions;
    std::uint64_t contentions;
    std::uint64_t blocked_count;
};

SyncMetrics get_metrics();

} // namespace minios::sync
