#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/early_exceptions.hpp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/core/boot.hpp>
#include <minios/core/boot_validation.hpp>
#include <minios/core/memory_boot.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/drivers/timer.hpp>
#include <minios/memory/metrics.hpp>

namespace {
minios::core::BootCleanup boot_cleanup;
volatile std::uint64_t bss_probe;
std::uint64_t observed_tick;
void observe_tick(std::uint64_t tick) { observed_tick = tick; }

void exception_diagnostic(std::uint64_t vector, std::uint64_t error, std::uint64_t address,
                          std::uint64_t instruction) {
    if (vector == 14) {
        minios::memory::record_page_fault();
    }
    using namespace minios::drivers;
    serial::write("\nMINIOS_EXCEPTION vector=");
    serial::write_decimal(vector);
    serial::write(" error=");
    serial::write_hex(error);
    serial::write(" address=");
    serial::write_hex(address);
    serial::write(" rip=");
    serial::write_hex(instruction);
    serial::write("\n");
    minios::core::panic("Excepción temprana irrecuperable");
}

[[noreturn]] void reject_boot(const char* message) {
    minios::drivers::serial::write("MINIOS_BOOT_REJECTED\n");
    minios::core::panic(message);
}
} // namespace

namespace minios::core {
void set_boot_cleanup(BootCleanup cleanup) { boot_cleanup = cleanup; }
void discard_bootloader_references() {
    if (boot_cleanup != nullptr) {
        boot_cleanup();
        boot_cleanup = nullptr;
    }
}
void initialize_boot_diagnostics() {
    if (!drivers::serial::initialize()) {
        arch::x86_64::halt_forever();
    }
    debug::set_sink(drivers::serial::write);
    arch::x86_64::install_early_exceptions(exception_diagnostic);
}
} // namespace minios::core

extern "C" [[noreturn]] void kernel_entry(const minios::boot::BootInfo* info) {
    using namespace minios;
    core::initialize_boot_diagnostics();
    drivers::serial::write("\n== Kernel MiniOS ==\n");
    if (const auto* error = arch::x86_64::validate_entry_cpu()) {
        reject_boot(error);
    }
    if (info == nullptr || reinterpret_cast<std::uint64_t>(info) % alignof(boot::BootInfo) != 0) {
        reject_boot("Puntero de entrada ausente o desalineado");
    }
    if (const auto* error = core::validate_boot_header(*info)) {
        reject_boot(error);
    }
    const auto* regions = reinterpret_cast<const boot::MemoryRegion*>(info->direct_map_offset +
                                                                      info->memory_map_address);
    if (const auto* error = core::validate_boot_memory_map(*info, regions)) {
        reject_boot(error);
    }
    const auto info_virtual = reinterpret_cast<std::uint64_t>(info);
    if (info_virtual < info->direct_map_offset) {
        reject_boot("BootInfo no pertenece al HHDM");
    }
    const auto info_physical = info_virtual - info->direct_map_offset;
    bool reserved = false;
    for (std::uint64_t i = 0; i < info->memory_map_count; ++i) {
        const auto& region = regions[i];
        if (region.kind == boot::MemoryKind::BootloaderReclaimable &&
            info_physical >= region.physical_start && info_physical <= UINT64_MAX - sizeof(*info) &&
            info_physical + sizeof(*info) <= region.physical_start + region.length) {
            reserved = true;
        }
    }
    if (!reserved || bss_probe != 0) {
        reject_boot("Reserva de BootInfo o estado inicial de .bss inválido");
    }
    debug::log(debug::LogLevel::Info, "MiniOS: entrada al kernel validada");
    drivers::serial::write("BootInfo version=");
    drivers::serial::write_decimal(info->version);
    drivers::serial::write(" bytes=");
    drivers::serial::write_decimal(info->byte_size);
    drivers::serial::write(" regions=");
    drivers::serial::write_decimal(info->memory_map_count);
    drivers::serial::write("\nHHDM=");
    drivers::serial::write_hex(info->direct_map_offset);
    drivers::serial::write(" kernel_physical=");
    drivers::serial::write_hex(info->kernel_physical_base);
    drivers::serial::write(" kernel_bytes=");
    drivers::serial::write_decimal(info->kernel_byte_size);
    drivers::serial::write("\nMINIOS_BOOT_OK\n");
    arch::x86_64::initialize_interrupts();
    drivers::serial::write("MINIOS_IRQ_READY\n");
    core::initialize_owned_memory(*info);
}

namespace minios::core {
[[noreturn]] void run_timer_demo() {
    using namespace minios;
    drivers::serial::write(
        "== Demo: temporizador PIT ==\n  El PIT interrumpe 100 veces por segundo; "
        "se cuentan 10 ticks y se detiene.\n\n");
    if (!drivers::timer::initialize(100, observe_tick)) {
        core::panic("No se pudo inicializar el temporizador");
    }
    if (!arch::x86_64::verify_irq_registers()) {
        core::panic("IRQ alteró registros o flags");
    }
    drivers::serial::write("MINIOS_IRQ_REGISTERS_OK\n");
    while (drivers::timer::snapshot().ticks < 10) {
        arch::x86_64::wait_for_interrupt();
    }
    const auto state = drivers::timer::snapshot();
    if (state.ticks != observed_tick) {
        core::panic("Callback de ticks incoherente");
    }
    drivers::timer::stop();
    const auto stopped = drivers::timer::snapshot();
    if (stopped.running || stopped.ticks != state.ticks) {
        core::panic("El temporizador no se detuvo correctamente");
    }
    drivers::serial::write("  [OK] Registros y flags intactos tras cada interrupción\n");
    drivers::serial::write("  [OK] ");
    drivers::serial::write_decimal(state.ticks);
    drivers::serial::write(" ticks a 100 Hz (");
    drivers::serial::write_decimal(state.ticks * 10);
    drivers::serial::write(" ms); el callback vio cada tick y el temporizador se detuvo\n\n");
    drivers::serial::write("MINIOS_TIMER_OK ticks=");
    drivers::serial::write_decimal(state.ticks);
    drivers::serial::write(" hz=100 stopped=1\n");
    arch::x86_64::halt_forever();
}

} // namespace minios::core
