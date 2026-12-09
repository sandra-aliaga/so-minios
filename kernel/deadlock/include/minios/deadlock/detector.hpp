#pragma once

#include <cstddef>
#include <minios/process/process.hpp>
#include <minios/sync/mutex.hpp>
#include <minios/sync/wait_snapshot.hpp>

namespace minios::deadlock {

// Cada thread bloqueado espera un único mutex: el grafo real tiene como máximo un arco y un
// nodo por thread. Los límites se derivan de la tabla de threads, no de valores sueltos.
inline constexpr std::size_t kMaxWaitEdges = process::kMaxThreads;
inline constexpr std::size_t kMaxNodes = process::kMaxThreads;
inline constexpr std::size_t kMaxCycleLength = process::kMaxThreads;

struct DeadlockResult {
    bool detected;
    // true si no se pudo analizar todo el grafo (buffer o tabla de nodos insuficiente).
    // Con detected == false e incomplete == true el resultado NO es concluyente.
    bool incomplete;
    std::size_t cycle_length;
    // Solo válidos si detected: cycle[i] espera cycle_resources[i], que posee
    // cycle[(i + 1) % cycle_length].
    process::ThreadId cycle[kMaxCycleLength];
    sync::MutexId cycle_resources[kMaxCycleLength];
};

// Lógica pura sobre arcos ya capturados. total es la cantidad real de arcos; si es mayor que
// count, el resultado se marca incompleto. Un ciclo encontrado en una parte del grafo sigue
// siendo real porque la instantánea es coherente.
DeadlockResult analyze_wait_graph(const sync::WaitEdge* edges, std::size_t count,
                                  std::size_t total);

// Captura el grafo de espera público de sync y busca un ciclo mediante DFS.
// Solo lectura: no mata threads, no libera mutex ni toma acciones correctivas.
DeadlockResult detect_deadlocks();

} // namespace minios::deadlock
