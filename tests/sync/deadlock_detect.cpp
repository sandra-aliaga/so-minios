#include <cassert>
#include <csetjmp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/deadlock/detector.hpp>
#include <minios/process/process.hpp>
#include <minios/process/thread.hpp>
#include <minios/sync/mutex.hpp>
#include <minios/sync/wait_snapshot.hpp>

using namespace minios;

// --- Stubs globales (simular scheduler e IRQ en host) ---
namespace {

std::uint64_t flags = 0x202;
process::ThreadId current;

void select(process::ThreadId id) {
    assert(process::start_running(id) == process::ProcessError::None);
    current = id;
}

// Estado del stub block_current según escenario activo.
enum class BlockMode {
    Complete,   // un solo waiter: transfiere propiedad y continúa
    MultiBlock, // dos waiters simultáneos: longjmp al escapar el segundo bloqueo
};

struct BlockState {
    BlockMode mode = BlockMode::Complete;
    // Complete mode:
    process::ThreadId holder;
    sync::MutexId mutex;
    bool check_edges = false;
    process::ThreadId expected_waiter;
    process::ThreadId expected_holder;
    bool edge_checked = false;
    // MultiBlock mode:
    process::ThreadId second;
    sync::MutexId second_mutex;
    int calls = 0;
    std::jmp_buf escape;
} bs;

} // namespace

namespace minios::arch::x86_64 {
std::uint64_t save_and_disable_interrupts() {
    const auto old = flags;
    flags &= ~0x200ULL;
    return old;
}
void restore_interrupts(std::uint64_t old) { flags = old; }
} // namespace minios::arch::x86_64

namespace minios::scheduler {
process::ThreadId current_task() { return current; }
process::ProcessError wake_task(process::ThreadId id) { return process::make_runnable(id); }

void block_current() {
    assert((flags & 0x200) == 0);
    ++bs.calls;

    if (bs.mode == BlockMode::Complete) {
        const auto waiter = current;
        assert(process::block_thread(waiter) == process::ProcessError::None);
        if (bs.check_edges && !bs.edge_checked) {
            sync::WaitEdge edges[8];
            const auto snapshot = sync::get_wait_edges(edges, 8);
            assert(snapshot.written == 1 && snapshot.total == 1);
            assert(edges[0].waiter == bs.expected_waiter);
            assert(edges[0].holder == bs.expected_holder);
            assert(edges[0].resource == bs.mutex);
            bs.edge_checked = true;
        }
        // bs.holder ya está en Runnable (fue yield_thread'd antes del bloqueo).
        select(bs.holder);
        assert(sync::unlock_mutex(bs.holder, bs.mutex) == sync::MutexError::None);
        assert(process::yield_thread(bs.holder) == process::ProcessError::None);
        select(waiter);
    } else {
        // MultiBlock: bloquear hilo actual; al segundo bloqueo escapar con longjmp.
        assert(process::block_thread(current) == process::ProcessError::None);
        if (bs.calls == 1) {
            // acquire() verifica que IF estaba habilitado antes de bloquear;
            // como estamos dentro de otro acquire (IF=0), lo restauramos.
            flags = 0x202;
            // bs.second ya está en Runnable (fue yield_thread'd antes del bloqueo).
            select(bs.second);
            sync::lock_mutex(bs.second, bs.second_mutex); // provoca el segundo bloqueo
            // No se alcanza (longjmp lo evita).
        } else {
            longjmp(bs.escape, 1);
        }
    }
}
} // namespace minios::scheduler

// --- Tests ---
namespace {

process::ProcessId g_owner;

void cleanup(process::ThreadId id) {
    if (id != process::kInvalidThreadId)
        process::terminate_thread(id);
}

void test_no_deadlock_empty() {
    const auto result = deadlock::detect_deadlocks();
    assert(!result.detected && !result.incomplete && result.cycle_length == 0);
}

void test_no_deadlock_single_lock() {
    const auto m = sync::create_mutex();
    const auto t = process::create_thread(g_owner);
    assert(process::make_runnable(t.id) == process::ProcessError::None);
    select(t.id);
    assert(sync::lock_mutex(t.id, m.id) == sync::MutexError::None);
    assert(flags == 0x202);

    const auto result = deadlock::detect_deadlocks();
    assert(!result.detected);

    assert(sync::unlock_mutex(t.id, m.id) == sync::MutexError::None);
    assert(sync::destroy_mutex(m.id) == sync::MutexError::None);
    cleanup(t.id);
}

void test_wait_edges_reflect_real_state() {
    const auto m = sync::create_mutex();
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);

