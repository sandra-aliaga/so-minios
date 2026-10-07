#pragma once
#include <cstddef>
#include <cstdint>
#include <minios/boot/boot_info.hpp>
namespace minios::memory {
enum class PageError {
    None,
    InvalidMap,
    InvalidStorage,
    AlreadyInitialized,
    NotInitialized,
    Exhausted,
    InvalidPage
};
struct PageResult {
    std::uint64_t address;
    PageError error;
};
struct PhysicalMetrics {
    std::uint64_t total_pages;
    std::uint64_t free_pages;
    std::uint64_t allocated_pages;
    std::uint64_t reclaimable_pages;
};
// Lógica pura sin heap ni hardware. El llamador conserva el bitmap y serializa operaciones.
class PhysicalAllocator {
  public:
    PhysicalAllocator() = default;
    PhysicalAllocator(const PhysicalAllocator&) = delete;
    PhysicalAllocator& operator=(const PhysicalAllocator&) = delete;
    PageError initialize(const boot::MemoryRegion* regions, std::size_t count,
                         std::uint64_t physical_limit, std::uint8_t* storage, std::size_t bytes);
    PageResult allocate();
    PageError release(std::uint64_t physical);
    // Solo después de abandonar TODOS los datos, código, tablas y pilas del loader.
    std::uint64_t reclaim_bootloader();
    PhysicalMetrics metrics() const;
    static constexpr std::size_t storage_bytes(std::uint64_t limit) {
        return static_cast<std::size_t>((limit / boot::kPageBytes + 3) / 4);
    }

  private:
    std::uint8_t state(std::uint64_t page) const;
    void set_state(std::uint64_t page, std::uint8_t value);
    std::uint8_t* storage_ = nullptr;
    std::uint64_t pages_ = 0;
    std::uint64_t cursor_ = 1;
    PhysicalMetrics metrics_{};
};
// Instancia del kernel: una CPU, IF=0, sin espera. El bitmap queda reservado en Kernel.
PhysicalAllocator& physical_allocator();
} // namespace minios::memory
