#pragma once

#include <minios/arch/x86_64/context.hpp>
#include <minios/process/process.hpp>

namespace minios::process {
struct KernelTaskStart {
    arch::x86_64::ContextEntry entry;
    void* argument;
};
// Una CPU, IF=0. Process posee contexto, metadatos y pila estática de 16 KiB.
// bootstrap recibe un KernelTaskStart prestado; on_exit no retorna. Sin heap ni guardas.
// Devuelve New: el coordinador publica Runnable después de completar la preparación.
CreateResult create_kernel_task(KernelTaskStart start, arch::x86_64::ContextEntry bootstrap,
                                arch::x86_64::ContextExit on_exit);
// Préstamo exclusivo del coordinador: no expone PCB ni transiciones privadas.
// No retener después de terminar; nullptr para ID inválido o descriptor solo lógico.
arch::x86_64::KernelContext* kernel_context(ProcessId id);
bool kernel_stack_intact(ProcessId id);
} // namespace minios::process
