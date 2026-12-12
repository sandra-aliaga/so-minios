#include "contention_demo.hpp"
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/sync/metrics.hpp>
#include <minios/sync/mutex.hpp>
namespace minios::core {
namespace {
sync::MutexId mutex;
unsigned counter;
unsigned order[12];
void require(bool value) {
    if (!value) {
        panic("Fallo en contencion real B7");
    }
}
void worker(void* argument) {
    const auto index = reinterpret_cast<std::uintptr_t>(argument);
    const auto id = scheduler::current_task();
    for (unsigned round = 0; round < 4; ++round) {
        require(sync::lock_mutex(id, mutex) == sync::MutexError::None);
        const auto before = counter;
        require(before < 12 && sync::get_mutex_snapshot(mutex).snapshot.owner == id);
        scheduler::yield_current();
        require(counter == before && sync::get_mutex_snapshot(mutex).snapshot.owner == id);
        order[counter++] = index;
        require(sync::unlock_mutex(id, mutex) == sync::MutexError::None);
        scheduler::yield_current();
    }
}
} // namespace
[[noreturn]] void run_sync_demo() {
    debug::write_section("Demo: exclusión mutua con mutex");
    drivers::serial::write("  Tres tareas incrementan un contador compartido 4 veces cada una. "
                           "Cada tarea\n  cede la CPU con el mutex tomado, así las otras chocan "
                           "con él y se bloquean.\n");
    const auto made = sync::create_mutex();
    require(made.error == sync::MutexError::None);
    mutex = made.id;
    require(scheduler::initialize_runtime(false, 2));
    for (std::uintptr_t i = 0; i < 3; ++i) {
        require(scheduler::create_task(worker, reinterpret_cast<void*>(i)).error ==
                process::ProcessError::None);
    }
    scheduler::run_tasks();
    require(counter == 12);
    for (unsigned i = 0; i < 12; ++i) {
        require(order[i] == i % 3);
    }
    const auto runtime = scheduler::runtime_snapshot();
    const auto metrics = sync::get_metrics();
    require(runtime.exits == 3 && runtime.blocks >= 2 && runtime.user_faults == 0);
    require(metrics.acquisitions == 12 && metrics.contentions >= 2 && metrics.blocked_count == 0);
    require(!sync::get_mutex_snapshot(mutex).snapshot.locked);
    require(sync::destroy_mutex(mutex) == sync::MutexError::None);
    debug::write_subsection("Orden de entrada a la sección crítica");
    drivers::serial::write("  ");
    for (unsigned i = 0; i < 12; ++i) {
        drivers::serial::write(" T");
        drivers::serial::write_decimal(order[i]);
    }
    drivers::serial::write("\n\n");
    debug::write_ok("Contador final = 12 (3 tareas x 4): ningún incremento se perdió");
    debug::write_ok_prefix();
    drivers::serial::write_decimal(metrics.acquisitions);
    drivers::serial::write(" adquisiciones y ");
    drivers::serial::write_decimal(metrics.contentions);
    drivers::serial::write(" contenciones: las tareas esperaron bloqueadas\n");
    debug::write_ok("El mutex se entregó por orden de llegada (FIFO)");
    debug::write_ok("Solo el dueño lo liberó; al final quedó libre y se destruyó");
    drivers::serial::write("\n");
    drivers::serial::write(
        "MINIOS_SYNC_OK tasks=3 counter=12 fifo=ok block=real wake=ok ownership=ok reclaimed=ok\n");
    arch::x86_64::halt_forever();
}
} // namespace minios::core
