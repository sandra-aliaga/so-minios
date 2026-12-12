#include "thread_demo.hpp"
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/paging.hpp>
#include <minios/core/memory_boot.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/memory/physical.hpp>
#include <minios/scheduler/runtime.hpp>
namespace minios::core {
extern "C" char user_threads_start[], user_threads_end[], user_threads_first[],
    user_threads_second[];
namespace {
process::ProcessId owner{};
process::ThreadId first_id{};
process::ThreadId second_id{};
bool survivor;
void require(bool condition) {
    if (!condition) {
        panic("Invariante rota en demo de threads de usuario");
    }
}
std::uint64_t allocate(void*) {
    const auto page = memory::physical_allocator().allocate();
    return page.error == memory::PageError::None ? page.address : 0;
}
void release(void*, std::uint64_t physical) {
    require(memory::physical_allocator().release(physical) == memory::PageError::None);
}
void* access(void* context, std::uint64_t physical) {
    return reinterpret_cast<void*>(reinterpret_cast<std::uint64_t>(context) + physical);
}
std::uint64_t active_root(void*) { return arch::x86_64::current_page_root(); }
std::uint64_t offset(const char* label) {
    return reinterpret_cast<std::uint64_t>(label) -
           reinterpret_cast<std::uint64_t>(user_threads_start);
}
arch::x86_64::UserCallResult handler(const user::CallRequest& request) {
    require(scheduler::current_task() == second_id);
    require(process::get_snapshot(second_id).snapshot.process == owner);
    require(process::terminate_process(owner) == process::ProcessError::Busy);
    if (request.number == 10) {
        const bool finished =
            process::get_snapshot(first_id).error == process::ProcessError::InvalidId;
        if (finished) {
            require(process::get_process_snapshot(owner).snapshot.thread_count == 1);
        }
        return {finished ? 1ULL : 0ULL, false};
    }
    require(request.number == 11 && request.arguments[0] == 2);
    survivor = true;
    return {2, true};
}
} // namespace
[[noreturn]] void run_thread_demo() {
    debug::write_section("Demo: procesos e hilos de usuario");
    drivers::serial::write("  Un proceso con dos hilos CPL 3 comparte memoria; otro proceso "
                           "queda aislado.\n  El primer hilo falla a propósito para mostrar que "
                           "el fallo es local.\n\n");
    const auto baseline = memory::physical_allocator().metrics();
    const auto kernel_root = arch::x86_64::current_page_root();
    const memory::UserMemory provider{
        {reinterpret_cast<void*>(boot_snapshot().direct_map_offset), allocate, release, access},
        kernel_root,
        active_root};
    const auto size = offset(user_threads_end);
    const auto created = process::create_user_process(
        provider, {user_threads_start, static_cast<std::size_t>(size), 2});
    const auto other = process::create_user_process(
        provider, {user_threads_start, static_cast<std::size_t>(size), 1});
    require(created.error == process::ProcessError::None &&
            other.error == process::ProcessError::None);
    owner = created.id;
    require(process::retain_process(owner) == process::ProcessError::None);
    const auto data = process::user_mapping(owner, memory::kUserData);
    const auto other_data = process::user_mapping(other.id, memory::kUserData);
    require(data.present && other_data.present && data.physical != other_data.physical &&
            process::get_process_snapshot(owner).snapshot.page_root !=
                process::get_process_snapshot(other.id).snapshot.page_root);
    require(scheduler::initialize_runtime(true, 2));
    const auto first = scheduler::create_user_task(owner, offset(user_threads_first), handler);
    const auto second = scheduler::create_user_task(owner, offset(user_threads_second), handler);
    require(first.error == process::ProcessError::None &&
            second.error == process::ProcessError::None);
    first_id = first.id;
    second_id = second.id;
    const auto* first_context = process::user_context(first.id);
    const auto* second_context = process::user_context(second.id);
    require(first_context != nullptr && second_context != nullptr &&
            first_context != second_context &&
            first_context->stack_top != second_context->stack_top &&
            first_context->privilege_stack_top != second_context->privilege_stack_top &&
            process::kernel_context(first.id) != process::kernel_context(second.id));
    scheduler::run_tasks();
    const auto execution = scheduler::runtime_snapshot();
    const auto* shared =
        static_cast<const std::uint64_t*>(access(provider.pages.context, data.physical));
    const auto* separate =
        static_cast<const std::uint64_t*>(access(provider.pages.context, other_data.physical));
    require(survivor && execution.preemptions >= 2 && execution.exits == 2 &&
            execution.user_faults == 1 && shared[2] == 2 && separate[2] == 0 &&
            arch::x86_64::current_page_root() == kernel_root);
    require(process::get_process_snapshot(owner).snapshot.thread_count == 0);
    require(process::terminate_process(owner) == process::ProcessError::Busy);
    require(process::release_process(owner) == process::ProcessError::None);
    require(process::terminate_process(owner) == process::ProcessError::None &&
            process::terminate_process(other.id) == process::ProcessError::None);
    const auto final = memory::physical_allocator().metrics();
    require(final.free_pages == baseline.free_pages &&
            final.allocated_pages == baseline.allocated_pages &&
            process::get_process_metrics().process_count == 0);
    debug::write_ok("2 hilos del mismo proceso compartieron datos, cada uno con su pila");
    debug::write_ok("El otro proceso tiene sus propias tablas y páginas: no vio esos datos");
    debug::write_ok_prefix();
    drivers::serial::write("El temporizador alternó los hilos: ");
    drivers::serial::write_decimal(execution.preemptions);
    drivers::serial::write(" preempciones\n");
    debug::write_ok("El primer hilo falló y el segundo terminó igual (fallo local)");
    debug::write_ok("Al terminar, todas las páginas volvieron al asignador");
    drivers::serial::write("\n");
    drivers::serial::write(
        "MINIOS_USER_THREADS_OK processes=2 threads=2 cpl=3 shared=ok isolated=ok stacks=ok "
        "preempt=ok fault=local lifetime=ok reclaimed=ok\n");
    arch::x86_64::halt_forever();
}
} // namespace minios::core
