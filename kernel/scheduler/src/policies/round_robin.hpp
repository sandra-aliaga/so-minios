#pragma once

#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::scheduler {

// Devuelve el descriptor de la política Round Robin.
const SchedulerPolicy& round_robin_policy();

} // namespace minios::scheduler
