#include <cassert>
#include <minios/process/kernel_task.hpp>

namespace {
void entry(void*) {}
void exit_task(void*) {}
} // namespace

int main() {
    using namespace minios::process;
    const auto owner = create_process().id;
    const auto invalid = create_kernel_task(owner, {nullptr, nullptr}, entry, exit_task);
    assert(invalid.error == ProcessError::InvalidArgument);
    assert(get_metrics().runnable_count == 0);
    assert(create_kernel_task(owner, {entry, nullptr}, nullptr, exit_task).error ==
           ProcessError::InvalidArgument);
    assert(create_kernel_task(owner, {entry, nullptr}, entry, nullptr).error ==
           ProcessError::InvalidArgument);
    ThreadId ids[kMaxThreads]{};
    for (auto& id : ids) {
        const auto result = create_kernel_task(owner, {entry, nullptr}, entry, exit_task);
        assert(result.error == ProcessError::None);
        id = result.id;
        assert(kernel_context(id) != nullptr && kernel_context(id)->stack_pointer != 0);
        assert(kernel_stack_intact(id));
    }
    const auto full = create_kernel_task(owner, {entry, nullptr}, entry, exit_task);
    assert(full.error == ProcessError::TableFull && full.id == kInvalidThreadId);
    assert(make_runnable(ids[0]) == ProcessError::None);
    assert(start_running(ids[0]) == ProcessError::None);
    // No liberar una pila asociada a Running, aunque los descriptores lógicos B2 lo permitan.
    assert(terminate_thread(ids[0]) == ProcessError::InvalidTransition);
    assert(kernel_context(ids[0]) != nullptr && kernel_stack_intact(ids[0]));
    assert(block_thread(ids[0]) == ProcessError::None);
    const auto stale = ids[0];
    for (const auto id : ids) {
        assert(terminate_thread(id) == ProcessError::None);
        assert(kernel_context(id) == nullptr && !kernel_stack_intact(id));
    }
    const auto reused = create_kernel_task(owner, {entry, nullptr}, entry, exit_task);
    assert(reused.error == ProcessError::None && reused.id > stale);
    assert(kernel_context(stale) == nullptr && kernel_stack_intact(reused.id));
    assert(terminate_thread(reused.id) == ProcessError::None);
    const auto logical = create_thread(owner);
    assert(kernel_context(logical.id) == nullptr);
    assert(terminate_thread(logical.id) == ProcessError::None);
    assert(terminate_process(owner) == ProcessError::None);
    const auto metrics = get_metrics();
    assert(metrics.runnable_count == 0 && metrics.running_count == 0 && metrics.blocked_count == 0);
}
