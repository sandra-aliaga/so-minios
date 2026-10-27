#pragma once
#include <cstddef>
#include <cstdint>
#include <minios/arch/x86_64/user_mode.hpp>
#include <minios/drivers/serial.hpp>
namespace minios::syscall {
struct Console {
    void* context;
    drivers::serial::Transfer (*read)(void*, std::uint8_t*, std::size_t);
    drivers::serial::Transfer (*write)(void*, const std::uint8_t*, std::size_t);
};
// Una CPU, IF=0, antes de publicar threads. Inicializa una sola vez y reinicia contadores.
// Callbacks síncronos acotados; no retienen el buffer, esperan ni cambian contexto.
bool initialize(Console console);
// Handler A4/B5: resuelve el thread actual, valida argumentos y usa APIs responsables.
// Solo Exit válido solicita Stop; el resto retorna con IF aún deshabilitado.
arch::x86_64::UserCallResult dispatch(const user::CallRequest& request);
} // namespace minios::syscall
