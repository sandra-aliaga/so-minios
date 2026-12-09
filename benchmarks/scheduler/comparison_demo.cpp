#include "comparison_demo.hpp"

#include <cstddef>
#include <cstdint>
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/core/panic.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/drivers/timer.hpp>
#include <minios/scheduler/metrics.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/scheduler/scheduler.hpp>

namespace minios::benchmarks {

namespace {

inline constexpr std::size_t kTaskCount = 3;
inline constexpr std::uint32_t kQuantumTicks = 3;
// Ráfagas en ticks activos (PIT a 100 Hz = 10 ms/tick): una tarea larga seguida de dos cortas
// para observar el efecto convoy en FCFS frente al reparto por quantum de RR y Lottery.
inline constexpr std::uint64_t kBurstTicks[kTaskCount]{10, 3, 3};
inline constexpr std::uint64_t kLotterySeed = 0x5eed1234cafe9001ULL;

struct PolicyRun {
    scheduler::PolicyId policy;
    std::uint64_t dispatches;
    std::uint64_t preemptions;
    std::uint64_t switches;
    unsigned order[kTaskCount];
    std::uint64_t response[kTaskCount];
    std::uint64_t turnaround[kTaskCount];
    std::uint64_t total_response;
    std::uint64_t total_turnaround;
};

volatile std::uint64_t g_iterations[kTaskCount]{};
std::uint64_t g_first_tick[kTaskCount]{};
std::uint64_t g_finish_tick[kTaskCount]{};
unsigned g_order[kTaskCount]{};
std::size_t g_completed = 0;

void require(bool condition) {
    if (!condition) {
        core::panic("Fallo en comparativa de planificacion B9");
    }
}

const char* policy_name(scheduler::PolicyId policy) {
    switch (policy) {
    case scheduler::PolicyId::Fcfs:
        return "fcfs";
    case scheduler::PolicyId::RoundRobin:
        return "round_robin";
    case scheduler::PolicyId::Lottery:
        return "lottery";
    }
    return "unknown";
}

// Carga CPU-bound sin cesión voluntaria: consume exactamente kBurstTicks[index] ticks mientras
// esta tarea está en ejecución. Si el coordinador la suspende, sincroniza al reanudar sin
// acreditarse los ticks consumidos por otras tareas.
void cpu_burst_task(void* argument) {
    const auto index = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(argument));
    require(index < kTaskCount);

    const auto init_flags = arch::x86_64::save_and_disable_interrupts();
    std::uint64_t last_dispatches = scheduler::runtime_snapshot().dispatches;
    std::uint64_t last_tick = drivers::timer::snapshot().ticks;
    arch::x86_64::restore_interrupts(init_flags);
    g_first_tick[index] = last_tick;

    std::uint64_t worked = 0;
    while (worked < kBurstTicks[index]) {
        for (unsigned spin = 0; spin < 256; ++spin) {
            ++g_iterations[index];
        }
        // Lectura atómica del par (dispatches, ticks) para que una preempción no divida ambos.
        const auto flags = arch::x86_64::save_and_disable_interrupts();
        const auto now_dispatches = scheduler::runtime_snapshot().dispatches;
        const auto now_tick = drivers::timer::snapshot().ticks;
        arch::x86_64::restore_interrupts(flags);
        if (now_dispatches != last_dispatches) {
            last_dispatches = now_dispatches;
            last_tick = now_tick;
            continue;
        }
        if (now_tick > last_tick) {
            worked += now_tick - last_tick;
            last_tick = now_tick;
        }
    }

