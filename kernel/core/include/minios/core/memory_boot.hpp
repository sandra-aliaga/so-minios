#pragma once
#include <minios/boot/boot_info.hpp>
namespace minios::core {
// BootInfo ya validado, una CPU e IF=0; abandona las tablas y pila del loader.
[[noreturn]] void initialize_owned_memory(const boot::BootInfo& info);
[[noreturn]] void run_timer_demo();
struct BootSnapshot {
    const boot::MemoryRegion* original_regions;
    std::uint64_t region_count;
    std::uint64_t direct_map_offset;
    boot::Framebuffer framebuffer;
    std::uint64_t rsdp_address;
    const char* bootloader_name;
    const char* command_line;
};
// Copia persistente de datos de arranque; el mapa es histórico, no estado del asignador.
BootSnapshot boot_snapshot();
} // namespace minios::core
