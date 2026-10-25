#pragma once
#include <minios/process/process.hpp>
namespace minios::process {
// Helpers privados del módulo; el llamador valida el PCB antes de referenciarlo.
void add_thread_reference(ProcessId id);
void remove_thread_reference(ProcessId id);
struct UserThreadResources {
    std::uint64_t entry;
    std::uint64_t stack_top;
};
UserThreadResources next_user_resources(ProcessId id, std::uint64_t offset);
void commit_user_slot(ProcessId id);
} // namespace minios::process
