#pragma once
#include <cstdint>
namespace minios::arch::x86_64 {
struct PagePermissions {
    bool writable;
    bool executable;
    bool uncached;
    bool user = false;
};
struct PageTranslation {
    std::uint64_t physical;
    PagePermissions permissions;
    bool present;
};
struct TableProvider {
    void* context;
    std::uint64_t (*allocate)(void*);
    void (*release)(void*, std::uint64_t);
    void* (*access)(void*, std::uint64_t);
};
// Tablas nuevas de cuatro niveles, páginas base 4 KiB. No modifica tablas activas.
class PageTables {
  public:
    PageTables() = default;
    PageTables(const PageTables&) = delete;
    PageTables& operator=(const PageTables&) = delete;
    bool initialize(TableProvider provider);
    // PML4 nuevo: mitad alta supervisora prestada e inmutable; mitad baja propia.
    bool initialize_user(TableProvider provider, std::uint64_t supervisor_root);
    bool map(std::uint64_t virtual_address, std::uint64_t physical, PagePermissions permissions);
    PageTranslation translate(std::uint64_t virtual_address) const;
    // Liberar solo antes de activar; un espacio activo conserva todas sus tablas.
    void discard();
    std::uint64_t root() const { return root_; }

  private:
    std::uint64_t new_table();
    void release_tree(std::uint64_t physical, unsigned level);
    TableProvider provider_{};
    std::uint64_t root_ = 0;
    bool shared_upper_ = false;
};
using MemoryContinuation = void (*)();
// IF=0, todos los objetos vivos mapeados. No vuelve a la pila anterior.
extern "C" [[noreturn]] void activate_memory(std::uint64_t root, std::uint64_t stack_top,
                                             MemoryContinuation continuation);
// IF=0, raíz alineada y todos los objetos vivos mapeados; retorna sobre la misma pila.
void select_page_root(std::uint64_t root);
std::uint64_t current_page_root();
std::uint64_t current_stack_pointer();
extern "C" void trigger_unmapped_read();
} // namespace minios::arch::x86_64
