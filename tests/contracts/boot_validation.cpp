#include <cassert>
#include <minios/core/boot_validation.hpp>

using namespace minios;

int main() {
    boot::BootInfo info{};
    info.magic = boot::kBootInfoMagic;
    info.version = boot::kBootInfoVersion;
    info.byte_size = sizeof(info);
    info.direct_map_offset = 0xffff800000000000;
    info.memory_map_address = 0x1000;
    info.memory_map_count = 3;
    info.kernel_physical_base = 0x100000;
    info.kernel_byte_size = 0x2000;
    boot::MemoryRegion regions[] = {
        {0x1000, 0x8000, boot::MemoryKind::BootloaderReclaimable, 0},
        {0x100000, 0x2000, boot::MemoryKind::Kernel, 0},
        {0x102000, 0x100000, boot::MemoryKind::Usable, 0},
    };
    assert(core::validate_boot_header(info) == nullptr);
    assert(core::validate_boot_memory_map(info, regions) == nullptr);

    auto bad = info;
    bad.version = 2;
    assert(core::validate_boot_header(bad) != nullptr);
    bad = info;
    bad.memory_map_count = UINT64_MAX;
    assert(core::validate_boot_header(bad) != nullptr);
    bad = info;
    bad.memory_map_address = UINT64_MAX - 7;
    assert(core::validate_boot_header(bad) != nullptr);
    bad = info;
    bad.direct_map_offset = 0x1000;
    assert(core::validate_boot_header(bad) != nullptr);
    bad = info;
    bad.direct_map_offset = boot::kKernelVirtualBase - bad.kernel_physical_base;
    assert(core::validate_boot_header(bad) != nullptr);
    bad = info;
    bad.kernel_byte_size = 0x80000000;
    assert(core::validate_boot_header(bad) != nullptr);
    bad = info;
    bad.framebuffer.width = 1;
    assert(core::validate_boot_header(bad) != nullptr);

    regions[1].kind = boot::MemoryKind::Usable;
    assert(core::validate_boot_memory_map(info, regions) != nullptr);
    regions[1].kind = boot::MemoryKind::Kernel;
    regions[1].length = 0x1000;
    assert(core::validate_boot_memory_map(info, regions) != nullptr);
    regions[1].length = 0x3000;
    assert(core::validate_boot_memory_map(info, regions) != nullptr);
    regions[1].length = 0x2000;
    regions[0].kind = boot::MemoryKind::Usable;
    assert(core::validate_boot_memory_map(info, regions) != nullptr);
    regions[0].kind = boot::MemoryKind::BootloaderReclaimable;
    regions[2].reserved = 1;
    assert(core::validate_boot_memory_map(info, regions) != nullptr);
    regions[2].reserved = 0;
    regions[2].length = UINT64_MAX;
    assert(core::validate_boot_memory_map(info, regions) != nullptr);
    regions[2].length = 0x100000;
    regions[2].kind = static_cast<boot::MemoryKind>(99);
    assert(core::validate_boot_memory_map(info, regions) == nullptr);

    boot::MemoryRegion split_kernel[] = {
        regions[0],
        {0x100000, 0x1000, boot::MemoryKind::Kernel, 0},
        {0x101000, 0x1000, boot::MemoryKind::Kernel, 0},
        regions[2],
    };
    bad = info;
    bad.memory_map_count = 4;
    assert(core::validate_boot_memory_map(bad, split_kernel) == nullptr);
    split_kernel[2].physical_start += 1;
    split_kernel[2].length -= 1;
    assert(core::validate_boot_memory_map(bad, split_kernel) != nullptr);
    split_kernel[2].physical_start = 0x100000;
    assert(core::validate_boot_memory_map(bad, split_kernel) != nullptr);

    bad = info;
    bad.bootloader_name_address = 0x8f80;
    assert(core::validate_boot_header(bad) == nullptr);
    assert(core::validate_boot_memory_map(bad, regions) != nullptr);
    bad.bootloader_name_address = 0x1100;
    assert(core::validate_boot_memory_map(bad, regions) == nullptr);

    bad = info;
    bad.framebuffer = {0x300000, 4096, 16, 16, 64, 32, 16, 8, 8, 8, 0, 8, 0};
    assert(core::validate_boot_header(bad) == nullptr);
    bad.framebuffer.green_shift = 16;
    assert(core::validate_boot_header(bad) != nullptr);
    bad.framebuffer.green_shift = 8;
    bad.framebuffer.pitch_bytes = 63;
    assert(core::validate_boot_header(bad) != nullptr);
    bad.framebuffer.pitch_bytes = 64;
    bad.framebuffer.byte_size = 100;
    assert(core::validate_boot_header(bad) != nullptr);
    bad.framebuffer.byte_size = 4096;
    boot::MemoryRegion with_fb[] = {
        regions[0], regions[1], regions[2], {0x300000, 4096, boot::MemoryKind::Framebuffer, 0}};
    bad.memory_map_count = 4;
    assert(core::validate_boot_memory_map(bad, with_fb) == nullptr);
    with_fb[3].kind = boot::MemoryKind::Usable;
    assert(core::validate_boot_memory_map(bad, with_fb) != nullptr);
    with_fb[3] = {0x300001, 4095, boot::MemoryKind::Framebuffer, 0};
    bad.framebuffer.physical_address = 0x300001;
    bad.framebuffer.byte_size = 4095;
    assert(core::validate_boot_memory_map(bad, with_fb) == nullptr);
    boot::MemoryRegion shared_page[] = {
        regions[0], regions[1], regions[2], {0x300000, 1, boot::MemoryKind::Usable, 0}, with_fb[3]};
    bad.memory_map_count = 5;
    assert(core::validate_boot_memory_map(bad, shared_page) != nullptr);
}
