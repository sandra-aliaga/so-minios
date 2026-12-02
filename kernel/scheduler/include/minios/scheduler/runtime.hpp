#pragma once

#include <minios/process/kernel_task.hpp>

namespace minios::scheduler {
struct RuntimeSnapshot {
    std::uint64_t dispatches;
    std::uint64_t preemptions;
    std::uint64_t yields;
    std::uint64_t blocks;
    std::uint64_t exits;
    std::uint64_t idle_waits;
    std::uint64_t user_faults;
};
// Una CPU, IF=0, IRQ inicializadas y sin tareas previas. PIT a 100 Hz.
// El modo cooperativo también entrega ticks para despertar durmientes.
bool initialize_runtime(bool preemptive, std::uint32_t quantum_ticks);
process::ThreadCreateResult create_task(arch::x86_64::ContextEntry entry, void* argument);
// IF=0 y pila del coordinador. Retorna al terminar todas las tareas; espera si hay bloqueadas.
void run_tasks();
// Crea un thread en un PCB de usuario preparado; entrada relativa al código de su imagen.
process::ThreadCreateResult create_user_task(process::ProcessId owner, std::uint64_t entry_offset,
                                             arch::x86_64::UserCallHandler handler);
// Solo desde una tarea, sin bloqueos IRQ poseídos. Conservan IF al reanudar.
// Un mutex de espera puede permanecer poseído al ceder CPU; no al terminar la tarea.
void yield_current();
void block_current();
bool sleep_for(std::uint64_t ticks);
process::ProcessError wake_task(process::ThreadId id);
process::ThreadId current_task();
// Copia consistente en una CPU, conservando IF. dispatches cuenta entradas reales a tareas.
RuntimeSnapshot runtime_snapshot();
} // namespace minios::scheduler
