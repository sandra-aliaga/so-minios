#pragma once

#include <minios/boot/boot_info.hpp>

namespace minios::core {
// Instala salida y diagnóstico fatal mínimo antes de seguir referencias del loader.
void initialize_boot_diagnostics();
// El adaptador conecta una limpieza opcional; la ruta propia no necesita conocer Limine.
using BootCleanup = void (*)();
void set_boot_cleanup(BootCleanup cleanup);
void discard_bootloader_references();
} // namespace minios::core

extern "C" [[noreturn]] void kernel_entry(const minios::boot::BootInfo* info);
