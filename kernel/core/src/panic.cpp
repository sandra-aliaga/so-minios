#include <minios/arch/x86_64/cpu.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>

namespace minios::core {

[[noreturn]] void panic(const char* message) {
    arch::x86_64::disable_interrupts();
    debug::log(debug::LogLevel::Fatal, message);
    arch::x86_64::halt_forever();
}

void assert_invariant(bool condition, const char* message) {
    if (!condition) {
        panic(message);
    }
}

} // namespace minios::core
