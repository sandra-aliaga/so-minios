#include <cstdint>
#include <minios/deadlock/detector.hpp>
#include <minios/sync/wait_snapshot.hpp>

namespace minios::deadlock {

namespace {

inline constexpr std::size_t kNotFound = kMaxNodes;

// Busca tid en nodes; devuelve su índice o kNotFound.
std::size_t find_node(const process::ThreadId* nodes, std::size_t count, process::ThreadId tid) {
    for (std::size_t i = 0; i < count; ++i) {
        if (nodes[i] == tid) {
            return i;
        }
    }
    return kNotFound;
}

// Agrega tid si no existe; devuelve su índice o kNotFound si la tabla está llena.
std::size_t add_node(process::ThreadId* nodes, std::size_t& count, process::ThreadId tid) {
    const auto idx = find_node(nodes, count, tid);
    if (idx != kNotFound || count >= kMaxNodes) {
        return idx;
    }
    nodes[count] = tid;
    return count++;
}

} // namespace

DeadlockResult analyze_wait_graph(const sync::WaitEdge* edges, std::size_t count,
                                  std::size_t total) {
    DeadlockResult result{};
    const std::size_t effective_count = edges == nullptr ? 0 : count;
    result.incomplete = total > effective_count || (edges == nullptr && count > 0);

    // Paso 1: compactar nodos y traducir cada arco a índices (from espera a to).
    process::ThreadId nodes[kMaxNodes]{};
    std::size_t node_count = 0;
    std::size_t from[kMaxWaitEdges]{};
    std::size_t to[kMaxWaitEdges]{};
    std::size_t source[kMaxWaitEdges]{}; // índice del arco original, para leer su mutex
    std::size_t edge_count = 0;
    for (std::size_t i = 0; i < effective_count; ++i) {
        const auto& edge = edges[i];
        if (edge.waiter == process::kInvalidThreadId || edge.holder == process::kInvalidThreadId) {
            continue;
        }
        const auto w = add_node(nodes, node_count, edge.waiter);
        const auto h = add_node(nodes, node_count, edge.holder);
        if (w == kNotFound || h == kNotFound || edge_count >= kMaxWaitEdges) {
            result.incomplete = true; // arco que no cupo: no se puede descartar un ciclo
            continue;
        }
        from[edge_count] = w;
        to[edge_count] = h;
        source[edge_count] = i;
        ++edge_count;
    }

    // Paso 2: DFS iterativo. color: 0 sin visitar, 1 en la pila activa, 2 terminado.
    // via[n] es el arco por el que n bajó a su hijo actual en la pila.
    std::uint8_t color[kMaxNodes]{};
    std::size_t stack[kMaxNodes]{};
    std::size_t via[kMaxNodes]{};
    for (std::size_t start = 0; start < node_count; ++start) {
        if (color[start] != 0) {
            continue;
        }
        std::size_t top = 0;
        stack[top++] = start;
        color[start] = 1;
        while (top > 0) {
            const std::size_t curr = stack[top - 1];
            bool pushed = false;
            for (std::size_t e = 0; e < edge_count; ++e) {
                if (from[e] != curr || color[to[e]] == 2) {
                    continue;
                }
                via[curr] = e;
                if (color[to[e]] == 1) {
                    // Arco hacia la pila activa: ciclo desde to[e] hasta curr.
                    std::size_t first = 0;
                    while (stack[first] != to[e]) {
                        ++first;
                    }
                    result.detected = true;
                    for (std::size_t s = first; s < top; ++s) {
                        const auto n = stack[s];
                        const auto i = result.cycle_length++;
                        result.cycle[i] = nodes[n];
                        result.cycle_resources[i] = edges[source[via[n]]].resource;
                    }
                    return result;
                }
                color[to[e]] = 1;
                stack[top++] = to[e];
                pushed = true;
                break;
            }
            if (!pushed) {
                color[curr] = 2;
                --top;
            }
        }
    }
    return result;
}

DeadlockResult detect_deadlocks() {
    sync::WaitEdge edges[kMaxWaitEdges]{};
    const auto snapshot = sync::get_wait_edges(edges, kMaxWaitEdges);
    return analyze_wait_graph(edges, snapshot.written, snapshot.total);
}

} // namespace minios::deadlock
