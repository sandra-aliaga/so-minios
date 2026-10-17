#include <minios/process/process.hpp>

namespace minios::process {

namespace {

// Descriptor interno; nunca se expone directamente al exterior.
struct Descriptor {
    ProcessId id{kInvalidProcessId};
    ProcessState state{ProcessState::New};
    // Número de secuencia del último make_runnable o yield; usado por el planificador.
    std::uint64_t ready_sequence{0};
};

// Tabla estática; el kernel no usa heap en esta fase.
Descriptor g_table[kMaxProcesses];

// Contador monotónico: los IDs nunca se reutilizan.
ProcessId g_next_id{1};

// Secuencia global de eventos de activación; incrementa en cada make_runnable/yield.
std::uint64_t g_sequence{0};

ProcessMetrics g_metrics{};

// ---- utilidades internas ----

Descriptor* find_descriptor(ProcessId id) {
    if (id == kInvalidProcessId)
        return nullptr;
    for (auto& d : g_table) {
        if (d.id == id)
            return &d;
    }
    return nullptr;
}

Descriptor* find_empty_slot() {
    for (auto& d : g_table) {
        if (d.id == kInvalidProcessId)
            return &d;
    }
    return nullptr;
}

void dec_metric(ProcessState s) {
    switch (s) {
    case ProcessState::Runnable:
        if (g_metrics.runnable_count > 0)
            --g_metrics.runnable_count;
        break;
    case ProcessState::Running:
        if (g_metrics.running_count > 0)
            --g_metrics.running_count;
        break;
    case ProcessState::Blocked:
        if (g_metrics.blocked_count > 0)
            --g_metrics.blocked_count;
        break;
    default:
        break;
    }
}

void inc_metric(ProcessState s) {
    switch (s) {
    case ProcessState::Runnable:
        ++g_metrics.runnable_count;
        break;
    case ProcessState::Running:
        ++g_metrics.running_count;
        break;
    case ProcessState::Blocked:
        ++g_metrics.blocked_count;
        break;
    default:
        break;
    }
}

} // namespace

// ---- API pública ----

CreateResult create_process() {
    auto* slot = find_empty_slot();
    if (!slot)
        return {kInvalidProcessId, ProcessError::TableFull};
    slot->id = g_next_id++;
    slot->state = ProcessState::New;
    slot->ready_sequence = 0;
    return {slot->id, ProcessError::None};
}

ProcessError make_runnable(ProcessId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->state != ProcessState::New && d->state != ProcessState::Blocked)
        return ProcessError::InvalidTransition;
    dec_metric(d->state);
    d->state = ProcessState::Runnable;
    d->ready_sequence = ++g_sequence;
    inc_metric(ProcessState::Runnable);
    return ProcessError::None;
}

ProcessError start_running(ProcessId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->state != ProcessState::Runnable)
        return ProcessError::InvalidTransition;
    dec_metric(ProcessState::Runnable);
    d->state = ProcessState::Running;
    inc_metric(ProcessState::Running);
    return ProcessError::None;
}

ProcessError yield_process(ProcessId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->state != ProcessState::Running)
        return ProcessError::InvalidTransition;
    dec_metric(ProcessState::Running);
    d->state = ProcessState::Runnable;
    d->ready_sequence = ++g_sequence;
    inc_metric(ProcessState::Runnable);
    return ProcessError::None;
}

ProcessError block_process(ProcessId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->state != ProcessState::Running)
        return ProcessError::InvalidTransition;
    dec_metric(ProcessState::Running);
    d->state = ProcessState::Blocked;
    inc_metric(ProcessState::Blocked);
    return ProcessError::None;
}

ProcessError terminate_process(ProcessId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    // Terminated ya no tiene ranura (se libera inmediatamente al terminar).
    dec_metric(d->state);
    d->id = kInvalidProcessId;
    d->state = ProcessState::New;
    d->ready_sequence = 0;
    return ProcessError::None;
}

SnapshotResult get_snapshot(ProcessId id) {
    const auto* d = find_descriptor(id);
    if (!d)
        return {{kInvalidProcessId, ProcessState::New}, ProcessError::InvalidId};
    return {{d->id, d->state}, ProcessError::None};
}

std::size_t get_runnable_entries(RunnableEntry* buffer, std::size_t capacity) {
    if (!buffer || capacity == 0)
        return 0;
    std::size_t count = 0;
    for (const auto& d : g_table) {
        if (count >= capacity)
            break;
        if (d.id != kInvalidProcessId && d.state == ProcessState::Runnable)
            buffer[count++] = {d.id, d.ready_sequence};
    }
    return count;
}

ProcessMetrics get_metrics() { return g_metrics; }

} // namespace minios::process
