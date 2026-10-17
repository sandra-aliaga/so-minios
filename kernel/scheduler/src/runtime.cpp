#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/core/panic.hpp>
#include <minios/drivers/timer.hpp>
#include <minios/scheduler/runtime.hpp>
#include <minios/scheduler/scheduler.hpp>

namespace minios::scheduler {
namespace {
enum class StopReason { None, Yield, Block, Exit, Preempt };
struct Sleeper {
    process::ProcessId id;
    std::uint64_t deadline;
};
Sleeper sleepers[process::kMaxProcesses];
arch::x86_64::KernelContext dispatcher;
process::ProcessId current;
StopReason stop_reason;
RuntimeSnapshot statistics;
std::uint64_t ticks;
std::uint32_t elapsed;
std::uint32_t quantum;
bool initialized;
bool running;
bool preemption_enabled;

void require(bool condition) {
    if (!condition) {
        core::panic("Invariante del coordinador de tareas rota");
    }
}
void on_tick(std::uint64_t tick) {
    ticks = tick;
    if (current != process::kInvalidProcessId && elapsed < quantum) {
        ++elapsed;
    }
}
void on_irq_return(const arch::x86_64::IrqFrame& frame) {
    if (preemption_enabled && current != process::kInvalidProcessId && elapsed >= quantum &&
        (frame.rflags & (1ULL << 9)) != 0) {
        auto* context = process::kernel_context(current);
        require(context != nullptr);
        stop_reason = StopReason::Preempt;
        arch::x86_64::switch_irq_context(*context, dispatcher);
    }
}
void suspend(StopReason reason) {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    require(running && current != process::kInvalidProcessId);
    auto* context = process::kernel_context(current);
    require(context != nullptr);
    stop_reason = reason;
    arch::x86_64::switch_context(*context, dispatcher);
    arch::x86_64::restore_interrupts(flags);
}
void bootstrap(void* argument) {
    // Copiar antes de habilitar IRQ; los metadatos siguen siendo propiedad de process.
    const auto start = *static_cast<const process::KernelTaskStart*>(argument);
    arch::x86_64::enable_interrupts();
    start.entry(start.argument);
}
[[noreturn]] void task_exit(void*) {
    suspend(StopReason::Exit);
    core::panic("El coordinador reanudó una tarea terminada");
}
void wake_sleepers() {
    for (auto& sleeper : sleepers) {
        if (sleeper.id != process::kInvalidProcessId && ticks >= sleeper.deadline) {
            require(process::make_runnable(sleeper.id) == process::ProcessError::None);
            sleeper = {};
        }
    }
}
} // namespace

bool initialize_runtime(bool preemptive, std::uint32_t quantum_ticks) {
    const auto metrics = process::get_metrics();
    if (initialized || quantum_ticks == 0 || metrics.runnable_count != 0 ||
        metrics.running_count != 0 || metrics.blocked_count != 0) {
        return false;
    }
    if (!drivers::timer::initialize(100, on_tick)) {
        return false;
    }
    for (auto& sleeper : sleepers) {
        sleeper = {};
    }
    ticks = 0;
    elapsed = 0;
    quantum = quantum_ticks;
    statistics = {};
    preemption_enabled = preemptive;
    current = process::kInvalidProcessId;
    initialized = true;
    arch::x86_64::set_irq_return_handler(on_irq_return);
    return true;
}

process::CreateResult create_task(arch::x86_64::ContextEntry entry, void* argument) {
    if (!initialized || running) {
        return {process::kInvalidProcessId, process::ProcessError::InvalidTransition};
    }
    const auto result = process::create_kernel_task({entry, argument}, bootstrap, task_exit);
    if (result.error == process::ProcessError::None) {
        require(process::make_runnable(result.id) == process::ProcessError::None);
    }
    return result;
}

void run_tasks() {
    require(initialized && !running);
    running = true;
    for (;;) {
        wake_sleepers();
        const auto metrics = process::get_metrics();
        require(metrics.running_count == 0);
        if (metrics.runnable_count == 0 && metrics.blocked_count == 0) {
            break;
        }
        const auto chosen = schedule();
        if (chosen == process::kInvalidProcessId) {
            ++statistics.idle_waits;
            arch::x86_64::wait_for_interrupt();
            continue;
        }
        auto* context = process::kernel_context(chosen);
        require(context != nullptr && process::kernel_stack_intact(chosen));
        current = chosen;
        elapsed = 0;
        stop_reason = StopReason::None;
        ++statistics.dispatches;
        arch::x86_64::switch_context(dispatcher, *context);
        // Ya no estamos en la pila de la tarea: las transiciones y liberación son seguras.
        current = process::kInvalidProcessId;
        require(process::kernel_stack_intact(chosen));
        switch (stop_reason) {
        case StopReason::Yield:
        case StopReason::Preempt:
            require(process::yield_process(chosen) == process::ProcessError::None);
            if (stop_reason == StopReason::Preempt) {
                ++statistics.preemptions;
            } else {
                ++statistics.yields;
            }
            break;
        case StopReason::Block:
            require(process::block_process(chosen) == process::ProcessError::None);
            ++statistics.blocks;
            break;
        case StopReason::Exit:
            require(process::block_process(chosen) == process::ProcessError::None);
            require(process::terminate_process(chosen) == process::ProcessError::None);
            ++statistics.exits;
            break;
        case StopReason::None:
            core::panic("Retorno de tarea sin motivo de suspensión");
        }
    }
    arch::x86_64::set_irq_return_handler(nullptr);
    drivers::timer::stop();
    running = false;
    initialized = false;
}
void yield_current() { suspend(StopReason::Yield); }
void block_current() { suspend(StopReason::Block); }
bool sleep_for(std::uint64_t delay) {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    require(running && current != process::kInvalidProcessId);
    if (delay > UINT64_MAX - ticks) {
        arch::x86_64::restore_interrupts(flags);
        return false;
    }
    for (auto& sleeper : sleepers) {
        if (sleeper.id == process::kInvalidProcessId) {
            sleeper = {current, ticks + delay};
            suspend(StopReason::Block);
            arch::x86_64::restore_interrupts(flags);
            return true;
        }
    }
    arch::x86_64::restore_interrupts(flags);
    return false;
}
process::ProcessError wake_task(process::ProcessId id) {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    const auto result = process::kernel_context(id) != nullptr ? process::make_runnable(id)
                                                               : process::ProcessError::InvalidId;
    if (result == process::ProcessError::None) {
        for (auto& sleeper : sleepers) {
            if (sleeper.id == id) {
                sleeper = {};
            }
        }
    }
    arch::x86_64::restore_interrupts(flags);
    return result;
}
process::ProcessId current_task() { return current; }
RuntimeSnapshot runtime_snapshot() {
    const auto flags = arch::x86_64::save_and_disable_interrupts();
    const auto result = statistics;
    arch::x86_64::restore_interrupts(flags);
    return result;
}
} // namespace minios::scheduler
