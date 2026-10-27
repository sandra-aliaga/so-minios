#include <minios/user/calls.hpp>
// Se compila con headers compartidos/de usuario; nunca se ejecuta como prueba host.
std::int64_t verify_user_calls(void* buffer, std::size_t bytes, minios::user::SystemInfo& info) {
    using namespace minios::user;
    return read(buffer, bytes) + write(buffer, bytes) + process_id() + thread_id() +
           system_info(info);
}
