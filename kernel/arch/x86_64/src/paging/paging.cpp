#include <minios/arch/x86_64/paging.hpp>
namespace minios::arch::x86_64 {
namespace {
constexpr std::uint64_t kAddress = 0x000ffffffffff000ULL;
constexpr std::uint64_t kNx = 1ULL << 63;
bool canonical(std::uint64_t value) {
    return value <= 0x7fffffffffffULL || value >= 0xffff800000000000ULL;
}
} // namespace
std::uint64_t PageTables::new_table() {
    const auto physical = provider_.allocate(provider_.context);
    if (physical == 0) {
        return 0;
    }
    if ((physical & ~kAddress) != 0) {
        provider_.release(provider_.context, physical);
        return 0;
    }
    auto* table = static_cast<std::uint64_t*>(provider_.access(provider_.context, physical));
    if (table == nullptr) {
        provider_.release(provider_.context, physical);
        return 0;
    }
    for (unsigned i = 0; i < 512; ++i) {
        table[i] = 0;
    }
    return physical;
}
bool PageTables::initialize(TableProvider provider) {
    if (root_ != 0 || provider.allocate == nullptr || provider.release == nullptr ||
        provider.access == nullptr) {
        return false;
    }
    provider_ = provider;
    root_ = new_table();
    return root_ != 0;
}
bool PageTables::initialize_user(TableProvider provider, std::uint64_t supervisor_root) {
    if (supervisor_root == 0 || (supervisor_root & ~kAddress) != 0 || !initialize(provider)) {
        return false;
    }
    auto* source =
        static_cast<const std::uint64_t*>(provider_.access(provider_.context, supervisor_root));
    auto* destination = static_cast<std::uint64_t*>(provider_.access(provider_.context, root_));
    if (source == nullptr || destination == nullptr) {
        discard();
        return false;
    }
    for (unsigned i = 256; i < 512; ++i) {
        if ((source[i] & 4) != 0) {
            discard();
            return false;
        }
    }
    for (unsigned i = 256; i < 512; ++i) {
        destination[i] = source[i];
    }
    shared_upper_ = true;
    return true;
}
bool PageTables::map(std::uint64_t va, std::uint64_t physical, PagePermissions permissions) {
    if (root_ == 0 || (shared_upper_ && va >= (1ULL << 47)) || !canonical(va) || (va & 4095) != 0 ||
        (physical & ~kAddress) != 0 || (permissions.writable && permissions.executable) ||
        (permissions.user && va >= (1ULL << 47))) {
        return false;
    }
    auto current = root_;
    for (unsigned level = 4; level > 1; --level) {
        auto* table = static_cast<std::uint64_t*>(provider_.access(provider_.context, current));
        if (table == nullptr) {
            return false;
        }
        auto& entry = table[(va >> (12 + (level - 1) * 9)) & 511];
        if ((entry & 1) == 0) {
            const auto child = new_table();
            if (child == 0) {
                return false;
            }
            entry = child | 3;
        }
        if (permissions.user) {
            entry |= 4;
        }
        current = entry & kAddress;
    }
    auto* table = static_cast<std::uint64_t*>(provider_.access(provider_.context, current));
    if (table == nullptr) {
        return false;
    }
    auto& entry = table[(va >> 12) & 511];
    const auto value = physical | 1 | (permissions.writable ? 2ULL : 0ULL) |
                       (permissions.executable ? 0ULL : kNx) |
                       (permissions.uncached ? 0x18ULL : 0ULL) | (permissions.user ? 4ULL : 0ULL);
    if ((entry & 1) != 0 && entry != value) {
        return false;
    }
    entry = value;
    return true;
}
PageTranslation PageTables::translate(std::uint64_t va) const {
    if (root_ == 0 || !canonical(va)) {
        return {};
    }
    auto current = root_;
    bool user = true;
    for (unsigned level = 4; level > 0; --level) {
        const auto* table =
            static_cast<const std::uint64_t*>(provider_.access(provider_.context, current));
        if (table == nullptr) {
            return {};
        }
        const auto entry = table[(va >> (12 + (level - 1) * 9)) & 511];
        if ((entry & 1) == 0) {
            return {};
        }
        user = user && (entry & 4) != 0;
        if (level == 1) {
            return {(entry & kAddress) | (va & 4095),
                    {(entry & 2) != 0, (entry & kNx) == 0, (entry & 0x18) != 0, user},
                    true};
        }
        current = entry & kAddress;
    }
    return {};
}
void PageTables::release_tree(std::uint64_t physical, unsigned level) {
    const auto* table =
        static_cast<const std::uint64_t*>(provider_.access(provider_.context, physical));
    if (level > 1 && table != nullptr) {
        for (unsigned i = 0; i < ((level == 4 && shared_upper_) ? 256U : 512U); ++i) {
            if ((table[i] & 1) != 0) {
                release_tree(table[i] & kAddress, level - 1);
            }
        }
    }
    provider_.release(provider_.context, physical);
}
void PageTables::discard() {
    if (root_ != 0) {
        release_tree(root_, 4);
        root_ = 0;
        shared_upper_ = false;
    }
}
void select_page_root(std::uint64_t root) {
    asm volatile("mov %0, %%cr3" : : "r"(root) : "memory");
}
std::uint64_t current_page_root() {
    std::uint64_t result;
    asm volatile("mov %%cr3, %0" : "=r"(result));
    return result;
}
std::uint64_t current_stack_pointer() {
    std::uint64_t result;
    asm volatile("mov %%rsp, %0" : "=r"(result));
    return result;
}
} // namespace minios::arch::x86_64
