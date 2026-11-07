#include <cassert>
#include <minios/process/process.hpp>
#include <minios/process/thread.hpp>
#include <minios/sync/metrics.hpp>
#include <minios/sync/mutex.hpp>

using namespace minios;

namespace {

process::ProcessId g_owner;

// Deja un thread en un estado limpio sin importar en cuál esté.
void cleanup(process::ThreadId id) {
    if (id == process::kInvalidThreadId)
        return;
    process::terminate_thread(id);
}

void test_create_and_destroy() {
    const auto r = sync::create_mutex();
    assert(r.error == sync::MutexError::None);
    assert(r.id != sync::kInvalidMutexId);

    const auto snap = sync::get_mutex_snapshot(r.id);
    assert(snap.error == sync::MutexError::None);
    assert(!snap.snapshot.locked);
    assert(snap.snapshot.owner == process::kInvalidThreadId);
    assert(snap.snapshot.waiter_count == 0);

    assert(sync::destroy_mutex(r.id) == sync::MutexError::None);
    // Después de destruir, el id ya no existe.
    assert(sync::get_mutex_snapshot(r.id).error == sync::MutexError::InvalidId);
}

void test_lock_free_mutex() {
    const auto m = sync::create_mutex();
    assert(m.error == sync::MutexError::None);

    const auto t = process::create_thread(g_owner);
    assert(t.error == process::ProcessError::None);
    process::make_runnable(t.id);
    // Simular que el thread está Running para poder llamar lock_mutex.
    process::start_running(t.id);

    const auto acquisitions_before = sync::get_metrics().acquisitions;
    const auto err = sync::lock_mutex(t.id, m.id);
    assert(err == sync::MutexError::None);
    assert(sync::get_metrics().acquisitions == acquisitions_before + 1);

    const auto snap = sync::get_mutex_snapshot(m.id);
    assert(snap.snapshot.locked);
    assert(snap.snapshot.owner == t.id);

    // Liberar para limpiar.
    assert(sync::unlock_mutex(t.id, m.id) == sync::MutexError::None);
    assert(sync::destroy_mutex(m.id) == sync::MutexError::None);
    cleanup(t.id);
}

void test_unlock_by_non_owner_fails() {
    const auto m = sync::create_mutex();
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);

    process::make_runnable(t1.id);
    process::start_running(t1.id);
    assert(sync::lock_mutex(t1.id, m.id) == sync::MutexError::None);

    // t2 intenta liberar un mutex que no posee.
    assert(sync::unlock_mutex(t2.id, m.id) == sync::MutexError::NotOwner);

    // El mutex sigue bloqueado por t1.
    assert(sync::get_mutex_snapshot(m.id).snapshot.owner == t1.id);

    sync::unlock_mutex(t1.id, m.id);
    sync::destroy_mutex(m.id);
    cleanup(t1.id);
    cleanup(t2.id);
}

void test_contention_blocks_second_thread() {
    const auto m = sync::create_mutex();
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);

    process::make_runnable(t1.id);
    process::start_running(t1.id);
    assert(sync::lock_mutex(t1.id, m.id) == sync::MutexError::None);

    process::make_runnable(t2.id);
    process::start_running(t2.id);

    const auto contentions_before = sync::get_metrics().contentions;
    // t2 intenta tomar el mutex ocupado por t1 → debe bloquearse.
    assert(sync::lock_mutex(t2.id, m.id) == sync::MutexError::None);
    assert(sync::get_metrics().contentions == contentions_before + 1);

    // t2 ahora está bloqueado; el mutex sigue siendo de t1.
    assert(process::get_snapshot(t2.id).snapshot.state == process::ThreadState::Blocked);
    assert(sync::get_mutex_snapshot(m.id).snapshot.owner == t1.id);
    assert(sync::get_mutex_snapshot(m.id).snapshot.waiter_count == 1);
    assert(sync::get_metrics().blocked_count == 1);

    // t1 libera → la propiedad se transfiere a t2 y t2 vuelve a Runnable.
    const auto acquisitions_before = sync::get_metrics().acquisitions;
    assert(sync::unlock_mutex(t1.id, m.id) == sync::MutexError::None);
    assert(sync::get_metrics().acquisitions == acquisitions_before + 1);
    assert(sync::get_mutex_snapshot(m.id).snapshot.owner == t2.id);
    assert(process::get_snapshot(t2.id).snapshot.state == process::ThreadState::Runnable);
    assert(sync::get_metrics().blocked_count == 0);

    // t2 libera el mutex para limpiar.
    assert(sync::unlock_mutex(t2.id, m.id) == sync::MutexError::None);
    sync::destroy_mutex(m.id);
    cleanup(t1.id);
    cleanup(t2.id);
}

