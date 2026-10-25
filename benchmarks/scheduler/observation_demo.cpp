#include <minios/arch/x86_64/cpu.hpp>
#include <minios/core/panic.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/monitor/snapshot.hpp>

#include "observation_demo.hpp"

namespace minios::benchmarks {
namespace {
process::ProcessId ids[2];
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
void check_states(unsigned slot, process::ProcessState first, process::ProcessState second) {
    require(samples[slot].tasks[0].state == first && samples[slot].tasks[1].state == second &&
            samples[slot].processes.running_count == 1);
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
bool serial_output(void*, const char* text) { return drivers::serial::try_write(text); }
bool unavailable_output(void*, const char*) { return false; }
} // namespace
[[noreturn]] void run_observation_demo() {
    using process::ProcessState;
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
    require(samples[1].processes.runnable_count == 2 &&
            samples[1].tasks[0].state == ProcessState::Runnable &&
            samples[1].tasks[1].state == ProcessState::Runnable);
    scheduler::run_tasks();
    require(memory::physical_allocator().release(page.address) == memory::PageError::None);
    collect(7, 0);
    check_states(2, ProcessState::Running, ProcessState::Runnable);
    check_states(3, ProcessState::Blocked, ProcessState::Running);
    check_states(4, ProcessState::Running, ProcessState::Runnable);
    check_states(5, ProcessState::Blocked, ProcessState::Running);
    require(samples[3].processes.blocked_count == 1 && samples[5].processes.blocked_count == 1);
    const auto& final = samples[7];
    require(resumed && samples[6].tasks[0].state == ProcessState::Running &&
            final.runtime.dispatches == 5 && final.runtime.yields == 1 &&
            final.runtime.blocks == 2 && final.runtime.exits == 2 &&
            final.runtime.preemptions == 0 && final.runtime.idle_waits > 0 &&
            final.processes.running_count == 0 && final.processes.runnable_count == 0 &&
            final.processes.blocked_count == 0 && !final.timer.running && final.timer.ticks >= 2);
    require(final.scheduler.context_switches - samples[0].scheduler.context_switches == 5 &&
            samples[1].memory.free_pages + 1 == samples[0].memory.free_pages &&
            samples[1].memory.allocated_pages == samples[0].memory.allocated_pages + 1 &&
            final.memory.free_pages == samples[0].memory.free_pages &&
            final.memory.allocated_pages == samples[0].memory.allocated_pages);
    // Un ID terminado no entrega una copia parcial ni provoca pánico.
    require(monitor::capture(ids, 2, samples[7]) == monitor::SnapshotError::InvalidProcess &&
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
    drivers::serial::write(
        "MINIOS_OBSERVE_OK tasks=2 snapshots=8 dispatches=5 block=ok wake=ok pages=ok errors=ok\n");
    arch::x86_64::halt_forever();
}
} // namespace minios::benchmarks
