#include <minios/arch/x86_64/context.hpp>
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/paging.hpp>
#include <minios/core/panic.hpp>
#include <minios/debug/log.hpp>
#include <minios/drivers/serial.hpp>

#include "context_demo.hpp"

namespace minios::core {

extern "C" bool verify_context_switch(arch::x86_64::KernelContext& outgoing,
                                      const arch::x86_64::KernelContext& incoming,
                                      std::uint64_t seed);

namespace {

constexpr std::size_t kStackBytes = 16384;
constexpr unsigned kTurns = 8;
constexpr std::uint64_t kCanary = 0xcafef00d12345678ULL;

struct alignas(16) DemoStack {
    std::uint64_t lower[2];
    alignas(16) std::uint8_t bytes[kStackBytes];
    std::uint64_t upper[2];
};

struct DemoTask {
    arch::x86_64::KernelContext context;
    unsigned id;
    unsigned turns;
    unsigned resumed;
    bool finished;
};

DemoStack stacks[2];
DemoTask tasks[2]{};
arch::x86_64::KernelContext dispatcher;
unsigned turn_sequence;

void verify_stack(const DemoTask& task) {
    std::uint64_t flags;
    asm volatile("pushfq; popq %0" : "=r"(flags) : : "memory");
    const auto rsp = arch::x86_64::current_stack_pointer();
    const auto begin = reinterpret_cast<std::uintptr_t>(stacks[task.id].bytes);
    if (rsp < begin || rsp >= begin + kStackBytes || (flags & 0x600) != 0) {
        panic("Contexto fuera de su pila o con IF/DF inválidos");
    }
}

void task_entry(void* argument) {
    auto* task_pointer = static_cast<DemoTask*>(argument);
    if (task_pointer != &tasks[0] && task_pointer != &tasks[1]) {
        panic("Argumento de contexto incorrecto");
    }
    auto& task = *task_pointer;
    for (unsigned round = 0; round < kTurns; ++round) {
        verify_stack(task);
        if (turn_sequence % 2 != task.id) {
            panic("Orden de cesión cooperativa incorrecto");
        }
        ++turn_sequence;
        ++task.turns;
        const auto seed = 1000 + task.id * 100 + round * 8;
        volatile std::uint64_t local = seed;
        if (!verify_context_switch(task.context, dispatcher, seed) || local != seed) {
            panic("El cambio cooperativo alteró registros o una variable local");
        }
        ++task.resumed;
    }
    verify_stack(task);
}

[[noreturn]] void task_exit(void* argument) {
    auto& task = *static_cast<DemoTask*>(argument);
    verify_stack(task);
    task.finished = true;
    arch::x86_64::switch_context(task.context, dispatcher);
    panic("Se reanudó una tarea terminada");
}

void verify_canaries() {
    for (const auto& stack : stacks) {
        if (stack.lower[0] != kCanary || stack.lower[1] != kCanary || stack.upper[0] != kCanary ||
            stack.upper[1] != kCanary) {
            panic("Canario de pila de contexto alterado");
        }
    }
}

} // namespace

[[noreturn]] void run_context_demo() {
    debug::write_section("Demo: cambio de contexto");
    drivers::serial::write("  Dos tareas, cada una con su pila, alternan turnos guardando y "
                           "restaurando sus registros.\n\n");
    for (unsigned i = 0; i < 2; ++i) {
        stacks[i].lower[0] = stacks[i].lower[1] = kCanary;
        stacks[i].upper[0] = stacks[i].upper[1] = kCanary;
        tasks[i].id = i;
        if (arch::x86_64::prepare_context(tasks[i].context, stacks[i].bytes, kStackBytes,
                                          task_entry, &tasks[i],
                                          task_exit) != arch::x86_64::ContextError::None) {
            panic("No se pudo preparar la demo de contextos");
        }
    }
    unsigned dispatches = 0;
    while (!tasks[0].finished || !tasks[1].finished) {
        for (auto& task : tasks) {
            if (!task.finished) {
                arch::x86_64::switch_context(dispatcher, task.context);
                ++dispatches;
                verify_canaries();
            }
        }
    }
    for (const auto& task : tasks) {
        if (task.turns != kTurns || task.resumed != kTurns) {
            panic("La demo perdió una continuación");
        }
    }
    if (dispatches != 18 || turn_sequence != 16) {
        panic("Conteos de contextos incoherentes");
    }
    debug::write_ok("2 tareas alternaron 16 turnos con 18 cambios de contexto");
    debug::write_ok("Registros y flags (IF=0, DF=0) intactos en cada regreso");
    debug::write_ok("Canarios de pila intactos y ambas tareas terminaron");
    drivers::serial::write("\n");
    drivers::serial::write("MINIOS_CONTEXT_OK tasks=2 turns=16 dispatches=18 registers=ok "
                           "if=0 df=0 stack=ok returned=2\n");
    arch::x86_64::halt_forever();
}

} // namespace minios::core
