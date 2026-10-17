#pragma once

#include <cstddef>
#include <cstdint>

namespace minios::process {

using ProcessId = std::uint64_t;
inline constexpr ProcessId kInvalidProcessId = 0;
inline constexpr std::size_t kMaxProcesses = 32;

enum class ProcessState : std::uint8_t { New, Runnable, Running, Blocked, Terminated };

enum class ProcessError : std::uint8_t {
    None,
    InvalidId,
    InvalidTransition,
    TableFull,
    InvalidArgument,
    ContextPreparationFailed
};

struct ProcessMetrics {
    std::uint64_t runnable_count;
    std::uint64_t running_count;
    std::uint64_t blocked_count;
};

// Instantánea inmutable de un proceso; no expone el descriptor interno.
struct ProcessSnapshot {
    ProcessId id;
    ProcessState state;
};

struct CreateResult {
    ProcessId id;
    ProcessError error;
};

struct SnapshotResult {
    ProcessSnapshot snapshot;
    ProcessError error;
};

// Entrada para el mecanismo de planificación; excluye el descriptor privado.
struct RunnableEntry {
    ProcessId id;
    // Número de secuencia asignado al volverse ejecutable; permite ordenar por antigüedad.
    std::uint64_t ready_sequence;
};

// Ciclo de vida -----------------------------------------------------------------

CreateResult create_process();

// New | Blocked → Runnable
ProcessError make_runnable(ProcessId id);
// Runnable → Running
ProcessError start_running(ProcessId id);
// Running → Runnable (cesión voluntaria)
ProcessError yield_process(ProcessId id);
// Running → Blocked
ProcessError block_process(ProcessId id);
// Libera la ranura; una tarea con pila propia en Running debe volver al dispatcher primero.
ProcessError terminate_process(ProcessId id);

// Observación ------------------------------------------------------------------

SnapshotResult get_snapshot(ProcessId id);

// Rellena buffer con hasta 'capacity' entradas ejecutables; devuelve el total escrito.
// Devuelve 0 si buffer es nulo o capacity es 0.
std::size_t get_runnable_entries(RunnableEntry* buffer, std::size_t capacity);

// Los descriptores y las transiciones de estado son privados del gestor de procesos.
ProcessMetrics get_metrics();

} // namespace minios::process
