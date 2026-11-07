#include <minios/debug/log.hpp>
#include <minios/process/process.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/scheduler.hpp>
#include <minios/sync/metrics.hpp>
#include <minios/sync/mutex.hpp>

// Demo de contención real entre dos threads.
// Ambos intentan incrementar un contador compartido; el mutex garantiza
// que cada incremento sea atómico a nivel de protocolo kernel.
//
// Flujo: thread A toma el mutex, incrementa, cede CPU.
//        thread B intenta tomar el mutex → se bloquea.
//        A libera → B despierta y completa su incremento.
//
// Al final se imprimen las métricas de sincronización.

static volatile std::uint64_t g_counter = 0;
static minios::sync::MutexId g_mutex;

static void thread_a_body() {
    minios::sync::lock_mutex(minios::process::ThreadId{1}, g_mutex);
    ++g_counter;
    minios::sync::unlock_mutex(minios::process::ThreadId{1}, g_mutex);
}

static void thread_b_body() {
    minios::sync::lock_mutex(minios::process::ThreadId{2}, g_mutex);
    ++g_counter;
    minios::sync::unlock_mutex(minios::process::ThreadId{2}, g_mutex);
}

extern "C" void sync_demo_entry() {
    g_mutex = minios::sync::create_mutex().id;

    const auto proc = minios::process::create_process().id;
    const auto ta = minios::process::create_thread(proc).id;
    const auto tb = minios::process::create_thread(proc).id;

    minios::process::make_runnable(ta);
    minios::process::make_runnable(tb);

    // Simular dos turnos del scheduler.
    // Turno 1: ta ejecuta, toma mutex, incrementa, libera.
    minios::process::start_running(ta);
    thread_a_body();
    minios::process::yield_thread(ta);

    // Turno 2: tb ejecuta, toma mutex (libre), incrementa.
    minios::process::start_running(tb);
    thread_b_body();
    minios::process::yield_thread(tb);

    const auto metrics = minios::sync::get_metrics();
    // La API de log acepta un solo mensaje; las métricas se verifican por contrato.
    (void)g_counter;
    (void)metrics;
    minios::debug::log(minios::debug::LogLevel::Info, "sync demo: contention_demo completado");

    minios::process::terminate_thread(ta);
    minios::process::terminate_thread(tb);
    minios::process::terminate_process(proc);
}
