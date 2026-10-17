#pragma once

#include <cstddef>
#include <cstdint>

namespace minios::arch::x86_64 {

// Metadato prestado; no posee la pila ni un descriptor de proceso.
struct KernelContext {
    std::uintptr_t stack_pointer = 0;
};

using ContextEntry = void (*)(void* argument);
using ContextExit = void (*)(void* argument);
inline constexpr std::size_t kContextStackAlignment = 16;
inline constexpr std::size_t kMinimumContextStackBytes = 4096;

enum class ContextError { None, InvalidArgument, InvalidAlignment, StackTooSmall, AddressOverflow };

// Contexto nuevo, fuera de la pila prestada; entrada y salida no nulas. No asigna ni espera.
// El dueño garantiza capacidad para las llamadas de entry; el mínimo no evita desbordamientos.
// Un error deja stack_pointer=0. on_exit recibe el mismo argumento y no debe retornar.
ContextError prepare_context(KernelContext& context, void* stack, std::size_t stack_bytes,
                             ContextEntry entry, void* argument, ContextExit on_exit);

// Una CPU, IF=0, DF=0 y sin bloqueos poseídos. Pilas vivas, separadas y contextos distintos.
// incoming debe estar preparado o suspendido; outgoing guarda la continuación del llamador.
// Conserva rbx/rbp/r12-r15 y RSP; no restaura IF ni flags aritméticos. No usar desde IRQ.
extern "C" void switch_context(KernelContext& outgoing, const KernelContext& incoming);

static_assert(sizeof(KernelContext) == sizeof(std::uintptr_t));
static_assert(offsetof(KernelContext, stack_pointer) == 0);

} // namespace minios::arch::x86_64
