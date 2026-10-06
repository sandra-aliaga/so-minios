#pragma once

#include <cstdint>
#include <minios/boot/boot_info.hpp>

namespace minios::core {
inline constexpr std::uint64_t kMaxBootMemoryRegions = 512;

// Devuelve nullptr si los escalares son válidos; no sigue referencias físicas.
const char* validate_boot_header(const boot::BootInfo& info);
// Requiere cabecera validada y un arreglo legible con memory_map_count entradas.
const char* validate_boot_memory_map(const boot::BootInfo& info, const boot::MemoryRegion* regions);
} // namespace minios::core
