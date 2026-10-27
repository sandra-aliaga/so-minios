#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/drivers/timer.hpp>
#include <minios/memory/physical.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/syscall/dispatch.hpp>
#include <minios/syscall/metrics.hpp>
namespace minios::syscall {
namespace {
Console console{};
bool ready;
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
    }
    return error(user::Error::Unsupported);
}
} // namespace
bool initialize(Console backend) {
    if (ready || backend.read == nullptr || backend.write == nullptr) {
        return false;
    }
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