    bs.mode = BlockMode::Complete;
    bs.holder = t1.id;
    bs.mutex = m.id;
    bs.check_edges = true;
    bs.expected_waiter = t2.id;
    bs.expected_holder = t1.id;
    bs.edge_checked = false;
    bs.calls = 0;

    assert(process::make_runnable(t1.id) == process::ProcessError::None);
    select(t1.id);
    assert(sync::lock_mutex(t1.id, m.id) == sync::MutexError::None);
    // Ceder t1 para que block_current pueda re-seleccionarlo desde Runnable.
    assert(process::yield_thread(t1.id) == process::ProcessError::None);

    sync::WaitEdge edges[8];
    assert(sync::get_wait_edges(edges, 8).total == 0);

    assert(process::make_runnable(t2.id) == process::ProcessError::None);
    select(t2.id);
    // lock_mutex llama block_current que verifica los arcos y transfiere propiedad.
    assert(sync::lock_mutex(t2.id, m.id) == sync::MutexError::None);

    assert(bs.edge_checked);
    assert(sync::get_wait_edges(edges, 8).total == 0);

    assert(sync::unlock_mutex(t2.id, m.id) == sync::MutexError::None);
    assert(sync::destroy_mutex(m.id) == sync::MutexError::None);
    cleanup(t1.id);
    cleanup(t2.id);
}

void test_no_deadlock_chain_no_cycle() {
    // Cadena T1->T2->T3 (T1 espera M1 de T2, T2 espera M2 de T3): sin ciclo.
    const auto m1 = sync::create_mutex();
    const auto m2 = sync::create_mutex();
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);
    const auto t3 = process::create_thread(g_owner);

    assert(process::make_runnable(t2.id) == process::ProcessError::None);
    select(t2.id);
    assert(sync::lock_mutex(t2.id, m1.id) == sync::MutexError::None);
    // Ceder t2 para que block_current lo re-seleccione desde Runnable.
    assert(process::yield_thread(t2.id) == process::ProcessError::None);

    assert(process::make_runnable(t3.id) == process::ProcessError::None);
    select(t3.id);
    assert(sync::lock_mutex(t3.id, m2.id) == sync::MutexError::None);
    // Ceder t3 para que sea Runnable antes del setjmp.
    assert(process::yield_thread(t3.id) == process::ProcessError::None);

    // T1 bloquea en M1 (T2 lo tiene); dentro del stub, T2 bloquea en M2 (T3 lo tiene).
    bs.mode = BlockMode::MultiBlock;
    bs.second = t2.id;
    bs.second_mutex = m2.id;
    bs.check_edges = false;
    bs.calls = 0;

    assert(process::make_runnable(t1.id) == process::ProcessError::None);
    select(t1.id);
    if (setjmp(bs.escape) == 0) {
        sync::lock_mutex(t1.id, m1.id); // bloquea -> T2 bloquea -> longjmp
    }
    flags = 0x202; // restaurar tras longjmp (InterruptGuard no ejecutó destructor)

    // T1 en M1.waiters, T2 en M2.waiters: cadena T1->T2->T3, sin ciclo.
    const auto result = deadlock::detect_deadlocks();
    assert(!result.detected && !result.incomplete);

    // Limpiar: T3 libera M2 → T2 lo adquiere; T2 libera M2 y M1 → T1 adquiere M1.
    // t3 está en Runnable (lo cedimos antes del setjmp).
    select(t3.id);
    assert(sync::unlock_mutex(t3.id, m2.id) == sync::MutexError::None); // wakes t2
    select(t2.id); // t2 Runnable gracias a wake_task
    assert(sync::unlock_mutex(t2.id, m2.id) == sync::MutexError::None);
    assert(sync::unlock_mutex(t2.id, m1.id) == sync::MutexError::None); // wakes t1
    select(t1.id); // t1 Runnable gracias a wake_task
    assert(sync::unlock_mutex(t1.id, m1.id) == sync::MutexError::None);
    assert(sync::destroy_mutex(m1.id) == sync::MutexError::None);
    assert(sync::destroy_mutex(m2.id) == sync::MutexError::None);
    cleanup(t1.id);
    cleanup(t2.id);
    cleanup(t3.id);
}

