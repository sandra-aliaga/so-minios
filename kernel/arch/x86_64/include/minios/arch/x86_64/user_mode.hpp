#pragma once
#include <cstdint>
#include <minios/user/syscall_abi.hpp>
namespace minios::arch::x86_64 {
inline constexpr std::uint64_t kUserCodeSelector = 0x33;
inline constexpr std::uint64_t kUserDataSelector = 0x2b;
constexpr bool valid_user_address(std::uint64_t value) {
    return value >= 4096 && value < (1ULL << 47);
}
constexpr bool valid_user_entry(std::uint64_t instruction, std::uint64_t stack_top) {
    return valid_user_address(instruction) && valid_user_address(stack_top) && stack_top % 16 == 0;
}
struct UserCallResult {
    std::uint64_t value;
    bool stop;
};
using UserCallHandler = UserCallResult (*)(const user::CallRequest& request);
enum class UserExitReason { Stopped, Fault, InvalidEntry, Busy };
struct UserRunResult {
    UserExitReason reason;
    std::uint64_t vector, error, address, instruction, code_selector, value;
};
// Estado de entrada por thread. Arquitectura posee el formato; process conserva su vida.
struct UserContext {
    std::uint64_t return_stack = 0;
    std::uint64_t instruction = 0;
    std::uint64_t stack_top = 0;
    std::uint64_t privilege_stack_top = 0;
    UserCallHandler handler = nullptr;
    UserRunResult result{};
    bool active = false;
};
// Exclusivo del coordinador, IF=0: retiene la continuación de cada thread al cambiar.
void select_user_context(UserContext* context);
// El contexto y la pila de privilegios pertenecen al thread y permanecen vivos.
// El coordinador selecciona contexto y CR3 antes de entrar; callback sigue sin bloquear.
UserRunResult run_user(UserContext& context);
// Una CPU, IF=0, GDT/IDT propias instaladas y sin timer/tareas concurrentes.
// El llamador posee los mapeos de código RX y pila RW/NX con U/S de usuario.
// Entrada Assembly sin dirección de retorno; el callback Stop o un fallo vuelve al llamador.
// Usa una pila de privilegios estática de 16 KiB, sin guarda. No implementa procesos B5/B6.
// Callback con IF=0: no esperar, cambiar contexto, habilitar IRQ ni desreferenciar argumentos.
UserRunResult run_user(std::uint64_t instruction, std::uint64_t stack_top, UserCallHandler handler);
} // namespace minios::arch::x86_64
