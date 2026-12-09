#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/sync/metrics.hpp>
#include <minios/sync/mutex.hpp>
#include <minios/sync/wait_snapshot.hpp>
namespace minios::sync {
namespace {
struct InterruptGuard {
    std::uint64_t flags = arch::x86_64::save_and_disable_interrupts();
    ~InterruptGuard() { arch::x86_64::restore_interrupts(flags); }
};
struct MutexDescriptor {
    MutexId id;
    process::ThreadId owner;
    process::ThreadId waiters[kMaxWaiters];
    std::size_t head;
    std::size_t count;
};
MutexDescriptor table[kMaxMutexes]{};
std::uint64_t next_id = 1;
std::uint64_t acquisitions;
std::uint64_t contentions;
MutexDescriptor* find(MutexId id) {
    for (auto& entry : table) {
        if (id != kInvalidMutexId && entry.id == id) {
            return &entry;
        }
    }
    return nullptr;
}
MutexError validate_caller(process::ThreadId caller) {
    const auto snapshot = process::get_snapshot(caller);
    if (snapshot.error != process::ProcessError::None) {
        return MutexError::InvalidThread;
    }
    if (scheduler::current_task() != caller ||
        snapshot.snapshot.state != process::ThreadState::Running) {
        return MutexError::InvalidContext;
    }
    return MutexError::None;
}
void pop(MutexDescriptor& entry) {
    entry.waiters[entry.head] = {};
    entry.head = (entry.head + 1) % kMaxWaiters;
    --entry.count;
}
MutexError acquire(process::ThreadId caller, MutexId id, bool wait) {
    InterruptGuard guard;
    const auto valid = validate_caller(caller);
    if (valid != MutexError::None) {
        return valid;
    }
    if (wait && (guard.flags & (1ULL << 9)) == 0) {
        return MutexError::InvalidContext;
    }
    auto* entry = find(id);
    if (entry == nullptr) {
        return MutexError::InvalidId;
    }
    if (entry->owner == process::kInvalidThreadId) {
        entry->owner = caller;
        ++acquisitions;
        return MutexError::None;
    }
    if (entry->owner == caller) {
        return MutexError::Deadlock;
    }
    if (!wait) {
        ++contentions;
        return MutexError::WouldBlock;
    }
    if (entry->count == kMaxWaiters) {
        return MutexError::WaiterQueueFull;
    }
    entry->waiters[(entry->head + entry->count) % kMaxWaiters] = caller;
    ++entry->count;
    ++contentions;
    // El coordinador cambia Running a Blocked sobre su propia pila. IF=0 evita
    // perder un despertar entre publicar la espera y suspender este contexto.
    do {
        scheduler::block_current();
    } while (entry->owner != caller);
    return MutexError::None;
}
} // namespace
MutexCreateResult create_mutex() {
    InterruptGuard guard;
    if (next_id == 0) {
        return {{}, MutexError::IdentifierExhausted};
    }
    for (auto& entry : table) {
        if (entry.id == kInvalidMutexId) {
            entry = {};
            entry.id = MutexId{next_id++};
            return {entry.id, MutexError::None};
        }
    }
    return {{}, MutexError::TableFull};
}
MutexError lock_mutex(process::ThreadId caller, MutexId id) { return acquire(caller, id, true); }
MutexError try_lock_mutex(process::ThreadId caller, MutexId id) {
    return acquire(caller, id, false);
}
MutexError unlock_mutex(process::ThreadId caller, MutexId id) {
    InterruptGuard guard;
    const auto valid = validate_caller(caller);
    if (valid != MutexError::None) {
        return valid;
    }
    auto* entry = find(id);
    if (entry == nullptr) {
        return MutexError::InvalidId;
    }
    if (entry->owner != caller) {
        return MutexError::NotOwner;
    }
    while (entry->count != 0) {
        const auto next = entry->waiters[entry->head];
        const auto snapshot = process::get_snapshot(next);
        if (snapshot.error != process::ProcessError::None) {
            pop(*entry);
            continue;
        }
        if (snapshot.snapshot.state == process::ThreadState::Blocked) {
            if (scheduler::wake_task(next) != process::ProcessError::None) {
                return MutexError::InvalidContext;
            }
        } else if (snapshot.snapshot.state != process::ThreadState::Runnable) {
            return MutexError::InvalidContext;
        }
        entry->owner = next;
        pop(*entry);
        ++acquisitions;
        return MutexError::None;
    }
    entry->owner = {};
    return MutexError::None;
}
MutexError destroy_mutex(MutexId id) {
    InterruptGuard guard;
    auto* entry = find(id);
    if (entry == nullptr) {
        return MutexError::InvalidId;
    }
    if (entry->owner != process::kInvalidThreadId || entry->count != 0) {
        return MutexError::Busy;
    }
    *entry = {};
    return MutexError::None;
}
MutexSnapshotResult get_mutex_snapshot(MutexId id) {
    InterruptGuard guard;
    const auto* entry = find(id);
    if (entry == nullptr) {
        return {{}, MutexError::InvalidId};
    }
    return {{entry->id, entry->owner != process::kInvalidThreadId, entry->owner, entry->count},
            MutexError::None};
}
SyncMetrics get_metrics() {
    InterruptGuard guard;
    std::uint64_t blocked = 0;
    for (const auto& entry : table) {
        blocked += entry.count;
    }
    return {acquisitions, contentions, blocked};
}
// Un thread permanece en la cola solo mientras espera de verdad: acquire no retorna hasta
// que unlock le entrega la propiedad y lo saca de la cola. Por eso cada entrada es un arco real.
WaitSnapshot get_wait_edges(WaitEdge* buffer, std::size_t capacity) {
    InterruptGuard guard;
    WaitSnapshot result{0, 0};
    for (const auto& entry : table) {
        if (entry.id == kInvalidMutexId || entry.owner == process::kInvalidThreadId) {
            continue;
        }
        for (std::size_t i = 0; i < entry.count; ++i) {
            ++result.total;
            if (buffer != nullptr && result.written < capacity) {
                buffer[result.written++] = {entry.waiters[(entry.head + i) % kMaxWaiters],
                                            entry.owner, entry.id};
            }
        }
    }
    return result;
}
} // namespace minios::sync
