#include <cassert>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/process/process.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/sync/metrics.hpp>
#include <minios/sync/mutex.hpp>
using namespace minios;
namespace {
std::uint64_t flags = 0x202;
process::ThreadId current;
process::ThreadId holder;
sync::MutexId contested;
unsigned suspensions;
void select(process::ThreadId id) {
    assert(process::start_running(id) == process::ProcessError::None);
    current = id;
}
} // namespace
namespace minios::arch::x86_64 {
std::uint64_t save_and_disable_interrupts() {
    const auto old = flags;
    flags &= ~0x200ULL;
    return old;
}
void restore_interrupts(std::uint64_t old) { flags = old; }
} // namespace minios::arch::x86_64
namespace minios::scheduler {
process::ThreadId current_task() { return current; }
process::ProcessError wake_task(process::ThreadId id) { return process::make_runnable(id); }
void block_current() {
    assert((flags & 0x200) == 0);
    ++suspensions;
    const auto waiter = current;
    assert(process::block_thread(waiter) == process::ProcessError::None);
    assert(sync::get_mutex_snapshot(contested).snapshot.owner == holder);
    select(holder);
    assert(sync::unlock_mutex(holder, contested) == sync::MutexError::None);
    assert(process::yield_thread(holder) == process::ProcessError::None);
    select(waiter);
}
} // namespace minios::scheduler
int main() {
    using sync::MutexError;
    auto owner = process::create_process().id;
    auto first = process::create_thread(owner).id;
    auto second = process::create_thread(owner).id;
    assert(process::make_runnable(first) == process::ProcessError::None);
    select(first);
    auto mutex = sync::create_mutex().id;
    assert(sync::lock_mutex(process::ThreadId{999999}, mutex) == MutexError::InvalidThread);
    assert(sync::lock_mutex(second, mutex) == MutexError::InvalidContext);
    assert(sync::lock_mutex(first, sync::MutexId{999999}) == MutexError::InvalidId);
    assert(sync::lock_mutex(first, mutex) == MutexError::None && flags == 0x202);
    assert(sync::destroy_mutex(mutex) == MutexError::Busy);
    assert(sync::lock_mutex(first, mutex) == MutexError::Deadlock);
    assert(process::yield_thread(first) == process::ProcessError::None);
    assert(process::make_runnable(second) == process::ProcessError::None);
    select(second);
    assert(sync::unlock_mutex(second, mutex) == MutexError::NotOwner);
    assert(sync::try_lock_mutex(second, mutex) == MutexError::WouldBlock);
    assert(process::get_snapshot(second).snapshot.state == process::ThreadState::Running);
    assert(sync::get_mutex_snapshot(mutex).snapshot.waiter_count == 0);
    flags = 2;
    assert(sync::lock_mutex(second, mutex) == MutexError::InvalidContext && flags == 2);
    assert(sync::try_lock_mutex(second, mutex) == MutexError::WouldBlock && flags == 2);
    flags = 0x202;
    holder = first;
    contested = mutex;
    assert(sync::lock_mutex(second, mutex) == MutexError::None);
    assert(suspensions == 1 && flags == 0x202);
    assert(current == second && sync::get_mutex_snapshot(mutex).snapshot.owner == second);
    assert(process::get_snapshot(second).snapshot.state == process::ThreadState::Running);
    assert(sync::get_metrics().blocked_count == 0);
    assert(sync::unlock_mutex(second, mutex) == MutexError::None);
    assert(sync::destroy_mutex(mutex) == MutexError::None);
    assert(sync::get_mutex_snapshot(mutex).error == MutexError::InvalidId);
    sync::MutexId ids[sync::kMaxMutexes];
    for (auto& id : ids) {
        const auto made = sync::create_mutex();
        assert(made.error == MutexError::None);
        id = made.id;
    }
    assert(sync::create_mutex().error == MutexError::TableFull);
    for (auto id : ids) {
        assert(sync::destroy_mutex(id) == MutexError::None);
    }
    assert(process::terminate_thread(first) == process::ProcessError::None);
    assert(process::terminate_thread(second) == process::ProcessError::None);
    assert(process::terminate_process(owner) == process::ProcessError::None);
}
