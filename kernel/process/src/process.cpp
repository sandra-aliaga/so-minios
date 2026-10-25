#include "process_owner.hpp"
#include <minios/process/kernel_task.hpp>

namespace minios::process {

namespace {
void user_placeholder(void*) {}

constexpr std::uint64_t kStackCanary = 0xadcafeb0adcafeb0ULL;
struct alignas(16) TaskStack {
    std::uint64_t lower[2];
    alignas(16) std::uint8_t bytes[16384];
    std::uint64_t upper[2];
};
// Descriptor interno; nunca se expone directamente al exterior.
struct Descriptor {
    ThreadId id{kInvalidThreadId};
    ProcessId owner{};
    bool user = false;
    arch::x86_64::UserContext user_context;
    TaskStack privilege_stack;
    ThreadState state{ThreadState::New};
    // Número de secuencia del último make_runnable o yield; usado por el planificador.
    std::uint64_t ready_sequence{0};
    bool has_context{false};
    arch::x86_64::KernelContext context;
    KernelTaskStart start{};
    TaskStack stack;
};

// Tabla estática; el kernel no usa heap en esta fase.
Descriptor g_table[kMaxThreads]{};

// Contador monotónico: los IDs nunca se reutilizan.
std::uint64_t g_next_id = 1;

// Secuencia global de eventos de activación; incrementa en cada make_runnable/yield.
std::uint64_t g_sequence{0};

ThreadMetrics g_metrics{};

Descriptor* find_descriptor(ThreadId id) {
    if (id == kInvalidThreadId)
        return nullptr;
    for (auto& d : g_table) {
        if (d.id == id)
            return &d;
    }
    return nullptr;
}

Descriptor* find_empty_slot() {
    for (auto& d : g_table) {
        if (d.id == kInvalidThreadId)
            return &d;
    }
    return nullptr;
}

void dec_metric(ThreadState s) {
    switch (s) {
    case ThreadState::Runnable:
        if (g_metrics.runnable_count > 0)
            --g_metrics.runnable_count;
        break;
    case ThreadState::Running:
        if (g_metrics.running_count > 0)
            --g_metrics.running_count;
        break;
    case ThreadState::Blocked:
        if (g_metrics.blocked_count > 0)
            --g_metrics.blocked_count;
        break;
    default:
        break;
    }
}

void inc_metric(ThreadState s) {
    switch (s) {
    case ThreadState::Runnable:
        ++g_metrics.runnable_count;
        break;
    case ThreadState::Running:
        ++g_metrics.running_count;
        break;
    case ThreadState::Blocked:
        ++g_metrics.blocked_count;
        break;
    default:
        break;
    }
}

} // namespace

ThreadCreateResult create_thread(ProcessId owner) {
    if (get_process_snapshot(owner).error != ProcessError::None) {
        return {{}, ProcessError::InvalidId};
    }
    auto* slot = find_empty_slot();
    if (!slot)
        return {kInvalidThreadId, ProcessError::TableFull};
    if (g_next_id == 0) {
        return {{}, ProcessError::IdentifierExhausted};
    }
    slot->id = ThreadId{g_next_id++};
    slot->owner = owner;
    add_thread_reference(owner);
    slot->state = ThreadState::New;
    slot->ready_sequence = 0;
    return {slot->id, ProcessError::None};
}

ThreadCreateResult create_kernel_task(ProcessId owner, KernelTaskStart start,
                                      arch::x86_64::ContextEntry bootstrap,
                                      arch::x86_64::ContextExit on_exit) {
    if (start.entry == nullptr || bootstrap == nullptr || on_exit == nullptr) {
        return {kInvalidThreadId, ProcessError::InvalidArgument};
    }
    const auto created = create_thread(owner);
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
        terminate_thread(created.id);
        return {kInvalidThreadId, ProcessError::ContextPreparationFailed};
    }
    descriptor.has_context = true;
    return created;
}

