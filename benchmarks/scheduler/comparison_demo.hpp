#pragma once

#include <cstddef>
#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::benchmarks {

inline constexpr std::size_t kMaxComparisonThreads = 16;

struct ComparisonResult {
    scheduler::PolicyId policy;
    std::size_t thread_count;
    std::size_t yields_per_thread;
    std::uint64_t context_switches;
};

// Ejecuta la misma carga bajo Round Robin y devuelve las métricas reales.
ComparisonResult run_rr_benchmark(std::size_t thread_count, std::size_t yields_per_thread);

// Ejecuta la misma carga bajo FCFS y devuelve las métricas reales.
ComparisonResult run_fcfs_benchmark(std::size_t thread_count, std::size_t yields_per_thread);

} // namespace minios::benchmarks
