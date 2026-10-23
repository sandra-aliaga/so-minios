#pragma once
#include <cstdint>
namespace minios::user {
inline constexpr std::uint64_t kAbiVersion = 1;
inline constexpr unsigned kCallVector = 0x80;
inline constexpr std::int64_t kUnsupportedCall = -38;
// int 0x80: RAX número; RDI, RSI, RDX, R10, R8, R9 argumentos; RAX resultado.
// El resto de registros generales y flags aritméticos/DF se conservan. IF=1, IOPL=0.
struct CallRequest {
    std::uint64_t number;
    std::uint64_t arguments[6];
};
} // namespace minios::user
