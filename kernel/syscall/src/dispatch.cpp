#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/drivers/timer.hpp>
#include <minios/fs/vfs.hpp>
#include <minios/memory/physical.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/sync/mutex.hpp>
#include <minios/syscall/dispatch.hpp>
#include <minios/syscall/metrics.hpp>
namespace minios::syscall {
static_assert(fs::kMaxFileBytes <= user::kMaxTransfer);
namespace {
Console console{};
bool ready;
sync::MutexId fs_mutex = sync::kInvalidMutexId;
SyscallMetrics totals{};
ServiceMetrics services[user::kServiceCount]{};
using Result = arch::x86_64::UserCallResult;
Result error(user::Error value) { return {static_cast<std::uint64_t>(value), false}; }
bool unused_zero(const user::CallRequest& request, unsigned used) {
    for (unsigned i = used; i < 6; ++i) {
        if (request.arguments[i] != 0) {
            return false;
        }
    }
    return true;
}
Result transfer(const user::CallRequest& request, process::ProcessId owner, bool reading) {
    const auto fd = request.arguments[0];
    if ((reading && fd != 0) || (!reading && fd != 1 && fd != 2)) {
        return error(user::Error::BadDescriptor);
    }
    const auto address = request.arguments[1];
    const auto bytes = request.arguments[2];
    if (bytes > user::kMaxTransfer) {
        return error(user::Error::TooBig);
    }
    if (bytes == 0) {
        return {0, false};
    }
    if (!process::validate_user_buffer(owner, address, bytes, reading)) {
        return error(user::Error::Fault);
    }
    std::uint8_t buffer[user::kMaxTransfer];
    drivers::serial::Transfer result{};
    if (reading) {
        result = console.read(console.context, buffer, bytes);
        if (result.bytes > bytes) {
            return error(user::Error::Io);
        }
        if (!process::copy_to_user(owner, address, buffer, result.bytes)) {
            return error(user::Error::Fault);
        }
    } else {
        if (!process::copy_from_user(owner, buffer, address, bytes)) {
            return error(user::Error::Fault);
        }
        result = console.write(console.context, buffer, bytes);
        if (result.bytes > bytes) {
            return error(user::Error::Io);
        }
    }
    if (result.bytes != 0) {
        return {result.bytes, false};
    }
    return error(result.failed ? user::Error::Io : user::Error::Again);
}
Result system_info(const user::CallRequest& request, process::ProcessId owner) {
    if (request.arguments[1] != sizeof(user::SystemInfo)) {
        return error(user::Error::InvalidArgument);
    }
    const auto processes = process::get_process_metrics();
    const auto threads = process::get_metrics();
    const auto pages = memory::physical_allocator().metrics();
    const auto timer = drivers::timer::snapshot();
    const user::SystemInfo info{user::kAbiVersion,
                                sizeof(user::SystemInfo),
                                processes.process_count,
                                processes.thread_count,
                                threads.runnable_count,
                                threads.running_count,
                                threads.blocked_count,
                                pages.total_pages,
                                pages.free_pages,
                                pages.allocated_pages,
                                timer.ticks,
                                timer.frequency,
                                totals.total_calls,
                                totals.rejected_calls};
    if (!process::copy_to_user(owner, request.arguments[0], &info, sizeof(info))) {
        return error(user::Error::Fault);
    }
    return {0, false};
}
Result file_error(fs::Error value) {
    switch (value) {
    case fs::Error::NotReady:
        return error(user::Error::NoDevice);
    case fs::Error::NotFound:
        return error(user::Error::NotFound);
    case fs::Error::AlreadyExists:
        return error(user::Error::AlreadyExists);
    case fs::Error::NoSpace:
        return error(user::Error::NoSpace);
    case fs::Error::NoMemory:
        return error(user::Error::NoMemory);
    case fs::Error::TooBig:
        return error(user::Error::TooBig);
    default:
        return error(user::Error::InvalidArgument);
    }
}
Result mutex_error(sync::MutexError value) {
    return error(value == sync::MutexError::WouldBlock ? user::Error::Again
                                                       : user::Error::NoContext);
}
// Adquiere el mutex VFS sin suspender (IF=0, contrato B7/ADR-017) y lo libera al salir.
struct FsMutexGuard {
    process::ThreadId caller;
    bool locked = false;
    explicit FsMutexGuard(process::ThreadId thread) : caller(thread) {}
    ~FsMutexGuard() {
        if (locked) {
            (void)sync::unlock_mutex(caller, fs_mutex);
        }
    }
    sync::MutexError try_acquire() {
        const auto result = sync::try_lock_mutex(caller, fs_mutex);
        locked = result == sync::MutexError::None;
        return result;
    }
};
Result files(const user::CallRequest& request, process::ProcessId owner, process::ThreadId caller,
             user::Service service) {
    if (service == user::Service::FileList) {
        if (request.arguments[2] != sizeof(fs::DirectoryEntry) ||
            request.arguments[0] > fs::kMaxFiles) {
            return error(user::Error::InvalidArgument);
        }
        const auto address = request.arguments[1];
        if (!process::validate_user_buffer(owner, address, sizeof(fs::DirectoryEntry), true)) {
            return error(user::Error::Fault);
        }
        fs::DirectoryEntry entry{};
        fs::Transfer result{};
        {
            FsMutexGuard guard(caller);
            const auto lock = guard.try_acquire();
            if (lock != sync::MutexError::None) {
                return mutex_error(lock);
            }
            result = fs::list(request.arguments[0], entry);
        }
        if (result.error != fs::Error::None) {
            return file_error(result.error);
        }
        if (!process::copy_to_user(owner, address, &entry, sizeof(entry))) {
            return error(user::Error::Fault);
        }
        return {result.bytes, false};
    }
    const auto length = request.arguments[1];
    if (length < 2 || length > fs::kMaxPathLength) {
        return error(user::Error::InvalidArgument);
    }
    char path[fs::kMaxPathLength]{};
    if (!process::copy_from_user(owner, path, request.arguments[0], length)) {
        return error(user::Error::Fault);
    }
    if (service == user::Service::FileCreate) {
        FsMutexGuard guard(caller);
        const auto lock = guard.try_acquire();
        if (lock != sync::MutexError::None) {
            return mutex_error(lock);
        }
        const auto result = fs::create(path, length);
        return result == fs::Error::None ? Result{0, false} : file_error(result);
    }
    const auto address = request.arguments[2];
    const auto bytes = request.arguments[3];
    if (bytes > fs::kMaxFileBytes) {
        return error(user::Error::TooBig);
    }
    const bool reading = service == user::Service::FileRead;
    if (!process::validate_user_buffer(owner, address, bytes, reading)) {
        return error(user::Error::Fault);
    }
    std::uint8_t buffer[fs::kMaxFileBytes]{};
    if (!reading && !process::copy_from_user(owner, buffer, address, bytes)) {
        return error(user::Error::Fault);
    }
    fs::Transfer result{};
    {
        FsMutexGuard guard(caller);
        const auto lock = guard.try_acquire();
        if (lock != sync::MutexError::None) {
            return mutex_error(lock);
        }
        result = reading ? fs::read(path, length, buffer, bytes)
                         : fs::write(path, length, buffer, bytes);
    }
    if (result.error != fs::Error::None) {
        return file_error(result.error);
    }
    if (reading && !process::copy_to_user(owner, address, buffer, result.bytes)) {
        return error(user::Error::Fault);
    }
    return {result.bytes, false};
}
Result handle(const user::CallRequest& request) {
    if (request.number >= user::kServiceCount) {
        return error(user::Error::Unsupported);
    }
    if (!ready) {
        return error(user::Error::NoDevice);
    }
    const auto thread = process::get_snapshot(scheduler::current_task());
    if (thread.error != process::ProcessError::None ||
        thread.snapshot.state != process::ThreadState::Running) {
        return error(user::Error::NoContext);
    }
    const auto owner = thread.snapshot.process;
    const auto pcb = process::get_process_snapshot(owner);
    if (pcb.error != process::ProcessError::None || !pcb.snapshot.user) {
        return error(user::Error::NoContext);
    }
    const auto service = static_cast<user::Service>(request.number);
    unsigned used = 0;
    if (service == user::Service::Read || service == user::Service::Write) {
        used = 3;
    } else if (service == user::Service::Exit) {
        used = 1;
    } else if (service == user::Service::SystemInfo) {
        used = 2;
    }
    if (service == user::Service::FileCreate) {
        used = 2;
    } else if (service == user::Service::FileList) {
        used = 3;
    } else if (service == user::Service::FileRead || service == user::Service::FileWrite) {
        used = 4;
    }
    if (!unused_zero(request, used)) {
        return error(user::Error::InvalidArgument);
    }
    switch (service) {
    case user::Service::Read:
        return transfer(request, owner, true);
    case user::Service::Write:
        return transfer(request, owner, false);
    case user::Service::Exit:
        return {request.arguments[0], true};
    case user::Service::ProcessId:
    case user::Service::ThreadId: {
        const auto id =
            service == user::Service::ProcessId ? owner.value : thread.snapshot.id.value;
        return id <= INT64_MAX ? Result{id, false} : error(user::Error::Overflow);
    }
    case user::Service::SystemInfo:
        return system_info(request, owner);
    case user::Service::FileCreate:
    case user::Service::FileRead:
    case user::Service::FileWrite:
    case user::Service::FileList:
        return files(request, owner, thread.snapshot.id, service);
    }
    return error(user::Error::Unsupported);
}
} // namespace
bool initialize(Console backend) {
    if (ready || backend.read == nullptr || backend.write == nullptr) {
        return false;
    }
    const auto made = sync::create_mutex();
    if (made.error != sync::MutexError::None) {
        return false;
    }
    fs_mutex = made.id;
    console = backend;
    totals = {};
    for (auto& service : services) {
        service = {};
    }
    ready = true;
    return true;
}
arch::x86_64::UserCallResult dispatch(const user::CallRequest& request) {
    ++totals.total_calls;
    if (request.number < user::kServiceCount) {
        ++services[request.number].calls;
    }
    const auto result = handle(request);
    if (!result.stop && result.value >= (1ULL << 63)) {
        ++totals.rejected_calls;
        if (request.number < user::kServiceCount) {
            ++services[request.number].errors;
        }
    }
    return result;
}
SyscallMetrics get_metrics() {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    const auto copy = totals;
    arch::x86_64::restore_interrupts(flags);
    return copy;
}
ServiceMetrics get_service_metrics(user::Service service) {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    const auto index = static_cast<std::uint64_t>(service);
    const auto copy = index < user::kServiceCount ? services[index] : ServiceMetrics{};
    arch::x86_64::restore_interrupts(flags);
    return copy;
}
} // namespace minios::syscall
