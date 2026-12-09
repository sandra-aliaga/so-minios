#pragma once

#include <minios/process/thread.hpp>
#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::scheduler {

enum class PolicyChangeResult { Applied, Unsupported, Busy };

// Selecciona el siguiente proceso ejecutable según la política activa y lo pone en Running.
// Devuelve kInvalidThreadId si no hay candidatos. El llamador debe asegurarse de que
// ningún proceso esté en Running antes de llamar (ceder con process::yield_thread primero).
// En esta fase todas las operaciones requieren una CPU con IF=0.
process::ThreadId schedule();

// Un cambio soportado se aplica antes de la siguiente selección; no modifica colas.
PolicyChangeResult set_policy(PolicyId policy);

// Indica si la política activa solicita preempción por quantum en el coordinador.
bool active_policy_preempts();

// Fija la semilla del generador determinista de Lottery; 0 restaura la semilla por defecto.
void set_random_seed(std::uint64_t seed);

// Reinicia los contadores acumulados del mecanismo conservando la política activa.
void reset_metrics();

} // namespace minios::scheduler