void test_fifo_wakeup_order() {
    // Tres threads esperan; deben ser despertados en orden de llegada (FIFO).
    const auto m = sync::create_mutex();
    const auto t0 = process::create_thread(g_owner);
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);
    const auto t3 = process::create_thread(g_owner);

    process::make_runnable(t0.id);
    process::start_running(t0.id);
    sync::lock_mutex(t0.id, m.id);

    // t1, t2, t3 llegan en ese orden y se bloquean.
    process::make_runnable(t1.id);
    process::start_running(t1.id);
    sync::lock_mutex(t1.id, m.id);
    process::make_runnable(t2.id);
    process::start_running(t2.id);
    sync::lock_mutex(t2.id, m.id);
    process::make_runnable(t3.id);
    process::start_running(t3.id);
    sync::lock_mutex(t3.id, m.id);

    // t0 libera → t1 recibe la propiedad.
    sync::unlock_mutex(t0.id, m.id);
    assert(sync::get_mutex_snapshot(m.id).snapshot.owner == t1.id);

    sync::unlock_mutex(t1.id, m.id);
    assert(sync::get_mutex_snapshot(m.id).snapshot.owner == t2.id);

    sync::unlock_mutex(t2.id, m.id);
    assert(sync::get_mutex_snapshot(m.id).snapshot.owner == t3.id);

    sync::unlock_mutex(t3.id, m.id);
    sync::destroy_mutex(m.id);
    cleanup(t0.id);
    cleanup(t1.id);
    cleanup(t2.id);
    cleanup(t3.id);
}

void test_destroy_with_waiters_fails() {
    const auto m = sync::create_mutex();
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);

    process::make_runnable(t1.id);
    process::start_running(t1.id);
    sync::lock_mutex(t1.id, m.id);
    process::make_runnable(t2.id);
    process::start_running(t2.id);
    sync::lock_mutex(t2.id, m.id); // t2 queda en espera

    // No se puede destruir mientras hay waiters.
    assert(sync::destroy_mutex(m.id) == sync::MutexError::WaiterQueueFull);

    // Limpiar correctamente.
    sync::unlock_mutex(t1.id, m.id); // despierta t2
    sync::unlock_mutex(t2.id, m.id);
    sync::destroy_mutex(m.id);
    cleanup(t1.id);
    cleanup(t2.id);
}

void test_invalid_id() {
    assert(sync::lock_mutex(process::kInvalidThreadId, sync::kInvalidMutexId) ==
           sync::MutexError::InvalidId);
    assert(sync::unlock_mutex(process::kInvalidThreadId, sync::kInvalidMutexId) ==
           sync::MutexError::InvalidId);
    assert(sync::destroy_mutex(sync::kInvalidMutexId) == sync::MutexError::InvalidId);
    assert(sync::get_mutex_snapshot(sync::kInvalidMutexId).error == sync::MutexError::InvalidId);
}

void test_table_full() {
    sync::MutexId ids[sync::kMaxMutexes];
    for (std::size_t i = 0; i < sync::kMaxMutexes; ++i) {
        const auto r = sync::create_mutex();
        assert(r.error == sync::MutexError::None);
        ids[i] = r.id;
    }
    assert(sync::create_mutex().error == sync::MutexError::TableFull);
    for (std::size_t i = 0; i < sync::kMaxMutexes; ++i)
        sync::destroy_mutex(ids[i]);
}

void test_metrics_accumulate() {
    const auto before = sync::get_metrics();
    const auto m = sync::create_mutex();
    const auto t1 = process::create_thread(g_owner);
    const auto t2 = process::create_thread(g_owner);

    process::make_runnable(t1.id);
    process::start_running(t1.id);
    sync::lock_mutex(t1.id, m.id); // +1 acquisition

    process::make_runnable(t2.id);
    process::start_running(t2.id);
    sync::lock_mutex(t2.id, m.id); // +1 contention, t2 blocked

    assert(sync::get_metrics().acquisitions == before.acquisitions + 1);
    assert(sync::get_metrics().contentions == before.contentions + 1);
    assert(sync::get_metrics().blocked_count == before.blocked_count + 1);

    sync::unlock_mutex(t1.id, m.id); // t2 despertado, +1 acquisition (transferencia)
    assert(sync::get_metrics().acquisitions == before.acquisitions + 2);
    assert(sync::get_metrics().blocked_count == before.blocked_count);

    sync::unlock_mutex(t2.id, m.id);
    sync::destroy_mutex(m.id);
    cleanup(t1.id);
    cleanup(t2.id);
}

} // namespace

int main() {
    g_owner = process::create_process().id;
    test_create_and_destroy();
    test_lock_free_mutex();
    test_unlock_by_non_owner_fails();
    test_contention_blocks_second_thread();
    test_fifo_wakeup_order();
    test_destroy_with_waiters_fails();
    test_invalid_id();
    test_table_full();
    test_metrics_accumulate();
}
