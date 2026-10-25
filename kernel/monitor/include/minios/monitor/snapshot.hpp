#pragma once

#include <cstddef>
#include <minios/drivers/timer.hpp>
#include <minios/memory/physical.hpp>
#include <minios/process/thread.hpp>
#include <minios/scheduler/metrics.hpp>
#include <minios/scheduler/runtime.hpp>

namespace minios::monitor {
enum class SnapshotError { None, InvalidArgument, InvalidThread, DuplicateThread };
struct ExecutionSnapshot {
    drivers::timer::Snapshot timer;
    memory::PhysicalMetrics memory;
    process::ProcessMetrics processes;
    process::ThreadMetrics threads;
    scheduler::SchedulerMetrics scheduler;
    scheduler::RuntimeSnapshot runtime;
    std::size_t task_count;
    process::ThreadSnapshot tasks[process::kMaxThreads];
};
// Una CPU, después de inicializar memoria/IRQ. Conserva IF; no imprime ni asigna.
// Copia coherente de APIs públicas. IDs seleccionados, únicos y aún vivos; máximo 32.
// En error no modifica output. count=0 admite ids=nullptr y recoge solo agregados.
SnapshotError capture(const process::ThreadId* ids, std::size_t count, ExecutionSnapshot& output);

struct OutputSink {
    void* context;
    // Consume sin retener el texto temporal; false detiene la emisión, posiblemente parcial.
    bool (*write)(void* context, const char* text);
};
enum class OutputError { None, InvalidArgument, OutputFailed };
// phase: 1..24 caracteres ASCII alfanuméricos o '_'. Sin asignación ni acceso al kernel.
// El llamador serializa el dispositivo; emitir fuera de la sección crítica de capture.
OutputError emit(const ExecutionSnapshot& snapshot, const char* phase, OutputSink sink);
} // namespace minios::monitor
