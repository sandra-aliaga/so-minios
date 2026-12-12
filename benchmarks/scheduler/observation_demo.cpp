#include <minios/arch/x86_64/cpu.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/monitor/snapshot.hpp>

#include "observation_demo.hpp"

namespace minios::benchmarks {
namespace {
process::ThreadId ids[2];
monitor::ExecutionSnapshot samples[8];
bool resumed;
void require(bool condition) {
    if (!condition) {
        core::panic("Invariante rota en demo de observación");
    }
}
void collect(unsigned slot, std::size_t count) {
    require(monitor::capture(ids, count, samples[slot]) == monitor::SnapshotError::None);
}
void check_states(unsigned slot, process::ThreadState first, process::ThreadState second) {
    require(samples[slot].tasks[0].state == first && samples[slot].tasks[1].state == second &&
            samples[slot].threads.running_count == 1);
}
void first_worker(void*) {
    collect(2, 2);
    scheduler::block_current();
    collect(4, 2);
    require(scheduler::sleep_for(2));
    collect(6, 1);
    resumed = true;
}
void second_worker(void*) {
    collect(3, 2);
    require(scheduler::wake_task(ids[0]) == process::ProcessError::None);
    scheduler::yield_current();
    collect(5, 2);
}
const char* state_label(process::ThreadState state) {
    switch (state) {
    case process::ThreadState::New:
        return "nueva";
    case process::ThreadState::Runnable:
        return "lista";
    case process::ThreadState::Running:
        return "corriendo";
    case process::ThreadState::Blocked:
        return "bloqueada";
    case process::ThreadState::Terminated:
        return "terminada";
    }
    return "?";
}
void write_cell(const char* text, std::size_t width) {
    std::size_t length = 0;
    while (text[length] != '\0') {
        ++length;
    }
    drivers::serial::write(text);
    for (; length < width; ++length) {
        drivers::serial::write(" ");
    }
}
// Resume las ocho instantáneas en una tabla: estado de cada tarea y páginas libres.
void print_timeline(const char* const* phases) {
    debug::write_subsection("Resumen de las instantáneas");
    drivers::serial::write("  Fase        t");
    drivers::serial::write_decimal(ids[0].value);
    drivers::serial::write("           t");
    drivers::serial::write_decimal(ids[1].value);
    drivers::serial::write("           Páginas libres\n");
    for (unsigned i = 0; i < 8; ++i) {
        const auto& sample = samples[i];
        drivers::serial::write("  ");
        write_cell(phases[i], 12);
        for (std::size_t task = 0; task < 2; ++task) {
            write_cell(task < sample.task_count ? state_label(sample.tasks[task].state) : "-", 13);
        }
        drivers::serial::write_decimal(sample.memory.free_pages);
        drivers::serial::write("\n");
    }
    drivers::serial::write("  (\"-\" = tarea no incluida en esa instantánea o ya terminada)\n\n");
    debug::write_ok("8 instantáneas capturadas a lo largo del ciclo de vida de dos tareas");
    debug::write_ok("Bloqueo, despertar, espera temporizada y contabilidad de páginas verificados");
    debug::write_ok("Consultas inválidas y fallos de salida manejados sin pánico");
    drivers::serial::write("\n");
}
bool serial_output(void*, const char* text) { return drivers::serial::try_write(text); }
bool unavailable_output(void*, const char*) { return false; }
} // namespace
[[noreturn]] void run_observation_demo() {
    using process::ThreadState;
    debug::write_section("Demo: monitor de tareas");
    drivers::serial::write("  Se toman 8 instantáneas mientras dos tareas pasan por lista, "
                           "corriendo,\n  bloqueada y terminada; también se reserva y libera una "
                           "página.\n\n");
    require(scheduler::initialize_runtime(false, 2));
    collect(0, 0);
    const auto page = memory::physical_allocator().allocate();
    require(page.error == memory::PageError::None);
    const auto first = scheduler::create_task(first_worker, nullptr);
    const auto second = scheduler::create_task(second_worker, nullptr);
    require(first.error == process::ProcessError::None &&
            second.error == process::ProcessError::None);
    ids[0] = first.id;
    ids[1] = second.id;
    collect(1, 2);
    require(samples[1].threads.runnable_count == 2 &&
            samples[1].tasks[0].state == ThreadState::Runnable &&
            samples[1].tasks[1].state == ThreadState::Runnable);
    scheduler::run_tasks();
    require(memory::physical_allocator().release(page.address) == memory::PageError::None);
    collect(7, 0);
    check_states(2, ThreadState::Running, ThreadState::Runnable);
    check_states(3, ThreadState::Blocked, ThreadState::Running);
    check_states(4, ThreadState::Running, ThreadState::Runnable);
    check_states(5, ThreadState::Blocked, ThreadState::Running);
    require(samples[3].threads.blocked_count == 1 && samples[5].threads.blocked_count == 1);
    const auto& final = samples[7];
    require(resumed && samples[6].tasks[0].state == ThreadState::Running &&
            final.runtime.dispatches == 5 && final.runtime.yields == 1 &&
            final.runtime.blocks == 2 && final.runtime.exits == 2 &&
            final.runtime.preemptions == 0 && final.runtime.idle_waits > 0 &&
            final.threads.running_count == 0 && final.threads.runnable_count == 0 &&
            final.threads.blocked_count == 0 && !final.timer.running && final.timer.ticks >= 2);
    require(final.scheduler.context_switches - samples[0].scheduler.context_switches == 5 &&
            samples[1].memory.free_pages + 1 == samples[0].memory.free_pages &&
            samples[1].memory.allocated_pages == samples[0].memory.allocated_pages + 1 &&
            final.memory.free_pages == samples[0].memory.free_pages &&
            final.memory.allocated_pages == samples[0].memory.allocated_pages);
    // Un ID terminado no entrega una copia parcial ni provoca pánico.
    require(monitor::capture(ids, 2, samples[7]) == monitor::SnapshotError::InvalidThread &&
            samples[7].runtime.exits == 2);
    require(monitor::emit(final, "finished", {nullptr, unavailable_output}) ==
            monitor::OutputError::OutputFailed);
    constexpr const char* kPhases[] = {"baseline", "ready",    "running", "blocked",
                                       "woken",    "sleeping", "awake",   "finished"};
    for (unsigned i = 0; i < 8; ++i) {
        if (monitor::emit(samples[i], kPhases[i], {nullptr, serial_output}) !=
            monitor::OutputError::None) {
            drivers::serial::write("MINIOS_OBSERVE_OUTPUT_FAILED\n");
            arch::x86_64::halt_forever();
        }
    }
    print_timeline(kPhases);
    drivers::serial::write(
        "MINIOS_OBSERVE_OK tasks=2 snapshots=8 dispatches=5 block=ok wake=ok pages=ok errors=ok\n");
    arch::x86_64::halt_forever();
}
} // namespace minios::benchmarks
