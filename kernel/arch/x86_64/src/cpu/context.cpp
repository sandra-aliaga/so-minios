#include <minios/arch/x86_64/context.hpp>
#include <new>

namespace minios::arch::x86_64 {

extern "C" void context_trampoline();
extern "C" void context_return_trap();

namespace {

// Orden inverso a los push/pop de switch_context; RIP y retorno del trampolín al final.
struct ContextFrame {
    std::uint64_t r15;
    std::uint64_t r14;
    std::uint64_t r13;
    std::uint64_t r12;
    std::uint64_t rbp;
    std::uint64_t rbx;
    std::uintptr_t instruction;
    std::uintptr_t unexpected_return;
};

static_assert(sizeof(ContextFrame) == 64);
static_assert(offsetof(ContextFrame, r15) == 0);
static_assert(offsetof(ContextFrame, r14) == 8);
static_assert(offsetof(ContextFrame, r13) == 16);
static_assert(offsetof(ContextFrame, r12) == 24);
static_assert(offsetof(ContextFrame, rbp) == 32);
static_assert(offsetof(ContextFrame, rbx) == 40);
static_assert(offsetof(ContextFrame, instruction) == 48);
static_assert(offsetof(ContextFrame, unexpected_return) == 56);

} // namespace

ContextError prepare_context(KernelContext& context, void* stack, std::size_t stack_bytes,
                             ContextEntry entry, void* argument, ContextExit on_exit) {
    context.stack_pointer = 0;
    if (stack == nullptr || entry == nullptr || on_exit == nullptr) {
        return ContextError::InvalidArgument;
    }
    const auto begin = reinterpret_cast<std::uintptr_t>(stack);
    if (begin % kContextStackAlignment != 0 || stack_bytes % kContextStackAlignment != 0) {
        return ContextError::InvalidAlignment;
    }
    if (stack_bytes < kMinimumContextStackBytes) {
        return ContextError::StackTooSmall;
    }
    if (stack_bytes > UINTPTR_MAX - begin) {
        return ContextError::AddressOverflow;
    }
    const auto end = begin + stack_bytes;
    const auto descriptor = reinterpret_cast<std::uintptr_t>(&context);
    if (descriptor >= begin && descriptor < end) {
        return ContextError::InvalidArgument;
    }
    const auto saved_stack = end - sizeof(ContextFrame);
    ::new (reinterpret_cast<void*>(saved_stack))
        ContextFrame{0,
                     reinterpret_cast<std::uintptr_t>(on_exit),
                     reinterpret_cast<std::uintptr_t>(argument),
                     reinterpret_cast<std::uintptr_t>(entry),
                     0,
                     0,
                     reinterpret_cast<std::uintptr_t>(context_trampoline),
                     reinterpret_cast<std::uintptr_t>(context_return_trap)};
    context.stack_pointer = saved_stack;
    return ContextError::None;
}

} // namespace minios::arch::x86_64
