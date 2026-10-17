#include <minios/scheduler/metrics.hpp>
#include <minios/scheduler/scheduler.hpp>

#include "policies/round_robin.hpp"

namespace minios::scheduler {

namespace {

// El kernel no ejecuta constructores globales: elegir RR al usar el mecanismo.
const SchedulerPolicy* g_active;
SchedulerMetrics g_metrics{PolicyId::RoundRobin, 0, 0};

// Buffer estático para no usar heap; capacidad igual a la tabla de procesos.
process::RunnableEntry g_entry_buf[process::kMaxProcesses];
RunnableProcess g_candidate_buf[process::kMaxProcesses];

const SchedulerPolicy* find_policy(PolicyId id) {
    if (id == PolicyId::RoundRobin) {
        return &round_robin_policy();
    }
    return nullptr;
}

} // namespace

process::ProcessId schedule() {
    const std::size_t count = process::get_runnable_entries(g_entry_buf, process::kMaxProcesses);

    for (std::size_t i = 0; i < count; ++i) {
        g_candidate_buf[i] = {g_entry_buf[i].id, g_entry_buf[i].ready_sequence, 1u};
    }

    // random_value = 0: RR no lo usa; Lottery lo consumirá cuando se implemente.
    const SelectionContext ctx{g_candidate_buf, count, 0};
    const auto& active = g_active != nullptr ? *g_active : round_robin_policy();
    const process::ProcessId chosen = active.select_next(ctx);

    if (chosen == process::kInvalidProcessId)
        return process::kInvalidProcessId;

    if (process::start_running(chosen) != process::ProcessError::None)
        return process::kInvalidProcessId;

    ++g_metrics.context_switches;
    return chosen;
}

PolicyChangeResult set_policy(PolicyId policy) {
    const SchedulerPolicy* p = find_policy(policy);
    if (!p)
        return PolicyChangeResult::Unsupported;
    g_active = p;
    g_metrics.active_policy = policy;
    return PolicyChangeResult::Applied;
}

SchedulerMetrics get_metrics() {
    SchedulerMetrics snapshot = g_metrics;
    snapshot.runnable_count = process::get_metrics().runnable_count;
    return snapshot;
}

} // namespace minios::scheduler
