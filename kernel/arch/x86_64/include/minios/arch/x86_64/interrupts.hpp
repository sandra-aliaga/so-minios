#pragma once
#include <cstdint>
namespace minios::arch::x86_64 {
using IrqHandler = void (*)();
// Una CPU, IF=0. Instalar después de la IDT temprana y antes de habilitar IRQ.
void initialize_interrupts();
// IRQ0 exclusivamente; el callback debe retornar con IF=0 y no esperar.
bool start_pit(std::uint32_t frequency, IrqHandler handler);
void stop_pit();
// Conservan IF al consultar/restaurar secciones críticas de una CPU.
std::uint64_t save_and_disable_interrupts();
void restore_interrupts(std::uint64_t flags);
void wait_for_interrupt();
// Demos A2: prueba de retorno real y fallos fatales deliberados.
extern "C" bool verify_irq_registers();
extern "C" void trigger_protection_fault();
extern "C" void trigger_nmi_vector();
} // namespace minios::arch::x86_64
