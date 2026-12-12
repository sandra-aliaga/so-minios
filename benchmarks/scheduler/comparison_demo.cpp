#include "comparison_demo.hpp"

#include <cstddef>
#include <cstdint>
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/debug/style.hpp>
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

// Resumen legible para la demostración. No sustituye las líneas MINIOS_BENCH_RUN, que
// siguen siendo la evidencia que comprueban los scripts.
const char* policy_label(scheduler::PolicyId policy) {
    switch (policy) {
    case scheduler::PolicyId::Fcfs:
        return "FCFS";
    case scheduler::PolicyId::RoundRobin:
        return "Round Robin";
    case scheduler::PolicyId::Lottery:
        return "Lottery";
    }
    return "?";
}

void write_spaces(std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        drivers::serial::write(" ");
    }
}

// Texto ASCII alineado a la izquierda dentro de `width` columnas.
void write_left(const char* text, std::size_t width) {
    std::size_t length = 0;
    while (text[length] != '\0') {
        ++length;
    }
    drivers::serial::write(text);
    write_spaces(width > length ? width - length : 0);
}

// Número alineado a la derecha dentro de `width` columnas.
void write_right(std::uint64_t value, std::size_t width) {
    std::size_t digits = 1;
    for (auto rest = value / 10; rest != 0; rest /= 10) {
        ++digits;
    }
    write_spaces(width > digits ? width - digits : 0);
    drivers::serial::write_decimal(value);
}

// Como write_right, seguido de `*` si es el mejor valor de la columna.
void write_number(std::uint64_t value, std::size_t width, bool best) {
    write_right(value, width);
    if (best) {
        debug::write_styled(debug::style::kGreen, " *");
    } else {
        drivers::serial::write("  ");
    }
}

// Celda "respuesta / turnaround" de 14 columnas para el detalle por tarea.
void write_pair(std::uint64_t response, std::uint64_t turnaround) {
    write_right(response, 4);
    drivers::serial::write(" / ");
    write_right(turnaround, 2);
    write_spaces(5);
}

void print_summary(const PolicyRun* runs, std::size_t count) {
    std::uint64_t best_response = runs[0].total_response;
    std::uint64_t best_turnaround = runs[0].total_turnaround;
    for (std::size_t i = 1; i < count; ++i) {
        best_response =
            runs[i].total_response < best_response ? runs[i].total_response : best_response;
        best_turnaround =
            runs[i].total_turnaround < best_turnaround ? runs[i].total_turnaround : best_turnaround;
    }

    debug::write_subsection("Resultado (en ticks; 1 tick = 10 ms)");
    drivers::serial::write(
        "  Respuesta: hasta que la tarea corre por primera vez. Turnaround: hasta "
        "que termina.\n\n");
    drivers::serial::write("  Política      Preempciones   Respuesta total   Turnaround total   "
                           "Orden de fin\n");
    drivers::serial::write("  -----------   ------------   ---------------   ----------------   "
                           "------------\n");
    for (std::size_t i = 0; i < count; ++i) {
        const auto& run = runs[i];
        drivers::serial::write("  ");
        write_left(policy_label(run.policy), 14);
        write_number(run.preemptions, 10, false);
        write_number(run.total_response, 16, run.total_response == best_response);
        write_number(run.total_turnaround, 17, run.total_turnaround == best_turnaround);
        drivers::serial::write("   ");
        for (std::size_t t = 0; t < kTaskCount; ++t) {
            drivers::serial::write(t == 0 ? "T" : " T");
            drivers::serial::write_decimal(run.order[t]);
        }
        drivers::serial::write("\n");
    }
    drivers::serial::write("\n  ");
    debug::write_styled(debug::style::kGreen, "*");
    drivers::serial::write(" = menor valor de la columna (mejor).\n");

    // Detalle por tarea: muestra a quién perjudica cada política.
    debug::write_subsection("Por tarea (respuesta / turnaround)");
    drivers::serial::write("                    T0 (larga)    T1 (corta)    T2 (corta)\n");
    for (std::size_t i = 0; i < count; ++i) {
        const auto& run = runs[i];
        drivers::serial::write("  ");
        write_left(policy_label(run.policy), 14);
        for (std::size_t t = 0; t < kTaskCount; ++t) {
            write_pair(run.response[t], run.turnaround[t]);
        }
        drivers::serial::write("\n");
    }
    debug::write_subsection("Conclusiones");
    debug::write_ok("FCFS no expulsa: T1 y T2 esperan a que termine T0 (efecto convoy)");
    debug::write_ok("Round Robin reparte la CPU por quantum: responde antes y las tareas cortas "
                    "terminan antes que la larga");
    debug::write_ok("Lottery aplica preempción por quantum con semilla fija reproducible");
    drivers::serial::write("\n");
}

} // namespace

[[noreturn]] void run_scheduler_comparison_demo() {
    // El encabezado sale antes de medir; cada corrida reinicia el temporizador.
    debug::write_section("Demo: comparación de planificadores (FCFS, Round Robin, Lottery)");
    drivers::serial::write("  Las tres políticas ejecutan la misma carga: T0 = ");
    drivers::serial::write_decimal(kBurstTicks[0]);
    drivers::serial::write(" ticks de CPU, T1 = ");
    drivers::serial::write_decimal(kBurstTicks[1]);
    drivers::serial::write(", T2 = ");
    drivers::serial::write_decimal(kBurstTicks[2]);
    drivers::serial::write(", quantum = ");
    drivers::serial::write_decimal(kQuantumTicks);
    drivers::serial::write(" ticks.\n\n");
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

    // Las conclusiones del resumen solo se imprimen si las reglas anteriores se cumplieron.
    const PolicyRun runs[]{fcfs, rr, lottery};
    print_summary(runs, 3);

    drivers::serial::write(
        "MINIOS_SCHED_COMPARE_OK policies=3 fcfs_preempt=0 rr_preempt=real lottery_seed=fixed "
        "convoy=observed\n");
    arch::x86_64::halt_forever();
}

} // namespace minios::benchmarks
