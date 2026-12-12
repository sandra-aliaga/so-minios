#include "fetch_banner.hpp"
#include <cstddef>
#include <cstdint>
#include <minios/boot/boot_info.hpp>
#include <minios/core/memory_boot.hpp>
#include <minios/debug/log.hpp>
#include <minios/debug/style.hpp>
#include <minios/drivers/serial.hpp>
#include <minios/memory/physical.hpp>
#include <minios_fetch_assets.hpp>

namespace minios::core {
namespace {

constexpr const char* kSeparator = "-------------------------------------";
constexpr std::size_t kLogoGapColumns = 3;
constexpr std::size_t kInfoRowCount = 7;

const char* non_empty_or(const char* value, const char* fallback) {
    return (value != nullptr && value[0] != '\0') ? value : fallback;
}

void write_spaces(std::size_t count) {
    while (count > 0) {
        drivers::serial::write(" ");
        --count;
    }
}

void write_key(const char* label) {
    debug::write_styled(debug::style::kGreen, label);
    drivers::serial::write(": ");
}

void write_info_row(std::size_t index, const char* loader_name, const char* mode_label,
                    const memory::PhysicalMetrics& metrics) {
    switch (index) {
    case 0:
        write_key("OS");
        drivers::serial::write("MiniOS x86-64");
        break;
    case 1:
        write_key("Kernel");
        drivers::serial::write("freestanding ELF64");
        break;
    case 2:
        write_key("Loader");
        drivers::serial::write(loader_name);
        break;
    case 3:
        write_key("Modo");
        drivers::serial::write(mode_label);
        break;
    case 4: {
        const auto free_mib = (metrics.free_pages * boot::kPageBytes) / (1024ULL * 1024ULL);
        write_key("Memoria");
        drivers::serial::write_decimal(metrics.allocated_pages);
        drivers::serial::write("/");
        drivers::serial::write_decimal(metrics.total_pages);
        drivers::serial::write(" páginas (");
        drivers::serial::write_decimal(free_mib);
        drivers::serial::write(" MiB libres)");
        break;
    }
    case 5:
        write_key("Paginación");
        drivers::serial::write("4 KiB · pila con guarda");
        break;
    case 6:
        write_key("Sistema");
        drivers::serial::write("GDT · IDT · TSS · PIC · PIT 100 Hz");
        break;
    default:
        break;
    }
}

} // namespace

void print_fetch_banner(const char* mode_label) {
    const auto snapshot = boot_snapshot();
    const auto metrics = memory::physical_allocator().metrics();
    const char* loader_name = non_empty_or(snapshot.bootloader_name, "UEFI propio");
    const char* effective_mode = non_empty_or(mode_label, "Estándar");

    const std::size_t logo_rows = fetch_assets::kLogoLineCount;
    const std::size_t title_rows = fetch_assets::kTitleLineCount;
    const bool has_logo = logo_rows > 0;
    const bool has_title = title_rows > 0;
    const std::size_t info_start = has_title ? title_rows + 1 : 0;
    const std::size_t right_rows = info_start + kInfoRowCount;
    const std::size_t total_rows = logo_rows > right_rows ? logo_rows : right_rows;
    const std::size_t left_width = fetch_assets::kLogoMaxColumns + kLogoGapColumns;

    for (std::size_t row = 0; row < total_rows; ++row) {
        const bool has_right = row < right_rows;
        drivers::serial::write("  ");

        if (has_logo) {
            std::size_t printed_columns = 0;
            if (row < logo_rows) {
                const auto& line = fetch_assets::kLogoLines[row];
                debug::write_styled(debug::style::kCyan, line.text);
                printed_columns = line.columns;
            }
            if (has_right && printed_columns < left_width) {
                write_spaces(left_width - printed_columns);
            }
        }

        if (has_right) {
            if (has_title && row < title_rows) {
                debug::write_styled(debug::style::kBoldCyan, fetch_assets::kTitleLines[row]);
            } else if (has_title && row == title_rows) {
                debug::write_styled(debug::style::kDim, kSeparator);
            } else {
                write_info_row(row - info_start, loader_name, effective_mode, metrics);
            }
        }

        drivers::serial::write("\n");
    }

    drivers::serial::write("\n");
}

} // namespace minios::core
