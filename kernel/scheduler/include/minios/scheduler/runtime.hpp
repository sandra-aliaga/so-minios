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
};
// Una CPU, IF=0, IRQ inicializadas y sin tareas previas. PIT a 100 Hz.
// El modo cooperativo también entrega ticks para despertar durmientes.
bool initialize_runtime(bool preemptive, std::uint32_t quantum_ticks);
process::CreateResult create_task(arch::x86_64::ContextEntry entry, void* argument);
// IF=0 y pila del coordinador. Retorna al terminar todas las tareas; espera si hay bloqueadas.
void run_tasks();
// Solo desde una tarea, sin bloqueos poseídos. Conservan el IF previo al reanudar.
void yield_current();
void block_current();
bool sleep_for(std::uint64_t ticks);
process::ProcessError wake_task(process::ProcessId id);
process::ProcessId current_task();
// Copia consistente en una CPU, conservando IF. dispatches cuenta entradas reales a tareas.
RuntimeSnapshot runtime_snapshot();
} // namespace minios::scheduler
