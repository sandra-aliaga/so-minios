#pragma once

#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::scheduler {

// Devuelve el descriptor de la política First Come, First Served.
const SchedulerPolicy& fcfs_policy();

} // namespace minios::scheduler
