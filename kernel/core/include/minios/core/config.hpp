#pragma once

#include <cstddef>
#include <cstdint>
#include <minios/debug/log.hpp>
#include <minios/scheduler/scheduler_policy.hpp>

namespace minios::core::config {

// Valores educativos provisionales; no definen una ABI de configuración en ejecución.
inline constexpr scheduler::PolicyId kDefaultSchedulerPolicy = scheduler::PolicyId::RoundRobin;
inline constexpr std::uint32_t kSchedulerQuantumTicks = 5;
inline constexpr std::size_t kMaxProcesses = 64;
inline constexpr std::size_t kKernelStackBytes = 16384;
inline constexpr debug::LogLevel kLogLevel = debug::LogLevel::Info;

} // namespace minios::core::config
