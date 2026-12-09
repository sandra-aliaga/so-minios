#pragma once

#include <cstddef>
#include <minios/process/process.hpp>
#include <minios/sync/mutex.hpp>

namespace minios::sync {

// Un arco del grafo de espera: waiter está bloqueado en la cola de resource, que posee holder.
struct WaitEdge {
    process::ThreadId waiter;
    process::ThreadId holder;
    MutexId resource;
};

// Resultado de una instantánea del grafo de espera.
// written: arcos copiados en el buffer. total: arcos reales en el momento de la captura.
// Si total > written, la instantánea está incompleta (el buffer no alcanzó) y quien la use
// no debe concluir que no hay ciclo.
struct WaitSnapshot {
    std::size_t written;
    std::size_t total;
};

// Copia los arcos reales del grafo de espera actual con IF desactivado (coherente en una
// CPU). No expone las colas internas: solo pares {waiter, holder, resource}.
// buffer puede ser nullptr si capacity es 0; total sigue contando todos los arcos.
WaitSnapshot get_wait_edges(WaitEdge* buffer, std::size_t capacity);

} // namespace minios::sync
