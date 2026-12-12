#pragma once

namespace minios::debug {

enum class LogLevel { Trace, Debug, Info, Warn, Error, Fatal };

using LogSink = void (*)(const char*);

// Configurar y usar durante el arranque con una CPU e interrupciones deshabilitadas.
// El destino toma prestados los fragmentos durante cada llamada; nullptr lo desactiva.
void set_sink(LogSink sink);
// El mensaje terminado en NUL se toma prestado solo durante la llamada.
void log(LogLevel level, const char* message);

// Emite texto con un código de estilo de <minios/debug/style.hpp> y restablece el color.
void write_styled(const char* ansi_code, const char* text);

// Emite un encabezado de sección principal y una subsección usando el destino activo.
void write_section(const char* title);
void write_subsection(const char* title);

// Emite la etiqueta de verificación exitosa sin corchetes en verde clásico.
void write_ok_prefix();
void write_ok(const char* message);

} // namespace minios::debug
