#include <minios/memory/metrics.hpp>
#include <minios/memory/physical.hpp>
namespace minios::memory {
namespace {
PhysicalAllocator allocator;
std::uint64_t page_faults;
constexpr std::uint8_t kFree = 1;
constexpr std::uint8_t kAllocated = 2;
constexpr std::uint8_t kReclaimable = 3;
} // namespace
std::uint8_t PhysicalAllocator::state(std::uint64_t page) const {
    return (storage_[page / 4] >> ((page % 4) * 2)) & 3;
}
void PhysicalAllocator::set_state(std::uint64_t page, std::uint8_t value) {
    const auto shift = static_cast<unsigned>((page % 4) * 2);
    storage_[page / 4] =
        static_cast<std::uint8_t>((storage_[page / 4] & ~(3U << shift)) | (value << shift));
}
PageError PhysicalAllocator::initialize(const boot::MemoryRegion* regions, std::size_t count,
                                        std::uint64_t limit, std::uint8_t* storage,
                                        std::size_t bytes) {
    if (storage_ != nullptr) {
        return PageError::AlreadyInitialized;
    }
    if (limit == 0 || limit % boot::kPageBytes != 0 || limit > (1ULL << 52) || storage == nullptr ||
        bytes < storage_bytes(limit)) {
        return PageError::InvalidStorage;
    }
    if (regions == nullptr || count == 0 || count > 512) {
        return PageError::InvalidMap;
    }
    std::uint64_t previous_end = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto& region = regions[i];
        if (region.length == 0 || region.physical_start > UINT64_MAX - region.length ||
            region.physical_start < previous_end || region.reserved != 0) {
            return PageError::InvalidMap;
        }
        previous_end = region.physical_start + region.length;
    }
    storage_ = storage;
    pages_ = limit / boot::kPageBytes;
    for (std::size_t i = 0; i < storage_bytes(limit); ++i) {
        storage_[i] = 0;
    }
    for (std::size_t i = 0; i < count; ++i) {
        const auto& region = regions[i];
        if (region.kind != boot::MemoryKind::Usable &&
            region.kind != boot::MemoryKind::BootloaderReclaimable) {
            continue;
        }
        const auto end = region.physical_start + region.length;
        auto first = region.physical_start / boot::kPageBytes;
        if (region.physical_start % boot::kPageBytes != 0) {
            ++first;
        }
        if (first == 0) {
            first = 1;
        }
        auto last = end / boot::kPageBytes;
        if (last > pages_) {
            last = pages_;
        }
        for (auto page = first; page < last; ++page) {
            const bool usable = region.kind == boot::MemoryKind::Usable;
            set_state(page, usable ? kFree : kReclaimable);
            if (usable) {
                ++metrics_.total_pages;
                ++metrics_.free_pages;
            } else {
                ++metrics_.reclaimable_pages;
            }
        }
    }
    return PageError::None;
}
PageResult PhysicalAllocator::allocate() {
    if (storage_ == nullptr) {
        return {0, PageError::NotInitialized};
    }
    if (metrics_.free_pages == 0) {
        return {0, PageError::Exhausted};
    }
    for (std::uint64_t searched = 0; searched < pages_; ++searched) {
        const auto page = cursor_;
        cursor_ = (cursor_ + 1) % pages_;
        if (state(page) == kFree) {
            set_state(page, kAllocated);
            --metrics_.free_pages;
            ++metrics_.allocated_pages;
            return {page * boot::kPageBytes, PageError::None};
        }
    }
    return {0, PageError::Exhausted};
}
PageError PhysicalAllocator::release(std::uint64_t address) {
    if (storage_ == nullptr) {
        return PageError::NotInitialized;
    }
    const auto page = address / boot::kPageBytes;
    if (address % boot::kPageBytes != 0 || page >= pages_ || state(page) != kAllocated) {
        return PageError::InvalidPage;
    }
    set_state(page, kFree);
    ++metrics_.free_pages;
    --metrics_.allocated_pages;
    return PageError::None;
}
std::uint64_t PhysicalAllocator::reclaim_bootloader() {
    if (storage_ == nullptr) {
        return 0;
    }
    const auto reclaimed = metrics_.reclaimable_pages;
    for (std::uint64_t page = 1; page < pages_; ++page) {
        if (state(page) == kReclaimable) {
            set_state(page, kFree);
        }
    }
    metrics_.total_pages += reclaimed;
    metrics_.free_pages += reclaimed;
    metrics_.reclaimable_pages = 0;
    return reclaimed;
}
PhysicalMetrics PhysicalAllocator::metrics() const { return metrics_; }
void record_page_fault() { ++page_faults; }
PhysicalAllocator& physical_allocator() { return allocator; }
MemoryMetrics get_metrics() {
    const auto stats = allocator.metrics();
    return {stats.total_pages, stats.free_pages, page_faults};
}
} // namespace minios::memory
