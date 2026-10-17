#pragma once
#include <cstddef>
#include <cstdint>
#include <minios/arch/x86_64/context.hpp>
namespace minios::arch::x86_64 {
using IrqHandler = void (*)();
// Layout de irq.S: todos los registros y el frame largo de CPU en modo de 64 bits.
struct IrqFrame {
    std::uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    std::uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    std::uint64_t irq, rip, cs, rflags, rsp, ss;
};
static_assert(sizeof(IrqFrame) == 168);
static_assert(offsetof(IrqFrame, irq) == 120);
static_assert(offsetof(IrqFrame, rip) == 128);
static_assert(offsetof(IrqFrame, rflags) == 144);
static_assert(offsetof(IrqFrame, rsp) == 152);
using IrqReturnHandler = void (*)(const IrqFrame& frame);
// Una CPU, IF=0. Se invoca después del EOI, con el frame completo aún en la pila.
// No espera ni habilita IRQ. Solo esta frontera puede suspender mediante el puente.
void set_irq_return_handler(IrqReturnHandler handler);
// Exclusivo del hook de retorno: mantiene vivo el frame hasta reanudar e iretq.
extern "C" void switch_irq_context(KernelContext& outgoing, const KernelContext& incoming);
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
