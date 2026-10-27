#pragma once
#include <cstddef>
#include <cstdint>
#include <minios/memory/user_space.hpp>
namespace minios::process {
struct ProcessId {
    std::uint64_t value;
};
struct ThreadId {
    std::uint64_t value;
};
constexpr bool operator==(ProcessId a, ProcessId b) { return a.value == b.value; }
constexpr bool operator!=(ProcessId a, ProcessId b) { return !(a == b); }
constexpr bool operator==(ThreadId a, ThreadId b) { return a.value == b.value; }
constexpr bool operator!=(ThreadId a, ThreadId b) { return !(a == b); }
constexpr bool operator<(ThreadId a, ThreadId b) { return a.value < b.value; }
constexpr bool operator>(ThreadId a, ThreadId b) { return b < a; }
inline constexpr ProcessId kInvalidProcessId{};
inline constexpr ThreadId kInvalidThreadId{};
inline constexpr std::size_t kMaxProcesses = 32;
inline constexpr std::size_t kMaxThreads = 32;
enum class ProcessError : std::uint8_t {
    None,
    InvalidId,
    InvalidTransition,
    TableFull,
    InvalidArgument,
    ContextPreparationFailed,
    Busy,
    MemoryFailure,
    IdentifierExhausted
};
struct CreateResult {
    ProcessId id;
    ProcessError error;
};
struct ProcessSnapshot {
    ProcessId id;
    std::uint64_t thread_count;
    std::uint64_t references;
    bool user;
    std::uint64_t page_root;
};
struct ProcessSnapshotResult {
    ProcessSnapshot snapshot;
    ProcessError error;
};
struct ProcessMetrics {
    std::uint64_t process_count;
    std::uint64_t thread_count;
};
// Una CPU, IF=0. El PCB posee recursos; no es una unidad planificable.
CreateResult create_process();
CreateResult create_user_process(memory::UserMemory provider, memory::UserImage image);
// Rechaza threads/préstamos vivos y espacios activos; no mata threads implícitamente.
ProcessError terminate_process(ProcessId id);
ProcessError retain_process(ProcessId id);
ProcessError release_process(ProcessId id);
ProcessSnapshotResult get_process_snapshot(ProcessId id);
ProcessMetrics get_process_metrics();
// Préstamo de solo observación; el llamador retiene el proceso durante su uso.
arch::x86_64::PageTranslation user_mapping(ProcessId id, std::uint64_t address);
// Una CPU, IF=0 y proceso retenido por el thread o por retain_process.
// Las copias validan todo el rango antes de modificar el destino; bytes=0 no accede.
bool validate_user_buffer(ProcessId id, std::uint64_t address, std::size_t bytes, bool writable);
bool copy_from_user(ProcessId id, void* destination, std::uint64_t address, std::size_t bytes);
bool copy_to_user(ProcessId id, std::uint64_t address, const void* source, std::size_t bytes);
} // namespace minios::process
