#pragma once

namespace minios::debug {

enum class LogLevel { Trace, Debug, Info, Warn, Error, Fatal };

// El mensaje terminado en NUL se toma prestado solo durante la llamada.
// La implementación elige el destino y garantiza salida segura ante interrupciones.
void log(LogLevel level, const char* message);

} // namespace minios::debug
