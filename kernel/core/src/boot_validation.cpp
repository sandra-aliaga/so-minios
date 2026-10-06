#include <minios/core/boot_validation.hpp>

namespace minios::core {
namespace {
using boot::MemoryKind;
using boot::MemoryRegion;
constexpr std::uint64_t kMax = UINT64_MAX;
constexpr std::uint64_t kUpperHalf = 0xffff800000000000;

bool valid_range(std::uint64_t start, std::uint64_t size) {
    return size != 0 && size <= kMax - start;
}

bool valid_direct_range(const boot::BootInfo& info, std::uint64_t start, std::uint64_t size) {
    if (!valid_range(start, size) || start > kMax - info.direct_map_offset) {
        return false;
    }
    const auto virtual_start = start + info.direct_map_offset;
    if (virtual_start < kUpperHalf || !valid_range(virtual_start, size)) {
        return false;
    }
    const auto virtual_end = virtual_start + size;
    const auto kernel_end = boot::kKernelVirtualBase + info.kernel_byte_size;
    return virtual_end <= boot::kKernelVirtualBase || virtual_start >= kernel_end;
}

bool covered(const MemoryRegion* regions, std::uint64_t count, std::uint64_t start,
             std::uint64_t size, MemoryKind kind) {
    auto cursor = start;
    const auto end = start + size;
    for (std::uint64_t i = 0; i < count && cursor < end; ++i) {
        const auto& region = regions[i];
        const auto region_end = region.physical_start + region.length;
        if (region_end <= cursor) {
            continue;
        }
        if (region.physical_start > cursor || region.kind != kind) {
            return false;
        }
        cursor = region_end < end ? region_end : end;
    }
    return cursor == end;
}

bool valid_channel(std::uint8_t shift, std::uint8_t bits, std::uint16_t pixel_bits) {
    return bits != 0 && static_cast<unsigned>(shift) + bits <= pixel_bits;
}
} // namespace

const char* validate_boot_header(const boot::BootInfo& info) {
    if (info.magic != boot::kBootInfoMagic || info.version != boot::kBootInfoVersion ||
        info.byte_size != sizeof(boot::BootInfo)) {
        return "Identificación o versión de BootInfo inválida";
    }
    if (info.flags != 0 || info.framebuffer.reserved != 0) {
        return "Campos reservados de BootInfo distintos de cero";
    }
    if (info.direct_map_offset == 0 || info.direct_map_offset % boot::kPageBytes != 0 ||
        info.direct_map_offset < kUpperHalf) {
        return "Offset HHDM inválido";
    }
    if (info.kernel_physical_base == 0 || info.kernel_physical_base % boot::kPageBytes != 0 ||
        info.kernel_byte_size == 0 || info.kernel_byte_size % boot::kPageBytes != 0 ||
        !valid_range(info.kernel_physical_base, info.kernel_byte_size) ||
        !valid_range(boot::kKernelVirtualBase, info.kernel_byte_size)) {
        return "Reserva de imagen del kernel inválida";
    }
    if (info.memory_map_address == 0 || info.memory_map_address % alignof(MemoryRegion) != 0 ||
        info.memory_map_count == 0 || info.memory_map_count > kMaxBootMemoryRegions) {
        return "Dirección o cantidad del mapa de memoria inválida";
    }
    if (!valid_direct_range(info, info.memory_map_address,
                            info.memory_map_count * sizeof(MemoryRegion)) ||
        !valid_direct_range(info, info.kernel_physical_base, info.kernel_byte_size)) {
        return "Rango HHDM del mapa o kernel inválido";
    }
    const std::uint64_t strings[] = {info.bootloader_name_address, info.command_line_address};
    for (auto address : strings) {
        if (address != 0 && !valid_direct_range(info, address, 256)) {
            return "Rango HHDM de cadena inválido";
        }
    }
    if (info.rsdp_address != 0 && !valid_direct_range(info, info.rsdp_address, 36)) {
        return "Rango HHDM de RSDP inválido";
    }
    const auto& fb = info.framebuffer;
    if (fb.physical_address == 0) {
        if (fb.byte_size != 0 || fb.width != 0 || fb.height != 0 || fb.pitch_bytes != 0 ||
            fb.bits_per_pixel != 0 || fb.red_shift != 0 || fb.red_bits != 0 ||
            fb.green_shift != 0 || fb.green_bits != 0 || fb.blue_shift != 0 || fb.blue_bits != 0) {
            return "Framebuffer ausente con campos activos";
        }
        return nullptr;
    }
    if (fb.width == 0 || fb.height == 0 || (fb.bits_per_pixel != 24 && fb.bits_per_pixel != 32) ||
        fb.pitch_bytes < static_cast<std::uint64_t>(fb.width) * (fb.bits_per_pixel / 8) ||
        fb.byte_size < static_cast<std::uint64_t>(fb.pitch_bytes) * fb.height ||
        !valid_direct_range(info, fb.physical_address, fb.byte_size) ||
        !valid_channel(fb.red_shift, fb.red_bits, fb.bits_per_pixel) ||
        !valid_channel(fb.green_shift, fb.green_bits, fb.bits_per_pixel) ||
        !valid_channel(fb.blue_shift, fb.blue_bits, fb.bits_per_pixel)) {
        return "Geometría o rango de framebuffer inválido";
    }
    const auto red = ((std::uint64_t{1} << fb.red_bits) - 1) << fb.red_shift;
    const auto green = ((std::uint64_t{1} << fb.green_bits) - 1) << fb.green_shift;
    const auto blue = ((std::uint64_t{1} << fb.blue_bits) - 1) << fb.blue_shift;
    if ((red & green) != 0 || (red & blue) != 0 || (green & blue) != 0) {
        return "Canales del framebuffer solapados";
    }
    return nullptr;
}

const char* validate_boot_memory_map(const boot::BootInfo& info, const MemoryRegion* regions) {
    if (regions == nullptr) {
        return "Mapa de memoria ausente";
    }
    std::uint64_t previous_end = 0;
    for (std::uint64_t i = 0; i < info.memory_map_count; ++i) {
        const auto& region = regions[i];
        if (!valid_range(region.physical_start, region.length) || region.reserved != 0 ||
            region.physical_start < previous_end) {
            return "Regiones vacías, solapadas, desordenadas o reservadas inválidas";
        }
        previous_end = region.physical_start + region.length;
        if (region.kind != MemoryKind::Reserved &&
            static_cast<std::uint32_t>(region.kind) <=
                static_cast<std::uint32_t>(MemoryKind::Framebuffer) &&
            !valid_direct_range(info, region.physical_start, region.length)) {
            return "Región requerida fuera del HHDM válido";
        }
    }
    if (!covered(regions, info.memory_map_count, info.kernel_physical_base, info.kernel_byte_size,
                 MemoryKind::Kernel)) {
        return "Imagen del kernel sin reserva completa";
    }
    if (!covered(regions, info.memory_map_count, info.memory_map_address,
                 info.memory_map_count * sizeof(MemoryRegion), MemoryKind::BootloaderReclaimable)) {
        return "Mapa sin reserva BootloaderReclaimable";
    }
    const std::uint64_t strings[] = {info.bootloader_name_address, info.command_line_address};
    for (auto address : strings) {
        if (address != 0 && !covered(regions, info.memory_map_count, address, 256,
                                     MemoryKind::BootloaderReclaimable)) {
            return "Cadena sin reserva BootloaderReclaimable";
        }
    }
    if (info.rsdp_address != 0 &&
        !covered(regions, info.memory_map_count, info.rsdp_address, 36,
                 MemoryKind::AcpiReclaimable) &&
        !covered(regions, info.memory_map_count, info.rsdp_address, 36, MemoryKind::AcpiNvs) &&
        !covered(regions, info.memory_map_count, info.rsdp_address, 36, MemoryKind::Reserved)) {
        return "RSDP sin reserva ACPI válida";
    }
    const auto& fb = info.framebuffer;
    if (fb.physical_address != 0) {
        if (!covered(regions, info.memory_map_count, fb.physical_address, fb.byte_size,
                     MemoryKind::Framebuffer)) {
            return "Framebuffer sin reserva completa";
        }
        const auto page_start = fb.physical_address & ~(boot::kPageBytes - 1);
        const auto end = fb.physical_address + fb.byte_size;
        if (end > kMax - (boot::kPageBytes - 1)) {
            return "Límite de página del framebuffer desbordado";
        }
        const auto page_end = (end + boot::kPageBytes - 1) & ~(boot::kPageBytes - 1);
        for (std::uint64_t i = 0; i < info.memory_map_count; ++i) {
            const auto& region = regions[i];
            if (region.physical_start < page_end &&
                region.physical_start + region.length > page_start &&
                region.kind != MemoryKind::Framebuffer && region.kind != MemoryKind::Reserved) {
                return "Página del framebuffer compartida con datos o RAM";
            }
        }
    }
    return nullptr;
}
} // namespace minios::core
