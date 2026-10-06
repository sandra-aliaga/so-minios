#pragma once

#include <cstdint>

namespace minios::process {

using ProcessId = std::uint64_t;
inline constexpr ProcessId kInvalidProcessId = 0;

enum class ProcessState : std::uint8_t { New, Runnable, Running, Blocked, Terminated };

struct ProcessMetrics {
    std::uint64_t runnable_count;
    std::uint64_t running_count;
    std::uint64_t blocked_count;
};

// Los descriptores y las transiciones de estado son privados del gestor de procesos.
ProcessMetrics get_metrics();

} // namespace minios::process
