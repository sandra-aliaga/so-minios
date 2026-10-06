#pragma once

#include <cstdint>

namespace minios::memory {

struct MemoryMetrics {
    std::uint64_t total_pages;
    std::uint64_t free_pages;
    std::uint64_t page_faults;
};

MemoryMetrics get_metrics();

} // namespace minios::memory
