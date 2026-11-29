#pragma once
#include <minios/fs/types.hpp>
namespace minios::fs {
enum class Error {
    None,
    NotReady,
    InvalidArgument,
    InvalidPath,
    NotFound,
    AlreadyExists,
    NoSpace,
    NoMemory,
    TooBig
};
struct Transfer {
    Error error;
    std::size_t bytes;
};
// Cada asignación entrega al menos kMaxFileBytes y vive hasta release.
struct Storage {
    void* context;
    void* (*allocate)(void*);
    void (*release)(void*, void*);
};
// Perfil monohilo con exclusión externa; no suspende ni retiene buffers del llamador.
// El proveedor debe vivir hasta unmount. El volumen es dueño de sus asignaciones.
bool initialize(Storage storage);
void unmount();
Error create(const char* path, std::size_t length);
Transfer read(const char* path, std::size_t length, void* buffer, std::size_t capacity);
// Reemplaza todo el contenido. Un error conserva los datos anteriores.
Transfer write(const char* path, std::size_t length, const void* buffer, std::size_t bytes);
// Orden de creación. Devuelve 1 entrada, 0 al final o error; no deja datos en entry al fallar.
Transfer list(std::size_t index, DirectoryEntry& entry);
} // namespace minios::fs
