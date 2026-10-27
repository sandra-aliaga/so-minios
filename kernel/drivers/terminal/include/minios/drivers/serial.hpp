#pragma once

#include <cstddef>
#include <cstdint>

namespace minios::drivers::serial {

// COM1 por sondeo, para el arranque con una CPU e interrupciones deshabilitadas.
// Devuelve false si falla el loopback; sin inicialización, descarta la salida.
bool initialize();
struct Transfer {
    std::size_t bytes;
    bool failed;
};
// Transferencias crudas, sin espera ni conversión CR/LF: un sondeo por byte, IF=0.
// bytes=0 sin failed indica falta de disponibilidad; puede haber transferencia parcial.
Transfer read_bytes(std::uint8_t* buffer, std::size_t capacity);
Transfer write_bytes(const std::uint8_t* buffer, std::size_t bytes);
// El mensaje se toma prestado durante la llamada. El sondeo tiene un límite
// por carácter y descarta el resto del mensaje si el dispositivo no responde.
// false si falta inicialización, el argumento es nulo o vence el sondeo acotado.
// Puede haber salida parcial. El llamador serializa el acceso al dispositivo.
bool try_write(const char* message);
void write(const char* message);
void write_hex(std::uint64_t value);
void write_decimal(std::uint64_t value);

} // namespace minios::drivers::serial
