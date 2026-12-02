#pragma once

#include <cstddef>
#include <cstdint>
#include <minios/process/process.hpp>

namespace minios::sync {

struct MutexId {
    std::uint64_t value;
};
constexpr bool operator==(MutexId a, MutexId b) { return a.value == b.value; }
constexpr bool operator!=(MutexId a, MutexId b) { return !(a == b); }

inline constexpr MutexId kInvalidMutexId{};
inline constexpr std::size_t kMaxMutexes = 16;
inline constexpr std::size_t kMaxWaiters = 8;

enum class MutexError : std::uint8_t {
    None,
    InvalidId,
    NotOwner,
    TableFull,
    WaiterQueueFull,
    InvalidThread,
    InvalidContext,
    WouldBlock,
    Deadlock,
    Busy,
    IdentifierExhausted,
};

struct MutexCreateResult {
    MutexId id;
    MutexError error;
};

struct MutexSnapshot {
    MutexId id;
    bool locked;
    process::ThreadId owner;
    std::size_t waiter_count;
};

struct MutexSnapshotResult {
    MutexSnapshot snapshot;
    MutexError error;
};

// Crea un nuevo mutex desbloqueado. Falla si la tabla está llena.
MutexCreateResult create_mutex();

// Una CPU; caller debe ser la tarea actual Running. No llamar desde IRQ.
// lock requiere IF=1 y retorna None solo con propiedad. Espera FIFO sin sondeo.
MutexError lock_mutex(process::ThreadId caller, MutexId id);
// No suspende; admite IF=0 y devuelve WouldBlock si otro thread lo posee.
MutexError try_lock_mutex(process::ThreadId caller, MutexId id);

// Libera el mutex. Solo el propietario puede desbloquearlo.
// Despierta al primer thread en espera si existe.
MutexError unlock_mutex(process::ThreadId caller, MutexId id);

// Solo destruye un mutex libre, sin propietario ni waiters.
MutexError destroy_mutex(MutexId id);

MutexSnapshotResult get_mutex_snapshot(MutexId id);

} // namespace minios::sync
