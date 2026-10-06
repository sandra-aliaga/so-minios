#pragma once

#include <cstdint>
#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::scheduler {

struct SchedulerMetrics {
    PolicyId active_policy;
    std::uint64_t context_switches;
    std::uint64_t runnable_count;
};

SchedulerMetrics get_metrics();

} // namespace minios::scheduler
