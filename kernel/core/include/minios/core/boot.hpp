#pragma once

#include <minios/boot/boot_info.hpp>

namespace minios::core {
// Instala salida y diagnóstico fatal mínimo antes de seguir referencias del loader.
void initialize_boot_diagnostics();
} // namespace minios::core

extern "C" [[noreturn]] void kernel_entry(const minios::boot::BootInfo* info);
