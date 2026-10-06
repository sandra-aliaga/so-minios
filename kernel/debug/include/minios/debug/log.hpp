#pragma once

namespace minios::debug {

enum class LogLevel { Trace, Debug, Info, Warn, Error, Fatal };

using LogSink = void (*)(const char*);

// Configurar y usar durante el arranque con una CPU e interrupciones deshabilitadas.
// El destino toma prestados los fragmentos durante cada llamada; nullptr lo desactiva.
void set_sink(LogSink sink);
// El mensaje terminado en NUL se toma prestado solo durante la llamada.
void log(LogLevel level, const char* message);

} // namespace minios::debug
