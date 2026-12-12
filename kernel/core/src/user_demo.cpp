#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/user_mode.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/memory/physical.hpp>

#include "user_demo.hpp"

namespace minios::core {
extern "C" char user_demo_start[], user_demo_end[], user_demo_good[];
extern "C" char user_probe_null[], user_probe_kernel[], user_probe_write[];
extern "C" char user_probe_execute[], user_probe_privileged[], user_probe_ud2[],
    user_probe_bad_stack[];
namespace {
constexpr std::uint64_t kCode = 0x400000;
constexpr std::uint64_t kStack = 0x800000;
constexpr std::uint64_t kStackTop = kStack + 4 * 4096;
unsigned calls;
void require(bool condition) {
    if (!condition) {
        panic("Fallo en demo de entrada a usuario");
    }
}
std::uint64_t allocate_page(std::uint64_t hhdm) {
    const auto page = memory::physical_allocator().allocate();
    require(page.error == memory::PageError::None);
    auto* bytes = reinterpret_cast<std::uint8_t*>(hhdm + page.address);
    for (unsigned i = 0; i < 4096; ++i) {
        bytes[i] = 0;
    }
    return page.address;
}
std::uint64_t entry_address(const char* symbol) {
    return kCode + reinterpret_cast<std::uint64_t>(symbol) -
           reinterpret_cast<std::uint64_t>(user_demo_start);
}
arch::x86_64::UserCallResult test_handler(const user::CallRequest& request) {
    ++calls;
    if (request.number == 0) {
        // Un segundo perfil no puede reutilizar la pila de privilegios activa.
        require(arch::x86_64::run_user(kCode, kStackTop, nullptr).reason ==
                arch::x86_64::UserExitReason::Busy);
        std::uint64_t sum = 0;
        for (const auto argument : request.arguments) {
            sum += argument;
        }
        return {sum, false};
    }
    if (request.number == 1) {
        return {request.arguments[0], true};
    }
    return {static_cast<std::uint64_t>(user::kUnsupportedCall), false};
}
// Fila legible de la tabla de fallos; se imprime solo después de verificar el fallo.
void report_fault(const char* attempt, const char* exception) {
    drivers::serial::write("  ");
    drivers::serial::write(attempt);
    drivers::serial::write(exception);
    drivers::serial::write("\n");
}
void verify_fault(const char* entry, std::uint64_t vector, std::uint64_t error,
                  std::uint64_t address) {
    const auto result = arch::x86_64::run_user(entry_address(entry), kStackTop, test_handler);
    require(result.reason == arch::x86_64::UserExitReason::Fault && result.vector == vector &&
            result.error == error && result.address == address && (result.code_selector & 3) == 3);
}
} // namespace

void prepare_user_demo(arch::x86_64::PageTables& tables, std::uint64_t hhdm) {
    const auto size = reinterpret_cast<std::uintptr_t>(user_demo_end) -
                      reinterpret_cast<std::uintptr_t>(user_demo_start);
    require(size > 0 && size <= 4096);
    const auto code = allocate_page(hhdm);
    auto* destination = reinterpret_cast<std::uint8_t*>(hhdm + code);
    for (std::size_t i = 0; i < size; ++i) {
        destination[i] = static_cast<std::uint8_t>(user_demo_start[i]);
    }
    require(tables.map(kCode, code, {false, true, false, true}));
    for (unsigned i = 0; i < 4; ++i) {
        require(tables.map(kStack + i * 4096, allocate_page(hhdm), {true, false, false, true}));
    }
}

[[noreturn]] void run_user_demo(const arch::x86_64::PageTables& tables) {
    debug::write_section("Demo: modo usuario y protección de memoria");
    drivers::serial::write("  Un programa en CPL 3 llama al kernel con int 0x80 y luego intenta "
                           "7 accesos\n  prohibidos; cada uno debe fallar sin tumbar al "
                           "kernel.\n\n");
    const auto code = tables.translate(kCode);
    require(code.present && code.permissions.user && code.permissions.executable &&
            !code.permissions.writable);
    for (unsigned i = 0; i < 4; ++i) {
        const auto stack = tables.translate(kStack + i * 4096);
        require(stack.present && stack.permissions.user && stack.permissions.writable &&
                !stack.permissions.executable);
    }
    require(!tables.translate(kStack - 4096).present && !tables.translate(kStackTop).present &&
            !tables.translate(0).present &&
            !tables.translate(0xffffffff80000000ULL).permissions.user);
    require(arch::x86_64::run_user(0, kStackTop, test_handler).reason ==
            arch::x86_64::UserExitReason::InvalidEntry);
    require(arch::x86_64::run_user(kCode, kStackTop, nullptr).reason ==
            arch::x86_64::UserExitReason::InvalidEntry);
    const auto returned =
        arch::x86_64::run_user(entry_address(user_demo_good), kStackTop, test_handler);
    require(returned.reason == arch::x86_64::UserExitReason::Stopped && returned.value == 1 &&
            returned.code_selector == arch::x86_64::kUserCodeSelector && calls == 3);
    debug::write_ok("Llamadas int 0x80 desde CPL 3: registros y flags conservados, llamada "
                    "desconocida rechazada");
    drivers::serial::write(
        "MINIOS_USER_CALL_OK cpl=3 registers=ok flags=ok unknown=ok returned=1\n");
    debug::write_subsection("El programa de usuario intenta...         Lo bloquea");
    verify_fault(user_probe_null, 14, 4, 0);
    report_fault("leer la dirección 0 (puntero nulo)        ", "#PF fallo de página");
    verify_fault(user_probe_kernel, 14, 5, 0xffffffff80000000ULL);
    report_fault("leer memoria del kernel                   ", "#PF página solo de supervisor");
    verify_fault(user_probe_write, 14, 7, kCode);
    report_fault("escribir en su código (solo lectura)      ", "#PF protección de escritura");
    verify_fault(user_probe_execute, 14, 21, kStackTop - 16);
    report_fault("ejecutar código en su pila                ", "#PF bit NX (no ejecutable)");
    verify_fault(user_probe_privileged, 13, 0, 0);
    report_fault("ejecutar una instrucción privilegiada     ", "#GP protección general");
    verify_fault(user_probe_ud2, 6, 0, 0);
    report_fault("ejecutar ud2 (instrucción inválida)       ", "#UD código de operación inválido");
    verify_fault(user_probe_bad_stack, 13, 0, 0);
    report_fault("usar una pila inválida                    ", "#GP protección general");
    require(calls == 3);
    drivers::serial::write("\n");
    debug::write_ok("Los 7 fallos se atraparon en modo usuario y el kernel sigue vivo");
    drivers::serial::write("\n");
    drivers::serial::write("MINIOS_USER_FAULT_OK null=ok supervisor=ok readonly=ok nx=ok "
                           "privileged=ok ud2=ok bad_stack=ok kernel_alive=1\n");
    arch::x86_64::halt_forever();
}
} // namespace minios::core
