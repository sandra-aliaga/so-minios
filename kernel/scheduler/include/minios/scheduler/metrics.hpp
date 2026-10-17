#pragma once

#include <cstdint>
#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::scheduler {

struct SchedulerMetrics {
    PolicyId active_policy;
    // En B3 cuenta selecciones exitosas; el cambio físico de contexto se integra en J2.
    std::uint64_t context_switches;
    std::uint64_t runnable_count;
};

// Una CPU con IF=0; runnable_count refleja el estado actual del gestor de procesos.
SchedulerMetrics get_metrics();

} // namespace minios::scheduler
