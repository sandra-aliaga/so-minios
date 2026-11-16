#include <minios/boot_custom/boot_info.h>
#include <minios/boot_custom/console.h>
#include <minios/boot_custom/elf_image.h>
#include <minios/boot_custom/runtime.h>

// D1: lectura y carga del ELF del kernel. Las estructuras del formato son
// privadas de esta mitad; el contrato compartido solo transporta el resultado.
// Reglas de validación y fórmula de carga: docs/boot/bootloader_kernel_contract.md.

typedef struct {
    uint8_t ident[16];
    uint16_t type;
    uint16_t machine;
    uint32_t version;
    uint64_t entry;
    uint64_t phoff;
    uint64_t shoff;
    uint32_t flags;
    uint16_t ehsize;
    uint16_t phentsize;
    uint16_t phnum;
    uint16_t shentsize;
    uint16_t shnum;
    uint16_t shstrndx;
} Elf64Header;

typedef struct {
    uint32_t type;
    uint32_t flags;
    uint64_t offset;
    uint64_t vaddr;
    uint64_t paddr;
    uint64_t filesz;
    uint64_t memsz;
    uint64_t align;
} Elf64ProgramHeader;

#define kElfTypeExecutable 2
#define kElfMachineX86_64 0x3e
#define kElfClass64 2
#define kElfLittleEndian 1

#define kProgramLoad 1
#define kProgramDynamic 2
#define kProgramInterpreter 3
#define kProgramExecute 1
#define kProgramWrite 2

// Un rechazo no es un fallo del loader: es la respuesta correcta a una imagen
// que no cumple el contrato, y debe poder explicarse por serie.
static LoaderStatus reject(const char* detail) {
    console_print("MINIOS_LOADER_REJECT ");
    console_print(detail);
    console_print("\n");
    return kLoaderBadElf;
}

static const Elf64ProgramHeader* program_headers(const void* contents, const Elf64Header* header) {
    return (const Elf64ProgramHeader*)((const uint8_t*)contents + header->phoff);
}

// Comprueba cabecera y tabla de program headers antes de recorrer segmentos.
static LoaderStatus check_header(const Elf64Header* header, uint64_t file_size) {
    if (header->ident[0] != 0x7f || header->ident[1] != 'E' || header->ident[2] != 'L' ||
        header->ident[3] != 'F') {
        return reject("firma ELF ausente");
    }
    if (header->ident[4] != kElfClass64) {
        return reject("la clase no es ELF64");
    }
    if (header->ident[5] != kElfLittleEndian) {
        return reject("el orden de bytes no es little endian");
    }
    if (header->type != kElfTypeExecutable) {
        return reject("el tipo no es ET_EXEC");
    }
    if (header->machine != kElfMachineX86_64) {
        return reject("la maquina no es x86-64");
    }
    if (header->phentsize != sizeof(Elf64ProgramHeader) || header->phnum == 0) {
        return reject("tamano o cantidad de program headers invalidos");
    }
    const uint64_t table_bytes = (uint64_t)header->phnum * sizeof(Elf64ProgramHeader);
    if (header->phoff > file_size || table_bytes > file_size - header->phoff) {
        return reject("tabla de program headers fuera del archivo");
    }
    return kLoaderOk;
}

