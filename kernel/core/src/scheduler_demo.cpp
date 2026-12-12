#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/scheduler/metrics.hpp>
#include <minios/scheduler/runtime.hpp>

#include "scheduler_demo.hpp"

namespace minios::core {
extern "C" bool verify_preempted_registers(const volatile std::uint64_t* stop);
namespace {
process::ThreadId first_id{};
unsigned sequence;
volatile std::uint64_t stop_worker;
volatile bool worker_started;
bool registers_preserved;
bool woke_from_idle;

void require(bool condition) {
    if (!condition) {
        panic("Fallo en demo integrada de tareas");
    }
}
void verify_running() {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    const auto metrics = process::get_metrics();
    const auto id = scheduler::current_task();
    const auto snapshot = process::get_snapshot(id);
    require(metrics.running_count == 1 && snapshot.error == process::ProcessError::None &&
            snapshot.snapshot.state == process::ThreadState::Running &&
            process::kernel_stack_intact(id));
    arch::x86_64::restore_interrupts(flags);
}
void cooperative_worker(void* argument) {
    const auto id = reinterpret_cast<std::uintptr_t>(argument);
    for (unsigned round = 0; round < 4; ++round) {
        verify_running();
        require(sequence % 2 == id);
        ++sequence;
        volatile unsigned local = round;
        scheduler::yield_current();
        require(local == round);
    }
    if (id == 0) {
        scheduler::block_current();
        verify_running();
        require(scheduler::sleep_for(2));
        verify_running();
        woke_from_idle = true;
    } else {
        const auto flags = arch::x86_64::save_and_disable_interrupts();
        const auto first = process::get_snapshot(first_id);
        require(first.error == process::ProcessError::None &&
                first.snapshot.state == process::ThreadState::Blocked);
        arch::x86_64::restore_interrupts(flags);
        require(scheduler::wake_task(first_id) == process::ProcessError::None);
        // Permitir que la primera tarea duerma antes de terminar la segunda.
        scheduler::yield_current();
    }
}
void cpu_worker(void*) {
    verify_running();
    worker_started = true;
    registers_preserved = verify_preempted_registers(&stop_worker);
    require(registers_preserved);
    verify_running();
}
void peer_worker(void*) {
    verify_running();
    // El primer trabajador no cede: llegar aquí requiere una preempción real.
    require(worker_started && stop_worker == 0);
    require(scheduler::runtime_snapshot().preemptions > 0);
    require(scheduler::sleep_for(3));
    verify_running();
    stop_worker = 1;
}
} // namespace

[[noreturn]] void run_scheduler_demo(bool preemptive) {
    if (preemptive) {
        debug::write_section("Demo: preempción por temporizador");
        drivers::serial::write("  Una tarea hace un bucle sin ceder la CPU; el temporizador la "
                               "interrumpe\n  para que la otra tarea pueda avanzar.\n\n");
    } else {
        debug::write_section("Demo: planificación cooperativa (Round Robin)");
        drivers::serial::write("  Dos tareas ceden la CPU voluntariamente, se bloquean y "
                               "despiertan; sin tareas\n  listas, la CPU espera en idle.\n\n");
    }
    require(!scheduler::initialize_runtime(preemptive, 0));
    require(scheduler::initialize_runtime(preemptive, 2));
    // La ausencia inicial de candidatos retorna sin cargar un contexto nulo.
    scheduler::run_tasks();
    require(scheduler::runtime_snapshot().dispatches == 0);
    require(scheduler::initialize_runtime(preemptive, 2));
    const auto invalid = scheduler::create_task(nullptr, nullptr);
    require(invalid.error == process::ProcessError::InvalidArgument);
    const auto first =
        scheduler::create_task(preemptive ? cpu_worker : cooperative_worker, nullptr);
    require(first.error == process::ProcessError::None);
    first_id = first.id;
    const auto second = scheduler::create_task(preemptive ? peer_worker : cooperative_worker,
                                               reinterpret_cast<void*>(1));
    require(second.error == process::ProcessError::None);
    const auto selections_before = scheduler::get_metrics().context_switches;
    scheduler::run_tasks();
    const auto runtime = scheduler::runtime_snapshot();
    const auto metrics = process::get_metrics();
    require(metrics.running_count == 0 && metrics.runnable_count == 0 &&
            metrics.blocked_count == 0 && runtime.exits == 2);
    require(process::get_snapshot(first.id).error == process::ProcessError::InvalidId &&
            process::get_snapshot(second.id).error == process::ProcessError::InvalidId &&
            process::kernel_context(first.id) == nullptr &&
            process::kernel_context(second.id) == nullptr);
    require(scheduler::get_metrics().context_switches - selections_before == runtime.dispatches);
    if (preemptive) {
        require(runtime.preemptions >= 2 && registers_preserved && stop_worker == 1);
        debug::write_ok_prefix();
        drivers::serial::write("La segunda tarea corrió sin que la primera cediera: ");
        drivers::serial::write_decimal(runtime.preemptions);
        drivers::serial::write(" preempciones\n");
        debug::write_ok("Los registros de la tarea interrumpida quedaron intactos");
        debug::write_ok_prefix();
        drivers::serial::write("Ambas tareas terminaron (");
        drivers::serial::write_decimal(runtime.dispatches);
        drivers::serial::write(" despachos)\n\n");
        drivers::serial::write(
            "MINIOS_PREEMPT_OK tasks=2 no_yield=1 registers=ok states=ok exited=2\n");
    } else {
        require(sequence == 8 && runtime.yields == 9 && runtime.blocks == 2 &&
                runtime.preemptions == 0 && runtime.idle_waits > 0 && woke_from_idle);
        debug::write_ok_prefix();
        drivers::serial::write("8 turnos alternados cediendo la CPU (");
        drivers::serial::write_decimal(runtime.yields);
        drivers::serial::write(" yields)\n");
        debug::write_ok_prefix();
        drivers::serial::write_decimal(runtime.blocks);
        drivers::serial::write(" bloqueos con su despertar; la CPU esperó en idle ");
        drivers::serial::write_decimal(runtime.idle_waits);
        drivers::serial::write(" veces\n");
        debug::write_ok("0 preempciones: ninguna tarea fue expulsada");
        drivers::serial::write("\n");
        drivers::serial::write(
            "MINIOS_SCHED_COOP_OK tasks=2 turns=8 block=ok wake=ok idle=ok exited=2\n");
    }
    drivers::serial::write("MINIOS_RUNTIME dispatches=");
    drivers::serial::write_decimal(runtime.dispatches);
    drivers::serial::write(" preemptions=");
    drivers::serial::write_decimal(runtime.preemptions);
    drivers::serial::write(" idle_waits=");
    drivers::serial::write_decimal(runtime.idle_waits);
    drivers::serial::write("\n");
    arch::x86_64::halt_forever();
}
} // namespace minios::core
