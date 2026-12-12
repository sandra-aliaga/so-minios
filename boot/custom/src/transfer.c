#include <minios/boot_custom/boot_info.h>
#include <minios/boot_custom/console.h>
#include <minios/boot_custom/runtime.h>
#include <minios/boot_custom/transfer.h>

// D2: espacio de direcciones propio y transferencia al kernel.
// Contrato: docs/boot/bootloader_kernel_contract.md y docs/boot/boot_protocol.md.
//
// Orden obligatorio: todas las reservas ocurren ANTES de capturar el mapa final.
// Pedir memoria entre GetMemoryMap y ExitBootServices invalida la clave y la
// llamada falla, así que las tablas, la pila, BootInfo y el arreglo de regiones
// se reservan al principio y después solo se escriben.

#define kHhdmOffset 0xffff800000000000ULL
#define kStackPages 8        // 32 KiB; el contrato exige 16 KiB como mínimo
#define kTableArenaPages 512 // 2 MiB para tablas de páginas de 4 KiB
#define kRegionPages 4       // 512 regiones de 24 bytes caben en 12288 bytes
#define kMaxRegions 512
#define kMapSlackDescriptors 16

#define kPresent 0x1ULL
#define kWritable 0x2ULL
#define kNoExecute 0x8000000000000000ULL
#define kAddressMask 0x000ffffffffff000ULL
#define kEferMsr 0xc0000080u
#define kEferNxBit (1u << 11)

// Reservas de transferencia; se rellenan en transfer_to_kernel antes del mapa.
static uint64_t arena_base;
static uint64_t arena_used;
static uint64_t page_root;
static MemoryRegion* regions;
static uint64_t region_count;

// ---------------------------------------------------------------- tablas de páginas

static uint64_t take_page(void) {
    if (arena_used >= kTableArenaPages) {
        return 0;
    }
    const uint64_t page = arena_base + arena_used * kPageBytes;
    arena_used++;
    memset((void*)(uintptr_t)page, 0, kPageBytes);
    return page;
}

static uint64_t* next_table(uint64_t* table, uint64_t index) {
    if ((table[index] & kPresent) == 0) {
        const uint64_t page = take_page();
        if (page == 0) {
            return 0;
        }
        // Los niveles intermedios no restringen: la hoja decide los permisos.
        table[index] = page | kPresent | kWritable;
    }
    return (uint64_t*)(uintptr_t)(table[index] & kAddressMask);
}

static int map_page(uint64_t virtual_address, uint64_t physical, int writable, int executable) {
    uint64_t* level4 = (uint64_t*)(uintptr_t)page_root;
    uint64_t* level3 = next_table(level4, (virtual_address >> 39) & 0x1ff);
    if (level3 == 0) {
        return 0;
    }
    uint64_t* level2 = next_table(level3, (virtual_address >> 30) & 0x1ff);
    if (level2 == 0) {
        return 0;
    }
    uint64_t* level1 = next_table(level2, (virtual_address >> 21) & 0x1ff);
    if (level1 == 0) {
        return 0;
    }
    uint64_t entry = (physical & ~(kPageBytes - 1)) | kPresent;
    if (writable) {
        entry |= kWritable;
    }
    if (!executable) {
        entry |= kNoExecute;
    }
    level1[(virtual_address >> 12) & 0x1ff] = entry;
    return 1;
}

// Mapea el rango redondeado a página que contiene [physical, physical + bytes).
static int map_range(uint64_t virtual_address, uint64_t physical, uint64_t bytes, int writable,
                     int executable) {
    const uint64_t start = physical & ~(kPageBytes - 1);
    const uint64_t end = (physical + bytes + kPageBytes - 1) & ~(kPageBytes - 1);
    const uint64_t base_virtual = (virtual_address & ~(kPageBytes - 1)) - (physical - start);
    for (uint64_t offset = 0; offset < end - start; offset += kPageBytes) {
        if (!map_page(base_virtual + offset, start + offset, writable, executable)) {
            return 0;
        }
    }
    return 1;
}

