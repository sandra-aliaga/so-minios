#pragma once

#include <cstdint>
#include <minios/user/services.hpp>

namespace minios::syscall {

struct SyscallMetrics {
    std::uint64_t total_calls;
    std::uint64_t rejected_calls;
};

struct ServiceMetrics {
    std::uint64_t calls;
    std::uint64_t errors;
};
// Instantáneas por valor, una CPU; conservan IF. Contadores modulares de 64 bits.
SyscallMetrics get_metrics();
ServiceMetrics get_service_metrics(user::Service service);

} // namespace minios::syscall
