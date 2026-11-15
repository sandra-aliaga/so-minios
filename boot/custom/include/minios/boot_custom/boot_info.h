#pragma once

// Espejo en C del contrato compartido shared/include/minios/boot/boot_info.hpp.
// El loader es C y no puede incluir el header C++ del kernel, así que esta copia
// repite el layout y lo afirma con _Static_assert. Si el contrato cambia, hay que
// cambiar ambos archivos a la vez y avisar a OS-A, que mantiene los consumidores.

#include <stdint.h>

#define kBootInfoMagic 0x4d494e494f534249ULL
#define kBootInfoVersion 1u
#define kPageBytes 4096ULL
#define kKernelVirtualBase 0xffffffff80000000ULL

// Clasificación de regiones; los valores los fija el protocolo v1.
typedef enum {
    kMemoryReserved = 0,
    kMemoryUsable = 1,
    kMemoryAcpiReclaimable = 2,
    kMemoryAcpiNvs = 3,
    kMemoryBootloaderReclaimable = 4,
    kMemoryKernel = 5,
    kMemoryFramebuffer = 6
} MemoryKind;

typedef struct {
    uint64_t physical_start;
    uint64_t length;
    uint32_t kind;
    uint32_t reserved;
} MemoryRegion;

typedef struct {
    uint64_t physical_address;
    uint64_t byte_size;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_bytes;
    uint16_t bits_per_pixel;
    uint8_t red_shift;
    uint8_t red_bits;
    uint8_t green_shift;
    uint8_t green_bits;
    uint8_t blue_shift;
    uint8_t blue_bits;
    uint32_t reserved;
} Framebuffer;

// Todas las direcciones son físicas; direct_map_offset es un desplazamiento.
typedef struct {
    uint64_t magic;
    uint32_t version;
    uint32_t byte_size;
    uint64_t memory_map_address;
    uint64_t memory_map_count;
    Framebuffer framebuffer;
    uint64_t rsdp_address;
    uint64_t bootloader_name_address;
    uint64_t command_line_address;
    uint64_t flags;
    uint64_t direct_map_offset;
    uint64_t kernel_physical_base;
    uint64_t kernel_byte_size;
} BootInfo;

_Static_assert(sizeof(MemoryRegion) == 24, "MemoryRegion del protocolo v1 ocupa 24 bytes");
_Static_assert(sizeof(Framebuffer) == 40, "Framebuffer del protocolo v1 ocupa 40 bytes");
_Static_assert(sizeof(BootInfo) == 128, "BootInfo del protocolo v1 ocupa 128 bytes");
_Static_assert(_Alignof(BootInfo) == 8, "BootInfo se alinea a 8 bytes");

// Offsets publicados en docs/boot/boot_protocol.md: un cambio accidental de orden
// compila sin avisar, así que se comprueban uno por uno.
_Static_assert(__builtin_offsetof(BootInfo, magic) == 0, "offset de magic");
_Static_assert(__builtin_offsetof(BootInfo, version) == 8, "offset de version");
_Static_assert(__builtin_offsetof(BootInfo, byte_size) == 12, "offset de byte_size");
_Static_assert(__builtin_offsetof(BootInfo, memory_map_address) == 16, "offset del mapa");
_Static_assert(__builtin_offsetof(BootInfo, memory_map_count) == 24, "offset de la cantidad");
_Static_assert(__builtin_offsetof(BootInfo, framebuffer) == 32, "offset del framebuffer");
_Static_assert(__builtin_offsetof(BootInfo, rsdp_address) == 72, "offset del RSDP");
_Static_assert(__builtin_offsetof(BootInfo, bootloader_name_address) == 80, "offset del nombre");
_Static_assert(__builtin_offsetof(BootInfo, command_line_address) == 88, "offset de la linea");
_Static_assert(__builtin_offsetof(BootInfo, flags) == 96, "offset de flags");
_Static_assert(__builtin_offsetof(BootInfo, direct_map_offset) == 104, "offset del HHDM");
_Static_assert(__builtin_offsetof(BootInfo, kernel_physical_base) == 112, "offset de la base");
_Static_assert(__builtin_offsetof(BootInfo, kernel_byte_size) == 120, "offset del tamano");
