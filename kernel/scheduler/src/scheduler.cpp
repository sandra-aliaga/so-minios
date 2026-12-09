#include <minios/scheduler/metrics.hpp>
#include <minios/scheduler/scheduler.hpp>

#include "policies/fcfs.hpp"
#include "policies/lottery.hpp"
#include "policies/round_robin.hpp"

namespace minios::scheduler {

namespace {

// El kernel no ejecuta constructores globales: elegir RR al usar el mecanismo.
const SchedulerPolicy* g_active;
SchedulerMetrics g_metrics{PolicyId::RoundRobin, 0, 0};

// Generador xorshift64 para Lottery; semilla distinta de cero requerida.
inline constexpr std::uint64_t kDefaultLotterySeed = 0xdeadbeefcafe1234ULL;
std::uint64_t g_rng_state{kDefaultLotterySeed};

std::uint64_t next_random() {
    g_rng_state ^= g_rng_state << 13;
    g_rng_state ^= g_rng_state >> 7;
    g_rng_state ^= g_rng_state << 17;
    return g_rng_state;
}

// Buffer estático para no usar heap; capacidad igual a la tabla de procesos.
process::RunnableEntry g_entry_buf[process::kMaxThreads];
RunnableThread g_candidate_buf[process::kMaxThreads];

const SchedulerPolicy* find_policy(PolicyId id) {
    if (id == PolicyId::RoundRobin)
        return &round_robin_policy();
    if (id == PolicyId::Fcfs)
        return &fcfs_policy();
    if (id == PolicyId::Lottery)
        return &lottery_policy();
    return nullptr;
}

const SchedulerPolicy& active_policy() {
    return g_active != nullptr ? *g_active : round_robin_policy();
}

} // namespace

process::ThreadId schedule() {
    const std::size_t count = process::get_runnable_entries(g_entry_buf, process::kMaxThreads);

    for (std::size_t i = 0; i < count; ++i) {
        g_candidate_buf[i] = {g_entry_buf[i].id, g_entry_buf[i].ready_sequence, 1u};
    }

    const auto& active = active_policy();
    const std::uint64_t random =
        (active.id == PolicyId::Lottery && count > 0) ? next_random() : 0ULL;
    const SelectionContext ctx{g_candidate_buf, count, random};
    const process::ThreadId chosen = active.select_next(ctx);

    if (chosen == process::kInvalidThreadId)
        return process::kInvalidThreadId;

    if (process::start_running(chosen) != process::ProcessError::None)
        return process::kInvalidThreadId;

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

bool active_policy_preempts() { return active_policy().preempts_on_quantum; }

void set_random_seed(std::uint64_t seed) { g_rng_state = seed != 0 ? seed : kDefaultLotterySeed; }

void reset_metrics() { g_metrics.context_switches = 0; }

SchedulerMetrics get_metrics() {
    SchedulerMetrics snapshot = g_metrics;
    snapshot.runnable_count = process::get_metrics().runnable_count;
    return snapshot;
}

} // namespace minios::scheduler