ThreadCreateResult create_user_thread(ProcessId owner, std::uint64_t entry_offset,
                                      arch::x86_64::UserCallHandler handler,
                                      arch::x86_64::ContextEntry bootstrap,
                                      arch::x86_64::ContextExit on_exit) {
    if (get_process_snapshot(owner).error != ProcessError::None) {
        return {{}, ProcessError::InvalidId};
    }
    const auto resources = next_user_resources(owner, entry_offset);
    if (handler == nullptr || resources.stack_top == 0) {
        return {{}, ProcessError::InvalidArgument};
    }
    const auto result = create_kernel_task(owner, {user_placeholder, nullptr}, bootstrap, on_exit);
    if (result.error != ProcessError::None) {
        return result;
    }
    auto& descriptor = *find_descriptor(result.id);
    descriptor.user = true;
    descriptor.privilege_stack.lower[0] = descriptor.privilege_stack.lower[1] = kStackCanary;
    descriptor.privilege_stack.upper[0] = descriptor.privilege_stack.upper[1] = kStackCanary;
    descriptor.user_context.instruction = resources.entry;
    descriptor.user_context.stack_top = resources.stack_top;
    descriptor.user_context.handler = handler;
    descriptor.user_context.privilege_stack_top = reinterpret_cast<std::uint64_t>(
        descriptor.privilege_stack.bytes + sizeof(descriptor.privilege_stack.bytes));
    commit_user_slot(owner);
    return result;
}
arch::x86_64::UserContext* user_context(ThreadId id) {
    auto* descriptor = find_descriptor(id);
    return descriptor != nullptr && descriptor->user ? &descriptor->user_context : nullptr;
}
std::uint64_t thread_page_root(ThreadId id) {
    const auto* descriptor = find_descriptor(id);
    return descriptor == nullptr ? 0 : get_process_snapshot(descriptor->owner).snapshot.page_root;
}

arch::x86_64::KernelContext* kernel_context(ThreadId id) {
    auto* descriptor = find_descriptor(id);
    return descriptor != nullptr && descriptor->has_context ? &descriptor->context : nullptr;
}

bool kernel_stack_intact(ThreadId id) {
    const auto* descriptor = find_descriptor(id);
    if (descriptor == nullptr || !descriptor->has_context) {
        return false;
    }
    if (descriptor->user) {
        const auto& stack = descriptor->privilege_stack;
        if (stack.lower[0] != kStackCanary || stack.lower[1] != kStackCanary ||
            stack.upper[0] != kStackCanary || stack.upper[1] != kStackCanary) {
            return false;
        }
    }
    const auto& stack = descriptor->stack;
    return stack.lower[0] == kStackCanary && stack.lower[1] == kStackCanary &&
           stack.upper[0] == kStackCanary && stack.upper[1] == kStackCanary;
}

ProcessError make_runnable(ThreadId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->state != ThreadState::New && d->state != ThreadState::Blocked)
        return ProcessError::InvalidTransition;
    dec_metric(d->state);
    d->state = ThreadState::Runnable;
    d->ready_sequence = ++g_sequence;
    inc_metric(ThreadState::Runnable);
    return ProcessError::None;
}

ProcessError start_running(ThreadId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->state != ThreadState::Runnable)
        return ProcessError::InvalidTransition;
    dec_metric(ThreadState::Runnable);
    d->state = ThreadState::Running;
    inc_metric(ThreadState::Running);
    return ProcessError::None;
}

ProcessError yield_thread(ThreadId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->state != ThreadState::Running)
        return ProcessError::InvalidTransition;
    dec_metric(ThreadState::Running);
    d->state = ThreadState::Runnable;
    d->ready_sequence = ++g_sequence;
    inc_metric(ThreadState::Runnable);
    return ProcessError::None;
}

ProcessError block_thread(ThreadId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->state != ThreadState::Running)
        return ProcessError::InvalidTransition;
    dec_metric(ThreadState::Running);
    d->state = ThreadState::Blocked;
    inc_metric(ThreadState::Blocked);
    return ProcessError::None;
}

ProcessError terminate_thread(ThreadId id) {
    auto* d = find_descriptor(id);
    if (!d)
        return ProcessError::InvalidId;
    if (d->has_context && d->state == ThreadState::Running) {
        return ProcessError::InvalidTransition;
    }
    remove_thread_reference(d->owner);
    d->user = false;
    d->user_context = {};
    d->has_context = false;
    d->context.stack_pointer = 0;
    d->start = {};
    // Terminated ya no tiene ranura (se libera inmediatamente al terminar).
    dec_metric(d->state);
    d->id = kInvalidThreadId;
    d->state = ThreadState::New;
    d->ready_sequence = 0;
    return ProcessError::None;
}

SnapshotResult get_snapshot(ThreadId id) {
    const auto* d = find_descriptor(id);
    if (!d)
        return {{kInvalidThreadId, ThreadState::New, {}}, ProcessError::InvalidId};
    return {{d->id, d->state, d->owner}, ProcessError::None};
}

std::size_t get_runnable_entries(RunnableEntry* buffer, std::size_t capacity) {
    if (!buffer || capacity == 0)
        return 0;
    std::size_t count = 0;
    for (const auto& d : g_table) {
        if (count >= capacity)
            break;
        if (d.id != kInvalidThreadId && d.state == ThreadState::Runnable)
            buffer[count++] = {d.id, d.ready_sequence};
    }
    return count;
}

ThreadMetrics get_metrics() { return g_metrics; }

} // namespace minios::process