void test_deadlock_two_threads_two_mutexes() {
    // Ciclo clásico: T1 tiene M1 y espera M2; T2 tiene M2 y espera M1.
    const auto m1 = sync::create_mutex();
    const auto m2 = sync::create_mutex();
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);

    assert(process::make_runnable(t1.id) == process::ProcessError::None);
    select(t1.id);
    assert(sync::lock_mutex(t1.id, m1.id) == sync::MutexError::None);
    // Ceder t1 para que block_current lo re-seleccione desde Runnable.
    assert(process::yield_thread(t1.id) == process::ProcessError::None);

    assert(process::make_runnable(t2.id) == process::ProcessError::None);
    select(t2.id);
    assert(sync::lock_mutex(t2.id, m2.id) == sync::MutexError::None);
    // Ceder t2 para que block_current lo re-seleccione desde Runnable.
    assert(process::yield_thread(t2.id) == process::ProcessError::None);

    bs.mode = BlockMode::MultiBlock;
    bs.second = t2.id;
    bs.second_mutex = m1.id;
    bs.check_edges = false;
    bs.calls = 0;

    // t1 ya está en Runnable (cedido arriba); solo seleccionar.
    select(t1.id);
    if (setjmp(bs.escape) == 0) {
        sync::lock_mutex(t1.id, m2.id); // bloquea -> T2 bloquea -> longjmp
    }
    flags = 0x202;

    // T1 en M2.waiters, T2 en M1.waiters: ciclo T1->T2->T1.
    const auto result = deadlock::detect_deadlocks();
    assert(result.detected && !result.incomplete);
    assert(result.cycle_length == 2);

    // Cada thread del ciclo espera el mutex que posee el otro.
    bool t1_waits_m2 = false, t2_waits_m1 = false;
    for (std::size_t i = 0; i < result.cycle_length; ++i) {
        if (result.cycle[i] == t1.id && result.cycle_resources[i] == m2.id)
            t1_waits_m2 = true;
        if (result.cycle[i] == t2.id && result.cycle_resources[i] == m1.id)
            t2_waits_m1 = true;
    }
    assert(t1_waits_m2 && t2_waits_m1);

    // Limpiar: T2 libera M2 → T1 lo adquiere; T1 libera M2 y M1 → T2 adquiere M1.
    // Ambos están Blocked; forzar t2 a Runnable primero.
    assert(process::make_runnable(t2.id) == process::ProcessError::None);
    select(t2.id);
    assert(sync::unlock_mutex(t2.id, m2.id) == sync::MutexError::None); // t1: Runnable, m2.owner=t1
    // Ceder t2 → Runnable; unlock_mutex solo acepta Blocked/Runnable en waiters.
    assert(process::yield_thread(t2.id) == process::ProcessError::None);
    select(t1.id); // t1 Runnable (wake_task de arriba) → Running
    assert(sync::unlock_mutex(t1.id, m2.id) == sync::MutexError::None); // m2.owner=invalid
    assert(sync::unlock_mutex(t1.id, m1.id) == sync::MutexError::None); // t2 Runnable → m1.owner=t2
    select(t2.id); // t2 Runnable (asignado dueño de m1) → Running
    assert(sync::unlock_mutex(t2.id, m1.id) == sync::MutexError::None); // m1.owner=invalid
    assert(sync::destroy_mutex(m1.id) == sync::MutexError::None);
    assert(sync::destroy_mutex(m2.id) == sync::MutexError::None);
    cleanup(t1.id);
    cleanup(t2.id);
}

