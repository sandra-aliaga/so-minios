#include <minios/memory/user_space.hpp>
namespace minios::memory {
bool UserAddressSpace::add_page(std::uint64_t address, bool executable) {
    const auto physical = provider_.pages.allocate(provider_.pages.context);
    if (physical == 0) {
        return false;
    }
    auto* bytes =
        static_cast<std::uint8_t*>(provider_.pages.access(provider_.pages.context, physical));
    if (bytes == nullptr) {
        provider_.pages.release(provider_.pages.context, physical);
        return false;
    }
    for (unsigned i = 0; i < 4096; ++i) {
        bytes[i] = 0;
    }
    pages_[page_count_++] = physical;
    return tables_.map(address, physical, {!executable, executable, false, true});
}
bool UserAddressSpace::initialize(UserMemory provider, UserImage image) {
    if (root() != 0 || provider.active_root == nullptr || image.code == nullptr ||
        image.code_bytes == 0 || image.code_bytes > 4096 || image.thread_capacity == 0 ||
        image.thread_capacity > kMaxUserThreads) {
        return false;
    }
    provider_ = provider;
    if (!tables_.initialize_user(provider.pages, provider.supervisor_root)) {
        return false;
    }
    bool valid = add_page(kUserCode, true) && add_page(kUserData, false);
    for (std::size_t slot = 0; valid && slot < image.thread_capacity; ++slot) {
        const auto bottom = 0x800000ULL + slot * 0x10000ULL;
        for (unsigned page = 0; valid && page < 4; ++page) {
            valid = add_page(bottom + page * 4096, false);
        }
    }
    if (!valid) {
        (void)discard();
        return false;
    }
    auto* destination =
        static_cast<std::uint8_t*>(provider.pages.access(provider.pages.context, pages_[0]));
    const auto* source = static_cast<const std::uint8_t*>(image.code);
    for (std::size_t i = 0; i < image.code_bytes; ++i) {
        destination[i] = source[i];
    }
    capacity_ = image.thread_capacity;
    return true;
}
bool UserAddressSpace::discard() {
    if (root() == 0) {
        return true;
    }
    if (provider_.active_root(provider_.pages.context) == root()) {
        return false;
    }
    tables_.discard();
    for (std::size_t i = 0; i < page_count_; ++i) {
        provider_.pages.release(provider_.pages.context, pages_[i]);
        pages_[i] = 0;
    }
    page_count_ = 0;
    capacity_ = 0;
    return true;
}
std::uint64_t UserAddressSpace::stack_top(std::size_t slot) const {
    return slot < capacity_ ? 0x804000ULL + slot * 0x10000ULL : 0;
}
arch::x86_64::PageTranslation UserAddressSpace::translate(std::uint64_t address) const {
    return tables_.translate(address);
}
bool UserAddressSpace::validate_buffer(std::uint64_t address, std::size_t bytes,
                                       bool writable) const {
    if (bytes == 0) {
        return true;
    }
    constexpr std::uint64_t kUserLimit = 1ULL << 47;
    if (root() == 0 || address < 4096 || address >= kUserLimit || bytes > kUserLimit - address) {
        return false;
    }
    const auto end = address + bytes;
    for (auto page = address & ~4095ULL; page < end; page += 4096) {
        const auto mapping = translate(page);
        if (!mapping.present || !mapping.permissions.user ||
            (writable && !mapping.permissions.writable) ||
            provider_.pages.access(provider_.pages.context, mapping.physical) == nullptr) {
            return false;
        }
    }
    return true;
}
bool UserAddressSpace::copy_from(void* destination, std::uint64_t address,
                                 std::size_t bytes) const {
    if ((bytes != 0 && destination == nullptr) || !validate_buffer(address, bytes, false)) {
        return false;
    }
    auto* output = static_cast<std::uint8_t*>(destination);
    for (std::size_t done = 0; done < bytes;) {
        const auto mapping = translate(address + done);
        const auto offset = mapping.physical & 4095;
        const auto* page = static_cast<const std::uint8_t*>(
            provider_.pages.access(provider_.pages.context, mapping.physical - offset));
        auto count = 4096 - offset;
        if (count > bytes - done) {
            count = bytes - done;
        }
        for (std::size_t i = 0; i < count; ++i) {
            output[done + i] = page[offset + i];
        }
        done += count;
    }
    return true;
}
bool UserAddressSpace::copy_to(std::uint64_t address, const void* source, std::size_t bytes) const {
    if ((bytes != 0 && source == nullptr) || !validate_buffer(address, bytes, true)) {
        return false;
    }
    const auto* input = static_cast<const std::uint8_t*>(source);
    for (std::size_t done = 0; done < bytes;) {
        const auto mapping = translate(address + done);
        const auto offset = mapping.physical & 4095;
        auto* page = static_cast<std::uint8_t*>(
            provider_.pages.access(provider_.pages.context, mapping.physical - offset));
        auto count = 4096 - offset;
        if (count > bytes - done) {
            count = bytes - done;
        }
        for (std::size_t i = 0; i < count; ++i) {
            page[offset + i] = input[done + i];
        }
        done += count;
    }
    return true;
}
} // namespace minios::memory
