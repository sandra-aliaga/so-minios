#include "syscall_demo.hpp"
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/paging.hpp>
#include <minios/core/memory_boot.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/memory/physical.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/syscall/dispatch.hpp>
#include <minios/syscall/metrics.hpp>
namespace minios::core {
extern "C" char user_syscalls_start[], user_syscalls_end[];
namespace {
void require(bool condition) {
    if (!condition) {
        panic("Fallo en servicios de usuario B6");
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
std::uint64_t active_root(void*) { return arch::x86_64::current_page_root(); }
drivers::serial::Transfer read_console(void*, std::uint8_t* buffer, std::size_t bytes) {
    return drivers::serial::read_bytes(buffer, bytes);
}
drivers::serial::Transfer write_console(void*, const std::uint8_t* buffer, std::size_t bytes) {
    return drivers::serial::write_bytes(buffer, bytes);
}
} // namespace
[[noreturn]] void run_syscall_demo() {
    debug::write_section("Demo: llamadas al sistema");
    drivers::serial::write("  Un programa CPL 3 usa los servicios del kernel (read, write, "
                           "exit, ids e info)\n  y también prueba argumentos inválidos, que "
                           "deben rechazarse.\n\n");
    const auto baseline = memory::physical_allocator().metrics();
    const memory::UserMemory provider{
        {reinterpret_cast<void*>(boot_snapshot().direct_map_offset), allocate, release, access},
        arch::x86_64::current_page_root(),
        active_root};
    const auto size = reinterpret_cast<std::uint64_t>(user_syscalls_end) -
                      reinterpret_cast<std::uint64_t>(user_syscalls_start);
    const auto created = process::create_user_process(
        provider, {user_syscalls_start, static_cast<std::size_t>(size), 1});
    require(created.error == process::ProcessError::None);
    require(syscall::initialize({nullptr, read_console, write_console}));
    require(scheduler::initialize_runtime(true, 2));
    const auto thread = scheduler::create_user_task(created.id, 0, syscall::dispatch);
    require(thread.error == process::ProcessError::None);
    scheduler::run_tasks();
    const auto runtime = scheduler::runtime_snapshot();
    const auto calls = syscall::get_metrics();
    require(runtime.exits == 1 && runtime.user_faults == 0 && calls.total_calls >= 16 &&
            calls.rejected_calls >= 7);
    require(syscall::get_service_metrics(user::Service::Exit).calls == 1 &&
            syscall::get_service_metrics(user::Service::Exit).errors == 0);
    require(syscall::get_service_metrics(user::Service::ProcessId).calls == 1 &&
            syscall::get_service_metrics(user::Service::SystemInfo).calls == 1);
    require(process::terminate_process(created.id) == process::ProcessError::None);
    const auto final = memory::physical_allocator().metrics();
    require(final.free_pages == baseline.free_pages &&
            final.allocated_pages == baseline.allocated_pages);
    drivers::serial::write("\n");
    debug::write_ok_prefix();
    drivers::serial::write_decimal(calls.total_calls);
    drivers::serial::write(" llamadas desde CPL 3; ");
    drivers::serial::write_decimal(calls.rejected_calls);
    // rejected_calls cuenta todo resultado de error: incluye cada "sin datos" de read mientras
    // se espera la tecla, además de los argumentos inválidos que el programa prueba a propósito.
    drivers::serial::write(" devolvieron error o \"reintentar\"\n"
                           "     (read sin datos mientras espera la tecla y argumentos inválidos "
                           "probados a propósito)\n");
    debug::write_ok("read y write usaron el puerto serie real");
    debug::write_ok("exit terminó el proceso y su memoria se recuperó");
    drivers::serial::write("\n");
    drivers::serial::write("MINIOS_SYSCALL_OK services=6 cpl=3 read=real write=real buffers=ok "
                           "errors=ok exit=ok reclaimed=ok\n");
    arch::x86_64::halt_forever();
}
} // namespace minios::core
