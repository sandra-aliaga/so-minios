#pragma once

#include <cstdint>

namespace minios::boot {

inline constexpr std::uint64_t kBootInfoMagic = 0x4d494e494f534249;
inline constexpr std::uint32_t kBootInfoVersion = 1;
inline constexpr std::uint64_t kPageBytes = 4096;
inline constexpr std::uint64_t kKernelVirtualBase = 0xffffffff80000000;

enum class MemoryKind : std::uint32_t {
    Reserved = 0,
    Usable = 1,
    AcpiReclaimable = 2,
    AcpiNvs = 3,
    BootloaderReclaimable = 4,
    Kernel = 5,
    Framebuffer = 6,
};

struct MemoryRegion {
    std::uint64_t physical_start;
    std::uint64_t length;
    MemoryKind kind;
    std::uint32_t reserved;
};

// La versión 1 admite píxeles RGB empaquetados. Una dirección cero indica ausencia.
struct Framebuffer {
    std::uint64_t physical_address;
    std::uint64_t byte_size;
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t pitch_bytes;
    std::uint16_t bits_per_pixel;
    std::uint8_t red_shift;
    std::uint8_t red_bits;
    std::uint8_t green_shift;
    std::uint8_t green_bits;
    std::uint8_t blue_shift;
    std::uint8_t blue_bits;
    std::uint32_t reserved;
};

// Los campos contienen direcciones físicas; la entrada recibe un puntero virtual HHDM.
struct BootInfo {
    std::uint64_t magic;
    std::uint32_t version;
    std::uint32_t byte_size;
    std::uint64_t memory_map_address;
    std::uint64_t memory_map_count;
    Framebuffer framebuffer;
    std::uint64_t rsdp_address;
    std::uint64_t bootloader_name_address;
    std::uint64_t command_line_address;
    std::uint64_t flags;
    std::uint64_t direct_map_offset;
    std::uint64_t kernel_physical_base;
    std::uint64_t kernel_byte_size;
};

} // namespace minios::boot
