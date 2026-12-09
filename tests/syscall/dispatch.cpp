#include <algorithm>
#include <cassert>
#include <cstring>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/drivers/timer.hpp>
#include <minios/fs/vfs.hpp>
#include <minios/memory/physical.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/sync/metrics.hpp>
#include <minios/syscall/dispatch.hpp>
#include <minios/syscall/metrics.hpp>
#include <string>
using namespace minios;
namespace {
alignas(4096) std::uint64_t pages[128][512]{};
bool used[128]{};
std::uint64_t flags = 2;
process::ThreadId current{};
std::uint64_t active;
std::uint64_t allocate(void*) {
    for (unsigned i = 0; i < 128; ++i) {
        if (!used[i]) {
            used[i] = true;
            return (i + 1) * 4096;
        }
    }
    return 0;
}
void release(void*, std::uint64_t page) {
    assert(used[page / 4096 - 1]);
    used[page / 4096 - 1] = false;
}
void* access(void*, std::uint64_t page) {
    return page != 0 && page <= sizeof(pages) && used[page / 4096 - 1] ? pages[page / 4096 - 1]
                                                                       : nullptr;
}
std::uint64_t active_root(void*) { return active; }
std::string input;
std::string output;
unsigned reads;
unsigned writes;
std::size_t limit = SIZE_MAX;
bool failed;
bool partial_error;
bool malformed;
drivers::serial::Transfer read_console(void*, std::uint8_t* buffer, std::size_t bytes) {
    assert((flags & 0x200) == 0);
    ++reads;
    if (malformed) {
        return {bytes + 1, false};
    }
    const auto count = failed ? 0 : std::min({bytes, limit, input.size()});
    for (std::size_t i = 0; i < count; ++i) {
        buffer[i] = input[i];
    }
    input.erase(0, count);
    return {count, failed || partial_error};
}
drivers::serial::Transfer write_console(void*, const std::uint8_t* buffer, std::size_t bytes) {
    assert((flags & 0x200) == 0);
    ++writes;
    if (malformed) {
        return {bytes + 1, false};
    }
    const auto count = failed ? 0 : std::min(bytes, limit);
    output.append(reinterpret_cast<const char*>(buffer), count);
    return {count, failed || partial_error};
}
auto request(user::Service service, std::uint64_t a = 0, std::uint64_t b = 0, std::uint64_t c = 0) {
    return user::CallRequest{static_cast<std::uint64_t>(service), {a, b, c, 0, 0, 0}};
}
std::int64_t invoke(const user::CallRequest& call) {
    const auto result = syscall::dispatch(call);
    assert(!result.stop);
    return static_cast<std::int64_t>(result.value);
}
std::uint8_t file_data[fs::kMaxFileBytes];
bool file_used;
bool file_failure;
void* file_allocate(void*) {
    assert((flags & 0x200) == 0);
    if (file_used || file_failure) {
        return nullptr;
    }
    file_used = true;
    return file_data;
}
void file_release(void*, void* data) {
    assert(file_used && data == file_data);
    file_used = false;
}
std::int64_t code(user::Error error) { return static_cast<std::int64_t>(error); }
} // namespace
namespace minios::scheduler {
process::ThreadId current_task() { return current; }
// Los handlers B6/A6 usan try_lock_mutex con IF=0 y nunca deben suspender la tarea.
void block_current() { assert(false); }
process::ProcessError wake_task(process::ThreadId id) { return process::make_runnable(id); }
} // namespace minios::scheduler
namespace minios::drivers::timer {
Snapshot snapshot() {
    assert((flags & 0x200) == 0);
    return {17, 100, true};
}
} // namespace minios::drivers::timer
namespace minios::arch::x86_64 {
std::uint64_t save_and_disable_interrupts() {
    const auto previous = flags;
    flags &= ~0x200ULL;
    return previous;
}
void restore_interrupts(std::uint64_t previous) { flags = previous; }
} // namespace minios::arch::x86_64
int main() {
    using user::Error;
    using user::Service;
    const boot::MemoryRegion region{4096, 8 * 4096, boot::MemoryKind::Usable, 0};
    std::uint8_t bitmap[memory::PhysicalAllocator::storage_bytes(9 * 4096)];
    auto& physical = memory::physical_allocator();
    assert(physical.initialize(&region, 1, 9 * 4096, bitmap, sizeof(bitmap)) ==
           memory::PageError::None);
    const auto allocated = physical.allocate();
    assert(allocated.error == memory::PageError::None);
    assert(invoke(request(Service::ProcessId)) == code(Error::NoDevice));
    assert(!syscall::initialize({nullptr, nullptr, write_console}));
    assert(syscall::initialize({nullptr, read_console, write_console}));
    assert(!syscall::initialize({nullptr, read_console, write_console}));
    assert(syscall::get_metrics().total_calls == 0);
    assert(invoke(request(Service::ProcessId)) == code(Error::NoContext));
    arch::x86_64::PageTables kernel;
    assert(kernel.initialize({nullptr, allocate, release, access}));
    active = kernel.root();
    const char image[] = "code";
    const memory::UserMemory memory{
        {nullptr, allocate, release, access}, kernel.root(), active_root};
    const auto first = process::create_user_process(memory, {image, sizeof(image), 1});
    const auto second = process::create_user_process(memory, {image, sizeof(image), 1});
    assert(first.error == process::ProcessError::None &&
           second.error == process::ProcessError::None);
    const auto one = process::create_thread(first.id);
    const auto two = process::create_thread(second.id);
    assert(process::make_runnable(one.id) == process::ProcessError::None);
    assert(process::start_running(one.id) == process::ProcessError::None);
    current = one.id;
    assert(invoke(request(Service::ProcessId)) == static_cast<std::int64_t>(first.id.value));
    assert(invoke(request(Service::ThreadId)) == static_cast<std::int64_t>(one.id.value));
    assert(invoke({UINT64_MAX, {}}) == code(Error::Unsupported));
    auto reserved = request(Service::ThreadId);
    reserved.arguments[5] = 1;
    assert(invoke(reserved) == code(Error::InvalidArgument));
    constexpr auto data = memory::kUserData;
    const char message[]{'a', '\0', 'b', 'c'};
    constexpr auto crossing = 0x800ffeULL;
    assert(process::copy_to_user(first.id, crossing, message, sizeof(message)));
    assert(invoke(request(Service::Write, 1, crossing, 4)) == 4 &&
           output == std::string(message, 4));
    assert(invoke(request(Service::Write, 0, data, 1)) == code(Error::BadDescriptor));
    assert(invoke(request(Service::Read, 2, data, 1)) == code(Error::BadDescriptor));
    const auto previous_writes = writes;
    const std::uint64_t invalid_addresses[]{0, 0xffffffff80000000ULL, 0x600fff, UINT64_MAX - 1};
    for (auto address : invalid_addresses) {
        assert(invoke(request(Service::Write, 1, address, 4)) == code(Error::Fault));
    }
    assert(writes == previous_writes);
    assert(invoke(request(Service::Write, 1, data, 257)) == code(Error::TooBig));
    assert(invoke(request(Service::Read, 0, data, UINT64_MAX)) == code(Error::TooBig));
    assert(invoke(request(Service::Write, 1, 0, 0)) == 0 &&
           invoke(request(Service::Read, 0, 0, 0)) == 0);
    limit = 2;
    assert(invoke(request(Service::Write, 2, crossing, 4)) == 2);
    partial_error = true;
    input = "XY";
    const auto errors_before_partial = syscall::get_metrics().rejected_calls;
    assert(invoke(request(Service::Read, 0, data + 128, 4)) == 2);
    assert(invoke(request(Service::Write, 1, crossing, 4)) == 2);
    assert(syscall::get_metrics().rejected_calls == errors_before_partial);
    partial_error = false;
    limit = 0;
    assert(invoke(request(Service::Write, 1, data, 1)) == code(Error::Again));
    failed = true;
    assert(invoke(request(Service::Write, 1, data, 1)) == code(Error::Io));
    failed = false;
    limit = SIZE_MAX;
    assert(invoke(request(Service::Read, 0, data, 1)) == code(Error::Again));
    input = "Z";
    const auto previous_reads = reads;
    assert(invoke(request(Service::Read, 0, memory::kUserCode, 1)) == code(Error::Fault));
    assert(invoke(request(Service::Read, 0, data + 4095, 2)) == code(Error::Fault));
    assert(reads == previous_reads && input == "Z");
    assert(invoke(request(Service::Read, 0, data, 4)) == 1 && input.empty());
    char received = 0;
    assert(process::copy_from_user(first.id, &received, data, 1) && received == 'Z');
    char untouched[2]{'x', 'y'};
    assert(!process::copy_from_user(first.id, untouched, data + 4095, 2));
    assert(!process::copy_to_user(first.id, data + 4095, message, 2));
    char tail = 1;
    assert(process::copy_from_user(first.id, &tail, data + 4095, 1) && tail == 0);
    assert(untouched[0] == 'x' && untouched[1] == 'y');
    failed = true;
    assert(invoke(request(Service::Read, 0, data, 1)) == code(Error::Io));
    failed = false;
    malformed = true;
    assert(invoke(request(Service::Read, 0, data, 1)) == code(Error::Io));
    assert(invoke(request(Service::Write, 1, data, 1)) == code(Error::Io));
    malformed = false;
    assert(invoke(request(Service::SystemInfo, data, 1)) == code(Error::InvalidArgument));
    assert(invoke(request(Service::SystemInfo, memory::kUserCode, sizeof(user::SystemInfo))) ==
           code(Error::Fault));
    const auto before = syscall::get_metrics().total_calls;
    assert(invoke(request(Service::SystemInfo, data, sizeof(user::SystemInfo))) == 0);
    user::SystemInfo info{};
    assert(process::copy_from_user(first.id, &info, data, sizeof(info)));
    assert(info.abi_version == 1 && info.byte_size == sizeof(info) && info.process_count == 2 &&
           info.thread_count == 2 && info.running_threads == 1);
    assert(info.total_pages == 8 && info.free_pages == 7 && info.allocated_pages == 1);
    assert(info.timer_ticks == 17 && info.timer_frequency == 100 &&
           info.syscall_calls == before + 1);
    constexpr auto path_address = data + 512;
    constexpr auto file_output = data + 640;
    const auto sync_before = sync::get_metrics();
    const char path[] = "/demo";
    assert(process::copy_to_user(first.id, path_address, path, sizeof(path) - 1));
    auto create_file = request(Service::FileCreate, path_address, sizeof(path) - 1);
    assert(invoke(create_file) == code(Error::NoDevice));
    assert(fs::initialize({nullptr, file_allocate, file_release}));
    file_failure = true;
    assert(invoke(create_file) == code(Error::NoMemory) && !file_used);
    file_failure = false;
    assert(invoke(create_file) == 0 && file_used);
    assert(invoke(create_file) == code(Error::AlreadyExists));
    auto file_call = request(Service::FileWrite, path_address, sizeof(path) - 1, crossing);
    file_call.arguments[3] = sizeof(message);
    assert(invoke(file_call) == sizeof(message));
    file_call.arguments[4] = 1;
    assert(invoke(file_call) == code(Error::InvalidArgument));
    file_call.arguments[4] = 0;
    file_call.arguments[2] = memory::kUserCode;
    file_call.number = static_cast<std::uint64_t>(Service::FileRead);
    assert(invoke(file_call) == code(Error::Fault));
    file_call.arguments[2] = file_output;
    assert(invoke(file_call) == sizeof(message));
    char file_copy[sizeof(message)]{};
    assert(process::copy_from_user(first.id, file_copy, file_output, sizeof(file_copy)) &&
           std::memcmp(file_copy, message, sizeof(message)) == 0);
    file_call.number = static_cast<std::uint64_t>(Service::FileWrite);
    file_call.arguments[2] = UINT64_MAX - 1;
    assert(invoke(file_call) == code(Error::Fault));
    file_call.arguments[2] = crossing;
    file_call.arguments[3] = fs::kMaxFileBytes + 1;
    assert(invoke(file_call) == code(Error::TooBig));
    file_call.number = static_cast<std::uint64_t>(Service::FileRead);
    file_call.arguments[2] = file_output;
    file_call.arguments[3] = sizeof(message);
    assert(invoke(file_call) == sizeof(message));
    assert(process::copy_from_user(first.id, file_copy, file_output, sizeof(file_copy)) &&
           std::memcmp(file_copy, message, sizeof(message)) == 0);
    auto bad_path = create_file;
    bad_path.arguments[0] = UINT64_MAX - 1;
    assert(invoke(bad_path) == code(Error::Fault));
    bad_path = create_file;
    bad_path.arguments[1] = UINT64_MAX;
    assert(invoke(bad_path) == code(Error::InvalidArgument));
    const char embedded_nul[]{'/', 'a', '\0', 'b'};
    assert(process::copy_to_user(first.id, path_address, embedded_nul, sizeof(embedded_nul)));
    bad_path.arguments[0] = path_address;
    bad_path.arguments[1] = sizeof(embedded_nul);
    assert(invoke(bad_path) == code(Error::InvalidArgument));
    assert(process::copy_to_user(first.id, path_address, path, sizeof(path) - 1));
    auto directory = request(Service::FileList, 0, file_output, sizeof(fs::DirectoryEntry));
    assert(invoke(directory) == 1);
    fs::DirectoryEntry entry{};
    assert(process::copy_from_user(first.id, &entry, file_output, sizeof(entry)) &&
           std::strcmp(entry.name, "demo") == 0 && entry.byte_size == sizeof(message));
    directory.arguments[0] = 1;
    assert(invoke(directory) == 0);
    assert(process::copy_from_user(first.id, &entry, file_output, sizeof(entry)) &&
           entry.name[0] == '\0');
    directory.arguments[0] = UINT64_MAX;
    assert(invoke(directory) == code(Error::InvalidArgument));
    directory.arguments[0] = 0;
    directory.arguments[1] = memory::kUserCode;
    assert(invoke(directory) == code(Error::Fault));
    directory.arguments[1] = file_output;
    directory.arguments[2] = sizeof(entry) - 1;
    assert(invoke(directory) == code(Error::InvalidArgument));
    fs::unmount();
    assert(!file_used);
    const auto sync_after = sync::get_metrics();
    assert(sync_after.acquisitions >= sync_before.acquisitions + 10 &&
           sync_after.blocked_count == 0 && sync_after.contentions == 0 && flags == 2);
    assert(process::block_thread(one.id) == process::ProcessError::None);
    assert(process::make_runnable(two.id) == process::ProcessError::None &&
           process::start_running(two.id) == process::ProcessError::None);
    current = two.id;
    assert(invoke(request(Service::ProcessId)) == static_cast<std::int64_t>(second.id.value));
    output.clear();
    assert(invoke(request(Service::Write, 1, crossing, 4)) == 4 && output == std::string(4, '\0'));
    const auto rejected = syscall::get_metrics().rejected_calls;
    const auto stopped = syscall::dispatch(request(Service::Exit, UINT64_MAX));
    assert(stopped.stop && stopped.value == UINT64_MAX &&
           syscall::get_metrics().rejected_calls == rejected);
    flags = 0x202;
    assert(syscall::get_metrics().total_calls > 20 && flags == 0x202);
    const auto metrics = syscall::get_service_metrics(Service::Read);
    assert(metrics.calls >= 6 && metrics.errors >= 4 && flags == 0x202);
    assert(syscall::get_service_metrics(static_cast<Service>(UINT64_MAX)).calls == 0);
    flags = 2;
    assert(process::terminate_thread(one.id) == process::ProcessError::None);
    assert(process::block_thread(two.id) == process::ProcessError::None &&
           process::terminate_thread(two.id) == process::ProcessError::None);
    current = {};
    assert(process::terminate_process(first.id) == process::ProcessError::None &&
           process::terminate_process(second.id) == process::ProcessError::None);
    active = 0;
    kernel.discard();
    assert(physical.release(allocated.address) == memory::PageError::None);
    for (bool live : used) {
        assert(!live);
    }
}
