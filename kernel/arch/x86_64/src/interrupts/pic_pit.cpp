#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/arch/x86_64/io.hpp>
namespace minios::arch::x86_64 {
namespace {
IrqHandler timer_handler;
IrqReturnHandler return_handler;
bool initialized;
void write_pic(std::uint16_t port, std::uint8_t value) {
    write_port8(port, value);
    write_port8(0x80, 0);
}
} // namespace
void set_irq_return_handler(IrqReturnHandler handler) { return_handler = handler; }
extern "C" void irq_return_dispatch(const IrqFrame& frame) {
    if (frame.irq == 0 && return_handler != nullptr) {
        return_handler(frame);
    }
}
void install_kernel_gdt();
void install_irq_gates();
std::uint64_t save_and_disable_interrupts() {
    std::uint64_t flags;
    asm volatile("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
    return flags;
}
void restore_interrupts(std::uint64_t flags) {
    if ((flags & (1ULL << 9)) != 0) {
        asm volatile("sti" : : : "memory");
    }
}
void wait_for_interrupt() { asm volatile("sti; hlt; cli" : : : "memory"); }
void initialize_interrupts() {
    disable_interrupts();
    // Evitar NMI durante el cambio de GDT/IDT; preservar el índice CMOS.
    const auto cmos = read_port8(0x70);
    write_port8(0x70, cmos | 0x80);
    install_kernel_gdt();
    install_irq_gates();
    // El perfil q35 usa PIC: desactivar el APIC local heredado del firmware/loader.
    std::uint32_t apic_low;
    std::uint32_t apic_high;
    asm volatile("rdmsr" : "=a"(apic_low), "=d"(apic_high) : "c"(0x1b));
    apic_low &= ~((1U << 11) | (1U << 10));
    asm volatile("wrmsr" : : "a"(apic_low), "d"(apic_high), "c"(0x1b) : "memory");
    write_port8(0x22, 0x70);
    write_port8(0x23, 0);
    write_pic(0x21, 0xff);
    write_pic(0xa1, 0xff);
    write_pic(0x20, 0x11);
    write_pic(0xa0, 0x11);
    write_pic(0x21, 0x20);
    write_pic(0xa1, 0x28);
    write_pic(0x21, 4);
    write_pic(0xa1, 2);
    write_pic(0x21, 1);
    write_pic(0xa1, 1);
    write_pic(0x21, 0xff);
    write_pic(0xa1, 0xff);
    initialized = true;
    write_port8(0x70, cmos);
}
bool start_pit(std::uint32_t frequency, IrqHandler handler) {
    constexpr std::uint32_t kClock = 1193182;
    if (!initialized || handler == nullptr || frequency < 19 || frequency > kClock) {
        return false;
    }
    const auto divisor = kClock / frequency;
    timer_handler = handler;
    write_port8(0x43, 0x34);
    write_port8(0x40, static_cast<std::uint8_t>(divisor));
    write_port8(0x40, static_cast<std::uint8_t>(divisor >> 8));
    write_pic(0x21, 0xfe);
    return true;
}
void stop_pit() {
    write_pic(0x21, 0xff);
    timer_handler = nullptr;
}
extern "C" void irq_dispatch(std::uint64_t irq) {
    // IRQ7/15 espurias no tienen bit ISR: no confirmar el PIC que no las emitió.
    if (irq == 7 || irq == 15) {
        const auto port = static_cast<std::uint16_t>(irq == 7 ? 0x20 : 0xa0);
        write_port8(port, 0x0b);
        if ((read_port8(port) & 0x80) == 0) {
            if (irq == 15) {
                write_port8(0x20, 0x20);
            }
            return;
        }
    }
    if (irq == 0 && timer_handler != nullptr) {
        timer_handler();
    }
    if (irq >= 8) {
        write_port8(0xa0, 0x20);
    }
    write_port8(0x20, 0x20);
}
} // namespace minios::arch::x86_64