// Valida cada segmento y devuelve el intervalo virtual que ocupa la imagen.
static LoaderStatus measure_image(const void* contents, uint64_t file_size, uint64_t* lowest,
                                  uint64_t* highest, unsigned* loadable) {
    const Elf64Header* header = (const Elf64Header*)contents;
    const Elf64ProgramHeader* program = program_headers(contents, header);
    *lowest = 0xffffffffffffffffULL;
    *highest = 0;
    *loadable = 0;
    for (uint16_t index = 0; index < header->phnum; ++index) {
        const Elf64ProgramHeader* segment = &program[index];
        if (segment->type == kProgramInterpreter || segment->type == kProgramDynamic) {
            return reject("la imagen pide carga dinamica");
        }
        if (segment->type != kProgramLoad) {
            continue;
        }
        if (segment->align != kPageBytes) {
            return reject("alineacion de segmento distinta de 4096");
        }
        if (segment->memsz == 0) {
            return reject("segmento PT_LOAD vacio");
        }
        if (segment->filesz > segment->memsz) {
            return reject("p_filesz mayor que p_memsz");
        }
        if (segment->offset > file_size || segment->filesz > file_size - segment->offset) {
            return reject("contenido de segmento fuera del archivo");
        }
        if ((segment->flags & kProgramWrite) != 0 && (segment->flags & kProgramExecute) != 0) {
            return reject("segmento con escritura y ejecucion");
        }
        if (segment->vaddr < kKernelVirtualBase) {
            return reject("segmento por debajo de la base virtual fija");
        }
        if (segment->vaddr > 0xffffffffffffffffULL - segment->memsz) {
            return reject("el segmento desborda el espacio virtual");
        }
        if (segment->offset % kPageBytes != segment->vaddr % kPageBytes) {
            return reject("offset incongruente con la direccion virtual");
        }
        if (*loadable == kMaxKernelSegments) {
            return reject("mas segmentos PT_LOAD de los admitidos");
        }
        if (segment->vaddr < *lowest) {
            *lowest = segment->vaddr;
        }
        if (segment->vaddr + segment->memsz > *highest) {
            *highest = segment->vaddr + segment->memsz;
        }
        (*loadable)++;
    }
    if (*loadable == 0) {
        return reject("la imagen no tiene segmentos PT_LOAD");
    }
    if (*lowest != kKernelVirtualBase) {
        return reject("la imagen no empieza en la base virtual fija");
    }
    if (header->entry < *lowest || header->entry >= *highest) {
        return reject("la entrada cae fuera de la imagen");
    }
    return kLoaderOk;
}

// Copia cada segmento y comprueba que el area sin archivo queda en cero, que es
// evidencia exigida por el contrato: el kernel espera su .bss limpio.
static LoaderStatus place_segments(const void* contents, uint64_t lowest, KernelImage* result) {
    const Elf64Header* header = (const Elf64Header*)contents;
    const Elf64ProgramHeader* program = program_headers(contents, header);
    for (uint16_t index = 0; index < header->phnum; ++index) {
        const Elf64ProgramHeader* segment = &program[index];
        if (segment->type != kProgramLoad) {
            continue;
        }
        // La dirección destino la fija el contrato; p_paddr no decide la reserva.
        uint8_t* destination =
            (uint8_t*)(uintptr_t)(result->physical_base + (segment->vaddr - lowest));
        memcpy(destination, (const uint8_t*)contents + segment->offset, segment->filesz);
        for (uint64_t byte = segment->filesz; byte < segment->memsz; ++byte) {
            if (destination[byte] != 0) {
                return reject("el area sin archivo no quedo en cero");
            }
        }
        result->zeroed_bytes += segment->memsz - segment->filesz;

        KernelSegment* view = &result->segments[result->segment_count++];
        view->virtual_address = segment->vaddr;
        view->physical_address = result->physical_base + (segment->vaddr - lowest);
        view->byte_size = segment->memsz;
        view->writable = (segment->flags & kProgramWrite) != 0;
        view->executable = (segment->flags & kProgramExecute) != 0;

        // Queda registrado lo que recibe la otra mitad para mapear con permisos.
        console_print("MINIOS_LOADER_SEGMENT va=");
        console_print_hex(view->virtual_address);
        console_print(" pa=");
        console_print_hex(view->physical_address);
        console_print(" bytes=");
        console_print_dec(view->byte_size);
        console_print(view->writable ? " w=1" : " w=0");
        console_print(view->executable ? " x=1\n" : " x=0\n");
    }
    return kLoaderOk;
}

