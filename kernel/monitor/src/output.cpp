#include <minios/monitor/snapshot.hpp>

namespace minios::monitor {
namespace {
class Line {
  public:
    explicit Line(const char* kind) { append(kind); }
    void append(const char* text) {
        for (; *text != '\0'; ++text) {
            if (size_ + 1 >= sizeof(buffer_)) {
                valid_ = false;
                return;
            }
            buffer_[size_++] = *text;
        }
        buffer_[size_] = '\0';
    }
    void number(const char* key, std::uint64_t value) {
        append(key);
        char digits[21];
        unsigned position = 20;
        digits[position] = '\0';
        do {
            digits[--position] = static_cast<char>('0' + value % 10);
            value /= 10;
        } while (value != 0);
        append(digits + position);
    }
    bool send(OutputSink sink) {
        append("\n");
        return valid_ && sink.write(sink.context, buffer_);
    }

  private:
    char buffer_[384]{};
    std::size_t size_ = 0;
    bool valid_ = true;
};
bool valid_phase(const char* phase) {
    if (phase == nullptr || *phase == '\0') {
        return false;
    }
    for (unsigned i = 0; i <= 24; ++i) {
        const auto c = phase[i];
        if (c == '\0') {
            return true;
        }
        if (i == 24 || !((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                         (c >= '0' && c <= '9') || c == '_')) {
            return false;
        }
    }
    return false;
}
const char* state_name(process::ThreadState state) {
    switch (state) {
    case process::ThreadState::New:
        return "New";
    case process::ThreadState::Runnable:
        return "Runnable";
    case process::ThreadState::Running:
        return "Running";
    case process::ThreadState::Blocked:
        return "Blocked";
    case process::ThreadState::Terminated:
        return "Terminated";
    }
    return nullptr;
}
} // namespace
OutputError emit(const ExecutionSnapshot& snapshot, const char* phase, OutputSink sink) {
    if (sink.write == nullptr || !valid_phase(phase) ||
        snapshot.task_count > process::kMaxThreads) {
        return OutputError::InvalidArgument;
    }
    for (std::size_t i = 0; i < snapshot.task_count; ++i) {
        if (state_name(snapshot.tasks[i].state) == nullptr) {
            return OutputError::InvalidArgument;
        }
    }
    Line header("MINIOS_SNAPSHOT phase=");
    header.append(phase);
    header.number(" ticks=", snapshot.timer.ticks);
    header.number(" frequency_hz=", snapshot.timer.frequency);
    header.number(" timer_running=", snapshot.timer.running ? 1 : 0);
    header.number(" tasks=", snapshot.task_count);
    if (!header.send(sink)) {
        return OutputError::OutputFailed;
    }
    Line memory("MINIOS_PAGES");
    memory.number(" total=", snapshot.memory.total_pages);
    memory.number(" free=", snapshot.memory.free_pages);
    memory.number(" allocated=", snapshot.memory.allocated_pages);
    memory.number(" reclaimable=", snapshot.memory.reclaimable_pages);
    if (!memory.send(sink)) {
        return OutputError::OutputFailed;
    }
    Line owners("MINIOS_PROCESSES");
    owners.number(" active=", snapshot.processes.process_count);
    owners.number(" threads=", snapshot.processes.thread_count);
    if (!owners.send(sink)) {
        return OutputError::OutputFailed;
    }
    Line states("MINIOS_STATES");
    states.number(" runnable=", snapshot.threads.runnable_count);
    states.number(" running=", snapshot.threads.running_count);
    states.number(" blocked=", snapshot.threads.blocked_count);
    states.number(" selections=", snapshot.scheduler.context_switches);
    states.number(" policy=", static_cast<std::uint64_t>(snapshot.scheduler.active_policy));
    states.number(" scheduler_runnable=", snapshot.scheduler.runnable_count);
    if (!states.send(sink)) {
        return OutputError::OutputFailed;
    }
    Line runtime("MINIOS_EXECUTION");
    runtime.number(" dispatches=", snapshot.runtime.dispatches);
    runtime.number(" preemptions=", snapshot.runtime.preemptions);
    runtime.number(" yields=", snapshot.runtime.yields);
    runtime.number(" blocks=", snapshot.runtime.blocks);
    runtime.number(" exits=", snapshot.runtime.exits);
    runtime.number(" idle_waits=", snapshot.runtime.idle_waits);
    runtime.number(" user_faults=", snapshot.runtime.user_faults);
    if (!runtime.send(sink)) {
        return OutputError::OutputFailed;
    }
    for (std::size_t i = 0; i < snapshot.task_count; ++i) {
        Line task("MINIOS_TASK");
        task.number(" id=", snapshot.tasks[i].id.value);
        task.number(" process=", snapshot.tasks[i].process.value);
        task.append(" state=");
        task.append(state_name(snapshot.tasks[i].state));
        if (!task.send(sink)) {
            return OutputError::OutputFailed;
        }
    }
    return OutputError::None;
}
} // namespace minios::monitor
