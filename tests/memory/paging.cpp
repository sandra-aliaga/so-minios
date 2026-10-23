#include <cassert>
#include <cstdint>
#include <minios/arch/x86_64/paging.hpp>
using namespace minios::arch::x86_64;
namespace {
struct Pool {
    alignas(4096) std::uint64_t pages[16][512]{};
    bool allocated[16]{};
    unsigned limit = 16;
    unsigned live = 0;
};
std::uint64_t allocate(void* context) {
    auto& pool = *static_cast<Pool*>(context);
    for (unsigned i = 0; i < pool.limit; ++i) {
        if (!pool.allocated[i]) {
            pool.allocated[i] = true;
            ++pool.live;
            return (i + 1) * 4096;
        }
    }
    return 0;
}
void release(void* context, std::uint64_t physical) {
    auto& pool = *static_cast<Pool*>(context);
    const auto index = physical / 4096 - 1;
    assert(index < 16 && pool.allocated[index]);
    pool.allocated[index] = false;
    --pool.live;
}
void* access(void* context, std::uint64_t physical) {
    auto& pool = *static_cast<Pool*>(context);
    if (physical == 0 || physical % 4096 != 0 || physical > 16 * 4096) {
        return nullptr;
    }
    return pool.pages[physical / 4096 - 1];
}
} // namespace
int main() {
    Pool pool;
    PageTables tables;
    assert(!tables.map(0, 0, {false, false, false}));
    assert(!tables.initialize({nullptr, nullptr, nullptr, nullptr}));
    assert(tables.initialize({&pool, allocate, release, access}));
    assert(!tables.initialize({&pool, allocate, release, access}));
    constexpr std::uint64_t kKernel = 0xffffffff80000000ULL;
    assert(tables.map(kKernel, 0x100000, {false, true, false}));
    assert(tables.map(kKernel, 0x100000, {false, true, false}));
    assert(!tables.map(kKernel, 0x101000, {false, true, false}));
    assert(!tables.map(kKernel + 4096, 0x101000, {true, true, false}));
    assert(!tables.map(0x800000000000ULL, 0x100000, {false, false, false}));
    assert(!tables.map(kKernel + 1, 0x100000, {false, false, false}));
    assert(!tables.map(kKernel + 4096, 0x100001, {false, false, false}));
    assert(tables.map(kKernel + 4096, 0x101000, {true, false, true}));
    const auto text = tables.translate(kKernel + 42);
    assert(text.present && text.physical == 0x10002a && text.permissions.executable &&
           !text.permissions.writable);
    const auto data = tables.translate(kKernel + 4096);
    assert(data.present && data.permissions.writable && !data.permissions.executable &&
           data.permissions.uncached);
    assert(!tables.translate(0).present);
    assert(!tables.translate(0x800000000000ULL).present);
    assert(!text.permissions.user && !data.permissions.user);
    assert(!tables.map(kKernel + 8192, 0x102000, {false, true, false, true}));
    // Promover los ancestros U/S no debe abrir una hoja supervisora vecina.
    assert(tables.map(0x401000, 0x103000, {true, false, false}));
    assert(tables.map(0x400000, 0x102000, {false, true, false, true}));
    const auto user_text = tables.translate(0x400000);
    assert(user_text.present && user_text.permissions.user && user_text.permissions.executable &&
           !user_text.permissions.writable);
    assert(!tables.translate(0x401000).permissions.user);
    assert(!tables.translate(kKernel).permissions.user);
    assert(tables.map(0x800000, 0x104000, {true, false, false, true}));
    const auto user_stack = tables.translate(0x800000);
    assert(user_stack.permissions.user && user_stack.permissions.writable &&
           !user_stack.permissions.executable);
    tables.discard();
    assert(pool.live == 0 && tables.root() == 0);
    pool.limit = 2;
    assert(tables.initialize({&pool, allocate, release, access}));
    assert(!tables.map(kKernel, 0x100000, {false, true, false}));
    assert(!tables.translate(kKernel).present);
    tables.discard();
    assert(pool.live == 0);
    pool.limit = 0;
    assert(!tables.initialize({&pool, allocate, release, access}));
    assert(pool.live == 0);
}
