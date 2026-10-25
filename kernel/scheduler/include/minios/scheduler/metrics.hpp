#pragma once

#include <cstdint>
#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::scheduler {

struct SchedulerMetrics {
    PolicyId active_policy;
    // Cuenta selecciones exitosas; RuntimeSnapshot cuenta las entradas reales a tareas.
    std::uint64_t context_switches;
    std::uint64_t runnable_count;
};

// Una CPU con IF=0; runnable_count refleja el estado actual del gestor de procesos.
SchedulerMetrics get_metrics();

} // namespace minios::scheduler
