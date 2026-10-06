#pragma once

#include <cstddef>
#include <cstdint>
#include <minios/process/process.hpp>

namespace minios::scheduler {

enum class PolicyId : std::uint8_t { Fcfs, RoundRobin, Lottery };

// Vista inmutable para seleccionar candidatos; no expone el PCB ni una cola mutable.
struct RunnableProcess {
    process::ProcessId id;
    std::uint64_t ready_sequence;
    std::uint32_t tickets;
};

struct SelectionContext {
    const RunnableProcess* candidates;
    std::size_t candidate_count;
    std::uint64_t random_value;
};

// No puede esperar, asignar memoria, modificar procesos ni acceder al hardware.
// Devuelve kInvalidProcessId si no hay candidatos; en otro caso, un ID de candidates.
using SelectNext = process::ProcessId (*)(const SelectionContext& context);

struct SchedulerPolicy {
    PolicyId id;
    const char* name;
    SelectNext select_next;
};

} // namespace minios::scheduler
