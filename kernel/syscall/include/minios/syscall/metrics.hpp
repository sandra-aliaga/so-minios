#pragma once

#include <cstdint>

namespace minios::syscall {

struct SyscallMetrics {
    std::uint64_t total_calls;
    std::uint64_t rejected_calls;
};

SyscallMetrics get_metrics();

} // namespace minios::syscall
