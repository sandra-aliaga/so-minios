#pragma once
#include <cstddef>
#include <cstdint>
namespace minios::fs {
inline constexpr std::size_t kMaxFiles = 8;
inline constexpr std::size_t kMaxNameLength = 31;
inline constexpr std::size_t kMaxPathLength = kMaxNameLength + 1;
inline constexpr std::size_t kMaxFileBytes = 256;
struct DirectoryEntry {
    char name[kMaxNameLength + 1];
    std::uint64_t byte_size;
};
static_assert(sizeof(DirectoryEntry) == 40);
static_assert(offsetof(DirectoryEntry, byte_size) == 32);
} // namespace minios::fs
