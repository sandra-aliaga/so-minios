#include <cassert>
#include <cstddef>
#include <minios/process/process.hpp>

// Pruebas del gestor de procesos: estados, transiciones, IDs, métricas y observación.
// Cada función limpia todos los procesos que crea; el estado global queda consistente.

using namespace minios;

namespace {

void test_create_and_lifecycle() {
    // Creación básica y ciclo completo de estados.
    const auto r = process::create_process();
    assert(r.error == process::ProcessError::None);
    assert(r.id != process::kInvalidProcessId);

    // Estado inicial es New.
    const auto snap_new = process::get_snapshot(r.id);
    assert(snap_new.error == process::ProcessError::None);
    assert(snap_new.snapshot.id == r.id);
    assert(snap_new.snapshot.state == process::ProcessState::New);

    // New → Runnable.
    assert(process::make_runnable(r.id) == process::ProcessError::None);
    assert(process::get_snapshot(r.id).snapshot.state == process::ProcessState::Runnable);

    // Runnable → Running.
    assert(process::start_running(r.id) == process::ProcessError::None);
    assert(process::get_snapshot(r.id).snapshot.state == process::ProcessState::Running);

    // Running → Runnable (yield).
    assert(process::yield_process(r.id) == process::ProcessError::None);
    assert(process::get_snapshot(r.id).snapshot.state == process::ProcessState::Runnable);

    // Runnable → Running de nuevo.
    assert(process::start_running(r.id) == process::ProcessError::None);

    // Running → Blocked.
    assert(process::block_process(r.id) == process::ProcessError::None);
    assert(process::get_snapshot(r.id).snapshot.state == process::ProcessState::Blocked);

    // Blocked → Runnable (despertar).
    assert(process::make_runnable(r.id) == process::ProcessError::None);
    assert(process::get_snapshot(r.id).snapshot.state == process::ProcessState::Runnable);

    // Terminar desde Runnable libera la ranura.
    assert(process::terminate_process(r.id) == process::ProcessError::None);

    // El ID ya no existe en la tabla.
    assert(process::get_snapshot(r.id).error == process::ProcessError::InvalidId);
}

void test_terminate_from_all_active_states() {
    // terminate_process acepta cualquier estado activo.
    auto r = process::create_process();
    assert(r.error == process::ProcessError::None);
    // Terminar desde New.
    assert(process::terminate_process(r.id) == process::ProcessError::None);

    r = process::create_process();
    process::make_runnable(r.id);
    // Terminar desde Runnable.
    assert(process::terminate_process(r.id) == process::ProcessError::None);

    r = process::create_process();
    process::make_runnable(r.id);
    process::start_running(r.id);
    // Terminar desde Running.
    assert(process::terminate_process(r.id) == process::ProcessError::None);

    r = process::create_process();
    process::make_runnable(r.id);
    process::start_running(r.id);
    process::block_process(r.id);
    // Terminar desde Blocked.
    assert(process::terminate_process(r.id) == process::ProcessError::None);
}

void test_invalid_transitions() {
    const auto r = process::create_process();
    assert(r.error == process::ProcessError::None);

    // Desde New: solo make_runnable es válido.
    assert(process::start_running(r.id) == process::ProcessError::InvalidTransition);
    assert(process::block_process(r.id) == process::ProcessError::InvalidTransition);
    assert(process::yield_process(r.id) == process::ProcessError::InvalidTransition);

    assert(process::make_runnable(r.id) == process::ProcessError::None);

    // Desde Runnable: solo start_running es válido.
    assert(process::make_runnable(r.id) == process::ProcessError::InvalidTransition);
    assert(process::block_process(r.id) == process::ProcessError::InvalidTransition);
    assert(process::yield_process(r.id) == process::ProcessError::InvalidTransition);

    assert(process::start_running(r.id) == process::ProcessError::None);

    // Desde Running: solo yield, block o terminate son válidos.
    assert(process::start_running(r.id) == process::ProcessError::InvalidTransition);
    assert(process::make_runnable(r.id) == process::ProcessError::InvalidTransition);

    assert(process::block_process(r.id) == process::ProcessError::None);

    // Desde Blocked: solo make_runnable o terminate son válidos.
    assert(process::start_running(r.id) == process::ProcessError::InvalidTransition);
    assert(process::block_process(r.id) == process::ProcessError::InvalidTransition);
    assert(process::yield_process(r.id) == process::ProcessError::InvalidTransition);

    assert(process::terminate_process(r.id) == process::ProcessError::None);
}

void test_invalid_id() {
    // Operaciones sobre ID nulo o inexistente.
    assert(process::make_runnable(process::kInvalidProcessId) == process::ProcessError::InvalidId);
    assert(process::start_running(process::kInvalidProcessId) == process::ProcessError::InvalidId);
    assert(process::yield_process(process::kInvalidProcessId) == process::ProcessError::InvalidId);
    assert(process::block_process(process::kInvalidProcessId) == process::ProcessError::InvalidId);
    assert(process::terminate_process(process::kInvalidProcessId) ==
           process::ProcessError::InvalidId);
    assert(process::get_snapshot(process::kInvalidProcessId).error ==
           process::ProcessError::InvalidId);

    // ID alto que nunca fue asignado.
    constexpr process::ProcessId kNeverAssigned = 0xffff;
    assert(process::make_runnable(kNeverAssigned) == process::ProcessError::InvalidId);
    assert(process::get_snapshot(kNeverAssigned).error == process::ProcessError::InvalidId);

    // ID de proceso terminado: ya no existe en la tabla.
    const auto r = process::create_process();
    const auto terminated_id = r.id;
    assert(process::terminate_process(terminated_id) == process::ProcessError::None);
    assert(process::make_runnable(terminated_id) == process::ProcessError::InvalidId);
    assert(process::get_snapshot(terminated_id).error == process::ProcessError::InvalidId);
}

void test_table_full() {
    const auto base = process::get_metrics();

    process::ProcessId ids[process::kMaxProcesses];
    for (std::size_t i = 0; i < process::kMaxProcesses; ++i) {
        const auto r = process::create_process();
        assert(r.error == process::ProcessError::None);
        assert(r.id != process::kInvalidProcessId);
        ids[i] = r.id;
    }

    // Un proceso adicional debe fallar con TableFull.
    const auto extra = process::create_process();
    assert(extra.error == process::ProcessError::TableFull);
    assert(extra.id == process::kInvalidProcessId);

    // El intento fallido no dejó una ranura corrupta: el ID devuelto es inválido.
    assert(process::get_snapshot(extra.id).error == process::ProcessError::InvalidId);

    // Liberar un proceso deja espacio para otro.
    assert(process::terminate_process(ids[0]) == process::ProcessError::None);
    const auto r2 = process::create_process();
    assert(r2.error == process::ProcessError::None);
    ids[0] = r2.id;

    // Liberar todos.
    for (std::size_t i = 0; i < process::kMaxProcesses; ++i) {
        assert(process::terminate_process(ids[i]) == process::ProcessError::None);
    }

    // Los contadores vuelven al estado inicial.
    const auto after = process::get_metrics();
    assert(after.runnable_count == base.runnable_count);
    assert(after.running_count == base.running_count);
    assert(after.blocked_count == base.blocked_count);
}

void test_metrics_correctness() {
    const auto before = process::get_metrics();

    const auto a = process::create_process();
    const auto b = process::create_process();

    // New no incrementa ningún contador.
    {
        const auto m = process::get_metrics();
        assert(m.runnable_count == before.runnable_count);
        assert(m.running_count == before.running_count);
        assert(m.blocked_count == before.blocked_count);
    }

    process::make_runnable(a.id);
    process::make_runnable(b.id);
    {
        const auto m = process::get_metrics();
        assert(m.runnable_count == before.runnable_count + 2);
        assert(m.running_count == before.running_count);
    }

    process::start_running(a.id);
    {
        const auto m = process::get_metrics();
        assert(m.runnable_count == before.runnable_count + 1);
        assert(m.running_count == before.running_count + 1);
    }

    process::block_process(a.id);
    {
        const auto m = process::get_metrics();
        assert(m.running_count == before.running_count);
        assert(m.blocked_count == before.blocked_count + 1);
    }

    process::make_runnable(a.id);
    {
        const auto m = process::get_metrics();
        assert(m.runnable_count == before.runnable_count + 2);
        assert(m.blocked_count == before.blocked_count);
    }

    process::terminate_process(a.id);
    process::terminate_process(b.id);

    const auto after = process::get_metrics();
    assert(after.runnable_count == before.runnable_count);
    assert(after.running_count == before.running_count);
    assert(after.blocked_count == before.blocked_count);
}

void test_runnable_entries() {
    const auto a = process::create_process();
    const auto b = process::create_process();
    const auto c = process::create_process();

    process::make_runnable(a.id);
    process::make_runnable(b.id);
    process::make_runnable(c.id);

    // Mover a a Running; ya no es candidato ejecutable.
    process::start_running(a.id);

    process::RunnableEntry buf[process::kMaxProcesses];
    const auto count = process::get_runnable_entries(buf, process::kMaxProcesses);
    assert(count == 2);

    bool found_b = false, found_c = false;
    for (std::size_t i = 0; i < count; ++i) {
        if (buf[i].id == b.id)
            found_b = true;
        if (buf[i].id == c.id)
            found_c = true;
        // a no debe aparecer.
        assert(buf[i].id != a.id);
    }
    assert(found_b && found_c);

    // Bloqueado tampoco es candidato ejecutable.
    process::block_process(a.id);
    const auto count2 = process::get_runnable_entries(buf, process::kMaxProcesses);
    assert(count2 == 2);

    // Capacidad 0 y buffer nulo devuelven 0.
    assert(process::get_runnable_entries(nullptr, process::kMaxProcesses) == 0);
    assert(process::get_runnable_entries(buf, 0) == 0);

    // Capacidad menor que el total devuelve solo lo que cabe.
    const auto count1 = process::get_runnable_entries(buf, 1);
    assert(count1 == 1);

    process::terminate_process(a.id);
    process::terminate_process(b.id);
    process::terminate_process(c.id);
}

void test_ready_sequence_ordering() {
    // El proceso que se activa primero tiene menor ready_sequence.
    const auto a = process::create_process();
    const auto b = process::create_process();

    process::make_runnable(a.id);
    process::make_runnable(b.id);

    process::RunnableEntry buf[2];
    assert(process::get_runnable_entries(buf, 2) == 2);

    process::RunnableEntry ea{}, eb{};
    for (const auto& e : buf) {
        if (e.id == a.id)
            ea = e;
        if (e.id == b.id)
            eb = e;
    }
    // a se activó antes que b.
    assert(ea.ready_sequence != 0);
    assert(eb.ready_sequence != 0);
    assert(ea.ready_sequence < eb.ready_sequence);

    // Yield actualiza ready_sequence: a cede y vuelve al final de la cola.
    process::start_running(a.id);
    process::yield_process(a.id);

    assert(process::get_runnable_entries(buf, 2) == 2);
    for (const auto& e : buf) {
        if (e.id == a.id)
            ea = e;
        if (e.id == b.id)
            eb = e;
    }
    // Después del yield, a tiene una secuencia mayor que b.
    assert(ea.ready_sequence > eb.ready_sequence);

    process::terminate_process(a.id);
    process::terminate_process(b.id);
}

} // namespace

int main() {
    test_create_and_lifecycle();
    test_terminate_from_all_active_states();
    test_invalid_transitions();
    test_invalid_id();
    test_table_full();
    test_metrics_correctness();
    test_runnable_entries();
    test_ready_sequence_ordering();
}