void test_truncated_snapshot() {
    // Dos arcos simultáneos (ciclo T1↔T2). Verifica que get_wait_edges respeta capacity
    // y no escribe fuera del buffer (snapshot incompleto coherente, sin falso positivo).
    const auto m1 = sync::create_mutex();
    const auto m2 = sync::create_mutex();
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);

    assert(process::make_runnable(t1.id) == process::ProcessError::None);
    select(t1.id);
    assert(sync::lock_mutex(t1.id, m1.id) == sync::MutexError::None);
    assert(process::yield_thread(t1.id) == process::ProcessError::None);

    assert(process::make_runnable(t2.id) == process::ProcessError::None);
    select(t2.id);
    assert(sync::lock_mutex(t2.id, m2.id) == sync::MutexError::None);
    assert(process::yield_thread(t2.id) == process::ProcessError::None);

    bs.mode = BlockMode::MultiBlock;
    bs.second = t2.id;
    bs.second_mutex = m1.id;
    bs.check_edges = false;
    bs.calls = 0;

    select(t1.id);
    if (setjmp(bs.escape) == 0) {
        sync::lock_mutex(t1.id, m2.id);
    }
    flags = 0x202;

    // Estado: 2 arcos reales (t1 espera m2 de t2; t2 espera m1 de t1).

    // Capacidad 0 o buffer nulo: no escribe nada, pero informa los 2 arcos reales.
    const auto none = sync::get_wait_edges(nullptr, 0);
    assert(none.written == 0 && none.total == 2);
    const auto null_buf = sync::get_wait_edges(nullptr, 4);
    assert(null_buf.written == 0 && null_buf.total == 2);

    // Capacidad 1: instantánea truncada — 1 arco coherente y total que delata la falta.
    sync::WaitEdge buf1[1]{};
    const auto partial = sync::get_wait_edges(buf1, 1);
    assert(partial.written == 1 && partial.total == 2);
    assert(buf1[0].waiter != process::kInvalidThreadId);
    assert(buf1[0].holder != process::kInvalidThreadId);
    assert(buf1[0].waiter != buf1[0].holder);

    // Con medio grafo no se ve el ciclo: el detector NO debe afirmar "sin deadlock".
    const auto truncated = deadlock::analyze_wait_graph(buf1, partial.written, partial.total);
    assert(!truncated.detected && truncated.incomplete);

    // Capacidad completa: ambos arcos.
    sync::WaitEdge buf2[8]{};
    const auto full = sync::get_wait_edges(buf2, 8);
    assert(full.written == 2 && full.total == 2);

    // detect_deadlocks usa su propio buffer (kMaxWaitEdges): ve todo y detecta el ciclo.
    const auto result = deadlock::detect_deadlocks();
    assert(result.detected && !result.incomplete && result.cycle_length == 2);

    // Limpieza idéntica a test_deadlock_two_threads_two_mutexes.
    assert(process::make_runnable(t2.id) == process::ProcessError::None);
    select(t2.id);
    assert(sync::unlock_mutex(t2.id, m2.id) == sync::MutexError::None);
    assert(process::yield_thread(t2.id) == process::ProcessError::None);
    select(t1.id);
    assert(sync::unlock_mutex(t1.id, m2.id) == sync::MutexError::None);
    assert(sync::unlock_mutex(t1.id, m1.id) == sync::MutexError::None);
    select(t2.id);
    assert(sync::unlock_mutex(t2.id, m1.id) == sync::MutexError::None);
    assert(sync::destroy_mutex(m1.id) == sync::MutexError::None);
    assert(sync::destroy_mutex(m2.id) == sync::MutexError::None);
    cleanup(t1.id);
    cleanup(t2.id);
}

// --- Lógica pura del detector con grafos sintéticos (no hay threads reales) ---

sync::WaitEdge edge(std::uint64_t waiter, std::uint64_t holder, std::uint64_t mutex) {
    return {process::ThreadId{waiter}, process::ThreadId{holder}, sync::MutexId{mutex}};
}

