#pragma once

#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::scheduler {

enum class PolicyChangeResult { Applied, Unsupported, Busy };

// Un cambio soportado se aplica al planificar; el llamador no puede modificar colas.
// Definir precondiciones de ciclo de vida y bloqueos antes de implementar.
PolicyChangeResult set_policy(PolicyId policy);

} // namespace minios::scheduler
