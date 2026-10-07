#pragma once

#include <cstdint>

namespace minios::memory {

struct MemoryMetrics {
    std::uint64_t total_pages;
    std::uint64_t free_pages;
    std::uint64_t page_faults;
};

// Una CPU, acceso serializado por el llamador (IF=0 en el kernel).
MemoryMetrics get_metrics();
void record_page_fault();

} // namespace minios::memory
