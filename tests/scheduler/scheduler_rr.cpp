#include <cassert>
#include <minios/process/process.hpp>
#include <minios/scheduler/metrics.hpp>
#include <minios/scheduler/scheduler.hpp>
#include <minios/scheduler/scheduler_policy.hpp>

// Pruebas del mecanismo Round Robin y su política de selección.
// Cada función limpia los procesos que crea; el estado global queda consistente.

using namespace minios;

namespace {

// Ayuda a limpiar un proceso en cualquier estado activo.
void cleanup(process::ProcessId id) {
    if (id == process::kInvalidProcessId)
        return;
    process::terminate_process(id);
}

void test_empty_schedule() {
    // Sin candidatos ejecutables, schedule devuelve kInvalidProcessId.
    const auto id = scheduler::schedule();
    assert(id == process::kInvalidProcessId);
}

void test_single_process() {
    const auto r = process::create_process();
    process::make_runnable(r.id);

    // Un único candidato se selecciona y pasa a Running.
    const auto chosen = scheduler::schedule();
    assert(chosen == r.id);
    assert(process::get_snapshot(r.id).snapshot.state == process::ProcessState::Running);

    // Bloquear la tarea deja cero candidatos y respeta el contrato de schedule.
    assert(process::block_process(chosen) == process::ProcessError::None);
    const auto next = scheduler::schedule();
    assert(next == process::kInvalidProcessId);

    cleanup(r.id);
}

void test_rr_selects_oldest() {
    // Tres procesos activados en orden a → b → c.
    // RR debe seleccionarlos en ese mismo orden (menor ready_sequence primero).
    const auto a = process::create_process();
    const auto b = process::create_process();
    const auto c = process::create_process();

    process::make_runnable(a.id);
    process::make_runnable(b.id);
    process::make_runnable(c.id);

    const auto first = scheduler::schedule();
    assert(first == a.id);
    assert(process::get_snapshot(a.id).snapshot.state == process::ProcessState::Running);

    // Ceder CPU; a vuelve a la cola con nueva secuencia (al final).
    process::yield_process(a.id);

    const auto second = scheduler::schedule();
    assert(second == b.id);
    process::yield_process(b.id);

    const auto third = scheduler::schedule();
    assert(third == c.id);
    process::yield_process(c.id);

    // Ahora a tiene la secuencia más baja de las tres (b y c cedieron después).
    const auto fourth = scheduler::schedule();
    assert(fourth == a.id);

    cleanup(a.id);
    cleanup(b.id);
    cleanup(c.id);
}

void test_rr_rotation() {
    // Dos procesos se alternan correctamente al ceder CPU.
    const auto a = process::create_process();
    const auto b = process::create_process();

    process::make_runnable(a.id);
    process::make_runnable(b.id);

    // Turno 1: a (activado primero).
    assert(scheduler::schedule() == a.id);
    process::yield_process(a.id);

    // Turno 2: b.
    assert(scheduler::schedule() == b.id);
    process::yield_process(b.id);

    // Turno 3: a de nuevo.
    assert(scheduler::schedule() == a.id);
    process::yield_process(a.id);

    // Turno 4: b de nuevo.
    assert(scheduler::schedule() == b.id);
    process::yield_process(b.id);

    cleanup(a.id);
    cleanup(b.id);
}

void test_blocked_not_selected() {
    const auto a = process::create_process();
    const auto b = process::create_process();

    process::make_runnable(a.id);
    process::make_runnable(b.id);

    // Ejecutar a y bloquearlo; solo b queda ejecutable.
    assert(scheduler::schedule() == a.id);
    process::block_process(a.id);

    const auto chosen = scheduler::schedule();
    assert(chosen == b.id);
    assert(chosen != a.id);

    // Despertar a: vuelve a ser candidato.
    process::yield_process(b.id);
    process::make_runnable(a.id);

    // a se activó después del yield de b, así que b tiene secuencia menor.
    assert(scheduler::schedule() == b.id);
    process::yield_process(b.id);
    assert(scheduler::schedule() == a.id);

    cleanup(a.id);
    cleanup(b.id);
}

void test_terminate_removes_from_candidates() {
    const auto a = process::create_process();
    const auto b = process::create_process();

    process::make_runnable(a.id);
    process::make_runnable(b.id);

    // Terminar b: solo a debe seleccionarse.
    process::terminate_process(b.id);

    const auto chosen = scheduler::schedule();
    assert(chosen == a.id);
    assert(chosen != b.id);

    cleanup(a.id);
}

void test_metrics_context_switches() {
    const auto before = scheduler::get_metrics().context_switches;

    const auto a = process::create_process();
    process::make_runnable(a.id);

    scheduler::schedule();
    assert(scheduler::get_metrics().context_switches == before + 1);

    process::yield_process(a.id);
    scheduler::schedule();
    assert(scheduler::get_metrics().context_switches == before + 2);

    // schedule sin candidatos no incrementa el contador.
    process::block_process(a.id);
    scheduler::schedule();
    assert(scheduler::get_metrics().context_switches == before + 2);

    cleanup(a.id);
}

void test_metrics_follow_process_transitions() {
    const auto a = process::create_process();
    const auto b = process::create_process();
    assert(a.error == process::ProcessError::None);
    assert(b.error == process::ProcessError::None);
    assert(scheduler::get_metrics().runnable_count == 0);

    assert(process::make_runnable(a.id) == process::ProcessError::None);
    assert(process::make_runnable(b.id) == process::ProcessError::None);
    assert(scheduler::get_metrics().runnable_count == 2);

    assert(scheduler::schedule() == a.id);
    assert(scheduler::get_metrics().runnable_count == 1);
    assert(process::yield_process(a.id) == process::ProcessError::None);
    assert(scheduler::get_metrics().runnable_count == 2);

    assert(scheduler::schedule() == b.id);
    assert(process::block_process(b.id) == process::ProcessError::None);
    assert(scheduler::get_metrics().runnable_count == 1);
    assert(process::terminate_process(a.id) == process::ProcessError::None);
    assert(scheduler::get_metrics().runnable_count == 0);

    const auto selections = scheduler::get_metrics().context_switches;
    assert(scheduler::schedule() == process::kInvalidProcessId);
    assert(scheduler::get_metrics().runnable_count == 0);
    assert(scheduler::get_metrics().context_switches == selections);

    assert(process::make_runnable(b.id) == process::ProcessError::None);
    assert(scheduler::get_metrics().runnable_count == 1);
    cleanup(b.id);
    assert(scheduler::get_metrics().runnable_count == 0);
}

void test_set_policy() {
    // RoundRobin está soportado.
    assert(scheduler::set_policy(scheduler::PolicyId::RoundRobin) ==
           scheduler::PolicyChangeResult::Applied);
    assert(scheduler::get_metrics().active_policy == scheduler::PolicyId::RoundRobin);

    // Fcfs y Lottery no están implementados aún; deben devolver Unsupported.
    assert(scheduler::set_policy(scheduler::PolicyId::Fcfs) ==
           scheduler::PolicyChangeResult::Unsupported);
    assert(scheduler::set_policy(scheduler::PolicyId::Lottery) ==
           scheduler::PolicyChangeResult::Unsupported);

    // La política activa no cambia tras un intento fallido.
    assert(scheduler::get_metrics().active_policy == scheduler::PolicyId::RoundRobin);
}

void test_deterministic_same_input() {
    // La misma entrada produce la misma selección: la política es pura.
    const auto a = process::create_process();
    const auto b = process::create_process();

    process::make_runnable(a.id);
    process::make_runnable(b.id);

    // Primera ronda: a (más antiguo).
    const auto first = scheduler::schedule();
    assert(first == a.id);
    process::yield_process(a.id);

    // Segunda ronda: b (más antiguo ahora).
    const auto second = scheduler::schedule();
    assert(second == b.id);
    process::yield_process(b.id);

    // Tercera ronda: a de nuevo (misma lógica).
    const auto third = scheduler::schedule();
    assert(third == a.id);

    cleanup(a.id);
    cleanup(b.id);
}

} // namespace

int main() {
    test_empty_schedule();
    test_single_process();
    test_rr_selects_oldest();
    test_rr_rotation();
    test_blocked_not_selected();
    test_terminate_removes_from_candidates();
    test_metrics_context_switches();
    test_metrics_follow_process_transitions();
    test_set_policy();
    test_deterministic_same_input();
}
