#include "shell_demo.hpp"
#include "fetch_banner.hpp"
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/paging.hpp>
#include <minios/core/memory_boot.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/fs/vfs.hpp>
#include <minios/memory/physical.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/sync/metrics.hpp>
#include <minios/syscall/dispatch.hpp>
#include <minios/syscall/metrics.hpp>
namespace minios::core {
extern "C" char user_shell_start[], user_shell_end[];
namespace {
void require(bool condition) {
    if (!condition) {
        panic("Fallo en shell de usuario A5");
    }
}
std::uint64_t allocate(void*) {
    const auto result = memory::physical_allocator().allocate();
    return result.error == memory::PageError::None ? result.address : 0;
}
void release(void*, std::uint64_t page) {
    require(memory::physical_allocator().release(page) == memory::PageError::None);
}
void* access(void* context, std::uint64_t page) {
    return reinterpret_cast<void*>(reinterpret_cast<std::uint64_t>(context) + page);
}
void* allocate_file(void* context) {
    const auto page = allocate(nullptr);
    return page == 0 ? nullptr : access(context, page);
}
void release_file(void* context, void* buffer) {
    release(nullptr,
            reinterpret_cast<std::uint64_t>(buffer) - reinterpret_cast<std::uint64_t>(context));
}
std::uint64_t active_root(void*) { return arch::x86_64::current_page_root(); }
drivers::serial::Transfer read_console(void*, std::uint8_t* buffer, std::size_t bytes) {
    return drivers::serial::read_bytes(buffer, bytes);
}
drivers::serial::Transfer write_console(void*, const std::uint8_t* buffer, std::size_t bytes) {
    return drivers::serial::write_bytes(buffer, bytes);
}
} // namespace
[[noreturn]] void run_shell_demo() {
    const auto baseline = memory::physical_allocator().metrics();
    const memory::UserMemory provider{
        {reinterpret_cast<void*>(boot_snapshot().direct_map_offset), allocate, release, access},
        arch::x86_64::current_page_root(),
        active_root};
    const auto size = reinterpret_cast<std::uint64_t>(user_shell_end) -
                      reinterpret_cast<std::uint64_t>(user_shell_start);
    const auto created = process::create_user_process(
        provider, {user_shell_start, static_cast<std::size_t>(size), 1});
    require(created.error == process::ProcessError::None);
    require(fs::initialize({provider.pages.context, allocate_file, release_file}));
    require(syscall::initialize({nullptr, read_console, write_console}));
    require(scheduler::initialize_runtime(true, 2));
    const auto thread = scheduler::create_user_task(created.id, 0, syscall::dispatch);
    require(thread.error == process::ProcessError::None);
    print_fetch_banner("Consola interactiva (CPL 3)");
    scheduler::run_tasks();
    const auto runtime = scheduler::runtime_snapshot();
    const auto calls = syscall::get_metrics();
    require(runtime.exits == 1 && runtime.user_faults == 0 && calls.total_calls > 0);
    require(syscall::get_service_metrics(user::Service::Exit).calls == 1 &&
            syscall::get_service_metrics(user::Service::Exit).errors == 0);
    const auto file_calls = syscall::get_service_metrics(user::Service::FileCreate).calls +
                            syscall::get_service_metrics(user::Service::FileRead).calls +
                            syscall::get_service_metrics(user::Service::FileWrite).calls +
                            syscall::get_service_metrics(user::Service::FileList).calls;
    const auto sync_metrics = sync::get_metrics();
    require(sync_metrics.blocked_count == 0 && (file_calls == 0 || sync_metrics.acquisitions > 0));
    require(process::terminate_process(created.id) == process::ProcessError::None);
    fs::unmount();
    const auto final = memory::physical_allocator().metrics();
    require(final.free_pages == baseline.free_pages &&
            final.allocated_pages == baseline.allocated_pages);
    debug::write_ok("Sesión de shell CPL 3 cerrada sin fallos; memoria recuperada");
    drivers::serial::write("MINIOS_SHELL_OK cpl=3 exited=1 faults=0 reclaimed=ok\n");
    arch::x86_64::halt_forever();
}
} // namespace minios::core
