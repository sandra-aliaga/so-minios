#include <cassert>
#include <cstdint>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/monitor/snapshot.hpp>
#include <minios/scheduler/scheduler.hpp>
#include <string>

using namespace minios;
namespace {
minios::process::ProcessId owner;
}

namespace {
std::uint64_t flags = 0x202;
unsigned writes;
unsigned fail_at;
std::string text;
bool collect(void*, const char* line) {
    assert(flags == 0x202);
    ++writes;
    if (writes == fail_at) {
        return false;
    }
    text += line;
    return true;
}
} // namespace
// El host modela IF y las fuentes de reloj/runtime; los demás subsistemas son reales.
namespace minios::arch::x86_64 {
std::uint64_t save_and_disable_interrupts() {
    const auto previous = flags;
    flags &= ~0x200ULL;
    return previous;
}
void restore_interrupts(std::uint64_t previous) { flags = previous; }
} // namespace minios::arch::x86_64
namespace minios::drivers::timer {
Snapshot snapshot() {
    assert((flags & 0x200) == 0);
    return {27, 100, true};
}
} // namespace minios::drivers::timer
namespace minios::scheduler {
RuntimeSnapshot runtime_snapshot() {
    assert((flags & 0x200) == 0);
    return {3, 0, 1, 1, 0, 0, 0};
}
} // namespace minios::scheduler

int main() {
    owner = process::create_process().id;
    const boot::MemoryRegion region{4096, 16384, boot::MemoryKind::Usable, 0};
    std::uint8_t storage[memory::PhysicalAllocator::storage_bytes(20480)];
    auto& allocator = memory::physical_allocator();
    assert(allocator.initialize(&region, 1, 20480, storage, sizeof(storage)) ==
           memory::PageError::None);
    const auto first = process::create_thread(owner);
    const auto second = process::create_thread(owner);
    assert(first.error == process::ProcessError::None &&
           second.error == process::ProcessError::None);
    assert(process::make_runnable(first.id) == process::ProcessError::None);
    assert(process::make_runnable(second.id) == process::ProcessError::None);
    assert(scheduler::schedule() == first.id);
    const process::ThreadId ids[]{first.id, second.id};
    monitor::ExecutionSnapshot snapshot{};
    assert(monitor::capture(ids, 2, snapshot) == monitor::SnapshotError::None);
    assert(flags == 0x202 && snapshot.task_count == 2 && snapshot.timer.ticks == 27);
    assert(snapshot.runtime.dispatches == 3 && snapshot.memory.free_pages == 4);
    assert(snapshot.tasks[0].state == process::ThreadState::Running &&
           snapshot.tasks[1].state == process::ThreadState::Runnable);
    assert(snapshot.threads.running_count == 1 && snapshot.threads.runnable_count == 1 &&
           snapshot.scheduler.runnable_count == 1 && snapshot.scheduler.context_switches == 1);
    const auto page = allocator.allocate();
    assert(page.error == memory::PageError::None);
    assert(process::block_thread(first.id) == process::ProcessError::None);
    assert(scheduler::schedule() == second.id);
    flags = 2;
    assert(monitor::capture(ids, 2, snapshot) == monitor::SnapshotError::None && flags == 2);
    assert(snapshot.memory.free_pages == 3 && snapshot.memory.allocated_pages == 1);
    assert(snapshot.threads.blocked_count == 1 &&
           snapshot.tasks[0].state == process::ThreadState::Blocked);
    assert(process::make_runnable(first.id) == process::ProcessError::None);
    assert(allocator.release(page.address) == memory::PageError::None);
    flags = 0x202;
    assert(monitor::capture(ids, 2, snapshot) == monitor::SnapshotError::None);
    assert(snapshot.tasks[0].state == process::ThreadState::Runnable &&
           snapshot.memory.free_pages == 4);
    const process::ThreadId duplicate[]{first.id, first.id};
    const process::ThreadId invalid[]{first.id, process::kInvalidThreadId};
    snapshot.timer.ticks = 999;
    assert(monitor::capture(duplicate, 2, snapshot) == monitor::SnapshotError::DuplicateThread);
    assert(monitor::capture(invalid, 2, snapshot) == monitor::SnapshotError::InvalidThread);
    assert(monitor::capture(nullptr, 1, snapshot) == monitor::SnapshotError::InvalidArgument);
    assert(monitor::capture(ids, process::kMaxThreads + 1, snapshot) ==
           monitor::SnapshotError::InvalidArgument);
    assert(flags == 0x202 && snapshot.timer.ticks == 999 && snapshot.task_count == 2);
    assert(process::get_snapshot(second.id).snapshot.state == process::ThreadState::Running);
    assert(monitor::emit(snapshot, "blocked", {nullptr, collect}) == monitor::OutputError::None);
    assert(writes == 7 && text.find("ticks=999 frequency_hz=100") != std::string::npos &&
           text.find("state=Running") != std::string::npos &&
           text.find("MINIOS_PAGES total=4 free=4 allocated=0 reclaimable=0") != std::string::npos);
    writes = 0;
    fail_at = 3;
    assert(monitor::emit(snapshot, "failed", {nullptr, collect}) ==
           monitor::OutputError::OutputFailed);
    assert(writes == 3);
    writes = 0;
    assert(monitor::emit(snapshot, "bad phase", {nullptr, collect}) ==
           monitor::OutputError::InvalidArgument);
    assert(monitor::emit(snapshot, "", {nullptr, collect}) ==
           monitor::OutputError::InvalidArgument);
    assert(monitor::emit(snapshot, nullptr, {nullptr, collect}) ==
           monitor::OutputError::InvalidArgument);
    assert(monitor::emit(snapshot, "1234567890123456789012345", {nullptr, collect}) ==
           monitor::OutputError::InvalidArgument);
    assert(monitor::emit(snapshot, "ok", {nullptr, nullptr}) ==
           monitor::OutputError::InvalidArgument);
    snapshot.task_count = process::kMaxThreads + 1;
    assert(monitor::emit(snapshot, "ok", {nullptr, collect}) ==
           monitor::OutputError::InvalidArgument);
    assert(writes == 0);
    assert(monitor::capture(nullptr, 0, snapshot) == monitor::SnapshotError::None &&
           snapshot.task_count == 0);
    // El límite de presentación admite todos los contadores de 64 bits y 32 tareas.
    snapshot.memory = {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX};
    snapshot.runtime = {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX,
                        UINT64_MAX, UINT64_MAX, UINT64_MAX};
    snapshot.task_count = process::kMaxThreads;
    for (auto& task : snapshot.tasks) {
        task = {process::ThreadId{UINT64_MAX}, process::ThreadState::Blocked, {}};
    }
    fail_at = 0;
    text.clear();
    assert(monitor::emit(snapshot, "123456789012345678901234", {nullptr, collect}) ==
           monitor::OutputError::None);
    assert(text.find("idle_waits=18446744073709551615") != std::string::npos && writes == 37);
    snapshot.tasks[0].state = static_cast<process::ThreadState>(255);
    assert(monitor::emit(snapshot, "invalid", {nullptr, collect}) ==
           monitor::OutputError::InvalidArgument);
}
