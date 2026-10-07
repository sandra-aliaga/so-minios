#include <cstddef>
#include <cstdint>
#include <limine.h>
#include <minios/arch/x86_64/early_exceptions.hpp>
#include <minios/boot/boot_info.hpp>
#include <minios/core/boot.hpp>
#include <minios/core/boot_validation.hpp>
#include <minios/core/panic.hpp>
#include <minios/drivers/serial.hpp>

extern "C" {
void limine_entry();
[[noreturn]] void enter_kernel(const minios::boot::BootInfo* info, std::uint64_t stack_top);
extern char __kernel_image_start[];
extern char __kernel_image_end[];
extern unsigned char __bss_start[];
extern unsigned char __bss_end[];
}

namespace {
using minios::boot::BootInfo;
using minios::boot::MemoryKind;
using minios::boot::MemoryRegion;
constexpr std::uint64_t kPage = minios::boot::kPageBytes;
constexpr std::uint64_t kStackBytes = 16384;

__attribute__((used, section(".limine_requests_start"))) volatile std::uint64_t requests_start[] =
    LIMINE_REQUESTS_START_MARKER;
__attribute__((used, section(".limine_requests"))) volatile std::uint64_t base_revision[] =
    LIMINE_BASE_REVISION(6);
__attribute__((used, section(".limine_requests"))) volatile limine_hhdm_request hhdm_request = {
    LIMINE_HHDM_REQUEST_ID, 0, nullptr};
__attribute__((used, section(".limine_requests"))) volatile limine_memmap_request map_request = {
    LIMINE_MEMMAP_REQUEST_ID, 0, nullptr};
__attribute__((
    used, section(".limine_requests"))) volatile limine_executable_address_request image_request = {
    LIMINE_EXECUTABLE_ADDRESS_REQUEST_ID, 0, nullptr};
__attribute__((used,
               section(".limine_requests"))) volatile limine_entry_point_request entry_request = {
    LIMINE_ENTRY_POINT_REQUEST_ID, 0, nullptr, limine_entry};
__attribute__((used,
               section(".limine_requests"))) volatile limine_stack_size_request stack_request = {
    LIMINE_STACK_SIZE_REQUEST_ID, 0, nullptr, 32768};
__attribute__((used,
               section(".limine_requests"))) volatile limine_paging_mode_request paging_request = {
    LIMINE_PAGING_MODE_REQUEST_ID, 0, nullptr, 0, 0, 0};
__attribute__((
    used, section(".limine_requests"))) volatile limine_firmware_type_request firmware_request = {
    LIMINE_FIRMWARE_TYPE_REQUEST_ID, 0, nullptr};
__attribute__((used, section(".limine_requests_end"))) volatile std::uint64_t requests_end[] =
    LIMINE_REQUESTS_END_MARKER;

void discard_limine_responses() {
    hhdm_request.response = nullptr;
    map_request.response = nullptr;
    image_request.response = nullptr;
    entry_request.response = nullptr;
    stack_request.response = nullptr;
    paging_request.response = nullptr;
    firmware_request.response = nullptr;
}

struct HandoffStorage {
    BootInfo info;
    MemoryRegion regions[minios::core::kMaxBootMemoryRegions];
    alignas(16) unsigned char stack[kStackBytes];
};
constexpr std::uint64_t kStorageBytes = (sizeof(HandoffStorage) + kPage - 1) & ~(kPage - 1);

MemoryKind translate_kind(std::uint64_t kind) {
    switch (kind) {
    case LIMINE_MEMMAP_USABLE:
        return MemoryKind::Usable;
    case LIMINE_MEMMAP_ACPI_RECLAIMABLE:
        return MemoryKind::AcpiReclaimable;
    case LIMINE_MEMMAP_ACPI_NVS:
        return MemoryKind::AcpiNvs;
    case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE:
        return MemoryKind::BootloaderReclaimable;
    case LIMINE_MEMMAP_FRAMEBUFFER:
        return MemoryKind::Framebuffer;
    default:
        return MemoryKind::Reserved;
    }
}

void append_region(HandoffStorage& storage, std::uint64_t start, std::uint64_t length,
                   MemoryKind kind) {
    if (length == 0)
        return;
    auto& count = storage.info.memory_map_count;
    if (count != 0) {
        auto& previous = storage.regions[count - 1];
        if (previous.kind == kind && previous.physical_start + previous.length == start) {
            previous.length += length;
            return;
        }
    }
    if (count == minios::core::kMaxBootMemoryRegions) {
        minios::core::panic("Mapa normalizado supera 512 regiones");
    }
    storage.regions[count++] = {start, length, kind, 0};
}

std::uint64_t reserve_handoff(const limine_memmap_response& map, std::uint64_t offset,
                              std::uint64_t image_start, std::uint64_t image_size) {
    std::uint64_t previous_end = 0;
    std::uint64_t selected = 0;
    for (std::uint64_t i = 0; i < map.entry_count; ++i) {
        const auto* entry = map.entries[i];
        if (entry == nullptr || entry->length == 0 || entry->length > UINT64_MAX - entry->base ||
            entry->base < previous_end) {
            minios::core::panic("Mapa nativo Limine inválido");
        }
        previous_end = entry->base + entry->length;
        if (entry->type == LIMINE_MEMMAP_USABLE && entry->base < image_start + image_size &&
            previous_end > image_start) {
            minios::core::panic("La imagen del kernel aparece como memoria Usable");
        }
        if (selected == 0 && entry->type == LIMINE_MEMMAP_USABLE &&
            entry->base <= UINT64_MAX - (kPage - 1)) {
            auto start = (entry->base + kPage - 1) & ~(kPage - 1);
            if (start == 0)
                start = kPage;
            if (start <= previous_end && kStorageBytes <= previous_end - start &&
                start <= UINT64_MAX - offset && offset + start < minios::boot::kKernelVirtualBase &&
                kStorageBytes <= minios::boot::kKernelVirtualBase - (offset + start)) {
                selected = start;
            }
        }
    }
    if (selected == 0)
        minios::core::panic("Sin RAM para datos y pila de transferencia");
    return selected;
}

// Partir las regiones evita marcar datos vivos como Usable; no es el asignador del OS.
void normalize_map(HandoffStorage& storage, const limine_memmap_response& map,
                   std::uint64_t handoff_physical) {
    const auto kernel_start = storage.info.kernel_physical_base;
    const auto kernel_end = kernel_start + storage.info.kernel_byte_size;
    const auto handoff_end = handoff_physical + kStorageBytes;
    for (std::uint64_t i = 0; i < map.entry_count; ++i) {
        const auto& entry = *map.entries[i];
        auto cursor = entry.base;
        const auto end = cursor + entry.length;
        while (cursor < end) {
            auto next = end;
            auto kind = translate_kind(entry.type);
            if (cursor >= kernel_start && cursor < kernel_end) {
                if (entry.type != LIMINE_MEMMAP_EXECUTABLE_AND_MODULES) {
                    minios::core::panic("Reserva nativa de la imagen incompatible");
                }
                kind = MemoryKind::Kernel;
                if (next > kernel_end)
                    next = kernel_end;
            } else if (cursor >= handoff_physical && cursor < handoff_end) {
                kind = MemoryKind::BootloaderReclaimable;
                if (next > handoff_end)
                    next = handoff_end;
            } else {
                if (cursor < kernel_start && next > kernel_start)
                    next = kernel_start;
                if (cursor < handoff_physical && next > handoff_physical)
                    next = handoff_physical;
            }
            append_region(storage, cursor, next - cursor, kind);
            cursor = next;
        }
    }
}
} // namespace

