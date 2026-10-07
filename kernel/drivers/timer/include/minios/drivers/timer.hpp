#pragma once
#include <cstdint>
namespace minios::drivers::timer {
using TickSink = void (*)(std::uint64_t tick);
struct Snapshot {
    std::uint64_t ticks;
    std::uint32_t frequency;
    bool running;
};
// Una CPU, IF=0 e IRQ ya inicializadas. Frecuencia solicitada aproximada por divisor PIT.
// Callback en IRQ con IF=0: no bloquear, imprimir, asignar ni habilitar interrupciones.
bool initialize(std::uint32_t frequency, TickSink sink);
Snapshot snapshot();
void stop();
} // namespace minios::drivers::timer
