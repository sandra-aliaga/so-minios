#include <cstddef>
#include <cstdint>
#include <minios/boot/boot_info.hpp>
#include <type_traits>

using minios::boot::BootInfo;
using minios::boot::Framebuffer;
using minios::boot::MemoryRegion;

static_assert(sizeof(void*) == 8, "La transferencia al kernel requiere x86-64");
static_assert(std::is_standard_layout_v<BootInfo>);
static_assert(std::is_trivially_copyable_v<BootInfo>);
static_assert(std::is_standard_layout_v<Framebuffer>);
static_assert(std::is_standard_layout_v<MemoryRegion>);
static_assert(sizeof(minios::boot::MemoryKind) == 4);
static_assert(sizeof(MemoryRegion) == 24);
static_assert(alignof(MemoryRegion) == 8);
static_assert(offsetof(MemoryRegion, physical_start) == 0);
static_assert(offsetof(MemoryRegion, length) == 8);
static_assert(offsetof(MemoryRegion, kind) == 16);
static_assert(offsetof(MemoryRegion, reserved) == 20);
static_assert(sizeof(Framebuffer) == 40);
static_assert(alignof(Framebuffer) == 8);
static_assert(offsetof(Framebuffer, physical_address) == 0);
static_assert(offsetof(Framebuffer, byte_size) == 8);
static_assert(offsetof(Framebuffer, width) == 16);
static_assert(offsetof(Framebuffer, height) == 20);
static_assert(offsetof(Framebuffer, pitch_bytes) == 24);
static_assert(offsetof(Framebuffer, bits_per_pixel) == 28);
static_assert(offsetof(Framebuffer, red_shift) == 30);
static_assert(offsetof(Framebuffer, red_bits) == 31);
static_assert(offsetof(Framebuffer, green_shift) == 32);
static_assert(offsetof(Framebuffer, green_bits) == 33);
static_assert(offsetof(Framebuffer, blue_shift) == 34);
static_assert(offsetof(Framebuffer, blue_bits) == 35);
static_assert(offsetof(Framebuffer, reserved) == 36);
static_assert(sizeof(BootInfo) == 128);
static_assert(alignof(BootInfo) == 8);
static_assert(offsetof(BootInfo, magic) == 0);
static_assert(offsetof(BootInfo, version) == 8);
static_assert(offsetof(BootInfo, byte_size) == 12);
static_assert(offsetof(BootInfo, memory_map_address) == 16);
static_assert(offsetof(BootInfo, memory_map_count) == 24);
static_assert(offsetof(BootInfo, framebuffer) == 32);
static_assert(offsetof(BootInfo, rsdp_address) == 72);
static_assert(offsetof(BootInfo, bootloader_name_address) == 80);
static_assert(offsetof(BootInfo, command_line_address) == 88);
static_assert(offsetof(BootInfo, flags) == 96);
static_assert(offsetof(BootInfo, direct_map_offset) == 104);
static_assert(offsetof(BootInfo, kernel_physical_base) == 112);
static_assert(offsetof(BootInfo, kernel_byte_size) == 120);

static_assert(minios::boot::kBootInfoVersion == 1);
static_assert(minios::boot::kPageBytes == 4096);
static_assert(minios::boot::kKernelVirtualBase == 0xffffffff80000000);
static_assert(minios::boot::kKernelVirtualBase % minios::boot::kPageBytes == 0);