extern "C" [[noreturn]] void limine_bootstrap() {
    bool bss_zero = true;
    for (auto* byte = __bss_start; byte < __bss_end; ++byte) {
        if (*byte != 0)
            bss_zero = false;
    }
    minios::core::initialize_boot_diagnostics();
    if (!bss_zero)
        minios::core::panic("Limine no limpió .bss");
    minios::drivers::serial::write("MINIOS_BSS_ZERO\n");
    if (const auto* error = minios::arch::x86_64::validate_entry_cpu())
        minios::core::panic(error);
    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision) || hhdm_request.response == nullptr ||
        map_request.response == nullptr || image_request.response == nullptr ||
        entry_request.response == nullptr || paging_request.response == nullptr ||
        firmware_request.response == nullptr ||
        firmware_request.response->firmware_type != LIMINE_FIRMWARE_TYPE_EFI64 ||
        paging_request.response->mode != LIMINE_PAGING_MODE_X86_64_4LVL) {
        minios::core::panic("Respuestas obligatorias Limine ausentes o incompatibles");
    }
    const auto& map = *map_request.response;
    const auto& image = *image_request.response;
    const auto offset = hhdm_request.response->offset;
    const auto virtual_start = reinterpret_cast<std::uint64_t>(__kernel_image_start);
    const auto virtual_end = reinterpret_cast<std::uint64_t>(__kernel_image_end);
    if (map.entries == nullptr || map.entry_count == 0 ||
        map.entry_count > minios::core::kMaxBootMemoryRegions - 4 ||
        image.virtual_base != minios::boot::kKernelVirtualBase ||
        virtual_start != image.virtual_base || virtual_end <= virtual_start ||
        image.physical_base == 0 || image.physical_base % kPage != 0 ||
        image.physical_base > UINT64_MAX - (virtual_end - virtual_start) ||
        offset < 0xffff800000000000 || offset % kPage != 0) {
        minios::core::panic("Mapa, offset o dirección de imagen Limine inválidos");
    }
    const auto physical =
        reserve_handoff(map, offset, image.physical_base, virtual_end - virtual_start);
    auto* storage = reinterpret_cast<HandoffStorage*>(offset + physical);
    auto* bytes = reinterpret_cast<volatile unsigned char*>(storage);
    for (std::uint64_t i = 0; i < kStorageBytes; ++i)
        bytes[i] = 0;
    auto& info = storage->info;
    info.magic = minios::boot::kBootInfoMagic;
    info.version = minios::boot::kBootInfoVersion;
    info.byte_size = sizeof(BootInfo);
    info.direct_map_offset = offset;
    info.kernel_physical_base = image.physical_base;
    info.kernel_byte_size = virtual_end - virtual_start;
    info.memory_map_address = physical + offsetof(HandoffStorage, regions);
    normalize_map(*storage, map, physical);
#if MINIOS_BOOT_TEST_MODE == 1
    info.magic = 0;
#elif MINIOS_BOOT_TEST_MODE == 2
    for (std::uint64_t i = 0; i < info.memory_map_count; ++i) {
        auto& region = storage->regions[i];
        if (info.memory_map_address >= region.physical_start &&
            info.memory_map_address < region.physical_start + region.length) {
            region.kind = MemoryKind::Usable;
        }
    }
#elif MINIOS_BOOT_TEST_MODE == 3
    asm volatile("ud2");
#endif
    const auto stack_top = reinterpret_cast<std::uint64_t>(storage->stack + kStackBytes);
    minios::core::set_boot_cleanup(discard_limine_responses);
    enter_kernel(&info, stack_top);
}
