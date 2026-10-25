#pragma once
#include <minios/process/process.hpp>
namespace minios::process {
enum class ThreadState : std::uint8_t { New, Runnable, Running, Blocked, Terminated };
struct ThreadMetrics {
    std::uint64_t runnable_count, running_count, blocked_count;
};
struct ThreadSnapshot {
    ThreadId id;
    ThreadState state;
    ProcessId process;
};
struct ThreadCreateResult {
    ThreadId id;
    ProcessError error;
};
struct SnapshotResult {
    ThreadSnapshot snapshot;
    ProcessError error;
};
struct RunnableEntry {
    ThreadId id;
    std::uint64_t ready_sequence;
};
// Una CPU, IF=0. Los IDs son monotónicos; no se convierten a ProcessId.
ThreadCreateResult create_thread(ProcessId owner);
ProcessError make_runnable(ThreadId id);
ProcessError start_running(ThreadId id);
ProcessError yield_thread(ThreadId id);
ProcessError block_thread(ThreadId id);
// No liberar pila/contexto Running; el coordinador termina desde su propia pila.
ProcessError terminate_thread(ThreadId id);
SnapshotResult get_snapshot(ThreadId id);
std::size_t get_runnable_entries(RunnableEntry* buffer, std::size_t capacity);
ThreadMetrics get_metrics();
} // namespace minios::process
