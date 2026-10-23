#include <cstddef>
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/early_exceptions.hpp>

namespace minios::arch::x86_64 {
// early_exceptions.S define esta tabla. Queda fuera del namespace anónimo para que GCC
// no mangle el símbolo y el enlazado lo resuelva.
extern "C" void* early_exception_stubs[32];
extern "C" void user_call_entry();
namespace {
struct __attribute__((packed)) IdtEntry {
    std::uint16_t offset_low;
    std::uint16_t selector;
    std::uint8_t ist;
    std::uint8_t attributes;
    std::uint16_t offset_middle;
    std::uint32_t offset_high;
    std::uint32_t reserved;
};
struct __attribute__((packed)) IdtDescriptor {
    std::uint16_t limit;
    std::uint64_t address;
};
static_assert(sizeof(IdtEntry) == 16);
static_assert(sizeof(IdtDescriptor) == 10);
alignas(16) IdtEntry entries[256];
ExceptionSink exception_sink;
} // namespace

void install_user_gate() {
    const auto address = reinterpret_cast<std::uint64_t>(user_call_entry);
    entries[0x80] = {static_cast<std::uint16_t>(address),
                     8,
                     0,
                     0xee,
                     static_cast<std::uint16_t>(address >> 16),
                     static_cast<std::uint32_t>(address >> 32),
                     0};
}
void install_irq_gates() {
    extern void* irq_stubs[16] asm("irq_stubs");
    for (std::size_t i = 0; i < 48; ++i) {
        entries[i].selector = 8;
    }
    entries[8].ist = 1;
    entries[2].ist = 2;
    for (std::size_t i = 0; i < 16; ++i) {
        const auto address = reinterpret_cast<std::uint64_t>(irq_stubs[i]);
        entries[32 + i] = {static_cast<std::uint16_t>(address),
                           8,
                           0,
                           0x8e,
                           static_cast<std::uint16_t>(address >> 16),
                           static_cast<std::uint32_t>(address >> 32),
                           0};
    }
    const IdtDescriptor descriptor{sizeof(entries) - 1, reinterpret_cast<std::uint64_t>(entries)};
    asm volatile("lidt %0" : : "m"(descriptor) : "memory");
}

void install_early_exceptions(ExceptionSink sink) {
    exception_sink = sink;
    std::uint16_t selector;
    asm volatile("mov %%cs, %0" : "=r"(selector));
    for (std::size_t i = 0; i < 32; ++i) {
        const auto address = reinterpret_cast<std::uint64_t>(early_exception_stubs[i]);
        entries[i] = {static_cast<std::uint16_t>(address),
                      selector,
                      0,
                      0x8e,
                      static_cast<std::uint16_t>(address >> 16),
                      static_cast<std::uint32_t>(address >> 32),
                      0};
    }
    const IdtDescriptor descriptor{sizeof(entries) - 1, reinterpret_cast<std::uint64_t>(entries)};
    asm volatile("lidt %0" : : "m"(descriptor) : "memory");
}

extern "C" [[noreturn]] void early_exception_handler(std::uint64_t vector, std::uint64_t error,
                                                     std::uint64_t instruction) {
    std::uint64_t address = 0;
    if (vector == 14) {
        asm volatile("mov %%cr2, %0" : "=r"(address));
    }
    if (exception_sink != nullptr) {
        exception_sink(vector, error, address, instruction);
    }
    halt_forever();
}

const char* validate_entry_cpu() {
    std::uint64_t cr0;
    std::uint64_t cr4;
    std::uint32_t low;
    std::uint32_t high;
    asm volatile("mov %%cr0, %0" : "=r"(cr0));
    asm volatile("mov %%cr4, %0" : "=r"(cr4));
    asm volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(0xc0000080));
    const auto efer = static_cast<std::uint64_t>(high) << 32 | low;
    constexpr std::uint64_t kCr0Required = (1ULL << 0) | (1ULL << 16) | (1ULL << 31);
    constexpr std::uint64_t kEferRequired = (1ULL << 8) | (1ULL << 10) | (1ULL << 11);
    if ((cr0 & kCr0Required) != kCr0Required || (cr4 & (1ULL << 5)) == 0 ||
        (cr4 & (1ULL << 12)) != 0 || (efer & kEferRequired) != kEferRequired) {
        return "CPU incompatible con el perfil x86-64 de cuatro niveles y NX";
    }
    return nullptr;
}

} // namespace minios::arch::x86_64
