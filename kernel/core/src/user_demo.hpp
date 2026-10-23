#pragma once
#include <minios/arch/x86_64/paging.hpp>
namespace minios::core {
void prepare_user_demo(arch::x86_64::PageTables& tables, std::uint64_t hhdm);
[[noreturn]] void run_user_demo(const arch::x86_64::PageTables& tables);
} // namespace minios::core
