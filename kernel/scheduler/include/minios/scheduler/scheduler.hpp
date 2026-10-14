#pragma once

#include <minios/process/process.hpp>
#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::scheduler {

enum class PolicyChangeResult { Applied, Unsupported, Busy };

// Selecciona el siguiente proceso ejecutable según la política activa y lo pone en Running.
// Devuelve kInvalidProcessId si no hay candidatos. El llamador debe asegurarse de que
// ningún proceso esté en Running antes de llamar (ceder con process::yield_process primero).
process::ProcessId schedule();

// Un cambio soportado se aplica al planificar; el llamador no puede modificar colas.
PolicyChangeResult set_policy(PolicyId policy);

} // namespace minios::scheduler
