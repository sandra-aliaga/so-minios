#include <minios/user/calls.hpp>
// Se compila con headers compartidos/de usuario; nunca se ejecuta como prueba host.
std::int64_t verify_user_calls(void* buffer, std::size_t bytes, minios::user::SystemInfo& info) {
    using namespace minios::user;
    return read(buffer, bytes) + write(buffer, bytes) + process_id() + thread_id() +
           system_info(info);
}

std::int64_t verify_file_calls(const char* path, std::size_t length, void* buffer) {
    minios::fs::DirectoryEntry entry{};
    return minios::user::file_create(path, length) +
           minios::user::file_write(path, length, buffer, 1) +
           minios::user::file_read(path, length, buffer, 1) + minios::user::file_list(0, entry);
}
