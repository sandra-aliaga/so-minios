#include <minios/process/kernel_task.hpp>

namespace minios::process {

namespace {

constexpr std::uint64_t kStackCanary = 0xadcafeb0adcafeb0ULL;
struct alignas(16) TaskStack {
    std::uint64_t lower[2];
    alignas(16) std::uint8_t bytes[16384];
    std::uint64_t upper[2];
};
// Descriptor interno; nunca se expone directamente al exterior.
struct Descriptor {
    ProcessId id{kInvalidProcessId};
    ProcessState state{ProcessState::New};
    // Número de secuencia del último make_runnable o yield; usado por el planificador.
    std::uint64_t ready_sequence{0};
    bool has_context{false};
    arch::x86_64::KernelContext context;
    KernelTaskStart start{};
    TaskStack stack;
};

// Tabla estática; el kernel no usa heap en esta fase.
Descriptor g_table[kMaxProcesses]{};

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

CreateResult create_kernel_task(KernelTaskStart start, arch::x86_64::ContextEntry bootstrap,
                                arch::x86_64::ContextExit on_exit) {
    if (start.entry == nullptr || bootstrap == nullptr || on_exit == nullptr) {
        return {kInvalidProcessId, ProcessError::InvalidArgument};
    }
    const auto created = create_process();
    if (created.error != ProcessError::None) {
        return created;
    }
    auto& descriptor = *find_descriptor(created.id);
    descriptor.start = start;
    descriptor.stack.lower[0] = descriptor.stack.lower[1] = kStackCanary;
    descriptor.stack.upper[0] = descriptor.stack.upper[1] = kStackCanary;
    if (arch::x86_64::prepare_context(descriptor.context, descriptor.stack.bytes,
                                      sizeof(descriptor.stack.bytes), bootstrap, &descriptor.start,
                                      on_exit) != arch::x86_64::ContextError::None) {
        terminate_process(created.id);
        return {kInvalidProcessId, ProcessError::ContextPreparationFailed};
    }
    descriptor.has_context = true;
    return created;
}

arch::x86_64::KernelContext* kernel_context(ProcessId id) {
    auto* descriptor = find_descriptor(id);
    return descriptor != nullptr && descriptor->has_context ? &descriptor->context : nullptr;
}

bool kernel_stack_intact(ProcessId id) {
    const auto* descriptor = find_descriptor(id);
    if (descriptor == nullptr || !descriptor->has_context) {
        return false;
    }
    const auto& stack = descriptor->stack;
    return stack.lower[0] == kStackCanary && stack.lower[1] == kStackCanary &&
           stack.upper[0] == kStackCanary && stack.upper[1] == kStackCanary;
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
    if (d->has_context && d->state == ProcessState::Running) {
        return ProcessError::InvalidTransition;
    }
    d->has_context = false;
    d->context.stack_pointer = 0;
    d->start = {};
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
