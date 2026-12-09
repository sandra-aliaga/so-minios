#include "round_robin.hpp"

#include <minios/process/thread.hpp>

namespace minios::scheduler {

namespace {

// Selecciona el candidato con menor ready_sequence (el más antiguo en la cola ejecutable).
// Si hay empate de secuencia (no debería ocurrir), gana el primero en el array.
// Función pura: no modifica estado, no asigna memoria, no accede a hardware.
process::ThreadId rr_select(const SelectionContext& ctx) {
    if (ctx.candidate_count == 0)
        return process::kInvalidThreadId;
    const RunnableThread* chosen = &ctx.candidates[0];
    for (std::size_t i = 1; i < ctx.candidate_count; ++i) {
        if (ctx.candidates[i].ready_sequence < chosen->ready_sequence)
            chosen = &ctx.candidates[i];
    }
    return chosen->id;
}

const SchedulerPolicy kRoundRobinPolicy{
    PolicyId::RoundRobin,
    "round_robin",
    rr_select,
    true,
};

} // namespace

const SchedulerPolicy& round_robin_policy() { return kRoundRobinPolicy; }

} // namespace minios::scheduler
