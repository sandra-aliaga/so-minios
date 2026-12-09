#include <cassert>
#include <minios/process/process.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/metrics.hpp>
#include <minios/scheduler/scheduler.hpp>
#include <minios/scheduler/scheduler_policy.hpp>

using namespace minios;

namespace {

process::ProcessId g_owner;

void cleanup(process::ThreadId id) {
    if (id == process::kInvalidThreadId)
        return;
    process::terminate_thread(id);
}

void test_set_policy_fcfs() {
    // FCFS debe aplicarse correctamente y reportarse en métricas.
    assert(scheduler::set_policy(scheduler::PolicyId::Fcfs) ==
           scheduler::PolicyChangeResult::Applied);
    assert(scheduler::get_metrics().active_policy == scheduler::PolicyId::Fcfs);

    // Restaurar RR para no afectar otros tests.
    assert(scheduler::set_policy(scheduler::PolicyId::RoundRobin) ==
           scheduler::PolicyChangeResult::Applied);
}

void test_fcfs_empty_schedule() {
    scheduler::set_policy(scheduler::PolicyId::Fcfs);
    assert(scheduler::schedule() == process::kInvalidThreadId);
    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
}

void test_fcfs_selects_oldest() {
    // FCFS elige el thread con menor ready_sequence: el que llegó primero.
    scheduler::set_policy(scheduler::PolicyId::Fcfs);

    const auto a = process::create_thread(g_owner);
    const auto b = process::create_thread(g_owner);
    const auto c = process::create_thread(g_owner);

    process::make_runnable(a.id);
    process::make_runnable(b.id);
    process::make_runnable(c.id);

    // Debe seleccionar a (activado primero, secuencia más baja).
    const auto chosen = scheduler::schedule();
    assert(chosen == a.id);
    assert(process::get_snapshot(a.id).snapshot.state == process::ThreadState::Running);

    process::yield_thread(a.id);
    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    cleanup(a.id);
    cleanup(b.id);
    cleanup(c.id);
}

void test_fcfs_no_rotation_on_block() {
    // Cuando un thread se bloquea, el siguiente en espera pasa a ejecutar.
    // A diferencia de RR, en FCFS no hay rotación artificial.
    scheduler::set_policy(scheduler::PolicyId::Fcfs);

    const auto a = process::create_thread(g_owner);
    const auto b = process::create_thread(g_owner);

    process::make_runnable(a.id);
    process::make_runnable(b.id);

    // a corre primero.
    assert(scheduler::schedule() == a.id);
    // a se bloquea: ahora solo b está disponible.
    process::block_thread(a.id);
    assert(scheduler::schedule() == b.id);
    // Sin más candidatos.
    process::yield_thread(b.id);
    assert(scheduler::schedule() == b.id);

    // Despertar a: vuelve como candidato con nueva secuencia (posterior a b).
    process::yield_thread(b.id);
    process::make_runnable(a.id);
    // b tiene secuencia menor ahora, así que b va primero.
    assert(scheduler::schedule() == b.id);

    process::yield_thread(b.id);
    assert(scheduler::schedule() == a.id);

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    cleanup(a.id);
    cleanup(b.id);
}

void test_fcfs_vs_rr_same_selection_function() {
    // Ambas políticas usan la misma función de selección: menor ready_sequence primero.
    // Se verifica que FCFS, igual que RR, elige el thread activado antes (secuencia menor).
    scheduler::set_policy(scheduler::PolicyId::Fcfs);

    const auto a = process::create_thread(g_owner);
    const auto b = process::create_thread(g_owner);
    const auto c = process::create_thread(g_owner);

    // Activar en orden a → b → c; a tiene la secuencia más baja.
    process::make_runnable(a.id);
    process::make_runnable(b.id);
    process::make_runnable(c.id);

    // FCFS debe seleccionar a (el más antiguo).
    const auto first = scheduler::schedule();
    assert(first == a.id);
    process::yield_thread(a.id);

    // Siguiente: b.
    const auto second = scheduler::schedule();
    assert(second == b.id);
    process::yield_thread(b.id);

    // Siguiente: c.
    const auto third = scheduler::schedule();
    assert(third == c.id);
    process::yield_thread(c.id);

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    cleanup(a.id);
    cleanup(b.id);
    cleanup(c.id);
}

void test_fcfs_metrics_context_switches() {
    scheduler::set_policy(scheduler::PolicyId::Fcfs);
    const auto before = scheduler::get_metrics().context_switches;

    const auto a = process::create_thread(g_owner);
    process::make_runnable(a.id);
    scheduler::schedule();
    assert(scheduler::get_metrics().context_switches == before + 1);

    process::yield_thread(a.id);
    scheduler::schedule();
    assert(scheduler::get_metrics().context_switches == before + 2);

    process::block_thread(a.id);
    scheduler::schedule();
    assert(scheduler::get_metrics().context_switches == before + 2);

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    cleanup(a.id);
}

void test_policy_change_mid_run() {
    // Cambiar de política en mitad de una carga no rompe el scheduler.
    const auto a = process::create_thread(g_owner);
    const auto b = process::create_thread(g_owner);

    process::make_runnable(a.id);
    process::make_runnable(b.id);

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    assert(scheduler::schedule() == a.id);
    process::yield_thread(a.id);

    // Cambiar a FCFS a mitad de la carga.
    scheduler::set_policy(scheduler::PolicyId::Fcfs);
    assert(scheduler::get_metrics().active_policy == scheduler::PolicyId::Fcfs);

    const auto chosen = scheduler::schedule();
    assert(chosen == b.id || chosen == a.id); // alguno válido
    process::yield_thread(chosen);

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    cleanup(a.id);
    cleanup(b.id);
}

void test_set_policy_lottery() {
    assert(scheduler::set_policy(scheduler::PolicyId::Lottery) ==
           scheduler::PolicyChangeResult::Applied);
    assert(scheduler::get_metrics().active_policy == scheduler::PolicyId::Lottery);
    assert(scheduler::set_policy(scheduler::PolicyId::RoundRobin) ==
           scheduler::PolicyChangeResult::Applied);
}

void test_lottery_selects_valid_candidate() {
    // Lottery debe devolver siempre un candidato válido de la lista.
    scheduler::set_policy(scheduler::PolicyId::Lottery);

    const auto a = process::create_thread(g_owner);
    const auto b = process::create_thread(g_owner);
    const auto c = process::create_thread(g_owner);

    process::make_runnable(a.id);
    process::make_runnable(b.id);
    process::make_runnable(c.id);

    // Correr varias rondas: el ganador siempre debe ser a, b o c.
    for (int round = 0; round < 10; ++round) {
        const auto chosen = scheduler::schedule();
        assert(chosen == a.id || chosen == b.id || chosen == c.id);
        process::yield_thread(chosen);
    }

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    cleanup(a.id);
    cleanup(b.id);
    cleanup(c.id);
}

void test_lottery_empty() {
    scheduler::set_policy(scheduler::PolicyId::Lottery);
    assert(scheduler::schedule() == process::kInvalidThreadId);
    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
}

void test_lottery_single_candidate() {
    // Con un solo candidato, Lottery siempre lo elige sin importar el random.
    scheduler::set_policy(scheduler::PolicyId::Lottery);

    const auto a = process::create_thread(g_owner);
    process::make_runnable(a.id);

    for (int round = 0; round < 5; ++round) {
        assert(scheduler::schedule() == a.id);
        process::yield_thread(a.id);
    }

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    cleanup(a.id);
}

void test_policy_preemption_contract() {
    assert(scheduler::set_policy(scheduler::PolicyId::Fcfs) ==
           scheduler::PolicyChangeResult::Applied);
    assert(!scheduler::active_policy_preempts());

    assert(scheduler::set_policy(scheduler::PolicyId::RoundRobin) ==
           scheduler::PolicyChangeResult::Applied);
    assert(scheduler::active_policy_preempts());

    assert(scheduler::set_policy(scheduler::PolicyId::Lottery) ==
           scheduler::PolicyChangeResult::Applied);
    assert(scheduler::active_policy_preempts());

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
}

void test_lottery_deterministic_seed_and_reset() {
    const auto a = process::create_thread(g_owner);
    const auto b = process::create_thread(g_owner);
    const auto c = process::create_thread(g_owner);
    process::make_runnable(a.id);
    process::make_runnable(b.id);
    process::make_runnable(c.id);

    constexpr std::uint64_t kSeed = 0x5eed1234cafe9001ULL;
    process::ThreadId first_run[12]{};
    process::ThreadId second_run[12]{};

    assert(scheduler::set_policy(scheduler::PolicyId::Lottery) ==
           scheduler::PolicyChangeResult::Applied);
    scheduler::reset_metrics();
    assert(scheduler::get_metrics().context_switches == 0);
    assert(scheduler::get_metrics().active_policy == scheduler::PolicyId::Lottery);

    scheduler::set_random_seed(kSeed);
    for (auto& slot : first_run) {
        slot = scheduler::schedule();
        assert(slot == a.id || slot == b.id || slot == c.id);
        process::yield_thread(slot);
    }
    assert(scheduler::get_metrics().context_switches == 12);

    // Reiniciar semilla y contadores reproduce exactamente la misma secuencia.
    scheduler::reset_metrics();
    assert(scheduler::get_metrics().context_switches == 0);
    scheduler::set_random_seed(kSeed);
    for (std::size_t i = 0; i < 12; ++i) {
        second_run[i] = scheduler::schedule();
        assert(second_run[i] == first_run[i]);
        process::yield_thread(second_run[i]);
    }

    // Semilla 0 restaura la semilla por defecto y sigue produciendo candidatos válidos.
    scheduler::set_random_seed(0);
    const auto fallback = scheduler::schedule();
    assert(fallback == a.id || fallback == b.id || fallback == c.id);
    process::yield_thread(fallback);

    scheduler::set_policy(scheduler::PolicyId::RoundRobin);
    cleanup(a.id);
    cleanup(b.id);
    cleanup(c.id);
}

} // namespace

int main() {
    g_owner = process::create_process().id;
    test_set_policy_fcfs();
    test_fcfs_empty_schedule();
    test_fcfs_selects_oldest();
    test_fcfs_no_rotation_on_block();
    test_fcfs_vs_rr_same_selection_function();
    test_fcfs_metrics_context_switches();
    test_policy_change_mid_run();
    test_set_policy_lottery();
    test_lottery_empty();
    test_lottery_single_candidate();
    test_lottery_selects_valid_candidate();
    test_policy_preemption_contract();
    test_lottery_deterministic_seed_and_reset();
    assert(process::terminate_process(g_owner) == process::ProcessError::None);
}
