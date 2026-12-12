#pragma once

namespace minios::debug::style {

// Códigos ANSI clásicos de terminal centralizados para evitar secuencias literales
// dispersas en los módulos del kernel.
inline constexpr const char* kReset = "\x1b[0m";
inline constexpr const char* kBold = "\x1b[1m";
inline constexpr const char* kDim = "\x1b[2m";

inline constexpr const char* kRed = "\x1b[31m";
inline constexpr const char* kGreen = "\x1b[32m";
inline constexpr const char* kYellow = "\x1b[33m";
inline constexpr const char* kBlue = "\x1b[34m";
inline constexpr const char* kCyan = "\x1b[36m";

inline constexpr const char* kBoldRed = "\x1b[1;31m";
inline constexpr const char* kBoldGreen = "\x1b[1;32m";
inline constexpr const char* kBoldYellow = "\x1b[1;33m";
inline constexpr const char* kBoldBlue = "\x1b[1;34m";
inline constexpr const char* kBoldCyan = "\x1b[1;36m";

} // namespace minios::debug::style
