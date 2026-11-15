#pragma once

// Frontera entre las dos mitades del loader, acordada en D0 (issue #41).
// Boot-A produce un KernelImage; Boot-B lo consume. Cambiar estas declaraciones
// obliga a coordinar entre ambas personas antes de editar.

#include <stdint.h>

#define kMaxKernelSegments 16

typedef enum {
    kLoaderOk = 0,
    kLoaderNotImplemented,
    kLoaderNoVolume,
    kLoaderNoKernelFile,
    kLoaderBadElf,
    kLoaderNoMemory,
    kLoaderBadContract,
    kLoaderExitBootServices
} LoaderStatus;

// Un segmento PT_LOAD ya copiado, con los permisos que exige su cabecera.
typedef struct {
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t byte_size;
    int writable;
    int executable;
} KernelSegment;

// Descripción de la imagen cargada. physical_base y byte_size son los valores
// que se publican en BootInfo; zeroed_bytes es la evidencia de que el area sin
// archivo quedo en cero, exigida por el contrato de arranque.
typedef struct {
    uint64_t physical_base;
    uint64_t byte_size;
    uint64_t entry;
    uint64_t zeroed_bytes;
    unsigned segment_count;
    KernelSegment segments[kMaxKernelSegments];
} KernelImage;

// Texto corto para el diagnóstico por COM1.
const char* loader_status_text(LoaderStatus status);