// EFER.NXE debe estar activo antes de marcar páginas como no ejecutables, o el
// bit 63 se interpreta como reservado y cada acceso produce un fallo.
static void enable_no_execute(void) {
    uint32_t low;
    uint32_t high;
    __asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(kEferMsr));
    low |= kEferNxBit;
    __asm__ volatile("wrmsr" : : "a"(low), "d"(high), "c"(kEferMsr));
}

// ---------------------------------------------------------------- mapa de memoria

static uint32_t translate_type(uint32_t efi_type) {
    switch (efi_type) {
    case kEfiConventionalMemory:
        return kMemoryUsable;
    case kEfiLoaderCode:
    case kEfiLoaderData:
    case kEfiBootServicesCode:
    case kEfiBootServicesData:
        return kMemoryBootloaderReclaimable;
    case kEfiAcpiReclaimMemory:
        return kMemoryAcpiReclaimable;
    case kEfiAcpiMemoryNvs:
        return kMemoryAcpiNvs;
    default:
        // Todo tipo desconocido, MMIO y memoria del firmware son Reserved.
        return kMemoryReserved;
    }
}

// Añade una región fusionándola con la anterior si son contiguas del mismo tipo.
// El validador del kernel exige regiones ordenadas, no vacías y sin solapes.
static int push_region(uint64_t start, uint64_t length, uint32_t kind) {
    if (length == 0) {
        return 1;
    }
    if (region_count != 0) {
        MemoryRegion* last = &regions[region_count - 1];
        if (last->kind == kind && last->physical_start + last->length == start) {
            last->length += length;
            return 1;
        }
    }
    if (region_count >= kMaxRegions) {
        return 0;
    }
    regions[region_count].physical_start = start;
    regions[region_count].length = length;
    regions[region_count].kind = kind;
    regions[region_count].reserved = 0;
    region_count++;
    return 1;
}

// UEFI no garantiza el orden del mapa, y el contrato sí lo exige.
static void sort_descriptors(EfiMemoryDescriptor** sorted, uint64_t count) {
    for (uint64_t i = 1; i < count; ++i) {
        EfiMemoryDescriptor* current = sorted[i];
        uint64_t j = i;
        while (j > 0 && sorted[j - 1]->physical_start > current->physical_start) {
            sorted[j] = sorted[j - 1];
            --j;
        }
        sorted[j] = current;
    }
}

// Convierte el mapa del firmware al del contrato y separa la imagen del kernel,
// que debe quedar publicada como Kernel y no como memoria reclamable.
static int normalize_map(EfiMemoryDescriptor** sorted, uint64_t count, const KernelImage* image) {
    const uint64_t image_end = image->physical_base + image->byte_size;
    region_count = 0;
    for (uint64_t i = 0; i < count; ++i) {
        const uint64_t start = sorted[i]->physical_start;
        const uint64_t length = sorted[i]->pages * kPageBytes;
        const uint32_t kind = translate_type(sorted[i]->type);
        if (length == 0) {
            continue;
        }
        if (start < image_end && start + length > image->physical_base) {
            if (start < image->physical_base &&
                !push_region(start, image->physical_base - start, kind)) {
                return 0;
            }
            if (!push_region(image->physical_base, image->byte_size, kMemoryKernel)) {
                return 0;
            }
            if (start + length > image_end &&
                !push_region(image_end, start + length - image_end, kind)) {
                return 0;
            }
            continue;
        }
        if (!push_region(start, length, kind)) {
            return 0;
        }
    }
    return region_count != 0;
}

// El kernel lee por HHDM todo lo que no sea Reserved, así que debe estar mapeado.
static int map_direct_region_window(void) {
    for (uint64_t i = 0; i < region_count; ++i) {
        if (regions[i].kind == kMemoryReserved) {
            continue;
        }
        if (!map_range(kHhdmOffset + regions[i].physical_start, regions[i].physical_start,
                       regions[i].length, 1, 0)) {
            return 0;
        }
    }
    return 1;
}

// ---------------------------------------------------------------- transferencia

