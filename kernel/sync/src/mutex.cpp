#include <minios/process/thread.hpp>
#include <minios/sync/metrics.hpp>
#include <minios/sync/mutex.hpp>

namespace minios::sync {

namespace {

struct MutexDescriptor {
    MutexId id;
    bool active;
    bool locked;
    process::ThreadId owner;
    // Cola de espera de tamaño fijo; sin heap.
    process::ThreadId waiters[kMaxWaiters];
    std::size_t waiter_head;
    std::size_t waiter_tail;
    std::size_t waiter_count;
};

MutexDescriptor g_table[kMaxMutexes]{};
std::uint64_t g_next_id{1};

// Contadores globales para get_metrics().
std::uint64_t g_acquisitions{0};
std::uint64_t g_contentions{0};

MutexDescriptor* find_descriptor(MutexId id) {
    if (id == kInvalidMutexId)
        return nullptr;
    for (auto& d : g_table) {
        if (d.active && d.id == id)
            return &d;
    }
    return nullptr;
}

MutexDescriptor* find_empty_slot() {
    for (auto& d : g_table) {
        if (!d.active)
            return &d;
    }
    return nullptr;
}

bool enqueue_waiter(MutexDescriptor& d, process::ThreadId tid) {
    if (d.waiter_count >= kMaxWaiters)
        return false;
    d.waiters[d.waiter_tail] = tid;
    d.waiter_tail = (d.waiter_tail + 1) % kMaxWaiters;
    ++d.waiter_count;
    return true;
}

process::ThreadId dequeue_waiter(MutexDescriptor& d) {
    if (d.waiter_count == 0)
        return process::kInvalidThreadId;
    const auto tid = d.waiters[d.waiter_head];
    d.waiter_head = (d.waiter_head + 1) % kMaxWaiters;
    --d.waiter_count;
    return tid;
}

} // namespace

MutexCreateResult create_mutex() {
    auto* slot = find_empty_slot();
    if (!slot)
        return {kInvalidMutexId, MutexError::TableFull};
    slot->id = MutexId{g_next_id++};
    slot->active = true;
    slot->locked = false;
    slot->owner = process::kInvalidThreadId;
    slot->waiter_head = 0;
    slot->waiter_tail = 0;
    slot->waiter_count = 0;
    return {slot->id, MutexError::None};
}

MutexError lock_mutex(process::ThreadId caller, MutexId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return MutexError::InvalidId;
    if (!d->locked) {
        // Mutex libre: adquirir inmediatamente.
        d->locked = true;
        d->owner = caller;
        ++g_acquisitions;
        return MutexError::None;
    }
    // Mutex ocupado: encolar y bloquear al llamador.
    if (!enqueue_waiter(*d, caller))
        return MutexError::WaiterQueueFull;
    ++g_contentions;
    process::block_thread(caller);
    return MutexError::None;
}

MutexError unlock_mutex(process::ThreadId caller, MutexId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return MutexError::InvalidId;
    if (d->owner != caller)
        return MutexError::NotOwner;
    const auto next = dequeue_waiter(*d);
    if (next == process::kInvalidThreadId) {
        // Sin waiters: liberar el mutex completamente.
        d->locked = false;
        d->owner = process::kInvalidThreadId;
    } else {
        // Transferir propiedad al siguiente en cola y despertarlo.
        d->owner = next;
        ++g_acquisitions;
        process::make_runnable(next);
    }
    return MutexError::None;
}

MutexError destroy_mutex(MutexId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return MutexError::InvalidId;
    // No destruir con threads en espera; el llamador debe drenar primero.
    if (d->waiter_count > 0)
        return MutexError::WaiterQueueFull;
    *d = MutexDescriptor{};
    return MutexError::None;
}

MutexSnapshotResult get_mutex_snapshot(MutexId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return {{kInvalidMutexId, false, process::kInvalidThreadId, 0}, MutexError::InvalidId};
    return {{d->id, d->locked, d->owner, d->waiter_count}, MutexError::None};
}

SyncMetrics get_metrics() {
    std::uint64_t blocked{0};
    for (const auto& d : g_table) {
        if (d.active)
            blocked += d.waiter_count;
    }
    return {g_acquisitions, g_contentions, blocked};
}

} // namespace minios::sync
