#include <cstddef>
#include <minios/arch/x86_64/cpu.hpp>
#include <minios/arch/x86_64/interrupts.hpp>
#include <minios/arch/x86_64/user_mode.hpp>

namespace minios::arch::x86_64 {
extern "C" void enter_user(std::uint64_t instruction, std::uint64_t stack_top);
extern "C" [[noreturn]] void leave_user();
extern "C" {
std::uint64_t user_kernel_return_stack;
}
extern "C" [[noreturn]] void early_exception_handler(std::uint64_t, std::uint64_t, std::uint64_t);
void set_privilege_stack(std::uint64_t stack_top);
void install_user_gate();
namespace {
// Coincide con las dos entradas Assembly: 15 registros, vector/error y frame CPU largo.
struct UserFrame {
    std::uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    std::uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    std::uint64_t vector, error, rip, cs, rflags, rsp, ss;
};
static_assert(sizeof(UserFrame) == 176);
static_assert(offsetof(UserFrame, rax) == 112);
static_assert(offsetof(UserFrame, vector) == 120);
static_assert(offsetof(UserFrame, rip) == 136);
static_assert(offsetof(UserFrame, cs) == 144);
static_assert(offsetof(UserFrame, rflags) == 152);
static_assert(offsetof(UserFrame, rsp) == 160);
static_assert(offsetof(UserFrame, ss) == 168);
constexpr std::uint64_t kCanary = 0x51ac51ac12345678ULL;
struct alignas(16) PrivilegeStack {
    std::uint64_t lower[2];
    alignas(16) std::uint8_t bytes[16384];
    std::uint64_t upper[2];
};
PrivilegeStack privilege_stack;
UserContext isolated_context;
UserContext* selected;
std::uint64_t fault_address(std::uint64_t vector) {
    std::uint64_t address = 0;
    if (vector == 14) {
        asm volatile("mov %%cr2, %0" : "=r"(address));
    }
    return address;
}
[[noreturn]] void finish(const UserFrame& frame, UserExitReason reason) {
    selected->result = {reason,    frame.vector, frame.error, fault_address(frame.vector),
                        frame.rip, frame.cs,     frame.rax};
    leave_user();
}
} // namespace
// Las excepciones de kernel siguen siendo fatales; solo el perfil usuario activo se recupera.
extern "C" [[noreturn]] void user_fault_dispatch(const UserFrame& frame) {
    if (selected != nullptr && selected->active && (frame.cs & 3) == 3 && frame.vector != 2 &&
        frame.vector != 8 && frame.vector != 18) {
        finish(frame, UserExitReason::Fault);
    }
    early_exception_handler(frame.vector, frame.error, frame.rip);
}
extern "C" void user_call_dispatch(UserFrame& frame) {
    if (selected == nullptr || !selected->active || frame.cs != kUserCodeSelector ||
        frame.ss != kUserDataSelector) {
        early_exception_handler(13, 0, frame.rip);
    }
    if (!valid_user_address(frame.rip) || !valid_user_address(frame.rsp)) {
        frame.vector = 13;
        frame.error = 0;
        finish(frame, UserExitReason::Fault);
    }
    const user::CallRequest request{
        frame.rax, {frame.rdi, frame.rsi, frame.rdx, frame.r10, frame.r8, frame.r9}};
    const auto response = selected->handler(request);
    frame.rax = response.value;
    if (response.stop) {
        finish(frame, UserExitReason::Stopped);
    }
    // Solo conservar flags de cálculo y DF; no propagar IOPL, NT, VM ni TF al retorno.
    frame.rflags = (frame.rflags & 0xcd5ULL) | 0x202;
}
void select_user_context(UserContext* context) {
    if (selected != nullptr) {
        selected->return_stack = user_kernel_return_stack;
    }
    selected = context;
    user_kernel_return_stack = context == nullptr ? 0 : context->return_stack;
    set_privilege_stack(context == nullptr ? 0 : context->privilege_stack_top);
}
UserRunResult run_user(UserContext& context) {
    if ((selected != nullptr && selected->active) || context.active) {
        return {UserExitReason::Busy, 0, 0, 0, 0, 0, 0};
    }
    if (!valid_user_entry(context.instruction, context.stack_top) || context.handler == nullptr ||
        context.privilege_stack_top == 0) {
        return {UserExitReason::InvalidEntry, 0, 0, 0, 0, 0, 0};
    }
    install_user_gate();
    select_user_context(&context);
    context.active = true;
    enter_user(context.instruction, context.stack_top);
    context.active = false;
    context.return_stack = 0;
    user_kernel_return_stack = 0;
    set_privilege_stack(0);
    return context.result;
}
UserRunResult run_user(std::uint64_t instruction, std::uint64_t stack_top,
                       UserCallHandler handler) {
    if (selected != nullptr && selected->active) {
        return {UserExitReason::Busy, 0, 0, 0, 0, 0, 0};
    }
    privilege_stack.lower[0] = privilege_stack.lower[1] = kCanary;
    privilege_stack.upper[0] = privilege_stack.upper[1] = kCanary;
    isolated_context = {};
    isolated_context.instruction = instruction;
    isolated_context.stack_top = stack_top;
    isolated_context.handler = handler;
    isolated_context.privilege_stack_top =
        reinterpret_cast<std::uint64_t>(privilege_stack.bytes + sizeof(privilege_stack.bytes));
    const auto result = run_user(isolated_context);
    if (privilege_stack.lower[0] != kCanary || privilege_stack.lower[1] != kCanary ||
        privilege_stack.upper[0] != kCanary || privilege_stack.upper[1] != kCanary) {
        early_exception_handler(12, 0, instruction);
    }
    select_user_context(nullptr);
    return result;
}
} // namespace minios::arch::x86_64
