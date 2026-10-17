#include <cassert>
#include <cstdint>
#include <minios/arch/x86_64/context.hpp>

namespace {
void entry(void*) {}
void on_exit(void*) {}
} // namespace

int main() {
    using namespace minios::arch::x86_64;
    alignas(16) std::uint8_t stack[kMinimumContextStackBytes]{};
    KernelContext context;
    assert(prepare_context(context, stack, sizeof(stack), entry, nullptr, on_exit) ==
           ContextError::None);
    const auto begin = reinterpret_cast<std::uintptr_t>(stack);
    assert(context.stack_pointer >= begin);
    assert(context.stack_pointer < begin + sizeof(stack));
    assert(context.stack_pointer % 16 == 0);

    // Cada rechazo invalida el contexto y no escribe en la pila prestada.
    const auto check_error = [&](void* buffer, std::size_t size, ContextEntry start,
                                 ContextExit finish, ContextError expected) {
        for (auto& byte : stack) {
            byte = 0xa5;
        }
        context.stack_pointer = 123;
        assert(prepare_context(context, buffer, size, start, nullptr, finish) == expected);
        assert(context.stack_pointer == 0);
        for (auto byte : stack) {
            assert(byte == 0xa5);
        }
    };
    check_error(nullptr, sizeof(stack), entry, on_exit, ContextError::InvalidArgument);
    check_error(stack, sizeof(stack), nullptr, on_exit, ContextError::InvalidArgument);
    check_error(stack, sizeof(stack), entry, nullptr, ContextError::InvalidArgument);
    check_error(stack + 1, sizeof(stack), entry, on_exit, ContextError::InvalidAlignment);
    check_error(stack, sizeof(stack) - 1, entry, on_exit, ContextError::InvalidAlignment);
    check_error(stack, sizeof(stack) - 16, entry, on_exit, ContextError::StackTooSmall);
    check_error(stack, 0, entry, on_exit, ContextError::StackTooSmall);
    auto* overflow = reinterpret_cast<void*>(UINTPTR_MAX - 15);
    check_error(overflow, sizeof(stack), entry, on_exit, ContextError::AddressOverflow);
}
