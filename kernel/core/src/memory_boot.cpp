#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/arch/x86_64/paging.hpp>
#include <minios/core/boot.hpp>
#include <minios/core/memory_boot.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/debug/style.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/memory/physical.hpp>

#if MINIOS_BOOT_TEST_MODE == 0
#include "fetch_banner.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 7
#include "context_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 8 || MINIOS_BOOT_TEST_MODE == 9
#include "scheduler_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 10
#include "user_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 11
#include "observation_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 12
#include "thread_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 13
#include "syscall_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 14
#include "shell_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 15
#include "contention_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 16
#include "deadlock_demo.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 17
#include "comparison_demo.hpp"
#endif
namespace minios::core {
// linker.ld define estos símbolos. Deben quedar fuera del namespace anónimo: dentro,
// GCC los mangla con el nombre del namespace y el ELF del kernel no enlaza.
extern "C" char __kernel_image_start[];
extern "C" char __kernel_rodata_start[];
extern "C" char __kernel_data_start[];
namespace {
constexpr std::uint64_t kPhysicalLimit = 1ULL << 32;
constexpr std::uint64_t kStackBase = 0xfffffe0000000000ULL;
constexpr std::uint64_t kStackTop = kStackBase + 5 * boot::kPageBytes;
struct MemoryBootState {
    std::uint64_t hhdm;
    std::uint64_t kernel_physical;
    std::uint64_t kernel_bytes;
    std::uint64_t count;
    boot::MemoryRegion regions[512];
    boot::Framebuffer framebuffer;
    std::uint64_t rsdp_address;
    char bootloader_name[256];
    char command_line[256];
};
MemoryBootState saved;
std::uint8_t bitmap[memory::PhysicalAllocator::storage_bytes(kPhysicalLimit)];
arch::x86_64::PageTables tables;
std::uint64_t old_root;
std::uint64_t stack_pages[4];
std::uint64_t allocate_table(void*) {
    const auto result = memory::physical_allocator().allocate();
    return result.error == memory::PageError::None ? result.address : 0;
}
void release_table(void*, std::uint64_t physical) {
    if (memory::physical_allocator().release(physical) != memory::PageError::None) {
        panic("Liberación inválida de tabla de páginas");
    }
}
void* access_table(void*, std::uint64_t physical) {
    return reinterpret_cast<void*>(saved.hhdm + physical);
}
void require_map(std::uint64_t va, std::uint64_t physical,
                 arch::x86_64::PagePermissions permissions) {
    if (!tables.map(va, physical, permissions)) {
        panic("No se pudo construir el espacio de direcciones propio");
    }
}
bool image_page(std::uint64_t physical) {
    return physical >= saved.kernel_physical &&
           physical - saved.kernel_physical < saved.kernel_bytes;
}
arch::x86_64::PagePermissions image_permissions(std::uint64_t physical, bool direct) {
    const auto va = boot::kKernelVirtualBase + physical - saved.kernel_physical;
    const auto rodata = reinterpret_cast<std::uint64_t>(__kernel_rodata_start);
    const auto data = reinterpret_cast<std::uint64_t>(__kernel_data_start);
    return {va >= data, !direct && va < rodata, false};
}
void copy_string(char* output, std::uint64_t physical) {
    if (physical == 0) {
        output[0] = '\0';
        return;
    }
    const auto* source = reinterpret_cast<const char*>(saved.hhdm + physical);
    for (unsigned i = 0; i < 256; ++i) {
        output[i] = source[i];
        if (source[i] == '\0') {
            return;
        }
    }
    panic("Cadena de arranque sin terminación dentro de 256 bytes");
}
void verify_alias(std::uint64_t physical) {
    const auto normal =
        tables.translate(boot::kKernelVirtualBase + physical - saved.kernel_physical);
    const auto direct = tables.translate(saved.hhdm + physical);
    const auto expected = image_permissions(physical, false);
    if (!normal.present || !direct.present || normal.physical != physical ||
        direct.physical != physical || normal.permissions.writable != expected.writable ||
        normal.permissions.executable != expected.executable ||
        direct.permissions.writable != expected.writable || direct.permissions.executable) {
        panic("Alias de imagen con permisos incoherentes");
    }
}
// Resumen legible del arranque con los valores ya verificados. Las líneas MINIOS_* anteriores
// siguen siendo la evidencia que comprueban los scripts.
void print_boot_summary(std::uint64_t reclaimed) {
    using drivers::serial::write;
    using drivers::serial::write_decimal;
    const auto metrics = memory::physical_allocator().metrics();
    debug::write_subsection("Arranque completado");
    debug::write_ok_prefix();
    write("Contrato BootInfo v1 validado (");
    write_decimal(saved.count);
    write(" regiones de memoria)\n");
    debug::write_ok("Interrupciones listas: GDT, IDT, TSS y PIC");
    debug::write_ok_prefix();
    write("Paginación propia activa: CR3=");
    drivers::serial::write_hex(tables.root());
    write(", páginas de 4 KiB, pila con página de guarda\n");
    debug::write_ok_prefix();
    write("Memoria del loader recuperada: ");
    write_decimal(reclaimed);
    write(" páginas (");
    write_decimal(reclaimed * boot::kPageBytes / (1024 * 1024));
    write(" MiB)\n");
    debug::write_ok_prefix();
    write("Asignador físico: ");
    write_decimal(metrics.free_pages);
    write(" páginas libres (");
    write_decimal(metrics.free_pages * boot::kPageBytes / (1024 * 1024));
    write(" MiB)\n\n");
}

// Encabezado de las pruebas que provocan una excepción del kernel a propósito.
[[maybe_unused]] void print_fault_test_header(const char* what) {
    drivers::serial::write("\n");
    debug::write_styled(debug::style::kBoldYellow, "Prueba: ");
    debug::write_styled(debug::style::kBoldYellow, what);
    drivers::serial::write(
        "\n  El kernel debe detectar la excepción, mostrar el diagnóstico y detenerse.\n");
}

[[noreturn]] void after_memory_switch() {
    using namespace drivers;
    const auto rsp = arch::x86_64::current_stack_pointer();
    if (arch::x86_64::current_page_root() != tables.root() || tables.root() == old_root ||
        rsp < kStackBase + boot::kPageBytes || rsp >= kStackTop ||
        tables.translate(kStackBase).present) {
        panic("La activación no abandonó tablas y pila heredadas");
    }
    const auto code = reinterpret_cast<std::uint64_t>(__kernel_image_start);
    verify_alias(saved.kernel_physical);
    verify_alias(saved.kernel_physical + reinterpret_cast<std::uint64_t>(__kernel_rodata_start) -
                 code);
    verify_alias(saved.kernel_physical + reinterpret_cast<std::uint64_t>(__kernel_data_start) -
                 code);
    for (unsigned i = 0; i < 4; ++i) {
        const auto mapping = tables.translate(kStackBase + (i + 1) * boot::kPageBytes);
        if (!mapping.present || mapping.physical != stack_pages[i] ||
            !mapping.permissions.writable || mapping.permissions.executable) {
            panic("Pila propia con mapeo inválido");
        }
    }
    serial::write("MINIOS_MEMORY_SWITCH_OK cr3=");
    serial::write_hex(tables.root());
    serial::write(" rsp=");
    serial::write_hex(rsp);
    serial::write("\nMINIOS_MEMORY_PERMISSIONS_OK page_bytes=4096 guard=1\n");
    // La continuación no retorna. GDT/IDT/TSS/IST y datos copiados pertenecen a Kernel.
    discard_bootloader_references();
    const auto before = memory::physical_allocator().metrics();
    const auto reclaimed = memory::physical_allocator().reclaim_bootloader();
    const auto after = memory::physical_allocator().metrics();
    if (after.free_pages != before.free_pages + reclaimed || after.reclaimable_pages != 0) {
        panic("Recuperación de memoria incoherente");
    }
    // Sobrescribir las páginas recuperadas detecta referencias supervivientes del loader.
    for (std::uint64_t i = 0; i < saved.count; ++i) {
        const auto& region = saved.regions[i];
        if (region.kind != boot::MemoryKind::BootloaderReclaimable) {
            continue;
        }
        auto begin = region.physical_start / boot::kPageBytes;
        if (region.physical_start % boot::kPageBytes != 0) {
            ++begin;
        }
        if (begin == 0) {
            begin = 1;
        }
        auto end = (region.physical_start + region.length) / boot::kPageBytes;
        if (end > kPhysicalLimit / boot::kPageBytes) {
            end = kPhysicalLimit / boot::kPageBytes;
        }
        for (auto page = begin; page < end; ++page) {
            auto* words =
                reinterpret_cast<volatile std::uint64_t*>(saved.hhdm + page * boot::kPageBytes);
            for (unsigned word = 0; word < 512; ++word) {
                words[word] = 0xa5a5a5a5a5a5a5a5ULL;
            }
        }
    }
    serial::write("MINIOS_BOOT_MEMORY_RECLAIM_OK pages=");
    serial::write_decimal(reclaimed);
    serial::write(" poisoned=1\n");
    const auto page = memory::physical_allocator().allocate();
    if (page.error != memory::PageError::None) {
        panic("Asignador agotado en la demo");
    }
    auto* probe = reinterpret_cast<volatile std::uint64_t*>(saved.hhdm + page.address);
    *probe = 0x123456789abcdef0ULL;
    if (*probe != 0x123456789abcdef0ULL ||
        memory::physical_allocator().release(page.address) != memory::PageError::None) {
        panic("Asignación física real inválida");
    }
    serial::write("MINIOS_PHYSICAL_ALLOCATOR_OK\n");
    print_boot_summary(reclaimed);
#if MINIOS_BOOT_TEST_MODE == 4
    print_fault_test_header("acceso con selector inválido (#GP)");
    arch::x86_64::trigger_protection_fault();
#elif MINIOS_BOOT_TEST_MODE == 5
    print_fault_test_header("interrupción no enmascarable (NMI) por software");
    arch::x86_64::trigger_nmi_vector();
#elif MINIOS_BOOT_TEST_MODE == 6
    print_fault_test_header("lectura de la página 0, que no está mapeada (#PF)");
    arch::x86_64::trigger_unmapped_read();
    panic("La página cero no produjo un fallo");
#endif
#if MINIOS_BOOT_TEST_MODE == 0
#include "fetch_banner.hpp"
#endif
#if MINIOS_BOOT_TEST_MODE == 7
    run_context_demo();
#elif MINIOS_BOOT_TEST_MODE == 8 || MINIOS_BOOT_TEST_MODE == 9
    run_scheduler_demo(MINIOS_BOOT_TEST_MODE == 9);
#elif MINIOS_BOOT_TEST_MODE == 10
    run_user_demo(tables);
#elif MINIOS_BOOT_TEST_MODE == 11
    benchmarks::run_observation_demo();
#elif MINIOS_BOOT_TEST_MODE == 12
    run_thread_demo();
#elif MINIOS_BOOT_TEST_MODE == 13
    run_syscall_demo();
#elif MINIOS_BOOT_TEST_MODE == 14
    run_shell_demo();
#elif MINIOS_BOOT_TEST_MODE == 15
    run_sync_demo();
#elif MINIOS_BOOT_TEST_MODE == 16
    run_deadlock_demo();
#elif MINIOS_BOOT_TEST_MODE == 17
    benchmarks::run_scheduler_comparison_demo();
#else
#if MINIOS_BOOT_TEST_MODE == 0
    print_fetch_banner("Arranque estándar");
#endif
    run_timer_demo();
#endif
}
} // namespace
[[noreturn]] void initialize_owned_memory(const boot::BootInfo& info) {
    saved.hhdm = info.direct_map_offset;
    saved.kernel_physical = info.kernel_physical_base;
    saved.kernel_bytes = info.kernel_byte_size;
    saved.count = info.memory_map_count;
    saved.framebuffer = info.framebuffer;
    saved.rsdp_address = info.rsdp_address;
    const auto* source =
        reinterpret_cast<const boot::MemoryRegion*>(saved.hhdm + info.memory_map_address);
    for (std::uint64_t i = 0; i < saved.count; ++i) {
        saved.regions[i] = source[i];
    }
    copy_string(saved.bootloader_name, info.bootloader_name_address);
    copy_string(saved.command_line, info.command_line_address);
    if (memory::physical_allocator().initialize(saved.regions, saved.count, kPhysicalLimit, bitmap,
                                                sizeof(bitmap)) != memory::PageError::None) {
        panic("No se pudo inicializar el asignador físico");
    }
    old_root = arch::x86_64::current_page_root();
    if (!tables.initialize({nullptr, allocate_table, release_table, access_table})) {
        panic("No se pudo asignar PML4");
    }
    for (std::uint64_t i = 0; i < saved.count; ++i) {
        const auto& region = saved.regions[i];
        const bool ram = region.kind == boot::MemoryKind::Usable ||
                         region.kind == boot::MemoryKind::Kernel ||
                         region.kind == boot::MemoryKind::BootloaderReclaimable ||
                         region.kind == boot::MemoryKind::AcpiReclaimable ||
                         region.kind == boot::MemoryKind::AcpiNvs;
        if (!ram) {
            continue;
        }
        if (region.physical_start >= kPhysicalLimit ||
            region.physical_start + region.length > kPhysicalLimit) {
            panic("RAM fuera del límite educativo de 4 GiB");
        }
        const auto begin = region.physical_start & ~(boot::kPageBytes - 1);
        const auto end = (region.physical_start + region.length + boot::kPageBytes - 1) &
                         ~(boot::kPageBytes - 1);
        for (auto physical = begin; physical < end; physical += boot::kPageBytes) {
            const auto permissions = image_page(physical)
                                         ? image_permissions(physical, true)
                                         : arch::x86_64::PagePermissions{true, false, false};
            require_map(saved.hhdm + physical, physical, permissions);
        }
    }
    if (saved.rsdp_address != 0) {
        const auto begin = saved.rsdp_address & ~(boot::kPageBytes - 1);
        const auto end = (saved.rsdp_address + 36 + boot::kPageBytes - 1) & ~(boot::kPageBytes - 1);
        for (auto physical = begin; physical < end; physical += boot::kPageBytes) {
            if (!tables.translate(saved.hhdm + physical).present) {
                require_map(saved.hhdm + physical, physical, {false, false, false});
            }
        }
    }
    if (saved.framebuffer.physical_address != 0) {
        const auto begin = saved.framebuffer.physical_address & ~(boot::kPageBytes - 1);
        const auto end = (saved.framebuffer.physical_address + saved.framebuffer.byte_size +
                          boot::kPageBytes - 1) &
                         ~(boot::kPageBytes - 1);
        for (auto physical = begin; physical < end; physical += boot::kPageBytes) {
            require_map(saved.hhdm + physical, physical, {true, false, true});
        }
    }
    for (std::uint64_t offset = 0; offset < saved.kernel_bytes; offset += boot::kPageBytes) {
        require_map(boot::kKernelVirtualBase + offset, saved.kernel_physical + offset,
                    image_permissions(saved.kernel_physical + offset, false));
    }
    for (unsigned i = 0; i < 4; ++i) {
        const auto page = memory::physical_allocator().allocate();
        if (page.error != memory::PageError::None) {
            panic("Sin memoria para la pila propia");
        }
        stack_pages[i] = page.address;
        require_map(kStackBase + (i + 1) * boot::kPageBytes, page.address, {true, false, false});
    }
#if MINIOS_BOOT_TEST_MODE == 10
    prepare_user_demo(tables, saved.hhdm);
#endif
    arch::x86_64::activate_memory(tables.root(), kStackTop, after_memory_switch);
}
BootSnapshot boot_snapshot() {
    return {saved.regions,      saved.count,           saved.hhdm,        saved.framebuffer,
            saved.rsdp_address, saved.bootloader_name, saved.command_line};
}
} // namespace minios::core