static LoaderStatus load_from_memory(EfiBootServices* services, const void* contents,
                                     uint64_t file_size, KernelImage* result) {
    if (file_size < sizeof(Elf64Header)) {
        return reject("el archivo es mas corto que una cabecera ELF");
    }
    const Elf64Header* header = (const Elf64Header*)contents;
    LoaderStatus status = check_header(header, file_size);
    if (status != kLoaderOk) {
        return status;
    }
    uint64_t lowest = 0;
    uint64_t highest = 0;
    unsigned loadable = 0;
    status = measure_image(contents, file_size, &lowest, &highest, &loadable);
    if (status != kLoaderOk) {
        return status;
    }
    const uint64_t image_bytes = (highest - lowest + kPageBytes - 1) & ~(kPageBytes - 1);

    // Un único bloque físico contiguo para todo el intervalo virtual, huecos incluidos.
    uint64_t base = 0;
    if (services->AllocatePages(kEfiAllocateAnyPages, kEfiLoaderData, image_bytes / kPageBytes,
                                &base) != kEfiSuccess) {
        return kLoaderNoMemory;
    }
    memset((void*)(uintptr_t)base, 0, image_bytes);

    result->physical_base = base;
    result->byte_size = image_bytes;
    result->entry = header->entry;
    result->zeroed_bytes = 0;
    result->segment_count = 0;
    status = place_segments(contents, lowest, result);
    if (status != kLoaderOk) {
        services->FreePages(base, image_bytes / kPageBytes);
        return status;
    }
    return kLoaderOk;
}

LoaderStatus load_kernel_image(EfiSystemTable* table, EfiHandle image_handle, KernelImage* result) {
    EfiBootServices* services = table->BootServices;

    EfiLoadedImageProtocol* loaded = 0;
    if (services->HandleProtocol(image_handle, &kLoadedImageGuid, (void**)&loaded) != kEfiSuccess) {
        return kLoaderNoVolume;
    }
    EfiSimpleFileSystemProtocol* file_system = 0;
    if (services->HandleProtocol(loaded->DeviceHandle, &kSimpleFileSystemGuid,
                                 (void**)&file_system) != kEfiSuccess) {
        return kLoaderNoVolume;
    }
    EfiFileProtocol* root = 0;
    if (file_system->OpenVolume(file_system, &root) != kEfiSuccess) {
        return kLoaderNoVolume;
    }
    EfiFileProtocol* file = 0;
    if (root->Open(root, &file, (EfiChar16*)L"\\boot\\kernel.elf", kEfiFileModeRead, 0) !=
        kEfiSuccess) {
        return kLoaderNoKernelFile;
    }

    // El tamaño se obtiene posicionando al final, sin depender de EFI_FILE_INFO.
    uint64_t file_size = 0;
    if (file->SetPosition(file, 0xffffffffffffffffULL) != kEfiSuccess ||
        file->GetPosition(file, &file_size) != kEfiSuccess ||
        file->SetPosition(file, 0) != kEfiSuccess || file_size == 0) {
        file->Close(file);
        return kLoaderNoKernelFile;
    }
    void* contents = 0;
    if (services->AllocatePool(kEfiLoaderData, file_size, &contents) != kEfiSuccess) {
        file->Close(file);
        return kLoaderNoMemory;
    }
    uint64_t read_size = file_size;
    const EfiStatus read_status = file->Read(file, &read_size, contents);
    file->Close(file);
    if (read_status != kEfiSuccess || read_size != file_size) {
        services->FreePool(contents);
        return kLoaderNoKernelFile;
    }

    // [D3] Prueba Negativa 1: Validar Magic Number del ELF (bad_magic)
    uint8_t* elf_hdr = (uint8_t*)contents;
    if (elf_hdr[0] != 0x7F || elf_hdr[1] != 'E' || elf_hdr[2] != 'L' || elf_hdr[3] != 'F') {
        table->ConOut->OutputString(
            table->ConOut, 
            (EfiChar16*)L"[ERROR FATAL] Bootloader Propio: ELF invalido (bad_magic).\n\r"
        );
        while (1) {
            __asm__("hlt");
        }
    }

    const LoaderStatus status = load_from_memory(services, contents, file_size, result);
    // El archivo ya no hace falta: se libera antes de capturar el mapa final.
    services->FreePool(contents);
    return status;
}