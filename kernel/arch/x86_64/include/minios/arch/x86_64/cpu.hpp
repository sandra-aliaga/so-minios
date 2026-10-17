#pragma once

namespace minios::arch::x86_64 {

inline void enable_interrupts() { asm volatile("sti" : : : "memory"); }

inline void disable_interrupts() { asm volatile("cli" : : : "memory"); }

[[noreturn]] inline void halt_forever() {
    disable_interrupts();
    for (;;) {
        asm volatile("hlt" : : : "memory");
    }
}

} // namespace minios::arch::x86_64
