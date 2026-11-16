#include <minios/boot_custom/boot_info.h>
#include <minios/boot_custom/transfer.h>
#include <minios/boot_custom/uefi.h>

#define HHDM_OFFSET 0xffff800000000000ULL
#define KERNEL_VIRTUAL_BASE 0xffffffff80000000ULL

__attribute__((noreturn)) static void jump_to_kernel(
    uint64_t entry_point, uint64_t stack_top_virtual,
    uint64_t boot_info_virtual, uint64_t pml4_physical) {
    __asm__ volatile("cli \n\t"
                     "cld \n\t"
                     "mov %3, %%cr3 \n\t"
                     "mov %1, %%rsp \n\t"
                     "xor %%rbp, %%rbp \n\t"
                     "mov %2, %%rdi \n\t"
                     "jmp *%0 \n\t"
                     :
                     : "r"(entry_point), "r"(stack_top_virtual),
                       "r"(boot_info_virtual), "r"(pml4_physical)
                     : "memory");
    __builtin_unreachable();
}

void transfer_to_kernel(EfiHandle image_handle, EfiSystemTable *st,
                        KernelImage *image) {
    EfiStatus status;

    uint64_t pml4_phys =
        build_page_tables(st, image, HHDM_OFFSET, KERNEL_VIRTUAL_BASE);

    void *stack_base = NULL;
    st->BootServices->AllocatePages(AllocateAnyPages, EfiLoaderData, 4,
                                    (uint64_t *)&stack_base);
    uint64_t stack_top_virtual =
        HHDM_OFFSET + (uint64_t)stack_base + (4 * 4096);

    stack_top_virtual &= ~0xFULL;

    uint64_t map_size = 0, map_key = 0, desc_size = 0;
    uint32_t desc_version = 0;
    EfiMemoryDescriptor *uefi_mmap = NULL;

    st->BootServices->GetMemoryMap(&map_size, NULL, &map_key, &desc_size,
                                   &desc_version);
    map_size += desc_size * 16;
    st->BootServices->AllocatePool(EfiLoaderData, map_size,
                                   (void **)&uefi_mmap);

    while (1) {
        status = st->BootServices->GetMemoryMap(&map_size, uefi_mmap, &map_key,
                                                &desc_size, &desc_version);
        if (status != 0) {
            continue;
        }

        status = st->BootServices->ExitBootServices(image_handle, map_key);
        if (status == 0) {
            break;
        }
    }

    BootInfo *info = (BootInfo *)((uint8_t *)uefi_mmap + map_size + 4096);
    MemoryRegion *regions =
        (MemoryRegion *)((uint8_t *)info + sizeof(BootInfo));

    info->magic = 0x4d494e494f534249;
    info->version = 1;
    info->byte_size = sizeof(BootInfo);
    info->direct_map_offset = HHDM_OFFSET;
    info->kernel_physical_base = image->physical_base;
    info->kernel_byte_size = image->byte_size;
    info->memory_map_address = (uint64_t)regions;

    uint64_t entry_count = map_size / desc_size;
    uint64_t valid_regions = 0;

    for (uint64_t i = 0; i < entry_count && valid_regions < 512; i++) {
        EfiMemoryDescriptor *desc =
            (EfiMemoryDescriptor *)((uint8_t *)uefi_mmap + (i * desc_size));

        if (desc->pages == 0) {
            continue;
        }

        regions[valid_regions].physical_start = desc->physical_start;
        regions[valid_regions].length = desc->pages * 4096;
        regions[valid_regions].reserved = 0;

        switch (desc->type) {
        case EfiConventionalMemory:
            regions[valid_regions].kind = kMemoryUsable;
            break;
        case EfiLoaderCode:
        case EfiLoaderData:
        case EfiBootServicesCode:
        case EfiBootServicesData:
            regions[valid_regions].kind = kMemoryBootloaderReclaimable;
            break;
        case EfiACPIReclaimMemory:
            regions[valid_regions].kind = kMemoryAcpiReclaimable;
            break;
        case EfiACPIMemoryNVS:
            regions[valid_regions].kind = kMemoryAcpiNvs;
            break;
        default:
            regions[valid_regions].kind = kMemoryReserved;
            break;
        }
        valid_regions++;
    }
    info->memory_map_count = valid_regions;

    uint64_t boot_info_virtual = HHDM_OFFSET + (uint64_t)info;
    jump_to_kernel(image->entry, stack_top_virtual, boot_info_virtual,
                   pml4_phys);
}