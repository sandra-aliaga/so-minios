#pragma once

namespace minios::core {

// Solo para fallos irrecuperables. No asigna memoria del heap ni retorna.
[[noreturn]] void panic(const char* message);
void assert_invariant(bool condition, const char* message);

} // namespace minios::core
