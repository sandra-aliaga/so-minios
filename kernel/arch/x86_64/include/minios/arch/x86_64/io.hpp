#pragma once

#include <cstdint>

namespace minios::arch::x86_64 {

inline std::uint8_t read_port8(std::uint16_t port) {
    std::uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port) : "memory");
    return value;
}

inline void write_port8(std::uint16_t port, std::uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port) : "memory");
}

} // namespace minios::arch::x86_64
