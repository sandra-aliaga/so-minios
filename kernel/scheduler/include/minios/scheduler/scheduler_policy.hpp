#pragma once

#include <cstddef>
#include <cstdint>
#include <minios/process/thread.hpp>

namespace minios::scheduler {

enum class PolicyId : std::uint8_t { Fcfs, RoundRobin, Lottery };

// Vista inmutable para seleccionar candidatos; no expone el PCB ni una cola mutable.
struct RunnableThread {
    process::ThreadId id;
    std::uint64_t ready_sequence;
    std::uint32_t tickets;
};

struct SelectionContext {
    const RunnableThread* candidates;
    std::size_t candidate_count;
    std::uint64_t random_value;
};

// No puede esperar, asignar memoria, modificar procesos ni acceder al hardware.
// Devuelve kInvalidThreadId si no hay candidatos; en otro caso, un ID de candidates.
using SelectNext = process::ThreadId (*)(const SelectionContext& context);

struct SchedulerPolicy {
    PolicyId id;
    const char* name;
    SelectNext select_next;
    // true si la política expira quantum por timer; false en políticas no preemptivas (FCFS).
    bool preempts_on_quantum;
};

} // namespace minios::scheduler
