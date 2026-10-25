#include <cassert>
#include <cstdint>
#include <minios/process/kernel_task.hpp>
#include <type_traits>
using namespace minios;
namespace {
struct Pool {
    alignas(4096) std::uint8_t bytes[128][4096]{};
    bool used[128]{};
    std::size_t live = 0;
    std::size_t attempts = 0;
    std::size_t fail_at = SIZE_MAX;
    std::uint64_t active = 0;
};
Pool pool;
std::uint64_t allocate(void*) {
    if (pool.attempts++ == pool.fail_at) {
        return 0;
    }
    for (std::size_t i = 0; i < 128; ++i) {
        if (!pool.used[i]) {
            pool.used[i] = true;
            ++pool.live;
            return (i + 1) * 4096;
        }
    }
    return 0;
}
void release(void*, std::uint64_t address) {
    assert(address != 0 && address % 4096 == 0 && address <= sizeof(pool.bytes));
    const auto index = address / 4096 - 1;
    assert(pool.used[index]);
    pool.used[index] = false;
    --pool.live;
}
void* access(void*, std::uint64_t address) {
    if (address == 0 || address % 4096 != 0 || address > sizeof(pool.bytes)) {
        return nullptr;
    }
    return pool.used[address / 4096 - 1] ? pool.bytes[address / 4096 - 1] : nullptr;
}
std::uint64_t active_root(void*) { return pool.active; }
void entry(void*) {}
arch::x86_64::UserCallResult handler(const user::CallRequest&) { return {0, true}; }
} // namespace
int main() {
    using namespace process;
    static_assert(!std::is_convertible_v<ProcessId, ThreadId>);
    static_assert(!std::is_convertible_v<ThreadId, ProcessId>);
    static_assert(!std::is_convertible_v<std::uint64_t, ThreadId>);
    const auto owner = create_process();
    assert(owner.error == ProcessError::None);
    const auto one = create_thread(owner.id);
    const auto two = create_thread(owner.id);
    assert(one.error == ProcessError::None && two.error == ProcessError::None);
    assert(get_snapshot(one.id).snapshot.process == owner.id);
    assert(get_process_snapshot(owner.id).snapshot.thread_count == 2);
    assert(terminate_process(owner.id) == ProcessError::Busy);
    assert(retain_process(owner.id) == ProcessError::None);
    assert(terminate_thread(one.id) == ProcessError::None);
    assert(get_process_snapshot(owner.id).snapshot.thread_count == 1);
    assert(terminate_thread(two.id) == ProcessError::None);
    assert(terminate_process(owner.id) == ProcessError::Busy);
    assert(release_process(owner.id) == ProcessError::None);
    assert(release_process(owner.id) == ProcessError::InvalidTransition);
    assert(terminate_process(owner.id) == ProcessError::None);
    assert(create_thread(owner.id).error == ProcessError::InvalidId);
    ProcessId owners[kMaxProcesses]{};
    for (auto& id : owners) {
        const auto result = create_process();
        assert(result.error == ProcessError::None);
        id = result.id;
    }
    assert(create_process().error == ProcessError::TableFull);
    for (const auto id : owners) {
        assert(terminate_process(id) == ProcessError::None);
    }
    const arch::x86_64::TableProvider pages{nullptr, allocate, release, access};
    arch::x86_64::PageTables kernel;
    assert(kernel.initialize(pages));
    assert(kernel.map(0xffffffff80000000ULL, 0x100000, {false, true, false}));
    pool.active = kernel.root();
    const auto baseline = pool.live;
    arch::x86_64::PageTables malformed;
    assert(!malformed.initialize_user(pages, kernel.root() + 1));
    assert(pool.live == baseline);
    const std::uint8_t code[]{0x90, 0x90, 0x0f, 0x0b};
    const memory::UserMemory memory{pages, kernel.root(), active_root};
    const auto first = create_user_process(memory, {code, sizeof(code), 2});
    const auto other = create_user_process(memory, {code, sizeof(code), 1});
    assert(first.error == ProcessError::None && other.error == ProcessError::None);
    const auto first_root = get_process_snapshot(first.id).snapshot.page_root;
    assert(first_root != kernel.root() &&
           first_root != get_process_snapshot(other.id).snapshot.page_root);
    const auto mapping = user_mapping(first.id, memory::kUserCode);
    assert(mapping.present && mapping.permissions.user && mapping.permissions.executable &&
           !mapping.permissions.writable);
    assert(static_cast<const std::uint8_t*>(access(nullptr, mapping.physical))[2] == code[2]);
    assert(!user_mapping(first.id, 0).present && !user_mapping(first.id, 0x7ff000).present);
    assert(!user_mapping(first.id, 0x804000).present);
    const auto supervisor = user_mapping(first.id, 0xffffffff80000000ULL);
    assert(supervisor.present && !supervisor.permissions.user);
    arch::x86_64::PageTables borrowed;
    const auto before_borrow = pool.live;
    assert(borrowed.initialize_user(pages, kernel.root()));
    assert(borrowed.translate(0xffffffff80000000ULL).present);
    assert(!borrowed.map(0xffffffff80000000ULL, 0x200000, {true, false, false}));
    borrowed.discard();
    assert(pool.live == before_borrow &&
           kernel.translate(0xffffffff80000000ULL).physical == 0x100000);
    assert(user_mapping(first.id, memory::kUserData).physical !=
           user_mapping(other.id, memory::kUserData).physical);
    const auto a = create_user_thread(first.id, 0, handler, entry, entry);
    const auto b = create_user_thread(first.id, 1, handler, entry, entry);
    assert(a.error == ProcessError::None && b.error == ProcessError::None);
    assert(kernel_context(a.id) != kernel_context(b.id));
    assert(user_context(a.id)->stack_top != user_context(b.id)->stack_top);
    assert(user_context(a.id)->privilege_stack_top != user_context(b.id)->privilege_stack_top);
    assert(thread_page_root(a.id) == first_root && thread_page_root(b.id) == first_root);
    assert(create_user_thread(first.id, 0, handler, entry, entry).error ==
           ProcessError::InvalidArgument);
    assert(terminate_thread(a.id) == ProcessError::None);
    assert(terminate_process(first.id) == ProcessError::Busy &&
           user_mapping(first.id, memory::kUserData).present);
    assert(terminate_thread(b.id) == ProcessError::None);
    pool.active = first_root;
    assert(terminate_process(first.id) == ProcessError::Busy);
    pool.active = kernel.root();
    assert(terminate_process(first.id) == ProcessError::None &&
           terminate_process(other.id) == ProcessError::None);
    assert(pool.live == baseline && kernel.translate(0xffffffff80000000ULL).present);
    // Cada punto de agotamiento revierte páginas, tablas y PCB sin referencias residuales.
    bool completed = false;
    for (unsigned failure = 0; failure < 32; ++failure) {
        pool.fail_at = pool.attempts + failure;
        const auto result = create_user_process(memory, {code, sizeof(code), 2});
        if (result.error == ProcessError::None) {
            assert(terminate_process(result.id) == ProcessError::None);
            completed = true;
        } else {
            assert(result.error == ProcessError::MemoryFailure);
        }
        assert(pool.live == baseline && get_process_metrics().process_count == 0);
        if (completed) {
            break;
        }
    }
    assert(completed);
    pool.fail_at = SIZE_MAX;
    pool.active = 0;
    kernel.discard();
    assert(pool.live == 0);
}
