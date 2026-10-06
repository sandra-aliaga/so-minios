#pragma once

#include <cstdint>

namespace minios::drivers::serial {

// COM1 por sondeo, para el arranque con una CPU e interrupciones deshabilitadas.
// Devuelve false si falla el loopback; sin inicialización, descarta la salida.
bool initialize();
// El mensaje se toma prestado durante la llamada. El sondeo tiene un límite
// por carácter y descarta el resto del mensaje si el dispositivo no responde.
void write(const char* message);
void write_hex(std::uint64_t value);
void write_decimal(std::uint64_t value);

} // namespace minios::drivers::serial
