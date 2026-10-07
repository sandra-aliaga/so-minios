#pragma once

#include <cstdint>

namespace minios::arch::x86_64 {

using ExceptionSink = void (*)(std::uint64_t vector, std::uint64_t error, std::uint64_t address,
                               std::uint64_t instruction);

// Arranque de una CPU con IF=0. Los handlers son fatales, no recuperan tareas.
void install_early_exceptions(ExceptionSink sink);
const char* validate_entry_cpu();

} // namespace minios::arch::x86_64
