#include <cstddef>
#include <cstdint>
namespace minios::arch::x86_64 {
namespace {
struct __attribute__((packed)) Tss {
    std::uint32_t reserved0;
    std::uint64_t rsp[3];
    std::uint64_t reserved1;
    std::uint64_t ist[7];
    std::uint64_t reserved2;
    std::uint16_t reserved3;
    std::uint16_t io_map;
};
struct __attribute__((packed)) Descriptor {
    std::uint16_t limit;
    std::uint64_t base;
};
static_assert(sizeof(Tss) == 104);
static_assert(offsetof(Tss, ist) == 36);
alignas(16) Tss tss;
alignas(16) std::uint64_t gdt[7];
alignas(16) std::uint8_t double_fault_stack[16384];
alignas(16) std::uint8_t nmi_stack[16384];
extern "C" void load_kernel_gdt(const Descriptor* descriptor);
} // namespace
void set_privilege_stack(std::uint64_t stack_top) { tss.rsp[0] = stack_top; }
void install_kernel_gdt() {
    tss = {};
    tss.ist[0] = reinterpret_cast<std::uint64_t>(double_fault_stack + sizeof(double_fault_stack));
    tss.ist[1] = reinterpret_cast<std::uint64_t>(nmi_stack + sizeof(nmi_stack));
    tss.io_map = sizeof(Tss);
    const auto base = reinterpret_cast<std::uint64_t>(&tss);
    constexpr std::uint64_t kLimit = sizeof(Tss) - 1;
    gdt[0] = 0;
    gdt[1] = 0x00af9a000000ffffULL;
    gdt[2] = 0x00cf92000000ffffULL;
    gdt[3] = kLimit | ((base & 0xffffff) << 16) | (0x89ULL << 40) | (((base >> 24) & 0xff) << 56);
    gdt[4] = base >> 32;
    gdt[5] = 0x00cff2000000ffffULL;
    gdt[6] = 0x00affa000000ffffULL;
    const Descriptor descriptor{sizeof(gdt) - 1, reinterpret_cast<std::uint64_t>(gdt)};
    load_kernel_gdt(&descriptor);
}
} // namespace minios::arch::x86_64
