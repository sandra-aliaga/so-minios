#pragma once
#include <cstddef>
#include <cstdint>
#include <minios/user/service_numbers.h>
#include <minios/user/syscall_abi.hpp>
namespace minios::user {
enum class Service : std::uint64_t {
    Read = MINIOS_SYS_READ,
    Write = MINIOS_SYS_WRITE,
    Exit = MINIOS_SYS_EXIT,
    ProcessId = MINIOS_SYS_PROCESS_ID,
    ThreadId = MINIOS_SYS_THREAD_ID,
    SystemInfo = MINIOS_SYS_SYSTEM_INFO,
    FileCreate = MINIOS_SYS_FILE_CREATE,
    FileRead = MINIOS_SYS_FILE_READ,
    FileWrite = MINIOS_SYS_FILE_WRITE,
    FileList = MINIOS_SYS_FILE_LIST
};
enum class Error : std::int64_t {
    NotFound = -2,
    NoContext = -3,
    NoMemory = -12,
    AlreadyExists = -17,
    NoSpace = -28,
    Io = -5,
    BadDescriptor = -9,
    Again = -11,
    Fault = -14,
    NoDevice = -19,
    InvalidArgument = -22,
    Unsupported = kUnsupportedCall,
    TooBig = -7,
    Overflow = -75
};
inline constexpr std::size_t kServiceCount = MINIOS_SYS_COUNT;
inline constexpr std::size_t kMaxTransfer = MINIOS_SYS_MAX_TRANSFER;
// Copia estable sin direcciones privadas. Tamaño y versión se comprueban en la llamada.
struct SystemInfo {
    std::uint64_t abi_version, byte_size;
    std::uint64_t process_count, thread_count;
    std::uint64_t runnable_threads, running_threads, blocked_threads;
    std::uint64_t total_pages, free_pages, allocated_pages;
    std::uint64_t timer_ticks, timer_frequency;
    std::uint64_t syscall_calls, syscall_errors;
};
static_assert(sizeof(SystemInfo) == 112);
static_assert(offsetof(SystemInfo, syscall_calls) == 96);
} // namespace minios::user
