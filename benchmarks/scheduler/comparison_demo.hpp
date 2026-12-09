#pragma once

namespace minios::benchmarks {

// Ejecuta la misma carga CPU-bound en QEMU bajo FCFS, Round Robin y Lottery (semilla fija),
// imprime métricas reales por COM1 y valida las diferencias de preempción y efecto convoy.
[[noreturn]] void run_scheduler_comparison_demo();

} // namespace minios::benchmarks
