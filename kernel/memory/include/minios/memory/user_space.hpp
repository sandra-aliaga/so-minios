#pragma once
#include <cstddef>
#include <cstdint>
#include <minios/arch/x86_64/paging.hpp>
namespace minios::memory {
inline constexpr std::uint64_t kUserCode = 0x400000;
inline constexpr std::uint64_t kUserData = 0x600000;
inline constexpr std::size_t kMaxUserThreads = 8;
struct UserImage {
    const void* code;
    std::size_t code_bytes;
    std::size_t thread_capacity;
};
struct UserMemory {
    arch::x86_64::TableProvider pages;
    std::uint64_t supervisor_root;
    std::uint64_t (*active_root)(void* context);
};
// Memoria acotada: código RX, datos compartidos RW/NX y pilas RW/NX de 4 páginas.
// Una CPU, IF=0. Preparar inactivo; el supervisor prestado debe vivir todo el espacio.
class UserAddressSpace {
  public:
    bool initialize(UserMemory provider, UserImage image);
    bool discard();
    // Valida el rango completo antes de copiar; no admite hojas supervisoras.
    bool validate_buffer(std::uint64_t address, std::size_t bytes, bool writable) const;
    bool copy_from(void* destination, std::uint64_t address, std::size_t bytes) const;
    bool copy_to(std::uint64_t address, const void* source, std::size_t bytes) const;
    std::uint64_t root() const { return tables_.root(); }
    std::size_t capacity() const { return capacity_; }
    std::uint64_t stack_top(std::size_t slot) const;
    arch::x86_64::PageTranslation translate(std::uint64_t address) const;

  private:
    bool add_page(std::uint64_t address, bool executable);
    UserMemory provider_{};
    arch::x86_64::PageTables tables_;
    std::uint64_t pages_[2 + 4 * kMaxUserThreads]{};
    std::size_t page_count_ = 0;
    std::size_t capacity_ = 0;
};
} // namespace minios::memory
