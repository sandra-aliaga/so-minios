#pragma once

#include <minios/arch/x86_64/context.hpp>
#include <minios/arch/x86_64/user_mode.hpp>
#include <minios/process/thread.hpp>

namespace minios::process {
struct KernelTaskStart {
    arch::x86_64::ContextEntry entry;
    void* argument;
};
// Una CPU, IF=0. Process posee contexto, metadatos y pila estática de 16 KiB.
// bootstrap recibe un KernelTaskStart prestado; on_exit no retorna. Sin heap ni guardas.
// Devuelve New: el coordinador publica Runnable después de completar la preparación.
ThreadCreateResult create_kernel_task(ProcessId owner, KernelTaskStart start,
                                      arch::x86_64::ContextEntry bootstrap,
                                      arch::x86_64::ContextExit on_exit);
// Préstamo exclusivo del coordinador: no expone PCB ni transiciones privadas.
// No retener después de terminar; nullptr para ID inválido o descriptor solo lógico.
arch::x86_64::KernelContext* kernel_context(ThreadId id);
bool kernel_stack_intact(ThreadId id);
ThreadCreateResult create_user_thread(ProcessId owner, std::uint64_t entry_offset,
                                      arch::x86_64::UserCallHandler handler,
                                      arch::x86_64::ContextEntry bootstrap,
                                      arch::x86_64::ContextExit on_exit);
arch::x86_64::UserContext* user_context(ThreadId id);
std::uint64_t thread_page_root(ThreadId id);
} // namespace minios::process
