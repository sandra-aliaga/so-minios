#include <cassert>
#include <cstdint>
#include <minios/memory/physical.hpp>
using namespace minios;
namespace {
void allocation_and_reservations() {
    const boot::MemoryRegion regions[] = {
        {0, 4096, boot::MemoryKind::Usable, 0},
        {4096, 8192, boot::MemoryKind::Usable, 0},
        {12288, 4096, boot::MemoryKind::Kernel, 0},
        {16384, 4096, boot::MemoryKind::BootloaderReclaimable, 0},
        {20480, 4096, boot::MemoryKind::AcpiReclaimable, 0},
        {24576, 4096, boot::MemoryKind::AcpiNvs, 0},
        {28672, 4096, boot::MemoryKind::Reserved, 0},
        {32768, 4096, boot::MemoryKind::Framebuffer, 0},
        {36864, 4096, static_cast<boot::MemoryKind>(99), 0},
    };
    std::uint8_t bitmap[3];
    memory::PhysicalAllocator allocator;
    assert(allocator.allocate().error == memory::PageError::NotInitialized);
    assert(allocator.release(4096) == memory::PageError::NotInitialized);
    assert(allocator.initialize(regions, 9, 40960, bitmap, sizeof(bitmap)) ==
           memory::PageError::None);
    const auto first = allocator.allocate();
    const auto second = allocator.allocate();
    assert(first.address == 4096 && second.address == 8192);
    assert(first.error == memory::PageError::None && second.error == memory::PageError::None);
    assert(allocator.allocate().error == memory::PageError::Exhausted);
    for (std::uint64_t address = 12288; address < 40960; address += 4096) {
        assert(allocator.release(address) == memory::PageError::InvalidPage);
    }
    assert(allocator.release(0) == memory::PageError::InvalidPage);
    assert(allocator.release(4097) == memory::PageError::InvalidPage);
    assert(allocator.release(40960) == memory::PageError::InvalidPage);
    assert(allocator.release(UINT64_MAX) == memory::PageError::InvalidPage);
    assert(allocator.release(first.address) == memory::PageError::None);
    assert(allocator.release(first.address) == memory::PageError::InvalidPage);
    assert(allocator.allocate().address == first.address);
    const auto metrics = allocator.metrics();
    assert(metrics.total_pages == 2 && metrics.free_pages == 0 && metrics.allocated_pages == 2);
    assert(metrics.reclaimable_pages == 1);
    assert(allocator.reclaim_bootloader() == 1);
    assert(allocator.reclaim_bootloader() == 0);
    assert(allocator.allocate().address == 16384);
    assert(allocator.allocate().error == memory::PageError::Exhausted);
    const auto final = allocator.metrics();
    assert(final.total_pages == 3 && final.allocated_pages == 3 && final.free_pages == 0);
}
void edges_and_errors() {
    std::uint8_t bitmap[8];
    memory::PhysicalAllocator allocator;
    boot::MemoryRegion map[] = {{4097, 8191, boot::MemoryKind::Usable, 0},
                                {16385, 8191, boot::MemoryKind::BootloaderReclaimable, 0}};
    assert(allocator.initialize(map, 2, 32768, bitmap, 1) == memory::PageError::InvalidStorage);
    assert(allocator.initialize(nullptr, 2, 32768, bitmap, 8) == memory::PageError::InvalidMap);
    map[1].physical_start = 4096;
    assert(allocator.initialize(map, 2, 32768, bitmap, 8) == memory::PageError::InvalidMap);
    map[1].physical_start = UINT64_MAX - 1;
    assert(allocator.initialize(map, 2, 32768, bitmap, 8) == memory::PageError::InvalidMap);
    map[1].physical_start = 16385;
    assert(allocator.initialize(map, 2, 32769, bitmap, 8) == memory::PageError::InvalidStorage);
    assert(allocator.initialize(map, 2, 32768, bitmap, 8) == memory::PageError::None);
    assert(allocator.initialize(map, 2, 32768, bitmap, 8) == memory::PageError::AlreadyInitialized);
    // Ningún borde parcial entra en el conjunto libre.
    assert(allocator.allocate().address == 8192);
    assert(allocator.allocate().error == memory::PageError::Exhausted);
    assert(allocator.reclaim_bootloader() == 1);
    assert(allocator.allocate().address == 20480);
}
void exhaustion_and_reuse() {
    std::uint8_t bitmap[16];
    memory::PhysicalAllocator allocator;
    const boot::MemoryRegion map[] = {{4096, 63 * 4096, boot::MemoryKind::Usable, 0}};
    assert(allocator.initialize(map, 1, 64 * 4096, bitmap, 16) == memory::PageError::None);
    bool seen[64]{};
    for (unsigned i = 0; i < 63; ++i) {
        const auto result = allocator.allocate();
        const auto page = result.address / 4096;
        assert(result.error == memory::PageError::None && page > 0 && page < 64 && !seen[page]);
        seen[page] = true;
    }
    assert(allocator.allocate().error == memory::PageError::Exhausted);
    for (unsigned page = 1; page < 64; ++page) {
        assert(allocator.release(page * 4096) == memory::PageError::None);
    }
    assert(allocator.metrics().free_pages == 63 && allocator.metrics().allocated_pages == 0);
    for (unsigned i = 0; i < 63; ++i) {
        assert(allocator.allocate().error == memory::PageError::None);
    }
}
} // namespace
int main() {
    allocation_and_reservations();
    edges_and_errors();
    exhaustion_and_reuse();
}
