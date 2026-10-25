#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/monitor/snapshot.hpp>

namespace minios::monitor {
SnapshotError capture(const process::ThreadId* ids, std::size_t count, ExecutionSnapshot& output) {
    if (count > process::kMaxThreads || (count != 0 && ids == nullptr)) {
        return SnapshotError::InvalidArgument;
    }
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    ExecutionSnapshot value{};
    SnapshotError error = SnapshotError::None;
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            if (ids[j] == ids[i]) {
                error = SnapshotError::DuplicateThread;
            }
        }
        if (error != SnapshotError::None) {
            break;
        }
        const auto task = process::get_snapshot(ids[i]);
        if (task.error != process::ProcessError::None) {
            error = SnapshotError::InvalidThread;
            break;
        }
        value.tasks[i] = task.snapshot;
    }
    if (error == SnapshotError::None) {
        value.task_count = count;
        value.timer = drivers::timer::snapshot();
        value.memory = memory::physical_allocator().metrics();
        value.processes = process::get_process_metrics();
        value.threads = process::get_metrics();
        value.scheduler = scheduler::get_metrics();
        value.runtime = scheduler::runtime_snapshot();
        output = value;
    }
    arch::x86_64::restore_interrupts(flags);
    return error;
}
} // namespace minios::monitor