void test_pure_three_cycle() {
    // t1 -M10-> t2 -M20-> t3 -M30-> t1, más una rama t4 -M10-> t2 que no forma parte del ciclo.
    const sync::WaitEdge edges[] = {edge(4, 2, 10), edge(1, 2, 10), edge(2, 3, 20), edge(3, 1, 30)};
    const auto r = deadlock::analyze_wait_graph(edges, 4, 4);
    assert(r.detected && !r.incomplete && r.cycle_length == 3);
    // Cada cycle[i] espera cycle_resources[i], que posee cycle[i + 1].
    for (std::size_t i = 0; i < r.cycle_length; ++i) {
        const auto holder = r.cycle[(i + 1) % r.cycle_length];
        bool found = false;
        for (const auto& e : edges) {
            found = found || (e.waiter == r.cycle[i] && e.holder == holder &&
                              e.resource == r.cycle_resources[i]);
        }
        assert(found);
        assert(r.cycle[i] != process::ThreadId{4});
    }
}

void test_pure_long_chain_without_cycle() {
    sync::WaitEdge edges[deadlock::kMaxWaitEdges - 1];
    for (std::size_t i = 0; i < deadlock::kMaxWaitEdges - 1; ++i) {
        edges[i] = edge(i + 1, i + 2, 100 + i);
    }
    const auto r = deadlock::analyze_wait_graph(edges, deadlock::kMaxWaitEdges - 1,
                                                deadlock::kMaxWaitEdges - 1);
    assert(!r.detected && !r.incomplete && r.cycle_length == 0);
}

void test_pure_incomplete_without_cycle() {
    // Solo se capturó un arco de los dos reales: no hay ciclo visible, pero no es concluyente.
    const sync::WaitEdge edges[] = {edge(1, 2, 10)};
    const auto r = deadlock::analyze_wait_graph(edges, 1, 2);
    assert(!r.detected && r.incomplete);
}

void test_pure_incomplete_with_cycle() {
    // Aunque falten arcos, un ciclo visible en una instantánea coherente es real.
    const sync::WaitEdge edges[] = {edge(1, 2, 10), edge(2, 1, 20)};
    const auto r = deadlock::analyze_wait_graph(edges, 2, 5);
    assert(r.detected && r.incomplete && r.cycle_length == 2);
}

void test_pure_node_overflow_is_incomplete() {
    // Más threads distintos que kMaxNodes: los que no caben se informan como incompletos.
    sync::WaitEdge edges[deadlock::kMaxWaitEdges];
    for (std::size_t i = 0; i < deadlock::kMaxWaitEdges; ++i) {
        edges[i] = edge(1000 + i, 2000 + i, 1); // pares disjuntos: 2 nodos por arco
    }
    const auto r =
        deadlock::analyze_wait_graph(edges, deadlock::kMaxWaitEdges, deadlock::kMaxWaitEdges);
    assert(!r.detected && r.incomplete);
}

void test_pure_ignores_invalid_ids() {
    const sync::WaitEdge edges[] = {edge(0, 2, 10), edge(2, 0, 20)};
    const auto r = deadlock::analyze_wait_graph(edges, 2, 2);
    assert(!r.detected && !r.incomplete);
}

void test_pure_null_edges_is_incomplete() {
    const auto empty = deadlock::analyze_wait_graph(nullptr, 0, 0);
    assert(!empty.detected && !empty.incomplete);
    const auto missing = deadlock::analyze_wait_graph(nullptr, 0, 2);
    assert(!missing.detected && missing.incomplete);
    const auto invalid = deadlock::analyze_wait_graph(nullptr, 2, 2);
    assert(!invalid.detected && invalid.incomplete);
}

} // namespace

int main() {
    test_pure_three_cycle();
    test_pure_long_chain_without_cycle();
    test_pure_incomplete_without_cycle();
    test_pure_incomplete_with_cycle();
    test_pure_node_overflow_is_incomplete();
    test_pure_ignores_invalid_ids();
    test_pure_null_edges_is_incomplete();
    g_owner = process::create_process().id;
    test_no_deadlock_empty();
    test_no_deadlock_single_lock();
    test_wait_edges_reflect_real_state();
    test_no_deadlock_chain_no_cycle();
    test_deadlock_two_threads_two_mutexes();
    test_truncated_snapshot();
    assert(process::terminate_process(g_owner) == process::ProcessError::None);
}