    g_finish_tick[index] = drivers::timer::snapshot().ticks;
    require(g_completed < kTaskCount);
    g_order[g_completed++] = static_cast<unsigned>(index);
}

void write_triple(const std::uint64_t values[kTaskCount]) {
    for (std::size_t i = 0; i < kTaskCount; ++i) {
        if (i != 0) {
            drivers::serial::write(",");
        }
        drivers::serial::write_decimal(values[i]);
    }
}

void write_order(const unsigned values[kTaskCount]) {
    for (std::size_t i = 0; i < kTaskCount; ++i) {
        if (i != 0) {
            drivers::serial::write(",");
        }
        drivers::serial::write_decimal(values[i]);
    }
}

void print_run(const PolicyRun& run) {
    drivers::serial::write("MINIOS_BENCH_RUN policy=");
    drivers::serial::write(policy_name(run.policy));
    if (run.policy == scheduler::PolicyId::Lottery) {
        drivers::serial::write(" seed=");
        drivers::serial::write_hex(kLotterySeed);
    }
    drivers::serial::write(" quantum=");
    drivers::serial::write_decimal(kQuantumTicks);
    drivers::serial::write(" tasks=");
    drivers::serial::write_decimal(kTaskCount);
    drivers::serial::write(" dispatches=");
    drivers::serial::write_decimal(run.dispatches);
    drivers::serial::write(" preemptions=");
    drivers::serial::write_decimal(run.preemptions);
    drivers::serial::write(" switches=");
    drivers::serial::write_decimal(run.switches);
    drivers::serial::write(" order=");
    write_order(run.order);
    drivers::serial::write(" resp=");
    write_triple(run.response);
    drivers::serial::write(" turn=");
    write_triple(run.turnaround);
    drivers::serial::write(" total_resp=");
    drivers::serial::write_decimal(run.total_response);
    drivers::serial::write(" total_turn=");
    drivers::serial::write_decimal(run.total_turnaround);
    drivers::serial::write("\n");
}

PolicyRun execute_policy(scheduler::PolicyId policy) {
    require(scheduler::set_policy(policy) == scheduler::PolicyChangeResult::Applied);
    scheduler::reset_metrics();
    scheduler::set_random_seed(kLotterySeed);

    for (std::size_t i = 0; i < kTaskCount; ++i) {
        g_iterations[i] = 0;
        g_first_tick[i] = 0;
        g_finish_tick[i] = 0;
        g_order[i] = 0;
    }
    g_completed = 0;

    require(scheduler::initialize_runtime(true, kQuantumTicks));
    for (std::uintptr_t i = 0; i < kTaskCount; ++i) {
        require(scheduler::create_task(cpu_burst_task, reinterpret_cast<void*>(i)).error ==
                process::ProcessError::None);
    }
    scheduler::run_tasks();

    const auto runtime = scheduler::runtime_snapshot();
    const auto sched = scheduler::get_metrics();
    const auto proc = process::get_metrics();
    require(proc.running_count == 0 && proc.runnable_count == 0 && proc.blocked_count == 0);
    require(runtime.exits == kTaskCount && runtime.user_faults == 0 && g_completed == kTaskCount);
    require(sched.active_policy == policy && sched.context_switches == runtime.dispatches);

    PolicyRun result{};
    result.policy = policy;
    result.dispatches = runtime.dispatches;
    result.preemptions = runtime.preemptions;
    result.switches = sched.context_switches;

    bool seen[kTaskCount]{};
    for (std::size_t i = 0; i < kTaskCount; ++i) {
        require(g_iterations[i] > 0 && g_finish_tick[i] >= g_first_tick[i]);
        require(g_order[i] < kTaskCount && !seen[g_order[i]]);
        seen[g_order[i]] = true;
        result.order[i] = g_order[i];
        result.response[i] = g_first_tick[i];
        result.turnaround[i] = g_finish_tick[i];
        result.total_response += g_first_tick[i];
        result.total_turnaround += g_finish_tick[i];
    }

    print_run(result);
    return result;
}

} // namespace

[[noreturn]] void run_scheduler_comparison_demo() {
    const auto fcfs = execute_policy(scheduler::PolicyId::Fcfs);
    const auto rr = execute_policy(scheduler::PolicyId::RoundRobin);
    const auto lottery = execute_policy(scheduler::PolicyId::Lottery);

    // Restaurar la política por defecto tras finalizar el experimento.
    require(scheduler::set_policy(scheduler::PolicyId::RoundRobin) ==
            scheduler::PolicyChangeResult::Applied);

    // Reglas de FCFS no preemptivo: cero preempciones, 1 despacho por tarea y orden FIFO exacto.
    require(fcfs.preemptions == 0 && fcfs.dispatches == kTaskCount);
    require(fcfs.order[0] == 0 && fcfs.order[1] == 1 && fcfs.order[2] == 2);
    require(fcfs.response[0] < fcfs.response[1] && fcfs.response[1] < fcfs.response[2]);

    // Reglas de Round Robin: preempción real por quantum, menor respuesta total y las dos
    // tareas cortas terminan antes que la tarea larga (mitiga el efecto convoy).
    require(rr.preemptions >= 4 && rr.dispatches > fcfs.dispatches);
    require(rr.total_response < fcfs.total_response);
    require(rr.turnaround[1] < rr.turnaround[0] && rr.turnaround[2] < rr.turnaround[0]);

    // Reglas de Lottery: preempción real por quantum con semilla determinista fija.
    require(lottery.preemptions >= 2 && lottery.dispatches > fcfs.dispatches);

    drivers::serial::write(
        "MINIOS_SCHED_COMPARE_OK policies=3 fcfs_preempt=0 rr_preempt=real lottery_seed=fixed "
        "convoy=observed\n");
    arch::x86_64::halt_forever();
}

} // namespace minios::benchmarks
