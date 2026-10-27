#include "process_owner.hpp"
namespace minios::process {
namespace {
struct Process {
    ProcessId id{};
    std::uint64_t threads = 0;
    std::uint64_t references = 0;
    bool user = false;
    std::size_t next_slot = 0;
    std::size_t code_bytes = 0;
    memory::UserAddressSpace space;
};
Process table[kMaxProcesses]{};
std::uint64_t next_id = 1;
Process* find(ProcessId id) {
    if (id == kInvalidProcessId) {
        return nullptr;
    }
    for (auto& process : table) {
        if (process.id == id) {
            return &process;
        }
    }
    return nullptr;
}
} // namespace
CreateResult create_process() {
    if (next_id == 0) {
        return {{}, ProcessError::IdentifierExhausted};
    }
    for (auto& process : table) {
        if (process.id == kInvalidProcessId) {
            process.id = ProcessId{next_id++};
            return {process.id, ProcessError::None};
        }
    }
    return {{}, ProcessError::TableFull};
}
CreateResult create_user_process(memory::UserMemory provider, memory::UserImage image) {
    const auto created = create_process();
    if (created.error != ProcessError::None) {
        return created;
    }
    auto& process = *find(created.id);
    if (!process.space.initialize(provider, image)) {
        process.id = {};
        return {{}, ProcessError::MemoryFailure};
    }
    process.user = true;
    process.code_bytes = image.code_bytes;
    return created;
}
ProcessError terminate_process(ProcessId id) {
    auto* process = find(id);
    if (process == nullptr) {
        return ProcessError::InvalidId;
    }
    if (process->threads != 0 || process->references != 0) {
        return ProcessError::Busy;
    }
    if (!process->space.discard()) {
        return ProcessError::Busy;
    }
    process->id = {};
    process->user = false;
    process->next_slot = 0;
    process->code_bytes = 0;
    return ProcessError::None;
}
ProcessError retain_process(ProcessId id) {
    auto* process = find(id);
    if (process == nullptr) {
        return ProcessError::InvalidId;
    }
    if (process->references == UINT64_MAX) {
        return ProcessError::Busy;
    }
    ++process->references;
    return ProcessError::None;
}
ProcessError release_process(ProcessId id) {
    auto* process = find(id);
    if (process == nullptr) {
        return ProcessError::InvalidId;
    }
    if (process->references == 0) {
        return ProcessError::InvalidTransition;
    }
    --process->references;
    return ProcessError::None;
}
ProcessSnapshotResult get_process_snapshot(ProcessId id) {
    const auto* process = find(id);
    if (process == nullptr) {
        return {{}, ProcessError::InvalidId};
    }
    return {{id, process->threads, process->references, process->user, process->space.root()},
            ProcessError::None};
}
ProcessMetrics get_process_metrics() {
    ProcessMetrics metrics{};
    for (const auto& process : table) {
        if (process.id != kInvalidProcessId) {
            ++metrics.process_count;
            metrics.thread_count += process.threads;
        }
    }
    return metrics;
}
arch::x86_64::PageTranslation user_mapping(ProcessId id, std::uint64_t address) {
    const auto* process = find(id);
    return process != nullptr && process->user ? process->space.translate(address)
                                               : arch::x86_64::PageTranslation{};
}
void add_thread_reference(ProcessId id) { ++find(id)->threads; }
void remove_thread_reference(ProcessId id) { --find(id)->threads; }
UserThreadResources next_user_resources(ProcessId id, std::uint64_t offset) {
    const auto* process = find(id);
    if (process == nullptr || !process->user || offset >= process->code_bytes) {
        return {};
    }
    const auto stack = process->space.stack_top(process->next_slot);
    return stack == 0 ? UserThreadResources{}
                      : UserThreadResources{memory::kUserCode + offset, stack};
}
void commit_user_slot(ProcessId id) { ++find(id)->next_slot; }
bool validate_user_buffer(ProcessId id, std::uint64_t address, std::size_t bytes, bool writable) {
    const auto* process = find(id);
    return process != nullptr && process->user &&
           process->space.validate_buffer(address, bytes, writable);
}
bool copy_from_user(ProcessId id, void* destination, std::uint64_t address, std::size_t bytes) {
    const auto* process = find(id);
    return process != nullptr && process->user &&
           process->space.copy_from(destination, address, bytes);
}
bool copy_to_user(ProcessId id, std::uint64_t address, const void* source, std::size_t bytes) {
    const auto* process = find(id);
    return process != nullptr && process->user && process->space.copy_to(address, source, bytes);
}
} // namespace minios::process
