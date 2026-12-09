#pragma once
#include <cstddef>
#include <cstdint>
#include <minios/fs/types.hpp>
#include <minios/user/services.hpp>
namespace minios::user {
// Solo en CPL 3 x86-64; la barrera impide mover accesos a buffers a través de la llamada.
inline std::int64_t call(Service service, std::uint64_t a0 = 0, std::uint64_t a1 = 0,
                         std::uint64_t a2 = 0, std::uint64_t a3 = 0, std::uint64_t a4 = 0,
                         std::uint64_t a5 = 0) {
    register std::uint64_t fourth asm("r10") = a3;
    register std::uint64_t fifth asm("r8") = a4;
    register std::uint64_t sixth asm("r9") = a5;
    std::int64_t result;
    asm volatile("int $0x80"
                 : "=a"(result)
                 : "a"(static_cast<std::uint64_t>(service)), "D"(a0), "S"(a1), "d"(a2), "r"(fourth),
                   "r"(fifth), "r"(sixth)
                 : "memory", "cc");
    return result;
}
inline std::int64_t read(void* buffer, std::size_t bytes) {
    return call(Service::Read, 0, reinterpret_cast<std::uint64_t>(buffer), bytes);
}
inline std::int64_t write(const void* buffer, std::size_t bytes, std::uint64_t descriptor = 1) {
    return call(Service::Write, descriptor, reinterpret_cast<std::uint64_t>(buffer), bytes);
}
inline std::int64_t process_id() { return call(Service::ProcessId); }
inline std::int64_t thread_id() { return call(Service::ThreadId); }
inline std::int64_t system_info(SystemInfo& info) {
    return call(Service::SystemInfo, reinterpret_cast<std::uint64_t>(&info), sizeof(info));
}
inline std::int64_t file_create(const char* path, std::size_t length) {
    return call(Service::FileCreate, reinterpret_cast<std::uint64_t>(path), length);
}
inline std::int64_t file_read(const char* path, std::size_t length, void* buffer,
                              std::size_t capacity) {
    return call(Service::FileRead, reinterpret_cast<std::uint64_t>(path), length,
                reinterpret_cast<std::uint64_t>(buffer), capacity);
}
inline std::int64_t file_write(const char* path, std::size_t length, const void* buffer,
                               std::size_t bytes) {
    return call(Service::FileWrite, reinterpret_cast<std::uint64_t>(path), length,
                reinterpret_cast<std::uint64_t>(buffer), bytes);
}
inline std::int64_t file_list(std::size_t index, fs::DirectoryEntry& entry) {
    return call(Service::FileList, index, reinterpret_cast<std::uint64_t>(&entry), sizeof(entry));
}
[[noreturn]] inline void exit_thread(std::uint64_t code) {
    (void)call(Service::Exit, code);
    for (;;) {
        asm volatile("ud2");
    }
}
} // namespace minios::user
