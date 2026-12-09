#include "lottery.hpp"

#include <minios/process/thread.hpp>

namespace minios::scheduler {

namespace {

// Sortea al ganador usando random_value como número de ticket ganador.
// Cada candidato posee 'tickets' boletos; el que contiene el número ganador ejecuta.
// Con tickets iguales la probabilidad es uniforme; tickets mayores dan más prioridad.
// Función pura: sin estado, sin memoria dinámica, sin acceso a hardware.
process::ThreadId lottery_select(const SelectionContext& ctx) {
    if (ctx.candidate_count == 0)
        return process::kInvalidThreadId;

    // Sumar el total de tickets disponibles.
    std::uint64_t total = 0;
    for (std::size_t i = 0; i < ctx.candidate_count; ++i)
        total += ctx.candidates[i].tickets;

    if (total == 0)
        return ctx.candidates[0].id;

    // El número ganador es random_value módulo total.
    std::uint64_t winning = ctx.random_value % total;
    for (std::size_t i = 0; i < ctx.candidate_count; ++i) {
        if (winning < ctx.candidates[i].tickets)
            return ctx.candidates[i].id;
        winning -= ctx.candidates[i].tickets;
    }

    // No debería llegar aquí; devolver el último como fallback.
    return ctx.candidates[ctx.candidate_count - 1].id;
}

const SchedulerPolicy kLotteryPolicy{
    PolicyId::Lottery,
    "lottery",
    lottery_select,
    true,
};

} // namespace

const SchedulerPolicy& lottery_policy() { return kLotteryPolicy; }

} // namespace minios::scheduler
