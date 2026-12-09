#include "fcfs.hpp"

#include <minios/process/thread.hpp>

namespace minios::scheduler {

namespace {

// Selecciona el candidato con menor ready_sequence: el que llegó primero.
// FCFS no rota: el thread seleccionado debe correr hasta bloquearse o terminar;
// si cede voluntariamente vuelve con nueva secuencia y pierde su turno prioritario.
// Función pura: sin estado, sin memoria dinámica, sin acceso a hardware.
process::ThreadId fcfs_select(const SelectionContext& ctx) {
    if (ctx.candidate_count == 0)
        return process::kInvalidThreadId;
    const RunnableThread* chosen = &ctx.candidates[0];
    for (std::size_t i = 1; i < ctx.candidate_count; ++i) {
        if (ctx.candidates[i].ready_sequence < chosen->ready_sequence)
            chosen = &ctx.candidates[i];
    }
    return chosen->id;
}

const SchedulerPolicy kFcfsPolicy{
    PolicyId::Fcfs,
    "fcfs",
    fcfs_select,
    false,
};

} // namespace

const SchedulerPolicy& fcfs_policy() { return kFcfsPolicy; }

} // namespace minios::scheduler