// Con RDI, RSP y CR3 en registros fijos: dejar que el compilador elija podría
// asignar RDI a otro operando y perderse el puntero a BootInfo.
// La LDT se anula porque un selector con el bit TI a uno debe producir un fallo
// de protección general, no la lectura de una LDT heredada del firmware.
__attribute__((noreturn)) static void enter_kernel(uint64_t root, uint64_t stack_top, uint64_t info,
                                                   uint64_t entry) {
    __asm__ volatile("cli\n\t"
                     "cld\n\t"
                     "xor %%si, %%si\n\t"
                     "lldt %%si\n\t"
                     "mov %%rax, %%cr3\n\t"
                     "mov %%rcx, %%rsp\n\t"
                     "xor %%rbp, %%rbp\n\t"
                     "jmp *%%rdx\n\t"
                     :
                     : "a"(root), "c"(stack_top), "d"(entry), "D"(info)
                     : "memory", "rsi");
    __builtin_unreachable();
}

LoaderStatus transfer_to_kernel(EfiSystemTable* table, EfiHandle image_handle,
                                const KernelImage* image) {
    EfiBootServices* services = table->BootServices;

    // La rutina de transición y la pila actual deben seguir accesibles después
    // de cambiar CR3, así que se identifican para mapearlas en las tablas nuevas.
    EfiLoadedImageProtocol* loaded = 0;
    if (services->HandleProtocol(image_handle, &kLoadedImageGuid, (void**)&loaded) != kEfiSuccess) {
        return kLoaderNoVolume;
    }
    uint64_t own_stack = 0;
    __asm__ volatile("mov %%rsp, %0" : "=r"(own_stack));

    // --- reservas, todas antes de capturar el mapa ---
    uint64_t arena = 0;
    uint64_t stack = 0;
    uint64_t info_page = 0;
    uint64_t region_block = 0;
    if (services->AllocatePages(kEfiAllocateAnyPages, kEfiLoaderData, kTableArenaPages, &arena) !=
            kEfiSuccess ||
        services->AllocatePages(kEfiAllocateAnyPages, kEfiLoaderData, kStackPages, &stack) !=
            kEfiSuccess ||
        services->AllocatePages(kEfiAllocateAnyPages, kEfiLoaderData, 1, &info_page) !=
            kEfiSuccess ||
        services->AllocatePages(kEfiAllocateAnyPages, kEfiLoaderData, kRegionPages,
                                &region_block) != kEfiSuccess) {
        return kLoaderNoMemory;
    }
    arena_base = arena;
    arena_used = 0;
    regions = (MemoryRegion*)(uintptr_t)region_block;
    memset((void*)(uintptr_t)stack, 0, kStackPages * kPageBytes);
    memset((void*)(uintptr_t)info_page, 0, kPageBytes);
    memset((void*)(uintptr_t)region_block, 0, kRegionPages * kPageBytes);

    page_root = take_page();
    if (page_root == 0) {
        return kLoaderNoMemory;
    }

    // La imagen va en sus direcciones de enlace, con los permisos que entregó D1.
    for (unsigned i = 0; i < image->segment_count; ++i) {
        const KernelSegment* segment = &image->segments[i];
        if (!map_range(segment->virtual_address, segment->physical_address, segment->byte_size,
                       segment->writable, segment->executable)) {
            return kLoaderNoMemory;
        }
    }
    // Identidad para el código de transición y una ventana de la pila actual.
    if (!map_range((uint64_t)(uintptr_t)loaded->ImageBase, (uint64_t)(uintptr_t)loaded->ImageBase,
                   loaded->ImageSize, 1, 1) ||
        !map_range((own_stack - 0x10000) & ~(kPageBytes - 1),
                   (own_stack - 0x10000) & ~(kPageBytes - 1), 0x20000, 1, 0)) {
        return kLoaderNoMemory;
    }

    // Búferes del mapa del firmware: se reservan ahora y se reutilizan en cada
    // intento, para no pedir memoria con una clave de mapa ya capturada.
    uint64_t map_size = 0;
    uint64_t descriptor_size = 0;
    uint64_t map_key = 0;
    uint32_t descriptor_version = 0;
    services->GetMemoryMap(&map_size, 0, &map_key, &descriptor_size, &descriptor_version);
    if (descriptor_size == 0) {
        return kLoaderBadContract;
    }
    map_size += kMapSlackDescriptors * descriptor_size;
    void* map_buffer = 0;
    void* sorted_buffer = 0;
    if (services->AllocatePool(kEfiLoaderData, map_size, &map_buffer) != kEfiSuccess ||
        services->AllocatePool(kEfiLoaderData, (map_size / descriptor_size) * sizeof(void*),
                               &sorted_buffer) != kEfiSuccess) {
        return kLoaderNoMemory;
    }

    BootInfo* info = (BootInfo*)(uintptr_t)info_page;
    char* name = (char*)(uintptr_t)(info_page + 256);
    const char* identification = "MiniOS UEFI loader";
    memcpy(name, identification, 19);

    for (unsigned attempt = 0; attempt < 4; ++attempt) {
        uint64_t size = map_size;
        const EfiStatus status =
            services->GetMemoryMap(&size, (EfiMemoryDescriptor*)map_buffer, &map_key,
                                   &descriptor_size, &descriptor_version);
        if (status != kEfiSuccess) {
            // Sin servicios de arranque no hay forma de ampliar el búfer: el
            // margen reservado arriba es la única oportunidad.
            console_print("MINIOS_LOADER_FAIL mapa de memoria mas grande que su reserva\n");
            return kLoaderBadContract;
        }
        const uint64_t count = size / descriptor_size;
        EfiMemoryDescriptor** sorted = (EfiMemoryDescriptor**)sorted_buffer;
        for (uint64_t i = 0; i < count; ++i) {
            sorted[i] = (EfiMemoryDescriptor*)((uint8_t*)map_buffer + i * descriptor_size);
        }
        sort_descriptors(sorted, count);
        if (!normalize_map(sorted, count, image) || !map_direct_region_window()) {
            return kLoaderBadContract;
        }

        // BootInfo completo: la página se puso a cero, así que framebuffer,
        // flags, RSDP y línea de comandos quedan ausentes como permite v1.
        info->magic = kBootInfoMagic;
        info->version = kBootInfoVersion;
        info->byte_size = sizeof(BootInfo);
        info->memory_map_address = region_block;
        info->memory_map_count = region_count;
        info->bootloader_name_address = info_page + 256;
        info->direct_map_offset = kHhdmOffset;
        info->kernel_physical_base = image->physical_base;
        info->kernel_byte_size = image->byte_size;

        // Pruebas negativas de contrato para D3: alteran BootInfo o el mapa
        // justo antes de entregarlos para validar MINIOS_BOOT_REJECTED.
#ifdef LOADER_BAD_MAGIC
        info->magic = 0;
#endif
#ifdef LOADER_BAD_MAP
        for (uint64_t i = 0; i < region_count; ++i) {
            if (regions[i].physical_start <= region_block &&
                region_block < regions[i].physical_start + regions[i].length) {
                regions[i].kind = kMemoryUsable;
            }
        }
#endif

        console_print("MINIOS_LOADER_MAP regiones=");
        console_print_dec(region_count);
        console_print(" tablas=");
        console_print_dec(arena_used);
        console_print("\n");
        console_print("MINIOS_LOADER_HANDOFF hhdm=");
        console_print_hex(kHhdmOffset);
        console_print(" rdi=");
        console_print_hex(kHhdmOffset + info_page);
        console_print(" entry=");
        console_print_hex(image->entry);
        console_print("\n  Tablas de paginas y BootInfo listos: se sale de UEFI y se salta al "
                      "kernel.\n");

        const EfiStatus exit_status = services->ExitBootServices(image_handle, map_key);
        if (exit_status == kEfiSuccess) {
            enable_no_execute();
            enter_kernel(page_root, kHhdmOffset + stack + kStackPages * kPageBytes,
                         kHhdmOffset + info_page, image->entry);
        }
        if (exit_status != kEfiInvalidParameter) {
            return kLoaderExitBootServices;
        }
        // La clave cambió: hay que volver a pedir el mapa y reintentar.
        console_print("MINIOS_LOADER_RETRY mapa invalidado\n");
    }
    return kLoaderExitBootServices;
}
