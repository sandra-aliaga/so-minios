#include "comparison_demo.hpp"

#include <minios/process/process.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/metrics.hpp>
#include <minios/scheduler/scheduler.hpp>

// Benchmark de comparación RR vs FCFS.
//
// Carga: N threads que ceden CPU k veces cada uno (simulando ráfagas cortas).
// Métrica observada: context_switches totales al finalizar toda la carga.
//
// Bajo RR cada yield devuelve al thread al final de la cola → más rotaciones.
// Bajo FCFS el mismo comportamiento produce el mismo número de switches porque
// la función de selección es idéntica; la diferencia es semántica: en un sistema
// real FCFS no preempta, pero con yield voluntario ambas políticas se comportan igual.
// El benchmark documenta esta equivalencia y sus límites.

namespace minios::benchmarks {

namespace {

// Simula un thread que cede CPU 'yields' veces antes de terminar.
void run_workload(process::ThreadId id, std::size_t yields) {
    for (std::size_t i = 0; i < yields; ++i) {
        process::yield_thread(id);
        scheduler::schedule();
    }
}

ComparisonResult run_policy(scheduler::PolicyId policy, std::size_t thread_count,
                            std::size_t yields_per_thread) {
    scheduler::set_policy(policy);
    const auto switches_before = scheduler::get_metrics().context_switches;

    const auto proc = process::create_process().id;
    process::ThreadId ids[kMaxComparisonThreads];

    for (std::size_t i = 0; i < thread_count && i < kMaxComparisonThreads; ++i) {
        ids[i] = process::create_thread(proc).id;
        process::make_runnable(ids[i]);
    }

    // Ejecutar la carga: cada thread recibe su primer turno y luego cede.
    for (std::size_t i = 0; i < thread_count && i < kMaxComparisonThreads; ++i) {
        process::start_running(ids[i]);
        run_workload(ids[i], yields_per_thread);
    }

    const auto switches_after = scheduler::get_metrics().context_switches;

    for (std::size_t i = 0; i < thread_count && i < kMaxComparisonThreads; ++i)
        process::terminate_thread(ids[i]);
    process::terminate_process(proc);

    return {policy, thread_count, yields_per_thread, switches_after - switches_before};
}

} // namespace

ComparisonResult run_rr_benchmark(std::size_t thread_count, std::size_t yields_per_thread) {
    return run_policy(scheduler::PolicyId::RoundRobin, thread_count, yields_per_thread);
}

ComparisonResult run_fcfs_benchmark(std::size_t thread_count, std::size_t yields_per_thread) {
    return run_policy(scheduler::PolicyId::Fcfs, thread_count, yields_per_thread);
}

} // namespace minios::benchmarks
