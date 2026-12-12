#include "deadlock_demo.hpp"

#include <minios/arch/x86_64/cpu.hpp>
#include <minios/core/panic.hpp>
#include <minios/deadlock/detector.hpp>
#include <minios/debug/log.hpp>
#include <minios/debug/style.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/sync/mutex.hpp>

namespace minios::core {

namespace {

sync::MutexId g_m1;
sync::MutexId g_m2;
process::ThreadId g_task_a;
process::ThreadId g_task_b;

void require(bool v) {
    if (!v)
        panic("deadlock demo: invariante rota");
}

// Narra un paso de una tarea: "  t<tarea> <acción> M<mutex><final>". Solo hace legible la
// demostración; las líneas MINIOS_DEADLOCK_* siguen siendo la evidencia de las pruebas.
void narrate(process::ThreadId task, const char* action, sync::MutexId mutex, const char* tail) {
    drivers::serial::write("  t");
    drivers::serial::write_decimal(task.value);
    drivers::serial::write(action);
    drivers::serial::write_decimal(mutex.value);
    drivers::serial::write(tail);
}

// T_A: adquiere M1, cede la CPU y luego pide M2 → queda bloqueada (T_B posee M2).
// Las órdenes inversas de T_A y T_B son el error intencional que produce el ciclo.
void task_a(void*) {
    const auto id = scheduler::current_task();
    require(sync::lock_mutex(id, g_m1) == sync::MutexError::None);
    narrate(id, " toma M", g_m1, "\n");
    scheduler::yield_current();
    // lock_mutex no retorna si se bloquea: el mensaje debe salir antes de pedirlo.
    narrate(id, " pide M", g_m2, " ... queda esperando\n");
    sync::lock_mutex(id, g_m2); // espera real: no retorna mientras T_B posea M2
    panic("deadlock demo: task_a obtuvo M2 sin que T_B lo liberara");
}

// T_B: adquiere M2, cede la CPU y luego pide M1 → queda bloqueada (T_A posee M1).
void task_b(void*) {
    const auto id = scheduler::current_task();
    require(sync::lock_mutex(id, g_m2) == sync::MutexError::None);
    narrate(id, " toma M", g_m2, "\n");
    scheduler::yield_current();
    narrate(id, " pide M", g_m1, " ... queda esperando\n");
    sync::lock_mutex(id, g_m1); // espera real: no retorna mientras T_A posea M1
    panic("deadlock demo: task_b obtuvo M1 sin que T_A lo liberara");
}

// Comprueba que el ciclo detectado es exactamente T_A ⇄ T_B con los mutex cruzados.
bool cycle_matches(const deadlock::DeadlockResult& result) {
    if (!result.detected || result.incomplete || result.cycle_length != 2) {
        return false;
    }
    for (std::size_t i = 0; i < 2; ++i) {
        const auto waiter = result.cycle[i];
        const auto resource = result.cycle_resources[i];
        const bool a_waits_m2 = waiter == g_task_a && resource == g_m2;
        const bool b_waits_m1 = waiter == g_task_b && resource == g_m1;
        if (!a_waits_m2 && !b_waits_m1) {
            return false;
        }
    }
    return result.cycle[0] != result.cycle[1];
}

// Publica el ciclo observado: "t<waiter> espera M<mutex> de t<holder>" por cada arco.
void print_cycle(const deadlock::DeadlockResult& result) {
    drivers::serial::write("MINIOS_DEADLOCK_CYCLE");
    for (std::size_t i = 0; i < result.cycle_length; ++i) {
        const auto holder = result.cycle[(i + 1) % result.cycle_length];
        drivers::serial::write(" t");
        drivers::serial::write_decimal(result.cycle[i].value);
        drivers::serial::write("->M");
        drivers::serial::write_decimal(result.cycle_resources[i].value);
        drivers::serial::write("->t");
        drivers::serial::write_decimal(holder.value);
    }
    drivers::serial::write("\n");
}

// Explica cada arco del ciclo en lenguaje natural, con los mismos datos que print_cycle.
void explain_cycle(const deadlock::DeadlockResult& result) {
    drivers::serial::write("\n  ");
    debug::write_styled(debug::style::kBoldYellow, "Interbloqueo detectado");
    drivers::serial::write(": ciclo de ");
    drivers::serial::write_decimal(result.cycle_length);
    drivers::serial::write(" tareas\n");
    for (std::size_t i = 0; i < result.cycle_length; ++i) {
        const auto holder = result.cycle[(i + 1) % result.cycle_length];
        drivers::serial::write("    t");
        drivers::serial::write_decimal(result.cycle[i].value);
        drivers::serial::write(" espera M");
        drivers::serial::write_decimal(result.cycle_resources[i].value);
        drivers::serial::write(", que tiene t");
        drivers::serial::write_decimal(holder.value);
        drivers::serial::write("\n");
    }
    if (result.cycle_length == 2) {
        // Dibujo del ciclo: arriba el arco de la primera tarea, abajo el de la segunda.
        const auto first = result.cycle[0].value;
        const auto second = result.cycle[1].value;
        drivers::serial::write("\n           espera M");
        drivers::serial::write_decimal(result.cycle_resources[0].value);
        drivers::serial::write("\n      t");
        drivers::serial::write_decimal(first);
        drivers::serial::write(" ----------> t");
        drivers::serial::write_decimal(second);
        drivers::serial::write(
            "\n       ^             |\n       +-------------+\n           espera M");
        drivers::serial::write_decimal(result.cycle_resources[1].value);
        drivers::serial::write("\n\n");
    }
    drivers::serial::write("  Ninguna puede avanzar. No hay recuperación: reiniciar la VM para "
                           "repetir.\n\n");
}

// Monitor: primero comprueba que sin esperas no hay ciclo; tras los bloqueos lo detecta.
void monitor(void*) {
    auto result = deadlock::detect_deadlocks();
    require(!result.detected && !result.incomplete);
    drivers::serial::write("  Monitor: todavía no hay esperas, no hay ciclo\n");
    scheduler::yield_current();
    // Después de este yield: T_A pidió M2 y se bloqueó; T_B pidió M1 y se bloqueó.
    // El monitor es el único thread ejecutable.
    drivers::serial::write("  Monitor: busca ciclos en el grafo de espera\n");
    result = deadlock::detect_deadlocks();
    require(cycle_matches(result));
    print_cycle(result);
    explain_cycle(result);
    drivers::serial::write("MINIOS_DEADLOCK_OK detected=1 incomplete=0 cycle=");
    drivers::serial::write_decimal(result.cycle_length);
    drivers::serial::write(" tasks=2\n");
    // Sin política de recuperación: los threads quedan bloqueados y la VM se detiene aquí.
    // El reinicio controlado es arrancar una VM nueva (ver docs/experiments/B8_DEADLOCK.md).
    arch::x86_64::halt_forever();
}

} // namespace

[[noreturn]] void run_deadlock_demo() {
    auto r = sync::create_mutex();
    require(r.error == sync::MutexError::None);
    g_m1 = r.id;

    r = sync::create_mutex();
    require(r.error == sync::MutexError::None);
    g_m2 = r.id;

    debug::write_section("Demo: detección de interbloqueo (deadlock)");
    drivers::serial::write(
        "  Dos tareas toman dos mutex en orden inverso; un monitor busca ciclos\n"
        "  en el grafo de espera.\n\n");

    require(scheduler::initialize_runtime(false, 2));
    const auto a = scheduler::create_task(task_a, nullptr);
    require(a.error == process::ProcessError::None);
    g_task_a = a.id;
    const auto b = scheduler::create_task(task_b, nullptr);
    require(b.error == process::ProcessError::None);
    g_task_b = b.id;
    require(scheduler::create_task(monitor, nullptr).error == process::ProcessError::None);

    scheduler::run_tasks();
    panic("scheduler termino sin detectar deadlock");
}

} // namespace minios::core
